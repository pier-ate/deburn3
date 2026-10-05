// render_007 (config/tu_split.csv tu 65, 0x340E0-0x38200, .CRT$XCU segment 59).
// Light-trail ribbons drawn from the effects pass (0x17F871 begin, 0x17F90F/0x17F949/0x17F972
// per trail, 0x17F98C end), plus a few neighbours whose ownership is not settled (see the notes on
// each). The range probably holds more than one source file.
#include <stddef.h>
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/defs.h"
#include <xtl.h>
#include "rw/rwcore.h"
#include "render/graphicsmgr.h"
#include "render/trails.h"
#include "core/conv.h"
#include "race/playerflow.h"
#include "vehicle/collisionhull.h"     // Vec4Min

// The online library's allocator hook (cg1/lobbyclient.h), also used for the trail memory.
extern void *(*g_onlineAlloc)(int size, int flags);   // 0x007593D4

// FUNCTION: 0x000340e0 ?Lerp@@YA?AUCVec4@@ABU1@0M@Z  (NONMATCHING: header body spills a/b through pointer locals; this copy names the parameters in the asm)
// With `mov esi, a` / `mov edi, b` naming the reference parameters directly, the copy matches
// (build/agent_e2/scratch/lerp.cpp); the pointer-local form in include/core/vec4.h was chosen for
// the HUD's inlined uses, and the header owner has to reconcile the two.
// The out-of-line copy of core/vec4.h's Lerp: the ribbon draw (0x34130, 0x3465C) is the first
// module in link order that calls it without inlining it. Also called by hud_010 (0x542D0).
HEADER_INLINE(CVec4 Lerp(const CVec4 &a, const CVec4 &b, float t))

bool g_trailsPassB;                     // 0x0045D190
bool g_trailsPassA;                     // 0x0045D191

// Field view of a CStreak for Init (the header keeps the tail as padding); offsets checked below.
struct CStreakView
{
    CStreakList      lists[2];          // +0x00, +0x1C
    void            *texture;           // +0x38
    const CStreakDef *def;              // +0x3C
    CVec4            colour[3];         // +0x40
    CVec4            one;               // +0x70
    CVec4            zero;              // +0x80
    float            dir[3];            // +0x90
    int              f9C;               // +0x9C
    float            fA0;               // +0xA0
    float            fA4;               // +0xA4
    float            fA8;               // +0xA8
    int              fAC;               // +0xAC
    int              mode;              // +0xB0
    float            fB4;               // +0xB4
    int              fB8;               // +0xB8
    float            time;              // +0xBC
    int              fC0, fC4, fC8, fCC, fD0, fD4, fD8, fDC;   // +0xC0..+0xDC
    float            fE0, fE4;          // +0xE0, +0xE4
    int              fE8;               // +0xE8
    char             _padEC[0xF0 - 0xEC];
    float            fF0;               // +0xF0
    float            fF4;               // +0xF4
    int              blend;             // +0xF8
};
typedef char CheckOfs_CStreakView[(offsetof(CStreakView, def) == 0x3C && offsetof(CStreakView, one) == 0x70 && offsetof(CStreakView, mode) == 0xB0 && offsetof(CStreakView, blend) == 0xF8) ? 1 : -1];

static __forceinline void StreakByteColour(CVec4 &dst, const unsigned char *src)
{
    dst.x = (float)src[0];
    dst.y = (float)src[1];
    dst.z = (float)src[2];
    dst.w = (float)src[3];
}

// FUNCTION: 0x00035740 (NONMATCHING field sequence, switch and jump table right; game batches the four byte loads of each colour before the stores (our loads stay interleaved), re-reads this->def per group, stores zero(0x80) before one(0x70) before dir(0x90), copies def+0x44 with movss; tried: helper with pointer, per-group def local, float locals fwd/rev, store group permutations)
void CStreak::Init(int type)
{
    CStreakView *s = (CStreakView *)this;
    const CStreakDef *d = &g_streakDefs[type];
    s->def = d;
    s->texture = 0;
    int n0 = d->count0;
    s->lists[0].count = n0;
    s->lists[0].next = 0;
    s->lists[0].interval = 0.0f;
    if (n0 == 0)
        s->lists[0].segs = 0;
    else
        s->lists[0].segs = (CStreakSegment *)g_onlineAlloc(n0 * (int)sizeof(CStreakSegment), 0);
    int n1 = s->def->count1;
    s->lists[1].count = n1;
    s->lists[1].next = 0;
    s->lists[1].interval = 0.0f;
    if (n1 == 0)
        s->lists[1].segs = 0;
    else
        s->lists[1].segs = (CStreakSegment *)g_onlineAlloc(n1 * (int)sizeof(CStreakSegment), 0);
    {
        const CStreakDef *dd = s->def;
        s->colour[0].w = (float)dd->colour[0][3];
        s->colour[0].z = (float)dd->colour[0][2];
        s->colour[0].y = (float)dd->colour[0][1];
        s->colour[0].x = (float)dd->colour[0][0];
    }
    {
        const CStreakDef *dd = s->def;
        s->colour[1].w = (float)dd->colour[1][3];
        s->colour[1].z = (float)dd->colour[1][2];
        s->colour[1].y = (float)dd->colour[1][1];
        s->colour[1].x = (float)dd->colour[1][0];
    }
    {
        const CStreakDef *dd = s->def;
        s->colour[2].w = (float)dd->colour[2][3];
        s->colour[2].z = (float)dd->colour[2][2];
        s->colour[2].y = (float)dd->colour[2][1];
        s->colour[2].x = (float)dd->colour[2][0];
    }
    float v = 0.5f;
    if (s->def->dim == 0)
        v = 0.25f;
    CVec4 scale;
    scale.x = scale.y = scale.z = v;
    scale.w = 1.0f;
    s->colour[0] *= scale;
    s->colour[1] *= scale;
    s->colour[2] *= scale;
    s->dir[0] = 0.0f; s->dir[1] = 0.0f; s->dir[2] = 0.0f;
    s->one.x = 1.0f; s->one.y = 1.0f; s->one.z = 1.0f; s->one.w = 1.0f;
    s->zero.x = 0.0f; s->zero.y = 0.0f; s->zero.z = 0.0f; s->zero.w = 0.0f;
    s->f9C = s->def->f70;
    s->fA4 = s->def->f44;
    s->fA0 = 0.0f;
    s->fA8 = 0.0f;
    s->fAC = s->def->f74;
    s->time = 0.0f;
    s->fB4 = s->def->f10;
    s->fB8 = s->def->f14;
    s->fC8 = s->def->f34;
    s->fCC = s->def->f38;
    s->fC0 = s->def->f3C;
    s->fC4 = s->def->f40;
    s->fD4 = s->def->f28;
    s->fD8 = s->def->f2C;
    s->fDC = s->def->f30;
    s->fE8 = s->def->f58;
    s->fE0 = s->def->f4C;
    s->fE4 = Sqrt(1.0f - s->def->f4C * s->def->f4C);
    s->fD0 = s->def->f6C;
    s->fF4 = s->fB4;
    s->fF0 = s->def->f78 * s->fB4;
    s->blend = s->def->blend;
    switch (s->def->mode) {
    case 0:
        s->mode = s->def->hasList1 != 0;
        break;
    case 1:
        s->mode = (s->def->hasList1 != 0) + 2;
        break;
    case 2:
        s->mode = 4;
        break;
    case 3:
        s->mode = 5;
        break;
    }
}

// FUNCTION: 0x00035a80  (NONMATCHING: with the driver's inlining budget (HARNESS-LINK /d2:-inlT60, esc9) Normalise is called out of line (0x11640) and `this` comes from the stack as in the game; left: the game keeps max/d at esp+0x30 and limit at +0x20 (ours swapped) and re-reads d.y for Dir()[2]; tried: limit declared first, `CVec4 d; d = dir;` (kept: gives the game's movaps copy))
// Per-frame set-up: the two colours (scaled, clamped, alpha 1) and the normalised direction.
// The direction's z takes y again (as in the game).
void CStreak::Update(const CVec4 &colour, const CVec4 &dir)
{
    CStreakStyle *style = Style();
    CVec4 max;
    max.w = 1.0f;
    if (style->bright) {
        max.x = 1.99f;
        max.y = 1.99f;
        max.z = 1.99f;
    } else {
        max.x = 1.0f;
        max.y = 1.0f;
        max.z = 1.0f;
    }
    CVec4 limit;
    limit = max;
    ColourA() = colour * style->scaleA;
    ColourB() = colour * Style()->scaleB;
    ColourA().w = 1.0f;
    ColourB().w = 1.0f;
    ColourA() = Vec4Min(ColourA(), limit);
    ColourB() = Vec4Min(ColourB(), limit);
    CVec4 d;
    d = dir;
    d.x = dir.x;
    d.y = Style()->dirY * dir.y;
    d.z = dir.z;
    d.Normalise();
    Dir()[0] = d.x;
    Dir()[1] = d.y;
    Dir()[2] = d.y;
}

// FUNCTION: 0x00035c00  (NONMATCHING: convention; the game has this=EAX, pos=EDX, colour on the stack; ours this=ECX, pos=EAX, colour=EDX)
// Pinning colour (CONV_STACK_ASM) moves it to the stack but `this`/pos stay ECX/EAX; putting pos
// last moves `second` into AL instead. The body otherwise lines up.
// Adds a segment at the head of one of the streak's rings unless the last one is too recent
// (`force` skips that check). Called by the car light-trail code (0x182072, 0x18249B, 0x182909).
bool CStreak::AddSegment(const CVec4 &pos, const CVec4 &colour, float segTime, float inner,
                         float width, float u, float v, float alpha, bool force, bool second)
{
    CStreakList *list = second ? &lists[1] : &lists[0];
    CStreakSegment *seg = &list->segs[list->next];
    if (!force && time - seg->time < list->interval)
        return false;
    seg->pos[0] = pos.x;
    seg->pos[1] = pos.y;
    seg->pos[2] = pos.z;
    seg->time = segTime;
    CVec4 c = colour;
    seg->colour[0] = c.x;
    seg->colour[1] = c.y;
    seg->colour[2] = c.z;
    seg->alpha = alpha;
    seg->inner = width * 0.5f;
    seg->outer = seg->inner + inner;
    seg->u = u;
    seg->v = v;
    list->lastTime = segTime;
    if (list->next == 0)
        list->next = list->count;
    list->next--;
    return true;
}

// FUNCTION: 0x00035d00
// Blend states for one trail style; called by the ribbon draw (0x34130) before flushing states.
void SetTrailBlend(const CStreak *style)
{
    g_rwXbStageTexture[0] = style->texture;
    switch (style->blend) {
    case TRAILBLEND_ALPHA:
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        break;
    case TRAILBLEND_SUBTRACT:
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
        RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_REVSUBTRACT);
        break;
    case TRAILBLEND_ADD:
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
        RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        break;
    }
}

// FUNCTION: 0x00035ea0
// Back to normal alpha blending after a non-default style; unbinds the texture.
void ResetTrailBlend(const CStreak *style)
{
    if (style->blend != TRAILBLEND_ALPHA) {
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    }
    g_rwXbStageTexture[0] = NULL;
}

// FUNCTION: 0x00035f40
// States for the whole trail pass: blended, alpha test set to alpha > 2 but left off, no z-write, the manager's
// trail shaders. The two flags select which halves of each trail get drawn (read at 0x17F91E and
// 0x17F954).
void BeginTrails(bool passB, bool passA)
{
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATER);
    RwXbSetRenderState(D3DRS_ALPHAREF, 2);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_DITHERENABLE, TRUE);
    RwXbSetVertexShader(g_graphicsManager.m_trailVS);
    RwXbSetPixelShader(g_graphicsManager.m_trailPS);
    g_trailsPassB = passB;
    g_trailsPassA = passA;
}

// FUNCTION: 0x00036070
// Restores the defaults the trail pass changed.
void EndTrails()
{
    RwXbSetStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    RwXbSetStageState(0, D3DTSS_ALPHAKILL, D3DTALPHAKILL_DISABLE);
    RwXbSetStageState(0, D3DTSS_COLOROP, D3DTOP_DISABLE);
    RwXbSetStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    RwXbSetStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    RwXbSetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    RwXbSetRenderState(D3DRS_DITHERENABLE, FALSE);
}

// FUNCTION: 0x00036220
// Sits between the trail functions but belongs to the per-player flow objects (callers 0x45E6C,
// 0x168416-0x16924D, 0x17A042); its owning file is unknown.
bool CPlayerFlow::TestFlag(int bit) const
{
    return (m_flags & ((unsigned __int64)1 << bit)) != 0;
}

// FUNCTION: 0x00036250  (NONMATCHING: order of the four lifetimes in the sum and the scheduling of the count/groups stores)
// The game sums life[3]+life[1]+life[0]+life[2] whatever order the source uses (24 permutations
// and three bracketings tried) and loads life before multiplying for rings 0, 1, 3 but not 2; the
// operand order of `scale * life` has no effect. A loop form is not unrolled.
// Splits the def's point budget over the four rings by weight (rounded up to whole groups) and
// carves each ring's groups out of the shared trail memory, 16-byte aligned.
void CTrailPool::Init(bool big, const CTrailDef *def)
{
    float points;
    if (big)
        points = def->pointsBig * 0.6666667f;
    else
        points = def->points;
    if (points < 1.0f) {
        current = -1;
        memset(ring, 0, sizeof(ring));
        return;
    }
    float scale = points / (def->life[3] + def->life[1] + def->life[0] + def->life[2]);
    ring[0].count = ((int)(def->life[0] * scale) + 3) & ~3;
    ring[1].count = ((int)(def->life[1] * scale) + 3) & ~3;
    ring[2].count = ((int)(scale * def->life[2]) + 3) & ~3;
    int used = (g_trailMemoryUsed + 15) & ~15;
    ring[0].groups = (CTrailGroup *)&g_trailMemory[used];
    ring[3].count = ((int)(def->life[3] * scale) + 3) & ~3;
    used = (used + ring[0].count / 4 * (int)sizeof(CTrailGroup) + 15) & ~15;
    ring[1].groups = (CTrailGroup *)&g_trailMemory[used];
    used = (used + ring[1].count / 4 * (int)sizeof(CTrailGroup) + 15) & ~15;
    ring[2].groups = (CTrailGroup *)&g_trailMemory[used];
    used = (used + ring[2].count / 4 * (int)sizeof(CTrailGroup) + 15) & ~15;
    ring[3].groups = (CTrailGroup *)&g_trailMemory[used];
    g_trailMemoryUsed = used + ring[3].count / 4 * (int)sizeof(CTrailGroup);
    ring[0].life = def->life[0];
    ring[1].life = def->life[1];
    ring[2].life = def->life[2];
    ring[3].life = def->life[3];
}

// FUNCTION: 0x000363c0
// Marks every point unused and rewinds the rings.
void CTrailPool::Clear()
{
    for (int r = 0; r < 4; r++) {
        for (int g = 0; g < ring[r].count / 4; g++) {
            ring[r].groups[g].time[0] = -9999.0f;
            ring[r].groups[g].time[1] = -9999.0f;
            ring[r].groups[g].time[2] = -9999.0f;
            ring[r].groups[g].time[3] = -9999.0f;
        }
        ring[r].next = 0;
    }
    current = 0;
}

static inline CVec4 ToVec4(float x, float y, float z, float w)
{
    CVec4 v;
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = w;
    return v;
}

// FUNCTION: 0x00036450
void CTrail::Init(int type)
{
    def = &g_trailDefs[type];
    pools[0].Init(false, def);
    pools[1].Init(true, def);
    colour[0] = ToVec4(def->colour[0][0], def->colour[0][1], def->colour[0][2], def->colour[0][3]) * 128.0f;
    colour[1] = ToVec4(def->colour[1][0], def->colour[1][1], def->colour[1][2], def->colour[1][3]) * 128.0f;
    colour[2] = ToVec4(def->colour[2][0], def->colour[2][1], def->colour[2][2], def->colour[2][3]) * 128.0f;
    colour[3] = ToVec4(def->colour[3][0], def->colour[3][1], def->colour[3][2], def->colour[3][3]) * 128.0f;
}

// FUNCTION: 0x000365d0  (NONMATCHING: register allocation; pos/vel arrive in EAX/EDI, the game keeps them on the stack)
// The game homes `this` on the stack (reloaded for each `def` access), `big` in AL, `height` in
// XMM5 and pos/vel on the stack (pos in EBP); the pool pointer is `this` adjusted in EBX. The
// arithmetic is believed right (constants 2, -1, 0.5 and the order of the bounce terms).
// Emits one point into the next ring of the normal or big pool. A point that would hit the
// ground (`height` above it, falling under the def's gravity) within the ring's lifetime gets its
// bounce worked out now: w of the position holds the height at the bounce and w of the velocity
// the damped vertical speed after it. Otherwise both w hold the plain y values.
void CTrail::AddPoint(bool big, float height, const CVec4 &pos, const CVec4 &vel, float time)
{
    CONV_STACK_THIS();
    CTrailPool *pool = big ? &pools[1] : &pools[0];
    CTrailRing *ring = &pool->ring[pool->current];
    int index = ring->next;
    CTrailGroup *group = &ring->groups[index / 4];
    CTrailPoint *point = &group->points[index & 3];
    ring->next = index + 1;
    if (index + 1 == ring->count)
        ring->next = 0;
    pool->current = (pool->current + 1) & 3;

    float vy = vel.y;
    if (vy < 0.0f && height <= 0.0f)
        vy = 0.0f - vy;
    float disc = vy * vy - def->gravity * 2.0f * height;
    if (disc > 0.0f) {
        float vEnd = ring->life * def->gravity + vy;
        if (disc < vEnd * vEnd) {
            float t = (Sqrt(disc) + vy) * (-1.0f / def->gravity);
            float dv = def->gravity * t;
            float bounce = 0.0f - (dv + vy) * def->drag - dv;
            point->pos.x = pos.x;
            point->pos.y = pos.y;
            point->pos.z = pos.z;
            point->pos.w = (pos.y - height) - bounce * t - def->gravity * 0.5f * t * t;
            point->vel.x = vel.x;
            point->vel.y = vel.y;
            point->vel.z = vel.z;
            point->vel.w = bounce;
            group->time[index & 3] = time;
            ring->lastTime = time;
            return;
        }
    }
    point->pos.x = pos.x;
    point->pos.y = pos.y;
    point->pos.z = pos.z;
    point->pos.w = pos.y;
    point->vel.x = vel.x;
    point->vel.y = vel.y;
    point->vel.z = vel.z;
    point->vel.w = vel.y;
    group->time[index & 3] = time;
    ring->lastTime = time;
}

// A ring's share of a pool's points, rounded up to whole groups of four.
static inline int RingPoints(float life, float scale)
{
    return ((int)(life * scale) + 3) & ~3;
}

// FUNCTION: 0x000380d0  (NONMATCHING: the game loads each life into XMM4 and multiplies by the scale (keeping the scale), this build copies the scale and multiplies by memory; the two hoisted constants load in the other order. Same symptom as CTrailPool::Init above. Tried open-coded, int locals, a by-value and a const& helper; esc11: same XMM numbers for the constants (0.6666667 XMM2, 1.0 XMM3), only their emission order differs; `pointsBig * (0.6666667f * inv)` gets the life-into-XMM4 shape of the first block but swaps sum/inv (15 lines); ptr/while/do loops and a sum local are worse)
// Sizes the trail point memory: every def's normal and big pools, for 48 trails of 0x24 bytes
// per point.
void AllocTrailMemory()
{
    int total = 0;
    for (int i = 0; i < kNumTrailDefs; i++) {
        const CTrailDef *def = &g_trailDefs[i];
        float inv = 1.0f / (def->life[3] + def->life[2] + def->life[1] + def->life[0]);
        if (def->points) {
            float scale = def->points * inv;
            total += RingPoints(def->life[0], scale) + RingPoints(def->life[1], scale)
                   + RingPoints(def->life[2], scale) + RingPoints(def->life[3], scale);
        }
        if (def->pointsBig) {
            float scale = def->pointsBig * 0.6666667f * inv;
            total += RingPoints(def->life[0], scale) + RingPoints(def->life[1], scale)
                   + RingPoints(def->life[2], scale) + RingPoints(def->life[3], scale);
        }
    }
    g_trailBuffer = g_onlineAlloc(total * 0x6C0, 0);
}
