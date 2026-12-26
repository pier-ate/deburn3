// Physics debug drawing (provisional; config/tu_split.csv tu 385, 0x1319C0-0x132950).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/fadelevel.h"
#include "core/consts/oldnames.h"
#include "physics/physicsdebug.h"
#include "physics/partfx.h"
#include "cg1/viewcamera.h"
#include "app/racetask.h"
#include "core/conv.h"
#include "core/deadlocals.h"            // DEAD_LOCALS_64 (m58x, 0x131F60)
#include "render/graphicsmgr.h"

// FUNCTION: 0x001319c0
void CDebugArrow::Set(const CVec4 &colour, const CVec4 &tail, const CVec4 &tip, const CVec4 &head1, const CVec4 &head2)
{
    CRGBA rgba;
    rgba.Set(colour);
    v[0].SetPos(tail);
    v[0].colour = rgba;
    v[1].SetPos(tip);
    v[1].colour = rgba;
    v[2].SetPos(head1);
    v[2].colour = rgba;
    v[3].SetPos(tip);
    v[3].colour = rgba;
    v[4].SetPos(tip);
    v[4].colour = rgba;
    v[5].SetPos(head2);
    v[5].colour = rgba;
}

// FUNCTION: 0x00131a80
void CPhysicsDebug::DrawBoxes()
{
    CVec4 colour;
    colour.x = 0.6f;
    colour.y = 1.0f;
    colour.z = 0.6f;
    colour.w = 1.0f;
    CDebugBox box;
    CDebugVertex v[24];
    for (int i = 0; i < 24; i++)
        v[i].colour.Set(colour);
    for (int part = 0; part < 7; part++) {
        GetBox(part, &box);
        const CVec4 &m = box.min;
        const CVec4 &M = box.max;
        v[0].x = M.x;  v[0].y = M.y;  v[0].z = M.z;
        v[1].x = M.x;  v[1].y = m.y;  v[1].z = M.z;
        v[2].x = M.x;  v[2].y = M.y;  v[2].z = M.z;
        v[3].x = m.x;  v[3].y = M.y;  v[3].z = M.z;
        v[4].x = M.x;  v[4].y = M.y;  v[4].z = M.z;
        v[5].x = M.x;  v[5].y = M.y;  v[5].z = m.z;
        v[6].x = m.x;  v[6].y = M.y;  v[6].z = m.z;
        v[7].x = m.x;  v[7].y = M.y;  v[7].z = M.z;
        v[8].x = m.x;  v[8].y = M.y;  v[8].z = m.z;
        v[9].x = M.x;  v[9].y = M.y;  v[9].z = m.z;
        v[10].x = m.x; v[10].y = M.y; v[10].z = m.z;
        v[11].x = m.x; v[11].y = m.y; v[11].z = m.z;
        v[12].x = m.x; v[12].y = m.y; v[12].z = M.z;
        v[13].x = m.x; v[13].y = m.y; v[13].z = m.z;
        v[14].x = m.x; v[14].y = m.y; v[14].z = M.z;
        v[15].x = m.x; v[15].y = M.y; v[15].z = M.z;
        v[16].x = m.x; v[16].y = m.y; v[16].z = M.z;
        v[17].x = M.x; v[17].y = m.y; v[17].z = M.z;
        v[18].x = M.x; v[18].y = m.y; v[18].z = m.z;
        v[19].x = M.x; v[19].y = m.y; v[19].z = M.z;
        v[20].x = M.x; v[20].y = m.y; v[20].z = m.z;
        v[21].x = m.x; v[21].y = m.y; v[21].z = m.z;
        v[22].x = M.x; v[22].y = m.y; v[22].z = m.z;
        v[23].x = M.x; v[23].y = M.y; v[23].z = m.z;
        BeginDebugDraw();
        SetDebugUntextured();
        DrawDebugLines(m_matrix, v, 24);
        ResetAlphaBlend();
    }
}

// FUNCTION: 0x00131e30
void CPhysicsDebug::DrawRect(float x0, float y0, float z0, float x1, float y1, float z1, const CVec4 *colour)
{
    CDebugVertex v[4];
    for (int i = 0; i < 4; i++)
        v[i].colour.Set(*colour);
    v[0].x = x0;
    v[0].y = y1;
    v[0].z = z0;
    v[1].x = x0;
    v[1].y = y0;
    v[1].z = z0;
    v[2].x = x1;
    v[2].y = y1;
    v[2].z = z1;
    v[3].x = x1;
    v[3].y = y0;
    v[3].z = z1;
    BeginDebugDraw();
    SetDebugUntextured();
    DrawDebugTriStrip(m_matrix, v, 4);
    ResetAlphaBlend();
}

// Byte-offset views of the two objects 0x131F60 reads (m_owner = the vehicle physics block, m_model =
// the part model block; both typed void* in CPhysicsDebug).
static inline CVec4 &OwnerVec(void *base, int off) { return *(CVec4 *)((char *)base + off); }
static inline float &OwnerFloat(void *base, int off) { return *(float *)((char *)base + off); }

// Byte-offset views of the two blocks 0x131F60 reads: m_owner (the vehicle physics block, = this) and
// m_model (the part model block). Both are void* in CPhysicsDebug.
static inline CVec4 &VecAt(void *base, int off) { return *(CVec4 *)((char *)base + off); }
static inline float &FloatAt(void *base, int off) { return *(float *)((char *)base + off); }
// m27p: the owner is the car damage record (SCarDamage, physics/cardamage.h); its pose arrays as the overlay reads them.
struct SOverlayPoses
{
    char    pad000[0x180];
    CMatrix partBase[6];                // +0x180
    char    pad300[0x700 - 0x300];
    CMatrix partInput[8];               // +0x700
    char    pad900[0xC00 - 0x900];
    CMatrix pairB[6][2];                // +0xC00 two per part
    char    padF00[0xF30 - 0xF00];
    float   pairData[6][2];             // +0xF30 two per part
};
// A small marker rect where the model's bound segment (ent[lo]..ent[hi]) meets the owner's line.
// m1p: the rect's centre is a vector of the caller (one for both ticks): it then has the original's stack slot.
// m58x: the direction `d` is a vector of the caller too (one for both ticks), see the note at 0x131F60.
static __forceinline void DrawSuspensionTick(CPhysicsDebug *dbg, int lo, int hi, const CVec4 *colour, CVec4 &r, CVec4 &d)
{
    void *m = dbg->m_model;
    CVec4 L;
    L = VecAt(m, lo);
    d = Vec4Sub(VecAt(m, hi), L);
    d.x = 0.0f;
    d.Normalise();
    float t = Vec4Sub(VecAt(m, 0x160), L).Dot(d);
    void *o = dbg->m_owner;
    d = Vec4Add(L, d * t);              // the direction's vector now holds the point on the segment
    float len = VecAt(o, 0x7c0).Length();
    d.x = (d.x - VecAt(o, 0x7f0).x) * len + VecAt(o, 0x7f0).x;
    CVec4 half = ((CPartFxEnd *)dbg)->PartAnchor(false, 0) * 0.5f;   // read through EAX (esc182)
    r.v = _mm_add_ps(_mm_sub_ps(d.v, VecAt(o, 0x7f0).v), half.v);
    dbg->DrawRect(r.x, r.y - 0.03f, r.z - 0.03f, r.x, r.y + 0.03f, r.z + 0.03f, colour);
}

// CPartFxEnd::PartAnchor (0x128C30) expanded inline over the owner's pose rows and the model block, as the game
// does for the two box anchors (the ticks call it out of line): the by-value return is the game's x/y/w copy.
// m58x: the sum `v` is a vector of the caller, the same one that later holds the ticks' centres.
static __forceinline CVec4 PartAnchorAt(void *o, void *m, int idx, int other, bool wide, CVec4 &v)
{
    v = Vec4Add(VecAt(o, 0x730 + idx * 0x40), VecAt(o, 0x720 + idx * 0x40) * FloatAt(m, 0xa70 + idx * 4));
    v.y += (FloatAt(m, 0xa4 + other * 0x40) - FloatAt(m, 0xa4 + idx * 0x40)) * (wide ? 0.4f : 0.5f);
    return v;
}

// m4p (59): the pose or single rows through a reference, a helper, a pointer or written out in full 59-398, the second loop's two
// matrices as references, one owner local or equal arms 59-80; 21 forms.
// m11l 59 -> 42: owner in a local, the row accesses written out, the row 2 address for the use behind the call through memcpy. Left: [owner + offset] for
// [offset + owner] in both loops and one EAX / ECX / EDX step from the second loop's second matrix address on, two counters' slots. The same memcpy
// on that address gives the game's `lea ecx` but 51. Equal arms / named references / indexed matrices on either loop 42-274.
// m27p (42, 33 builds): the owner typed with [part][end] arrays (SOverlayPoses) gives the same code without the memcpy; owner read again at each use 133-136.
// m51x (42 kept, 40 builds; start here): [owner + offset] in both loops and every EAX / ECX / EDX step follow the NUMBER OF SYMBOLS in front of the
// loops: 170 to 200 dead locals at the top give 16 (88 give 21, 240 give 37), so the plain statements are right. Left of the 16, two causes:
// (1) slots 0x48 / 0x4c / 0x68: the body offset (4 references) ties with the shared 16-byte slot 0x50 (16); one reference more there gives the
// game's frame (slotorder.py --what "54+1"). (2) `mov edx,[dbg->m_owner]` for pairData stands behind the four stores of `m = r`: our scheduler
// lets them alias, the game's does not. m as row copies, barbs as values or references, the tick's difference named: all 16.
// m53x: the count matters here through three sums of an owner pointer and an offset temporary (opsort.py --force 1d:278:98,20:278:98,3c:278:585 gives
// 18): 0x183 to 0x27A numbers more in front of the loops, or 0x231 to 0x27D fewer. VecAt / FloatAt as macros and the ticks written out do not give them.
// m58x 42 -> MATCH (52 builds). Three causes: (1) CONV_STACK(dbg) took the address of `dbg`, so every load through it could alias the locals: the
// read of m_owner for pairData stood behind the four stores of `m = r`. (2) The game has about 500 more symbols in front of the loops
// (three DEAD_LOCALS_64; [183h, 27Ah] fits, m53x); with more than 800h symbols in all the function also keeps the plain convention by itself.
// (3) The frame: `centre` also holds the two box anchors and `dir` is one vector for both ticks: found by computing the frame for all
// 19,200 ways to share these vectors (build/agent_m58x/slotvars.py on slotorder.py's trace); exactly one gives the game's.
// FUNCTION: 0x00131f60 ?DrawOverlay@CPhysicsBody@@ (m58x MATCH; history: 42; m1p 181 -> 59: the ticks' centre as one function-scope vector gives the
// original's slots 0x20 / 0x30 for the ticks and the colours (rule 33), the second loop copies m.row[3] into p, and both shaft
// ends are built in d in two steps. Left: &q in EDI across operator- in the first loop (ours keeps the owner), and
// a one-step EAX / ECX / EDX rotation in the second loop from its first instruction. Before: 181; i5p 200 -> 181: the poses as an array of matrices, the first loop's barbs scaled in h1 / h2 themselves, the model read before the owner for the
// two boxes; ~1,950 climbed forms. m12l (42 kept, 52 builds): byte offsets stepped by hand (`off += 0x40` for loop 1's rows, `body += 0x40`
// from 0x180 for the body matrix in loop 2) turn all [owner+offset] and scratch rows right: 45, only 7 rows by mnemonic. Left there: both
// offsets are set too early (before the hoisted vectors), slots 0x48/0x4c/0x68, the owner read too late behind `m = r`. Left: the game holds &q in EDI across the call to operator- 0x11570 and copies m.row[3] in the second loop. i2p 213 -> 200 (the second loop's shaft end), 620 forms of the first loop none better: order of s / q / r / p, q as a reference or a pointer, the owner or the row block in a local; h18a 226 -> 213: the arrow is set and drawn through one
// pointer (the game's EDI across the calls); an inlined DrawArrow helper gives the same code, q / r as rows of one matrix
// 254-267, the shaft start read before s 240, colour declaration orders no change; h11a no change, 369 climbed forms; h9a 315 -> 226 (~2400 climbed forms): the shaft and barb vectors
// are declared once for both loops, the barbs are bound to const references, the first loop counts i < 8, and the tick
// reuses its direction vector for the point (237 with a second one); `p = m.row[3]` in the second loop 244, `CVec4 L =`
// in the tick 377. Left: the slot order (game red/a/b 0x20, tick d / green 0x30; ours 0x20 / 0x60), q through a register in
// loop 1. w52h 501 -> 315 (insns 558 of 556): (1) the harness PartAnchor 0x128C30 stand-in (harness/physics/physics_003.partfx.cpp) is now the REAL body with CONV_STACK(wide) and `#pragma inline_depth(8)` (the file's inline_depth(0) kept the CVec4::operator* calls out of line and gave this=EBX / ret slot ESI-EBX): conv line SAME (eax edx, two stack args, ret 8, 0x106 bytes) and 501 -> 486; (2) the two box anchors are `CVec4 a = PartAnchorAt(..)` / `b` (a static __forceinline helper = the game's inline expansion of PartAnchor over the owner pose rows and the model block; the by-value return is the game's dead x/y/w copy into slot 0x50) with SEPARATE a and b: the game loads a.z into EDX (0x132274) before the second anchor overwrites slot 0x20, the first DrawRect reads a.z and the second b.z (w49b's `one vector v, both rects read the second anchor's z` was a misreading and a behaviour bug; CONV_EXPOSE is gone) 486 -> 315. Left (97 slot rows): the frame order of the colour vectors (game: red/a/b 0x20, green 0x30, tail vector 0x40, red2 0x70, yellow 0xC0; ours green 0x20, tail 0x30, red/a/b 0x40, red2 0x90, yellow 0xA0; declaration order, a/b at function scope, q/r as pointers: no change), the loop-1 splat pair of h1 in regs vs h2's in memory. w52h tried without effect: q/r as CVec4 pointers, colours declared in another order, a/b declared at function scope, assignment instead of copy-init. Older: w49b 534 -> 501: the two anchors are ONE vector `v` (the game's single slot 0x20: its second DrawRect and the first read the SECOND anchor's z; the old separate a/b drew the first rect at a.z, a behaviour difference) with CONV_EXPOSE(v) after the first anchor (the game keeps that anchor's y adjust and x/y/w copies into slot 0x50 as dead stores; an explicit dead `CVec4 p = v;` copy after each anchor gives 450 but is a dead assignment, not applied); the 0x128C30 PartAnchor stand-in still takes the return slot in ESI whatever the body (a `CVec4 r = g_paVec` before the opaque call: same 534); older note (w18b 797 -> 534: the 0.2/0.3 splat locals were not source: the game hoists `(r - q) * 0.2f * 0.3f` (CVec4::operator*(float) twice) per loop (loop-invariant splats in stack slots, one pair per arrow loop, slots shared with other locals), so write the expression plainly (797 -> 686, prologue now identical); the arrow tail is a by-value copy `CVec4 p; p.v = ..` (one movaps, not a union copy) while q and r stay reached through the owner (686 -> 648); the tick's `L` likewise `.v` (648 -> 534). Left: slot layout (frame 0x254 vs 0x264: the game keeps a and b in ONE slot, 0x20, and does a partial x/y/w copy of each into 0x50 that ours drops as dead, together with the .y adjust), the second loop's tail argument (game: copy of r.row[3] at 0x110; copying it here cost 5), register homes of owner/model pointers (game EAX/ECX, ours EDI); esc517 911 -> 888: the harness's ToMatrix is harness/common/quatpos_opaque.h (memory-opaque, as the game's 0x13E50); esc466: the conv verdict had drifted to dbg in EAX (ret 4); CONV_STACK on both params restores the game's this=ECX + 2 pushed (913 -> 911); PartAnchor's stand-in still takes the return slot in ESI (game: stacked), the real body gives EBX (976); structure, stack params, PartAnchor call and loop shapes match; the game's inline budget calls CVec4::operator-(0x11570) in the loop-1 arrows and CVec4::Normalise(0x11640) in the two tick blocks out of line (CMatrix::operator* 0x116E0 matches) while inlining it in the loop-2 arrows, which flagless harnesses expand everywhere (the /d2 -inlT56 flag also breaks DrawRect/DrawBoxes' SetDebugUntextured inlining); tried: for-n loop vs forceinline helper (unrolled correctly with helper), HARNESS-LINK -inlT56/-inlT62, inline_depth(0) (everything out of line))
void CPhysicsBody::DrawOverlay(CPhysicsDebug *dbg, const CMatrix *matrix)
{
    // m58x: matching: no code; about 500 more symbols in front of the loops, see the note above (0 with it, 42 without). They also
    // keep the plain convention (both arguments pushed) that esc466 had pinned with CONV_STACK(dbg) and CONV_STACK(matrix).
    DEAD_LOCALS_64()
    DEAD_LOCALS_64()
    DEAD_LOCALS_64()
    dbg->m_owner = this;
    if (this == 0)
        return;
    dbg->m_matrix = matrix;
    if (matrix == 0)
        return;
    dbg->m_model = *(void **)((char *)matrix + 0x40);
    if (dbg->m_model == 0)
        return;
    if (*(int *)((char *)dbg->m_model + 0xac0) == 0)
        return;

    CVec4 red, yellow, green, red2;
    red.x = 1.0f;    red.y = 0.0f;    red.z = 0.0f;    red.w = 1.0f;
    yellow.x = 1.0f; yellow.y = 1.0f; yellow.z = 0.0f; yellow.w = 1.0f;
    green.x = 0.0f;  green.y = 1.0f;  green.z = 0.0f;  green.w = 0.5f;
    red2.x = 1.0f;   red2.y = 0.0f;   red2.z = 0.0f;   red2.w = 1.0f;

    // Both arrow loops share these: shaft start, shaft end and the two barb ends.
    CDebugArrow arrow;
    CVec4 p, d, h1, h2;
    CVec4 nr;
    CVec4 centre;                           // scratch point: the two box anchors, then the two suspension ticks' rect centres
    CVec4 dir;                              // scratch: the ticks' direction, then the point on the segment (m58x)
    for (int i = 0; i < 8; i++) {
        float s = FloatAt(dbg->m_model, 0xa70 + i * 4);
        const SOverlayPoses *poses = (const SOverlayPoses *)dbg->m_owner;   // m27p: replaces m11l's memcpy of the row's address (42 too)
        p = poses->partInput[i].row[3];
        d = poses->partInput[i].row[2] * s;
        d = Vec4Add(p, d);
        h1 = Vec4Sub(poses->partInput[i].row[0], poses->partInput[i].row[2]) * 0.2f * 0.3f;
        h1 = Vec4Add(d, h1);
        nr = -poses->partInput[i].row[0];
        h2 = Vec4Sub(nr, poses->partInput[i].row[2]) * 0.2f * 0.3f;
        h2 = Vec4Add(d, h2);
        CDebugArrow *lines = &arrow;
        lines->Set(red, p, d, h1, h2);
        BeginDebugDraw();
        BindShadowTexture(0);
        DrawDebugLines(dbg->m_matrix, lines->v, 6);
        ResetAlphaBlend();
    }

    {
        void *m = dbg->m_model;
        void *o = dbg->m_owner;
        CVec4 a = PartAnchorAt(o, m, 3, 7, true, centre);
        CVec4 b = PartAnchorAt(o, m, 0, 6, false, centre);
        dbg->DrawRect(FloatAt(m, 0xe90), FloatAt(m, 0xe94), a.z, FloatAt(m, 0xe80), FloatAt(m, 0xe84), a.z, &green);
        m = dbg->m_model;
        dbg->DrawRect(FloatAt(m, 0xe90), FloatAt(m, 0xe94), b.z, FloatAt(m, 0xe80), FloatAt(m, 0xe84), b.z, &green);
    }

    DrawSuspensionTick(dbg, 0xe0, 0x1a0, &red2, centre, dir);
    DrawSuspensionTick(dbg, 0x120, 0x1e0, &red2, centre, dir);

    for (int i = 0; i < ((const signed char *)(*(void **)((char *)dbg->m_matrix + 0x40)))[0xc]; i++) {
        for (int k = 0; k < 2; k++) {
            CMatrix r = ((SOverlayPoses *)dbg->m_owner)->pairB[i][k] * ((SOverlayPoses *)dbg->m_owner)->partBase[i];
            CMatrix m;
            m = r;
            float s = ((SOverlayPoses *)dbg->m_owner)->pairData[i][k];
            p = m.row[3];
            d = m.row[2] * s;
            d = Vec4Add(p, d);
            h1 = Vec4Sub(m.row[0], m.row[2]) * 0.2f * 0.3f;     // m58x: written as in the first loop
            h1 = Vec4Add(d, h1);
            nr = -m.row[0];
            h2 = Vec4Sub(nr, m.row[2]) * 0.2f * 0.3f;
            h2 = Vec4Add(d, h2);
            CDebugArrow *lines = &arrow;
            lines->Set(yellow, p, d, h1, h2);
            BeginDebugDraw();
            SetDebugUntextured();
            DrawDebugLines(dbg->m_matrix, lines->v, 6);
            ResetAlphaBlend();
        }
    }

    CMatrix view = g_graphicsManager.m_currentView->m_target->m_placement.ToMatrix();
    dbg->DrawBoxes();
}
