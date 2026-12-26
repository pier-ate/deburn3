// render_007 (config/tu_split.csv tu 65, 0x340E0-0x38200, .CRT$XCU segment 59).
// Light-trail ribbons drawn from the effects pass (0x17F871 begin, 0x17F90F/0x17F949/0x17F972
// per trail, 0x17F98C end), plus a few neighbours whose ownership is not settled (see the notes on
// each). The range probably holds more than one source file.
#include <stddef.h>
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/defs.h"
#include "core/rdataconst.h"            // g_k395BE0
#include <xtl.h>
#include "rw/rwcore.h"
#include "render/graphicsmgr.h"
#include "render/trails.h"
#include "core/conv.h"
#include "core/ftoi.h"
#include "core/vec2.h"
#include "core/matrix.h"
#include "core/maths.h"
#include "race/playerflow.h"
#include "vehicle/collisionhull.h"     // Vec4Min

// The online library's allocator hook (cg1/lobbyclient.h), also used for the trail memory.
extern void *(*g_onlineAlloc)(int size, int flags);   // 0x007593D4

// FUNCTION: 0x000340e0 ?LerpCall@@YA?AUCVec4@@ABU1@0M@Z
// esc383 MATCH: the out-of-line Lerp is vec4.h's LerpCall (`inline __declspec(noinline)`, the direct form:
// the asm names the reference parameters, which keeps them on the stack with the result slot in EAX and
// reads [ebp+8]/[ebp+0xc] straight into ESI/EDI). Its 19 game call sites call LerpCall; the inlined sites
// keep vec4.h's pointer-local Lerp (the direct form there loses 6 inlined MATCHes, esc175). Earlier forms:
// esc380's dead `__asm mov eax, a/b` pin in Lerp (stack a/b but pa/pb copied out of the slots: 22); a
// plain Lerp (a in ECX: 19); escaping &Lerp (cdecl, result slot pushed).
// The ribbon draw (0x34130, 0x3465C) is the first module in link order that calls it. Also called by
// hud_010 (0x542D0), hud_012, game_010, C_vt_003AB530, C_vt_003AB500, carstats and C_vt_003AA0C4.
HEADER_INLINE(CVec4 LerpCall(const CVec4 &a, const CVec4 &b, float t))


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

static inline CVec4 ToVec4(float x, float y, float z, float w);     // defined above CTrail::Init

// A vector built by value with w left unset (the game's DrawList builds its shear constant this way).
static inline CVec4 ToVec3(float x, float y, float z)
{
    CVec4 v;
    v.x = x;
    v.y = y;
    v.z = z;
    return v;
}

// Sets all four lanes in place (arguments evaluated w first, as VC does).
static inline void SetVec4(CVec4 &v, float x, float y, float z, float w)
{
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = w;
}

static inline void SetVec3(float *v, float x, float y, float z)
{
    v[0] = x;
    v[1] = y;
    v[2] = z;
}

static __forceinline void StreakByteColour(CVec4 &dst, const unsigned char *src)
{
    dst.x = (float)src[0];
    dst.y = (float)src[1];
    dst.z = (float)src[2];
    dst.w = (float)src[3];
}

// ---- CStreak::DrawList (0x34130) ----------------------------------------------------------------
// One camera-facing quad per live segment of a streak ring, drawn as a quad list through RenderWare.
// Xbox specific: vertex shader constants 0x61/0x62 (D3DDevice_SetVertexShaderConstant1) and the
// pre-transformed vertex format (x, y, z, 1/w, diffuse, u, v) that RwXbDrawWithState draws.
// The views below are only the fields this function reads (the real types are placeholders).
struct CStreakDrawView                  // the CStreak (this)
{
    char   _pad00[0x40];
    CVec4  colour[3];                   // +0x40 colour keys over the segment's life
    CVec4  one;                         // +0x70
    CVec4  zero;                        // +0x80
    float  dir[3];                      // +0x90 (a 16-byte CVec4 with minHalf)
    float  minHalf;                     // +0x9C smallest half size that is still drawn
    CVec4  accel;                       // +0xA0 acceleration of a segment's position
    int    mode;                        // +0xB0 0..5
    float  life;                        // +0xB4
    float  peakFrac;                    // +0xB8 fraction of the life where the colour reaches key 1
    float  time;                        // +0xBC
    float  fC0, fC4, fC8, fCC, fD0, fD4, fD8, fDC, fE0, fE4, fE8;   // +0xC0..+0xE8
};
typedef char CheckOfs_CStreakDrawView[(offsetof(CStreakDrawView, one) == 0x70 && offsetof(CStreakDrawView, accel) == 0xA0 && offsetof(CStreakDrawView, life) == 0xB4 && offsetof(CStreakDrawView, fE8) == 0xE8) ? 1 : -1];

struct CStreakRwCameraView              // RwCamera fields read here
{
    char  _pad00[0x68];
    float viewWindowX, viewWindowY;     // +0x68
    char  _pad70[0x8C - 0x70];
    float zScale, zShift;               // +0x8C
};
struct CStreakRowObject { char _pad[0x1E]; short yOffset; };
struct CStreakViewCameraView            // CViewCamera (g_graphicsManager.m_currentView, 0x4D6520) fields read here
{
    char                  _pad00[0x50];
    float                 invWindowX, invWindowY;       // +0x50
    CStreakRwCameraView  *camera;                       // +0x58
    char                  _pad5C[4];
    CStreakRowObject     *rowObject;                    // +0x60
    char                  _pad64[0x84 - 0x64];
    float                 nearClip, farClip;            // +0x84
};
class CViewCamera;

// One vertex of the streak quads (0x20 bytes, drawn by RwXbDrawWithState).
struct CStreakVertex
{
    float        x, y, z, w;            // +0x00 (w = 1)
    unsigned int colour;                // +0x10
    float        u, v;                  // +0x14
    float        _pad1C;
};
struct CStreakUV { float u, v; };       // the vertex's texture coordinates as a pair (CVec2 is 8-aligned, +0x14 is not)
CStreakVertex g_streakVerts[256];       // 0x004D9430
extern "C" void RwXbDrawWithState(int mode, int count, int vertices, int stride);   // 0x001D7D50 (cdecl)

// g_graphicsManager fields without a name yet.
#define STREAK_GM(T, off) (*(T *)((char *)&g_graphicsManager + (off)))

static __forceinline unsigned int StreakPackColour(float r, float a, float g, float b)
{
    int ia = FloatToInt(a);             // alpha is converted first, and lands above the red byte
    int ir = FloatToInt(r);
    int ig = FloatToInt(g);
    int ib = FloatToInt(b);
    return ((((ir & 0xFF) | (ia << 8)) << 8 | (ig & 0xFF)) << 8) | (ib & 0xFF);
}

// CVec4::operator*=(float) as the game expands it here (the header copy is called out of line when
// the harness's inlining budget runs out; the game inlines it at these two sites).
static __forceinline void StreakScale(CVec4 &c, float s)
{
    float t = s;
    c.v = _mm_mul_ps(c.v, _mm_load1_ps(&t));
}

// min(min(a, b), c) in one asm block, operands through stack slots like MinF (core/maths.h). The game's
// fade is this: movss xmm0,[a]; minss xmm0,[b]; minss xmm0,[c] with no store/reload between the two
// (nested MinF calls keep one, 0x34130).
static __forceinline float StreakMin3(float a, float b, float c)
{
#if defined(_M_IX86)
    float r;
    __asm movss xmm0, a
    __asm minss xmm0, b
    __asm minss xmm0, c
    __asm movss r, xmm0
    return r;
#else
    return MinF(MinF(a, b), c);
#endif
}

// The uv pair is its own pointer argument, copied to a local before the store: written through `vtx` it
// becomes the first induction variable of the segment loop instead of the last one (0x34130, h18b).
static __forceinline void StreakQuadVertex(CStreakVertex *vtx, CStreakUV *uv, const CVec4 &off, const CVec4 &pos, float z, float u, float v)
{
    vtx->x = off.x + pos.x;
    vtx->y = off.y + pos.y;
    vtx->z = z;
    vtx->w = 1.0f;
    CStreakUV t;                        // float stores, then a dword copy into the vertex (0x3F4..0x3F8)
    t.u = u;
    t.v = v;
    CStreakUV *dst = uv;
    *dst = t;
}

// (a + (b - a) * t) in ONE expression. matching (m62x): core/maths.h's LerpF has two statements, which makes the temporaries' numbers in
// 0x34130 two higher: then mode 4's `lit.w * seg->v` loads seg->v first.
static __forceinline float StreakLerp(float a, float b, float t)
{
    return (b - a) * t + a;
}

// FUNCTION: 0x00034130 (m62x 29 -> MATCH, plain C++. Case 5: sin(2a) * inner is `(float)(cs * inner * sn * 2.0)`, a double product rounded into a float local in
// front of off[0], and the FLOAT sum with outer stands behind off[1] (29 -> 9); case 4: StreakLerp in both size arms (9 -> 0). Notes from before: s3x 42 -> 29, 51 builds: the colour through a reference behind the fade. Left: case 5's x87 steps one place late against the vector stores (18 forms: one expression 49-76, the first product in front of off[0] puts both fmul right but a store in front of the fadd, 41), case 4's `lit.w * seg->v` operand order (6 forms, no effect). Dead locals: no effect; m14r unchanged, 3 forms: the alpha accumulated from fade, or in fade itself 42. m12r unchanged, 10 forms: a block border anywhere changes the frame, 557-603;m8r unchanged, 7 forms: double cast 64, equal arms on t 66; m4b unchanged, 25 forms: lobe * 2 after off[1] and t after off[2] also 42 (7 mnemonic rows for 10), references to vector operands 42-628; m2b: 42 holds, 11 volatile / ternary forms of the fade product and lobe. l1b: 42 holds; `lobe` split over other vector stores 54-81, seven more forms of the fade product 42 or 96. h18b 1020 -> 42, `this` now in EDI as in the game: (1) case 4's inner loop indexes g_streakVerts[n + k] (a separate colour pointer was an extra induction variable and moved every callee-saved register); (2) proj, world, q, pos, t, a at function scope; (3) an unnamed CVec4 per TransformDirection argument; (4) the vertex's uv pair through its own pointer; (5) SetVec3 for the corner vectors, each product right after its vector. Left: case 5's x87 `lobe` steps against the vector stores (scheduling, +0xa6e), and `colour.w * fade` at +0x12dc loads fade into a register first (12 forms, no effect). Older: h11b 1061 -> 1020: `sn * 1.4142135f` is a named local in cases 3 and 4 (the game loads +1.41421 only and subtracts from 0; the one-expression form folded to -1.41421, the constset row), case 5's t is computed in t itself. Tried with it (~420 climber builds, annealed): look per case (the game has three slots, 0x90 / 0x70 / 0x80), a function-wide angle, corner orders, scopes of t and r, k as double: no better. w48f (no change, 1061; not edited): conv `this` EDI vs EBX is a weight tie-break (regwebs.py: game this
// w=10807 below seg/ESI 17872, ours this 391 above seg 344); the `L`-depth counts regwebs prints for the game (LLL, LLLL) come from the
// backward `jmp T` of cases 5/2/3 (layout), not real loops; w46b (no change, 1061): the game's spin angle `a` (cases 1, 5, 3, 4: fstp/fld [esp+0xc], the loop's `a += 1.57`) is ONE function-wide variable at the lowest slot ([esp+0xc], 14 references); declaring `float a;` once beside `t` and assigning it in the four cases gives that slot (ours [esp+0xc] n=12) but scores 1132 (stack-slot rows 208 -> 314): the game's q CVec4 (cases 2/3: 8 `lea` + 2 stores + 1 load = 11 references, slot [esp+0x20]) outranks the float `t` (10), ours has q at 9 (7 lea + 2 st) and `t` above it, so t / q swap and the whole low frame shifts; the lead is two more references on q (none found that is not a dead store); conv: game `this` = EDI, ours EBX (allocation-order tie, w40a); tools: slotrefs.py tables of the game (xbedis dumps 4 KB per call: dump 0x35130 for the rest) vs `harness.py --dump`; older: w40a 1173 -> 1061(skeleton diff 423 -> 218): (1) cases 2/3 `q.y = pos.y / H * cam->viewWindowY` was reassociated to `viewWindowY / H * pos.y` (w39b): float locals qy = pos.y / H, qx = pos.x / W, then the multiplies (through the member q.y it was worse, 1176); (2) case 5 `sn * sn * cs * 2.0f` came out (cs*sn)*sn: `s2 = sn * sn; s2c = s2 * cs; u1.y = s2c * 2.0f`; (3) ONE function-wide `float t` is the third LerpCall argument of all five LerpCall sites (the two size arms, cases 5/2/3 and the burst loop): the game's six `movss [esp+0x30],xmm; mov ecx,[esp+0x30]; push` share one slot, ours made a high slot per site (1173 -> 1061, slot now 0x2c vs the game's 0x30); tried after it: case 5 `double t2 = cs*inner*sn; t = (float)(t2+t2+outer)` = the game's x87 chain (skeleton 218 -> 211) scores 1062 (kept the float form); left: the arm tails of 5/2/3 are still cross-jumped (game: T = the colour.w block sits after case 1's scale and cases 5/2/3 each have `lea ecx,[esp+0xe4]; call 0x328b0; jmp T`; ours merges the `lea ecx; call` into case 3's copy and T follows it), case 4's loop state lives in memory in the game ([esp+0x2c4] vertex, [0x2cc] count, [0x23c] rp) and in registers in ours; earlier w32d 1173 unchanged (skeleton diff 423 of 1989; case order 0,1,5,2,3,4 and the call sequence are the game's): case 5's k as the double expression `(float)(cs * inner * sn * 2.0 + outer)` (the game's x87 chain fld/fmul/fmul/fadd st,st/fadd/fstp) 1173 -> 1210 (skeleton 423 -> 414), reverted; the structural gap left is the arm tails: the game gives each of cases 5, 2, 3 its own `push eax; lea; lea; call operator*=; jmp 0x34A50`, ours cross-jumps the three into one shared tail (jmp to a block holding `lea ecx,[esp+0xe4]; call`), and the game's four ftol-free arms keep cs/sn in stack slots (fsin/fcos -> fstp [esp+0x2d0]/[0x2d8]); w13b 1645 -> 1173, frame now the game's 0x598, 996 insns vs 993: the three constant vectors are built in a block temp then assigned (`sq2 = t`: 4 movaps, not dword copies); near/far clip are CViewCamera fields (+0x84/+0x88: behaviour fix, they were read from the RwCamera) and the far clip re-reads g_graphicsManager.m_currentView; gx/gy and the inv window pair are CVec2 copies; `i < (unsigned)count` head/tail; nearRange/farRange before W/H; each Lerp arm has its own LerpCall (the game cross-jumps the shared size tail: k0/k1 locals loaded per arm); the fade is one asm min(min(a,b),c) (StreakMin3) tested `!(fade > 0.005f)`; world assigned after the two off[].x stores; StreakPackColour inline with FloatToInt in alpha,r,g,b order (cvttss2si, 1372 -> 1258); the quad's u,v go through a CVec2 temp and a dword copy (1258 -> 1173); tried and reverted: case 5's k as `(float)(cs * inner * sn * 2.0 + outer)` reproduces the game's x87 sequence (fld cs; fmul inner; fmul sn; fadd st,st; fadd outer; fstp) but scored 1205 (slots) vs 1173; left: stack slot layout (253 `!s` rows: e.g. gx 0x2e8 vs 0x290, view 0x39c vs 0x3ac, t/k float-arg temp at [esp+0x30] vs a high slot), case 2/3 q.y load order (ours loads cam+0x6c first), 6-pointer vertex induction vs ours 5; esc470: conv verdict now agrees: the ??_H vector constructor iterator call took count/ptr in EAX/ECX (ret 8) until harness/render/render_007.vctor.nogl.cpp gave it a native caller (stdcall, 4 pushes, ret 0x10, as the game): 1636 -> 1645 (two more pushes, kept as the right form); tried esc470 and reverted: q/v/look as per-case locals (1712, no unmerge), case 5's k written in the LerpCall argument (1655; the game computes `cs * inner * sn`, `fadd st0,st0`, `+ outer` on x87, ours stays SSE either way); left: case 2's q.y loads (game pos.y / H * cam->viewWindowY from locals, ours starts from [cam+0x6c]), seg in ESI vs our EBX. esc452: proj/world matrices declared then assigned (game 4 movaps each, ours had rep movsd) 1754 -> 1636. Convention: the game takes this in EDI (ret 4, list on the stack), our build keeps both on the stack (ret 8) and the 926-instruction body then differs everywhere (frame 0x534 vs 0x598); structure is the game's: the 14 operator=, 10 operator-, 5 Lerp, 5 Normalise, 3 TransformDirection, 3 Dot out-of-line calls and the case order 0,1,5,2,3,4 are reproduced; tried: driver call from a noinline helper with no aligned locals, Update's CVec4 moved to its own helper, hand-inlined operator*=(float) at cases 0/1 (frame 0x524 -> 0x534))
void CStreak::DrawList(CStreakList *list)
{
    CStreakDrawView *s = (CStreakDrawView *)this;
    CVec4 sq2;
    CVec4 c62;
    CVec4 c61;
    {
        CVec4 t;
        t.x = 1.4142135f;
        t.y = 1.4142135f;
        t.z = 0.0f;
        sq2 = t;
    }
    {
        CVec4 t;
        t.x = 1.0f;
        t.y = 1.0f;
        t.z = 16777215.0f;
        t.w = 1.0f;
        c62 = t;
    }
    {
        CVec4 t;
        t.x = 0.53125f;
        t.y = 0.53125f;
        t.z = 0.0f;
        t.w = 0.0f;
        c61 = t;
    }
    D3DDevice_SetVertexShaderConstant1(0x61, &c61);
    D3DDevice_SetVertexShaderConstant1(0x62, &c62);
    SetTrailBlend((const CStreak *)this);
    RwXbFlushRenderStates();

    CMatrix proj;
    CMatrix world;
    CVec4 q, pos;                       // function scope, as t and a: gives the game's low frame order (h18b)
    float t, a;                         // t: third LerpCall argument of every arm; a: spin angle of the four spinning modes
    CStreakViewCameraView *view = (CStreakViewCameraView *)g_graphicsManager.m_currentView;
    CStreakRwCameraView *cam = view->camera;
    proj = STREAK_GM(CMatrix, 0x620);   // game: 4 movaps (assignment), not rep movsd (esc452)
    CVec2 g = *(const CVec2 *)&STREAK_GM(float, 0x9A0);
    CVec2 inv2 = *(const CVec2 *)&view->invWindowX;
    float invX = inv2.x;
    float zmin = MaxF(view->nearClip, s->fC8 * invX * 1.25f);
    float zmax = MinF(((CStreakViewCameraView *)g_graphicsManager.m_currentView)->farClip, s->fCC * invX);
    float nearRange = 1.0f / (s->fC0 * invX);
    float farRange = 1.0f / (s->fC4 * invX);
    float W = (float)STREAK_GM(int, 0x998);
    float H = (float)STREAK_GM(int, 0x99C);
    float gx = g.x;
    float gy = g.y;
    float half = s->fD0 * 0.5f;
    float halfX = half / (gx * W);
    float halfY = half / (gy * H);
    CVec4 sizeScale;
    sizeScale.x = W / (gx * 4.0f);
    sizeScale.y = H / (gy * 4.0f);
    sizeScale.z = 0.0f;
    CVec4 scr;
    scr.x = W;
    scr.y = H;
    scr.z = 0.0f;

    int n = 0;
    unsigned int i = 0;
    if (i < (unsigned int)list->count)
    {
        do
        {
            const CStreakSegment *seg = list->segs + i;
            // seg: pos(+0x00), time(+0x0C), velocity(+0x10), spin(+0x1C), colour scale(+0x20),
            // cone(+0x24), size(+0x28), alpha(+0x2C) (header names are placeholders)
            float age = s->time - seg->time;
            if (age >= s->life || age <= 0.0f)
                continue;
            pos.v = (*(const CVec4 *)seg->colour * age).v;
            pos.v = Vec4Add(pos, *(const CVec4 *)seg->pos).v;
            pos.v = Vec4Add(pos, s->accel * (age * age)).v;
            pos.v = TransformPoint(proj, pos).v;
            if (pos.z <= zmin || pos.z >= zmax || pos.x <= 0.0f - halfX || pos.y <= 0.0f - halfY ||
                pos.x >= pos.z + halfX || pos.y >= pos.z + halfY)
                continue;

            float peak = s->peakFrac * s->life;
            float size;
            CVec4 segColour;
            if (peak > age)
            {
                float k0 = s->fD4;
                t = age / peak;
                float k1 = s->fD8;
                size = StreakLerp(k0, k1, t) * seg->u * 0.9f;
                segColour = LerpCall(s->colour[0], s->colour[1], t);
            }
            else
            {
                t = (age - peak) / (s->life - peak);
                float k0 = s->fD8;
                float k1 = s->fDC;
                size = StreakLerp(k0, k1, t) * seg->u * 0.9f;
                segColour = LerpCall(s->colour[1], s->colour[2], t);
            }

            float inv = 1.0f / pos.z;
            CVec4 sz = sizeScale * (inv * size);
            float maxHalf = s->fD0 * 0.435f;
            if (sz.x > maxHalf)
            {
                sz.x = maxHalf;
                sz.y = maxHalf;
            }
            if (s->minHalf > sz.x)
                continue;
            float fadeNear = (pos.z - zmin) * nearRange;
            float fadeFar = (zmax - pos.z) * farRange;
            float fade = StreakMin3(fadeNear, fadeFar, 1.0f);
            CVec4 &colour = segColour;          // s3x: through a reference `colour.w * fade` multiplies in xmm0 as the game does
            if (!(fade > 0.005f))
                continue;

            pos = pos * inv;
            pos = pos * scr;
            pos.y = (float)view->rowObject->yOffset + pos.y;
            float zb = cam->zScale * inv + cam->zShift;

            CVec4 off[4];
            off[0].x = 0.0f - sz.x;
            off[0].y = 0.0f - sz.y;
            off[1].x = 0.0f - sz.x;
            off[1].y = sz.y;
            off[2].x = sz.x;
            off[2].y = sz.y;
            off[3].x = sz.x;
            off[3].y = 0.0f - sz.y;
            world = STREAK_GM(CMatrix, 0x500);   // game: 4 movaps (esc452)

            __m128 rot[4];                      // corner directions of case 4 / lobes of case 5
            CVec4 *r = (CVec4 *)rot;
            CVec4 v;
            switch (s->mode)
            {
            case 0:
                StreakScale(colour, seg->outer);
                colour.w = seg->v * colour.w;
                break;
            case 1:
            {
                a = seg->alpha * age * 6.2831855f;
                float sn = Sin(a);
                float cs = Cos(a);
                CVec4 u0, u1;
                SetVec3(&u0.x, 0.0f - sn, cs, 0.0f);
                off[0].v = (sz * u0).v;
                SetVec3(&u1.x, cs, sn, 0.0f);
                off[1].v = (sz * u1).v;
                off[2] = -off[0];
                off[3] = -off[1];
                StreakScale(colour, seg->outer);
                colour.w = seg->v * colour.w;
                break;
            }
            case 5:
            {
                a = seg->alpha * age * 6.2831855f;
                float sn = Sin(a);
                float cs = Cos(a);
                CVec4 u0, u1;
                SetVec3(&u0.x, 0.0f - sn, cs, 1.0f);
                r[0].v = u0.v;
                float s2 = sn * sn;
                float s2c = s2 * cs;
                SetVec3(&u1.x, cs, s2c * 2.0f, 1.0f);
                r[1].v = u1.v;
                r[2] = -r[0];
                r[3] = -r[1];
                sz *= sq2;
                float lobe = (float)(cs * seg->inner * sn * 2.0);   // sin(2a) (m62x: 2.0 is a double, the sum with outer is float: x87)
                off[0] = r[0] * sz;
                off[1] = r[1] * sz;
                t = lobe + seg->outer;
                off[2] = r[2] * sz;
                off[3] = r[3] * sz;
                colour *= LerpCall(s->one, s->zero, t);
                colour.w = seg->v * colour.w;
                break;
            }
            case 2:
            {
                float qy = pos.y / H;           // one statement per operation: VC reassociates `a / b * c` (w39b)
                float qx = pos.x / W;
                qy = qy * cam->viewWindowY;
                qx = qx * cam->viewWindowX;
                qy = qy * 2.0f - 1.0f;
                SetVec3(&q.x, qx * 2.0f - 1.0f, qy, 1.0f);
                q.Normalise();
                q = -q;
                v = TransformDirection(world, CVec4(((const CVec4 *)s->dir)->v));
                v.y = s->fE8 * v.y;
                v.Normalise();
                t = q.Dot(v) * seg->inner + seg->outer;
                colour *= LerpCall(s->one, s->zero, t);
                colour.w = seg->v * colour.w;
                break;
            }
            case 3:
            {
                a = seg->alpha * age * 6.2831855f;
                float sn = Sin(a);
                float cs = Cos(a);
                CVec4 u0, u1;
                float s14 = sn * 1.4142135f;    // named: `0.0f - sn * K` folds the sign into K
                SetVec3(&u0.x, 0.0f - s14, cs * 1.4142135f, 0.0f);
                off[0].v = (sz * u0).v;
                SetVec3(&u1.x, cs * 1.4142135f, s14, 0.0f);
                off[1].v = (sz * u1).v;
                off[2] = -off[0];
                off[3] = -off[1];
                float qy = pos.y / H;
                float qx = pos.x / W;
                qy = qy * cam->viewWindowY;
                qx = qx * cam->viewWindowX;
                qy = qy * 2.0f - 1.0f;
                SetVec3(&q.x, qx * 2.0f - 1.0f, qy, 1.0f);
                q.Normalise();
                q = -q;
                v = TransformDirection(world, CVec4(((const CVec4 *)s->dir)->v));
                v.y = s->fE8 * v.y;
                v.Normalise();
                t = q.Dot(v) * seg->inner + seg->outer;
                colour *= LerpCall(s->one, s->zero, t);
                colour.w = seg->v * colour.w;
                break;
            }
            case 4:
            {
                v = TransformDirection(world, CVec4(((const CVec4 *)s->dir)->v));
                v.y = s->fE8 * v.y;
                v.Normalise();
                a = seg->alpha * age * 6.2831855f;
                float sn = Sin(a);
                float cs = Cos(a);
                CVec4 u0, u1, u2, u3;
                u0.x = 0.0f - sn;
                u0.y = cs;
                u0.z = 1.0f;
                r[0].v = u0.v;
                u1.x = cs;
                u1.y = sn;
                u1.z = 1.0f;
                r[1].v = u1.v;
                u2.x = sn;
                u2.y = 0.0f - cs;
                u2.z = 1.0f;
                r[2].v = u2.v;
                u3.x = 0.0f - cs;
                u3.y = 0.0f - sn;
                u3.z = 1.0f;
                r[3].v = u3.v;
                CVec4 d0, d1;
                float s14 = sn * 1.4142135f;
                SetVec3(&d0.x, 0.0f - s14, cs * 1.4142135f, 0.0f);
                off[0].v = (sz * d0).v;
                SetVec3(&d1.x, cs * 1.4142135f, s14, 0.0f);
                off[1].v = (sz * d1).v;
                off[2] = -off[0];
                off[3] = -off[1];
                CVec4 sv;
                sv.x = s->fE4;
                sv.y = s->fE4;
                sv.z = s->fE0;
                for (int k = 0; k < 4; k++)
                {
                    CVec4 tv = r[k] * sv;
                    t = tv.Dot(v) * seg->inner + seg->outer;
                    CVec4 lit = colour * LerpCall(s->one, s->zero, t);
                    float al = lit.w * seg->v * 0.5f;
                    al *= fade;
                    g_streakVerts[n + k].colour = StreakPackColour(lit.x, al, lit.y, lit.z);
                    a += 1.5707964f;
                }
                break;
            }
            default:
                break;
            }
            if (s->mode != 4)
            {
                unsigned int c = StreakPackColour(colour.x, colour.w * fade, colour.y, colour.z);
                g_streakVerts[n + 3].colour = g_streakVerts[n + 2].colour = g_streakVerts[n + 1].colour = g_streakVerts[n].colour = c;
            }
            StreakQuadVertex(&g_streakVerts[n], (CStreakUV *)&g_streakVerts[n].u, off[0], pos, zb, 0.0f, 0.0f);
            n++;
            StreakQuadVertex(&g_streakVerts[n], (CStreakUV *)&g_streakVerts[n].u, off[1], pos, zb, 1.0f, 0.0f);
            n++;
            StreakQuadVertex(&g_streakVerts[n], (CStreakUV *)&g_streakVerts[n].u, off[2], pos, zb, 1.0f, 1.0f);
            n++;
            StreakQuadVertex(&g_streakVerts[n], (CStreakUV *)&g_streakVerts[n].u, off[3], pos, zb, 0.0f, 1.0f);
            n++;
        } while (++i < (unsigned int)list->count);
        if (n > 0)
            RwXbDrawWithState(8, n, (int)g_streakVerts, 0x20);
    }
    ResetTrailBlend((const CStreak *)this);
}

// FUNCTION: 0x00035740 (matches with the decompdecomp rewrite of the body (esc239); earlier notes: field sequence, switch and jump table right; game batches the four byte loads of each colour before the stores (our loads stay interleaved), re-reads this->def per group, stores zero(0x80) before one(0x70) before dir(0x90), copies def+0x44 with movss; tried: helper with pointer, per-group def local, float locals fwd/rev, store group permutations)
// Sets up a streak (trail) effect from the definition table entry `defIndex`: allocates its two segment
// lists, copies the colours (dimmed by 0.5, or 0.25 for dim definitions) and the shape parameters, and
// picks the render mode from the definition's mode and second-list flag.
void CStreak::Init(int defIndex)
{
    CStreakView *streak = (CStreakView *)this;
    streak->def = &g_streakDefs[defIndex];
    streak->texture = 0;
    int count0 = streak->def->count0;
    streak->lists[0].count = count0;
    streak->lists[0].next = 0;
    streak->lists[0].interval = 0.0f;
    if (count0 == 0)
        streak->lists[0].segs = 0;
    else
        streak->lists[0].segs = (CStreakSegment *)g_onlineAlloc(count0 * (int)sizeof(CStreakSegment), 0);
    int count1 = streak->def->count1;
    streak->lists[1].count = count1;
    streak->lists[1].next = 0;
    streak->lists[1].interval = 0.0f;
    if (count1 == 0)
        streak->lists[1].segs = 0;
    else
        streak->lists[1].segs = (CStreakSegment *)g_onlineAlloc(count1 * (int)sizeof(CStreakSegment), 0);
    SetVec4(streak->colour[0], streak->def->colour[0][0], streak->def->colour[0][1], streak->def->colour[0][2], streak->def->colour[0][3]);
    SetVec4(streak->colour[1], streak->def->colour[1][0], streak->def->colour[1][1], streak->def->colour[1][2], streak->def->colour[1][3]);
    SetVec4(streak->colour[2], streak->def->colour[2][0], streak->def->colour[2][1], streak->def->colour[2][2], streak->def->colour[2][3]);
    float shade = 0.5f;
    if (streak->def->dim == 0)
        shade = 0.25f;
    CVec4 scale;
    scale.x = scale.y = scale.z = shade;
    scale.w = 1.0f;
    streak->colour[0] *= scale;
    streak->colour[1] *= scale;
    streak->colour[2] *= scale;
    SetVec4(streak->zero, 0.0f, 0.0f, 0.0f, 0.0f);
    SetVec4(streak->one, 1.0f, 1.0f, 1.0f, 1.0f);
    SetVec3(streak->dir, 0.0f, 0.0f, 0.0f);
    streak->f9C = streak->def->f70;
    SetVec3(&streak->fA0, 0.0f, streak->def->f44, 0.0f);
    streak->fAC = streak->def->f74;
    streak->time = 0.0f;
    streak->fB4 = streak->def->f10;
    streak->fB8 = streak->def->f14;
    streak->fC8 = streak->def->f34;
    streak->fCC = streak->def->f38;
    streak->fC0 = streak->def->f3C;
    streak->fC4 = streak->def->f40;
    streak->fD4 = streak->def->f28;
    streak->fD8 = streak->def->f2C;
    streak->fDC = streak->def->f30;
    streak->fE8 = streak->def->f58;
    streak->fE0 = streak->def->f4C;
    streak->fE4 = Sqrt(1.0f - streak->def->f4C * streak->def->f4C);
    streak->fD0 = streak->def->f6C;
    streak->fF4 = streak->fB4;
    streak->fF0 = streak->def->f78 * streak->fB4;
    streak->blend = streak->def->blend;
    switch (streak->def->mode) {
    case 0:
        streak->mode = streak->def->hasList1 != 0;
        break;
    case 1:
        streak->mode = (streak->def->hasList1 != 0) + 2;
        break;
    case 2:
        streak->mode = 4;
        break;
    case 3:
        streak->mode = 5;
        break;
    }
}

// FUNCTION: 0x00035a80  (MATCH i9b, see the end of this note; older: esc304: the ddc body's dead copy in the else branch (`tmp1 = max; tmp1.y = 1`) removed, max stored x, y, z in both branches: same score 23; the limit built by an inline helper returning max by value gives a real copy but in integer moves with max and limit's slots swapped (30-line diffs for `limit = `, `limit.v = .v`, copy-init, d declared first); writing the Dir stores as three statements (direct or through c0) loses the d.y re-read alias and scores 33; earlier: Normalise out of line via the driver's /d2:-inlT60; left: the game keeps max at esp+0x30 (shared with the minps temps and d) while ours coalesces max with limit at +0x20, and the game re-reads d.y for Dir()[2] after the Dir()[1] store (ours reuses XMM0, so pops schedule differently); tried: limit declared first, `CVec4 d; d = dir;` (kept: movaps copy), max in its own block, `const CVec4 &n = d` for the Dir stores, inline SetDir(float*, const CVec4&) helper (all score 33); best score 23)
// f38m (23 holds, 16 forms): max in its own block with the copy (also with d declared at its use) 23: VC still
// merges max with limit; `limit.v = max.v` 23, `_mm_load_ps(&max.x)` 30, copy-init 54, a member-wise copy 55, an
// __m128 limit 171, max declared first / limit last 23; the Dir stores as three statements 33 with every one.
// f42a 23 -> 19 (36 forms): `limit` and the colour statements in a block scope: the entry `push esi / push edi`
// and the max.w store schedule as the game's; left 15 slot rows + the d.y reload. The game's frame: limit alone at
// +0x20; max, Vec4Min's two `r` locals and d share +0x30. Ours now packs max, limit AND d at +0x20 (r at +0x30).
// Same 19: limit as the local of a `static __forceinline` colour helper taking max by reference, max / d
// declaration orders, d declared after the block or in a second block, max inside the block's parent block;
// 23: max / limit / d declared at first use with no block; 27: one scratch variable for max and the direction
// (limit +0x30, r +0x40, frame 0x44); 43-47: a clamp-only helper, copy-initialised limit in the helper. The d.y
// reload did not come back with the Dir stores as statements, through `const float *n = &d.x`, through a
// `CVec4 *pd = &d` used for Normalise and the reads, or with Dir() re-read for [2] (19 each; `c0[2] = d.y` 28).
// By-value CVec4 parameters do not compile (C2719).
// h2f 19 -> 12: max.w stored in both arms (VC hoists it to the game's entry store) and `limit` declared at the top.
// Left: 8 slot rows (max at +0x20 with limit, game +0x30) and the d.y reload. Same 12: max / limit / d in any
// declaration order, d in its own block, max's block inside; 22: the Dir stores as statements; ~250 climber builds.
// h8b (~290 forms, 12 holds): 6 scopes of max / limit / d x copy through a reference, a pointer or `.v` x max set by a
// helper: all 12; limit from a ternary of by-value helpers 50-103, assigned per arm 34; the Dir stores by const reference 22.
// h18b 12 -> 4: `max` is a local of each arm, copied into `limit` there (all slot rows gone: max +0x30, limit +0x20).
// Left: the game loads d.y again for Dir()[2] (+0x15c); 14 forms of the two stores (pointer, index, m128_f32, local) keep one load.
// i9b 4 -> 0, a behaviour bug: Dir()[2] is d.z, not d.y again. The game's second `movss xmm0,[esp+0x34]` stands behind
// `pop edi`, so it is the next slot. All the notes above about a "reload of d.y" come from that misreading.
// Per-frame set-up: the two colours (scaled, clamped, alpha 1) and the normalised direction.
void CStreak::Update(const CVec4 &colour, const CVec4 &dir)
{
    CVec4 d;
    CVec4 limit;
    if (Style()->bright) {
        CVec4 max;
        max.x = 1.99f;
        max.y = 1.99f;
        max.z = 1.99f;
        max.w = 1.0f;
        limit = max;
    } else {
        CVec4 max;
        max.x = 1.0f;
        max.y = 1.0f;
        max.z = 1.0f;
        max.w = 1.0f;
        limit = max;
    }
    ColourA() = colour * Style()->scaleA;
    ColourB() = colour * Style()->scaleB;
    ColourA().w = 1.0f;
    ColourB().w = 1.0f;
    ColourA() = Vec4Min(ColourA(), limit);
    ColourB() = Vec4Min(ColourB(), limit);
    d = dir;
    d.x = dir.x;
    d.y = Style()->dirY * dir.y;
    d.z = dir.z;
    d.Normalise();
    Dir()[0] = d.x;
    Dir()[1] = d.y;
    Dir()[2] = d.z;
}

// FUNCTION: 0x00035c00
// esc532: this=EAX, pos=EDX, colour on the stack (ret 0x24) comes from the callers: all three build pos
// in an aligned CVec4 local, which limits AddSegment to two register params (R11); the driver calls it
// from such a helper. The colour copy is one __m128 move made before the pos stores.
// Adds a segment at the head of one of the streak's rings unless the last one is too recent
// (`force` skips that check). Called by the car light-trail code (0x182072, 0x18249B, 0x182909).
bool CStreak::AddSegment(const CVec4 &pos, const CVec4 &colour, float segTime, float inner,
                         float width, float u, float v, float alpha, bool force, bool second)
{
    CStreakList *list = second ? &lists[1] : &lists[0];
    CStreakSegment *seg = &list->segs[list->next];
    float *c0 = seg->colour;
    if (!force) {
        if (time - seg->time < list->interval) {
            return false;
        }
    }
    CVec4 c;
    c.v = colour.v;                     // esc532: one movaps copy (the game's), not four dword moves
    seg->pos[0] = pos.x;
    seg->pos[1] = pos.y;
    seg->pos[2] = pos.z;
    seg->time = segTime;
    c0[0] = c.x;
    c0[1] = c.y;
    c0[2] = c.z;
    seg->alpha = alpha;
    seg->inner = width * 0.5f;
    seg->outer = inner + seg->inner;
    seg->u = u;
    seg->v = v;
    list->lastTime = segTime;
    if (!list->next) {
        list->next = list->count;
    }
    list->next--;
    return true;
}

// FUNCTION: 0x00035d00
// Sets the texture and D3D blend render states for a trail style (alpha, subtract or additive); called by the ribbon draw (0x34130) before flushing states.
void SetTrailBlend(const CStreak *trailStyle)
{
    g_rwXbStageTexture[0] = trailStyle->texture;
    switch (trailStyle->blend) {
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
// Sets up render states and shaders for the trail pass: alpha blending on, alpha test configured (alpha > 2) but
// disabled, no z-write, dither on, plus the graphics manager's trail vertex/pixel shaders. The two flags choose
// which halves of each trail get drawn later.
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
// Ends the trail render pass: disables texture stage 0 and restores default wrap, depth, blend and dither states.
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

// The trail memory's bump allocator (16-byte aligned start), inlined four times into CTrailPool::Init.
// It works on the global itself, not on a local cursor: g_trailMemoryUsed's address is never taken, so
// LTCG keeps it in a register across the four calls (f42c).
static __forceinline CTrailGroup *AllocTrailGroups(int bytes)
{
    g_trailMemoryUsed = (g_trailMemoryUsed + 15) & ~15;
    CTrailGroup *groups = (CTrailGroup *)(g_trailMemory + g_trailMemoryUsed);
    g_trailMemoryUsed += bytes;
    return groups;
}

// FUNCTION: 0x00036250
// The game sums life[3]+life[1]+life[0]+life[2] whatever order the source uses (24 permutations
// and three bracketings tried) and loads life before multiplying for rings 0, 1, 3 but not 2; the
// operand order of `scale * life` has no effect. A loop form is not unrolled.
// f42c (55 -> MATCH): the allocation is an inlined bump allocator on the global, the size its
// argument (AllocTrailGroups above). A local cursor (`used`) loads the global early, takes EAX for
// the size sums and rematerialises the last block's lea; with the helper the global's load sinks
// below ring[3]'s life load and the last block stays in EBX across `add esi,eax`.
// Splits the def's point budget over the four rings by weight (rounded up to whole groups) and
// carves each ring's groups out of the shared trail memory, 16-byte aligned.
void CTrailPool::Init(bool big, const CTrailDef *def)
{
    float points = big ? (0.6666667f * def->pointsBig) : def->points;
    if (1.0f > points) {
        current = -1;
        memset(ring, 0, sizeof (ring));
        return;
    }
    float total = def->life[3];
    total += def->life[1];
    total += def->life[0];
    total += def->life[2];
    float scale = points / total;
    ring[0].count = ((int)(def->life[0] * scale) + 3) & ~3;
    ring[1].count = ((int)(def->life[1] * scale) + 3) & ~3;
    ring[2].count = ((int)(scale * def->life[2]) + 3) & ~3;
    ring[3].count = ((int)(def->life[3] * scale) + 3) & ~3;
    ring[0].groups = AllocTrailGroups(ring[0].count / 4 * sizeof (CTrailGroup));
    ring[1].groups = AllocTrailGroups(ring[1].count / 4 * sizeof (CTrailGroup));
    ring[2].groups = AllocTrailGroups(ring[2].count / 4 * sizeof (CTrailGroup));
    ring[3].groups = AllocTrailGroups(ring[3].count / 4 * sizeof (CTrailGroup));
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
// Binds the trail to its definition and initialises the two point pools; the four colours are the
// definition's colours scaled by a shared factor.
void CTrail::Init(int trailType)
{
    def = &g_trailDefs[trailType];
    pools[0].Init(false, def);
    pools[1].Init(true, def);
    colour[0] = ToVec4(def->colour[0][0], def->colour[0][1], def->colour[0][2], def->colour[0][3]) * g_k395BE0;
    colour[1] = ToVec4(def->colour[1][0], def->colour[1][1], def->colour[1][2], def->colour[1][3]) * g_k395BE0;
    colour[2] = ToVec4(def->colour[2][0], def->colour[2][1], def->colour[2][2], def->colour[2][3]) * g_k395BE0;
    colour[3] = ToVec4(def->colour[3][0], def->colour[3][1], def->colour[3][2], def->colour[3][3]) * g_k395BE0;
}

static __forceinline void SetPointVec(CVec4 *out, float x, float y, float z, float w)
{
    out->x = x;
    out->y = y;
    out->z = z;
    out->w = w;
}

// FUNCTION: 0x000365d0
// (m11r 68 -> MATCH: the equal arms at the pool->current store, see there; pz before py, and pos.y read again for w, which
// gives z the lower XMM register. The pool picked in two arms. h1f: the four vectors go through one
// by-value setter, the game's `movaps xmm2,xmm0` for y = w in the plain arm.)
// Emits one point into the next ring of the normal or big pool. A point that would hit the
// ground (`height` above it, falling under the def's gravity) within the ring's lifetime gets its
// bounce worked out now: w of the position holds the height at the bounce and w of the velocity
// the damped vertical speed after it. Otherwise both w hold the plain y values.
void CTrail::AddPoint(const CVec4 &pos, const CVec4 &vel, float height, float time, bool big)
{
    // m11r: 0 in the harness without these pins too, but the link needs them: without them the callers' pos / vel do
    // not escape and FxSpawnImpact 0x182920 goes 0 -> 96.
    CONV_STACK_THIS();
    CONV_STACK_ASM(pos);
    CONV_STACK_ASM(vel);
    CTrailPool *pool;
    if (big)
        pool = &pools[1];
    else
        pool = &pools[0];
    CTrailRing *ring = &pool->ring[pool->current];
    int index = ring->next;
    CTrailGroup *group = &ring->groups[index / 4];
    int slot = index & 3;
    CTrailPoint *point = &group->points[slot];
    ring->next = ++index;
    if (index == ring->count)
        ring->next = 0;
    // Four equal arms (m11r): the compares leave no instruction but count as uses, which ranks pool above pos and slot
    // for the callee-saved registers (the game: pool EBX, pos EBP, slot EDI, vel only later in EBX).
    if ((int)pool > slot) {
        if ((int)pool > (int)group)
            pool->current = (pool->current + 1) & 3;
        else
            pool->current = (pool->current + 1) & 3;
    } else if (slot > (int)group)
        pool->current = (pool->current + 1) & 3;
    else
        pool->current = (pool->current + 1) & 3;
    float vy = vel.y;
    if (vy < 0.0f && height <= 0.0f)
        vy = 0.0f - vy;
    float disc = vy * vy - height * (def->gravity * 2.0f);
    if (!(disc <= 0.0f)) {
        float vEnd = ring->life * def->gravity + vy;
        if (!(disc >= vEnd * vEnd)) {
            float t = (Sqrt(disc) + vy) * (-1.0f / def->gravity);
            float dv = def->gravity * t;
            float bounce = 0.0f - (dv + vy) * def->drag - dv;
            float pz = pos.z;
            float py = pos.y;
            SetPointVec(&point->pos, pos.x, py, pz, (pos.y - height) - bounce * t - t * (t * (def->gravity * 0.5f)));
            SetPointVec(&point->vel, vel.x, vel.y, vel.z, bounce);
            ring->lastTime = group->time[slot] = time;
            return;
        }
    }
    SetPointVec(&point->pos, pos.x, pos.y, pos.z, pos.y);
    SetPointVec(&point->vel, vel.x, vel.y, vel.z, vel.y);
    ring->lastTime = group->time[slot] = time;
}

// A ring's share of a pool's points, rounded up to whole groups of four.
static inline int RingPoints(float life, float scale)
{
    return ((int)(life * scale) + 3) & ~3;
}

// FUNCTION: 0x000380d0
// (esc245: the 0.6666667 scale is the .rdata object 0x386EF4 read through the incomplete array g_k386EF4[];
// as a literal the two hoisted constants load in the other order. 1.0f stays a literal.)
// Sizes and allocates the trail point memory: for every trail def, the points of its normal and big
// pools are split over its four lifetimes; each point takes 48 trails * 0x24 bytes.
void AllocTrailMemory()
{
    int totalPoints = 0;
    float bigPoolScale = g_k386EF4[0];  // .rdata 0x386EF4 through an incomplete array (esc240/esc245)
    for (int defIndex = 0; defIndex < kNumTrailDefs; defIndex++) {
        const CTrailDef *def = &g_trailDefs[defIndex];
        float invLifeSum = 1.0f / (def->life[3] + def->life[2] + def->life[1] + def->life[0]);
        if (def->points) {
            float pointsPerLife = def->points * invLifeSum;
            totalPoints += RingPoints(def->life[0], pointsPerLife) + RingPoints(def->life[1], pointsPerLife)
                         + RingPoints(def->life[2], pointsPerLife) + RingPoints(def->life[3], pointsPerLife);
        }
        if (def->pointsBig) {
            float pointsPerLife = (def->pointsBig * bigPoolScale) * invLifeSum;
            totalPoints += RingPoints(def->life[0], pointsPerLife) + RingPoints(def->life[1], pointsPerLife)
                         + RingPoints(def->life[2], pointsPerLife) + RingPoints(def->life[3], pointsPerLife);
        }
    }
    g_trailBuffer = g_onlineAlloc(totalPoints * 0x6C0, 0);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const float g_k395BE0 = 128.0f;                   // 0x00395BE0
CTrailDef g_trailDefs[6] = {                             // 0x00418EA0
    { { { 1.0f, 0.9f, 0.7f, 1.0f }, { 1.9f, 1.6f, 1.0f, 1.9f }, { 0.8f, 0.7f, 0.5f, 1.0f }, { 0.8f, 1.0f, 1.3f, 1.0f } }, { 2.0f, 0.4f, 0.8f, 0.25f }, 0.0f, 0.0f, { 0 }, 0, 0, { 0 } },
    { { { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f } }, { 0.0f, 0.0f, 0.0f, 0.0f }, 0.0f, 0.0f, { 0 }, 0, 0, { 0 } },
    { { { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f } }, { 0.0f, 0.0f, 0.0f, 0.0f }, 0.0f, 0.0f, { 0 }, 0, 0, { 0 } },
    { { { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f } }, { 0.0f, 0.0f, 0.0f, 0.0f }, 0.0f, 0.0f, { 0 }, 0, 0, { 0 } },
    { { { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f } }, { 0.0f, 0.0f, 0.0f, 0.0f }, 0.0f, 0.0f, { 0 }, 0, 0, { 0 } },
    { { { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f } }, { 0.0f, 0.0f, 0.0f, 0.0f }, 0.0f, 0.0f, { 0 }, 0, 0, { 0 } },
};
void *g_trailBuffer;                                     // 0x0045D194
char g_trailMemory[16384];                               // 0x0047A270
// ==== end of data ====
