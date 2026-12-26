// In-game effects, second half (config/tu_split.csv tu 480, 0x17C0F0-0x17E100): the Crash Breaker
// state object at 0x739C60 and a few helpers over the net session. Placeholder names.
#include "fx/fxtypes.h"
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "net/netsession_min.h"
#include "core/conv.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "app/racetask.h"
#include "audio/sfxplayer.h"
#include "score/boostbar.h"
#include "cg1/math_001.h"
#include "core/maths.h"
#include "render/water.h"
#include "debug/entitymgr.h"
#include "game/eventrequest.h"
#include <string.h>
#include "vehicle/netsnapshot.h"
#include "world/worldenv.h"
#include "audio/sound3d.h"
#include "gamemodes/modes007.h"
#include "render/graphicsmgr.h"

// FUNCTION: 0x0017c0f0
void NetPlayersFlag4D9A(CNetSession *s)
{
    for (int i = 0; i < s->m_numPlayers; i++) {
        char *p = (char *)s->m_players[i];
        if (p) {
            *(int *)(p + 0x4da0) = 5;
            *(bool *)(p + 0x4d9a) = true;
        }
    }
}

// FUNCTION: 0x0017c130
void NetPlayersFlag4D9B(CNetSession *s)
{
    for (int i = 0; i < s->m_numPlayers; i++) {
        char *p = (char *)s->m_players[i];
        if (p) {
            *(int *)(p + 0x4da0) = 5;
            *(bool *)(p + 0x4d9b) = true;
        }
    }
}

// What CEnvSlot::Update reads (placeholder views).
struct SEnvPoint                        // the slot's target: a position and a kind byte
{
    CVec4         pos;                  // +0x00
    unsigned char kind;                 // +0x10
};
struct SEnvMode                         // g_session+0x1B8: the game-mode rules, slots 16 / 39 / 40
{
    virtual void V00() = 0; virtual void V01() = 0; virtual void V02() = 0; virtual void V03() = 0;
    virtual void V04() = 0; virtual void V05() = 0; virtual void V06() = 0; virtual void V07() = 0;
    virtual void V08() = 0; virtual void V09() = 0; virtual void V10() = 0; virtual void V11() = 0;
    virtual void V12() = 0; virtual void V13() = 0; virtual void V14() = 0; virtual void V15() = 0;
    virtual int  V16() = 0;             // +0x40 scoring flags
    virtual void V17() = 0; virtual void V18() = 0; virtual void V19() = 0; virtual void V20() = 0;
    virtual void V21() = 0; virtual void V22() = 0; virtual void V23() = 0; virtual void V24() = 0;
    virtual void V25() = 0; virtual void V26() = 0; virtual void V27() = 0; virtual void V28() = 0;
    virtual void V29() = 0; virtual void V30() = 0; virtual void V31() = 0; virtual void V32() = 0;
    virtual void V33() = 0; virtual void V34() = 0; virtual void V35() = 0; virtual void V36() = 0;
    virtual void V37() = 0; virtual void V38() = 0;
    virtual bool V39() = 0;             // +0x9C
    virtual bool V40() = 0;             // +0xA0
};
struct SEnvCar                          // the slot car's vtable (slots 2 and 8)
{
    virtual void V00() = 0; virtual void V01() = 0;
    virtual void V02(int a, int b) = 0; // +0x08 (ret 8)
    virtual void V03() = 0; virtual void V04() = 0; virtual void V05() = 0; virtual void V06() = 0;
    virtual void V07() = 0;
    virtual void V08(int a) = 0;        // +0x20 (ret 4)
};

// The award block 0x17C3C8 / 0x17C409 repeated in every case of CEnvSlot::Update (inlined helper).
// A macro, not a function: Update is compiled under inline_depth(0) (Max and TransformPoint are called out of
// line in the game), which also stops __forceinline helpers.
#define ENV_AWARD(racerExpr, level)                                                                 \
    {                                                                                               \
        char *r2 = (racerExpr) + 0x11f4;                                                            \
        if (!g_game.IsShowingReplay() && *(int *)(r2 + 0x130) > (level)) {                          \
            SEnvMode *mode = *(SEnvMode **)((char *)g_session + 0x1b8);                             \
            if (mode->V16())                                                                        \
                *(int *)(r2 + 0x134) = Max(0, *(int *)(r2 + 0x134));                                \
        } else {                                                                                    \
            *(bool *)(r2 + 0x11) = true;                                                            \
            SEnvMode *mode = *(SEnvMode **)((char *)g_session + 0x1b8);                             \
            mode->V16();                                                                            \
            *(int *)(r2 + 0x130) = (level);                                                         \
            *(int *)(r2 + 0x134) = Max(0, *(int *)(r2 + 0x134));                                    \
            *(int *)(r2 + 0x138) = *(int *)(*(char **)(r2 + 0x148) + 0x10dc);                       \
            *(bool *)(r2 + 0x10) = true;                                                            \
        }                                                                                           \
    }


// h17c 98 -> 92: SphereBoxClass takes (sphere, box), the order this call sets them up in (0x17C2E8). 28 more forms of i, its
// exposure, the flags, the matrix copy: no change.
// m4p: 39 more forms of the entry test and the loop; the entry test stays `cmp ecx,eax`. i as the only loop variable gives the
// game's `test`, but then `mov [i],0` (89) or a second increment at the end (15).
// FUNCTION: 0x0017c170 ?Update@CEnvSlot@@QAEXM@Z
// m10l MATCH, 73 -> 3 -> 0: l1t's two counters and volatile store below, plus the counter's zero written with memset (a zero the compiler does
// not know as a constant, so the entry test is `test ecx,ecx`; with `i = 0` it is `cmp ecx,eax`). memset on cur instead of i 6,
// the test in the for statement 6, a plain store instead of the volatile one 286.
// Before (l1t: 73 -> 3 found but not used (a volatile store, kept only for a match):
// no CONV_EXPOSE(i); a second counter `cur` (0 at entry, `int i = cur;`) is what g_slotCars[] and the else arm use, everything else
// reads i; loop end `cur = i + 1; int num = numRacers; *(MATCH_VOLATILE int *)&i = cur; if (cur >= num) break;`. The one row left is the
// entry test: game `test ecx,ecx`, that form `cmp ecx,eax` against the zero register (about 25 ways to write the test and the
// two zeros). m3v: the plain form of it is `int i = 0; for (int cur = 0; cur < numRacers;) { .. cur = i + 1; *(MATCH_VOLATILE int *)&i = cur; }`, 3 too;
// the row stays as long as a named variable holds the zero (24 more entry forms), and is the game's only when i itself is the loop variable. The volatile store alone (`for (..; *(volatile int *)&i = i + 1)`) has the game's entry test and gives 15. i7b 84 -> 73, harness and link: the other car's pointer through `car ? car : 0` (found by i8a's sweep), which puts i and the flag bytes in the game's slots. Left: the car matrix pointer in EAX with ECX as the copy register (ours ECX / ESI). i5b 92 -> 84, source unchanged: the harness links the real NormaliseLook and SphereBoxClass, whose stand-ins kept the locals' addresses. h19c, 92 holds, about 200 forms: the CONV_EXPOSE(i) pin is
// what puts i at 0x10 and cm in ECX. Without it (243) those rows are the game's, but VC walks two pointers for i * 48 and
// i * 3. A second store to i inside the loop stops that: `i = numRacers; break;` for case 8's return gives 70, but the game
// has a plain `je` to the epilogue there (0x17CA57), so it is not used; loop forms, getters, an inline body, i++ per arm: 243
// or worse. h16c 123 -> 98: the 2.5 arm comes first (the game loads 2.5
// before the g_fe_5A3759 jump, 0x17C2D6), and the NormaliseLook stand-in takes its argument on the stack as the game's.
// Left: i in [esp+0x10] with the two flag bytes above it (game i 0x14, bytes 0x12 / 0x13), cm in ECX because i stays live in
// EAX (the game reloads i at the loop end); 45 more forms of the flags, the distance, the car position and i: 98. h15c 144 -> 123: the matrix pointer read again inside the
// distance test, its rows copied through a row pointer, sphere.w stored in each arm; left: cm in ECX for the game's EAX,
// i's slot, the two flag bytes' slots; about 1,000 climbed forms. h12c: local names do not move the score (namesearch); h10c 190 -> 144: inline_depth(0) on the TransformPoint
// call alone, its result's x, y, z copied through the returned pointer inside the same full expression (comma form):
// the game's `movss xmm0,[eax]; movss [esp+28],xmm0` pairs. Left: cm in ECX with &row[3] spilled (game cm EAX, copy temp
// ECX, `[eax+0x30]` read again), and sphere / carPos in each other's slots. ~200 forms of the car position copy, the
// length, the four rows (views, casts, inlines, a fresh read of car+0x204: worse) and the radius store: 144 at best. w33c (208 unchanged): the centre copy as `const CVec4 &centre = TransformPoint(..); *(SXyz *)&sphere = *(const SXyz *)&centre` (a local 3-float struct, to get the game's x,y,z copy) gives dword copies from the slot ([esp+0x48..0x50] via ecx/eax/edx, 223, +3 insns), not the game's `movss xmm0,[eax]; movss [esp+0x28],xmm0` through the returned pointer: that needs the copy expanded inline on the call's EAX result, which inline_depth(0) prevents; the first-block register split (game cm EAX, &row[3] = EDX not spilled, mat.row[3] re-read from [eax+0x30]; ours cm ECX + spill) is the only other large row group; older: w16c 233 -> 208: the point (m_00) is re-read at every use instead of a `pt` local (the game reloads it after each call; 233 -> 222); `sphere = TransformPoint(..)` assigned to a CVec4 declared in the loop body (the hidden return slot then sits at [esp+0xb0], frame 0xb4 = game, 222 -> 190; a `CVec4 c = ..` + x/y/z copies read the slot directly, 225, and a `.x = c.x` through a const reference the same: the game copies x,y,z with movss through the returned EAX, which needs the copy inlined and inline_depth(0) stops that, even for __forceinline); radius written `if (kind == 4) 1.3 else if (session == crash2P) 2.7 else { 2.5; if (g_fe) 2.7 }` = the game's blocks (208, the jump-offset rows hide the gain); left: the game keeps cm in EAX with ECX as the copy temp (ours cm ECX, temp ESI, &row[3] spilled to [esp+0x18]); slot order (game sphere 0x20, carPos 0x30, lenV 0x40; i at 0x14 with flagA/flagB bytes at 0x12/0x13 below it, ours i 0x10, bytes 0x16/0x17): hoisting the flags to function scope or `CVec4 sphere` first changed nothing; the call to the esc685 wrapper CrashStartCall stays a call under inline_depth(0): a direct Func_10DCA0 call gives the game's three pushes (208 -> 185) but esc685 measured that direct call losing in the final link; the second ENV_AWARD of case 4 stores the breaker flag after the car load in the game, before it in ours; stmtsweep: only mat-row order variants (186, shifts the &row[3] CSE, not the game's order); first draft, all 9 kinds written, frame 0xb4 = game; registers differ: the game keeps the slot car in EDI and this in EBX, ours loads the car through a pointer table and uses ESI/EDI differently, so most lines shift; tried: inline_depth(0) with open-coded Length and ENV_AWARD macro, .v row copies instead of operator= / rep movsd; esc437 323 -> 212: CONV_EXPOSE(i) (the game keeps i in [esp+0x14] and rebuilds i*48 each pass, ours had strength-reduced it into two pointer IVs) 230, the point pointer m_00 read in each arm after the m_08 test 212; tried esc437: CMatrix mat declared before CAabb box (212, same); left: our frame is now 0xa4 vs the game's 0xb4, box/mat slots swapped (game mat 0x50, box 0x90), carPos's &row[3] kept in a slot where the game reloads cm)
// Per racer: while the slot is idle and the racer's car is within 15 units of the slot's point, tests the
// car's box against a sphere around the point (transformed into the car's frame); on a touch it arms the
// slot (m_08/m_09, racer index in m_0A, a 0x1D record in the racer's effects) and awards by the point's
// kind (0 boost, 1..3 cash bonus, 4 HBreak, 5/6 multi, 7 CBreak, 8 steal). While armed it only keeps
// the racer's flag 0x4AC4 set for 30 units of time.
void CEnvSlot::Update(float time)
{
    // m10l: i and cur always hold the same racer index; i lives in memory (the game's [esp+0x14]), cur in a register.
    // The memset is the zero of `i = 0` (see the note above).
    int i;
    memset(&i, 0, sizeof(i));
    int cur = i;
    if (g_raceState.numRacers > 0) do {
        char *car = (char *)g_slotCars[cur].car;
        if (!m_08) {
            CVec4 sphere;
            CVec4 carPos = (*(CMatrix **)(car + 0x204))->row[3];
            CVec4 delta;
            delta.v = _mm_sub_ps(carPos.v, ((SEnvPoint *)m_00)->pos.v);   // w16c: m_00 is re-read at every use (the game never keeps it)
            // CVec4::Length open-coded (inline_depth(0) would call it)
            __m128 sq = _mm_mul_ps(delta.v, delta.v);
            __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
            __m128 len = _mm_add_ss(sq, yzwx);
            __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
            CVec4 lenV;
            lenV.v = _mm_add_ss(len, zwxy);
            lenV.v = _mm_sqrt_ss(lenV.v);
            float dist;
            _mm_store_ss(&dist, lenV.v);
            if (15.0f > dist) {
                CMatrix *cm = *(CMatrix **)(car + 0x204);
                CAabb box;
                box.a.v = ((CVec4 *)(car + 0x1d0))->v;
                box.b.v = ((CVec4 *)(car + 0x1e0))->v;
                CMatrix mat;
                const CVec4 *src = cm->row;
                mat.row[0].v = src[0].v;
                mat.row[1].v = src[1].v;
                mat.row[2].v = src[2].v;
                mat.row[3].v = src[3].v;
                NormaliseLook(&mat);
                // h10c: depth 0 for this call alone (the game calls TransformPoint but expands the copy of its result)
#pragma inline_depth(0)
                // One full expression: the returned temporary must outlive the three copies.
                const CVec4 *centre;
                centre = &TransformPoint(mat, ((SEnvPoint *)m_00)->pos),
                    sphere.x = centre->x, sphere.y = centre->y, sphere.z = centre->z;
#pragma inline_depth()
                if ((int)((SEnvPoint *)m_00)->kind == 4)
                    sphere.w = 1.3f;
                else if (!(g_session && (void *)g_session == (void *)&g_game.crashSetup2P) && !g_fe_5A3759)
                    sphere.w = 2.5f;
                else
                    sphere.w = 2.7f;
                if (SphereBoxClass(&sphere, &box)) {
                    SEnvMode *mode = *(SEnvMode **)((char *)g_session + 0x1b8);
                    bool flagA = mode->V40();
                    bool flagB = mode->V39();
                    m_08 = 1;
                    m_09 = 1;
                    m_0A = (char)i;
                    char *thing = *(char **)(*(char **)(car + 0x13f4) + 0x1348);
                    if (thing) {
                        CFxRecord *rec = ((CFxSlot *)thing)->NewRecord();
                        rec->a = 0;
                        rec->b = 0x1d;
                        rec->c = 0;
                        rec->d = 0.0f;
                    }
                    *(float *)&m_04 = time;
                    switch (((SEnvPoint *)m_00)->kind) {
                    case 0: {
                        char *racer = *(char **)(car + 0x13f4);
                        CBoostBar *bar = (CBoostBar *)(racer + 0x119c);
                        *(bool *)((char *)bar + 0x50) = true;
                        bar->Add(*(float *)((char *)bar + 0x34));
                        ENV_AWARD(*(char **)(car + 0x13f4), 200);
                        break;
                    }
                    case 7:
                        if (g_raceState.racers[i]->progress.kind == 0) {
                            int other;
                            if (flagA) {
                                other = (i == 0);
                                NetPlayersFlag4D9A(&g_netSession);
                            } else {
                                other = i;
                            }
                            if (g_raceState.racers[other]->progress.kind == 0) {
                                SEnvCar *oc = (SEnvCar *)g_slotCars[other].car;
                                CrashStartCall(g_64ACE8, g_slotCars[other].car, other, 0, 0);
                                oc->V02(other, 0);
                                oc->V08(1);
                                *(float *)((char *)oc + 0x3a74) = g_worldTime;
                            }
                        }
                        g_sfx.PlayCBreak();
                        break;
                    case 1:
                        g_breakerState.AddAward(i, 1);
                        ENV_AWARD(*(char **)(car + 0x13f4), 201);
                        g_sfx.PlayCashBonus();
                        break;
                    case 2:
                        g_breakerState.AddAward(i, 2);
                        ENV_AWARD(*(char **)(car + 0x13f4), 202);
                        g_sfx.PlayCashBonus();
                        break;
                    case 3:
                        g_breakerState.AddAward(i, 3);
                        ENV_AWARD(*(char **)(car + 0x13f4), 203);
                        g_sfx.PlayCashBonus();
                        break;
                    case 4:
                        *((char *)&g_breakerState + 0x4a9 + i * 3) = 1;
                        ENV_AWARD(*(char **)(car + 0x13f4), 204);
                        if (flagB) {
                            int other = (i == 0);
                            // matching: the always-equal test (i8a's sweep) only moves registers; the value is the car
                            char *oc = ((char *)g_slotCars[other].car) ? ((char *)g_slotCars[other].car) : 0;
                            *((char *)&g_breakerState + 0x4a9 + other * 3) = 1;
                            ENV_AWARD(*(char **)(oc + 0x13f4), 204);
                        }
                        g_sfx.PlayHBreak();
                        break;
                    case 5:
                        *((char *)&g_breakerState + 0x4aa + i * 3) = 1;
                        ENV_AWARD(*(char **)(car + 0x13f4), 205);
                        g_sfx.PlayMulti();
                        break;
                    case 6:
                        *((char *)&g_breakerState + 0x4ab + i * 3) = 1;
                        ENV_AWARD(*(char **)(car + 0x13f4), 206);
                        g_sfx.PlayMulti();
                        break;
                    case 8:
                        if (*(unsigned char *)(car + 0x215) == 3)
                            return;
                        *((char *)&g_breakerState + 0x4fb) = 1;
                        if (g_fe_5A3759) {
                            ENV_AWARD(*(char **)(car + 0x13f4), 208);
                            g_sfx.PlaySteal();
                            NetPlayersFlag4D9B(&g_netSession);
                        }
                        break;
                    }
                }
            }
        } else {
            SEnvPoint *pt = (SEnvPoint *)m_00;
            if (g_raceState.racers[cur]->progress.kind == 0 && cur == m_0A && pt->kind == 0) {
                if (30.0f > time - *(float *)&m_04)
                    *(bool *)(car + 0x4ac4) = true;
                else
                    *(bool *)(car + 0x4ac4) = false;
            }
        }
        cur = i + 1;
        *(MATCH_VOLATILE int *)&i = cur;    // only this form keeps i in memory without two walked pointers
    } while (cur < g_raceState.numRacers);
}

// The listener an environment channel follows (its position and a mode at +0x40).
struct CEnvTarget
{
    CVec4 row0;                         // +0x00
    CVec4 row1;                         // +0x10
    CVec4 row2;                         // +0x20
    CVec4 pos;                          // +0x30
    int   m_40;                         // +0x40 (2: ...)
};

// ---- CModelFx1::Update (0x17CBB0): the shadow-quad overlay of a model effect ----------------------------------
#include "physics/physicsdebug.h"
#include "rw/rwcore.h"
#include "core/matrix.h"
#include "core/colour.h"
#include "race/playerflow.h"
#include "vehicle/vehiclemodelset.h"
#include <xtl.h>

extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50 (cdecl)
extern float g_debugQuadAlpha;          // 0x004A1D34
#include "core/vec4init.h"
extern SVec4Init g_fxModelExtentData;  // 0x00415EC0 (half extents of the box)
#define g_fxModelExtent ((CVec4 &)g_fxModelExtentData)
extern SVec4Init g_fxModelColourData;  // 0x00415EF0 (vertex colour, set through CRGBA::Set)
#define g_fxModelColour ((CVec4 &)g_fxModelColourData)
// A texture coordinate pair; the game copies whole pairs (two integer moves), not the floats.
struct SModelFxUV { float u, v; };
extern SModelFxUV g_fxModelUV[3];       // 0x00415ED0 (u, v of the lo and left/right corners)
extern SModelFxUV g_fxModelUV2;         // 0x004A3ED0

struct SModelFxVert                     // 0x20 bytes
{
    float x, y, z, pad0;
    SModelFxUV uv;                      // +0x10
    CRGBA colour;                       // +0x18
    int   pad1;
};

// The effect object: +0x00 position, +0x08 disabled flag, +0x0C texture.
struct SModelFxData { const CVec4 *m_pos; int m_04; bool m_disabled; char m_09[3]; void *m_texture; };

// FUNCTION: 0x0017cbb0 ?Update@CModelFx1@@QAEXH@Z (MATCH, k1b 29 -> 0: `off` assigned twice. Older: h9c: about 135 more forms, none better (`centre +=` 33); f43j 35 -> 29: the matrix is ASSIGNED
// (`CMatrix m; m = qp->ToMatrix();`), not initialised, and row 0 is read through a reference: the call's return
// slot is m itself, operator= copies through the returned pointer and only row 0's copy survives (rows 1-3 are
// dead stores) = the game's `movaps xmm0,[eax]; movaps [esp+0x110],xmm0`; a CVec4 copy of the row (`right.v =
// m.row[0].v` 52, init 52), a temporary's row (52), by-value helpers (68-101), a const reference to the
// temporary's row (68) all give `right` its own slot. Left: the 1.4f store before the lo store and the right load
// after it (xmm3/xmm4): hi/lo/left/rgt statement orders 37-86, a k local, Vec4Add/Sub for hi/lo, initialised
// CVec4s, an `off = right * 1.4f` local (68) all 29 or worse. esc194 254 -> 35: CONV_STACK(player) loaded the
// parameter in the entry block (the game reads it at its use; it is on the stack anyway, ret 4); centre/right as `.v`
// copies (movaps); `right * 1.4f` (CVec4::operator*, the `float t` store + load1) instead of _mm_set1_ps; the UV
// pairs are 8-byte structs (the game copies them with integer moves); the ToMatrix result in a named CMatrix; vertex
// stores in index order; left: the game copies row 0 onto the matrix's own slot (+0x110) where ours reads the matrix,
// and the first 1.4f store sits earlier (xmm3/xmm4 swap); tried: right declared first, _mm_store_ps copies,
// CMatrix assigned, CVec4 copy-ctor forms, initialised hi/lo/left/rgt, the old v0,v3,v1,v2,v4,v5 order (31-46 lines vs 19))
// Draws two triangles (box corners hi/lo and the player's right vector +-1.4) with the debug-draw states.
void CModelFx1::Update(int player)
{
    SModelFxData *fx = (SModelFxData *)this;
    if (fx->m_disabled || !fx->m_pos)
        return;
    CVec4 centre;
    centre.v = fx->m_pos->v;
    CQuatPos *qp = (CQuatPos *)((char *)&g_playerFlows[player] + 0x270);
    CMatrix m;
    m = qp->ToMatrix();
    const CVec4 &right = m.row[0];
    SModelFxVert v[6];
    for (int i = 0; i < 6; i++)
        v[i].colour.Set(g_fxModelColour);
    CVec4 hi, lo, left, rgt;
    hi.v = _mm_add_ps(centre.v, g_fxModelExtent.v);
    lo.v = _mm_sub_ps(centre.v, g_fxModelExtent.v);
    CVec4 off;                          // one vector for both offsets: two temporaries load `right` too early (29)
    off = right * 1.4f;
    left = Vec4Sub(centre, off);
    off = right * 1.4f;
    rgt = Vec4Add(centre, off);
    v[0].x = hi.x; v[0].y = hi.y; v[0].z = hi.z; v[0].uv = g_fxModelUV2;
    v[1].x = left.x; v[1].y = left.y; v[1].z = left.z; v[1].uv = g_fxModelUV[2];
    v[2].x = lo.x; v[2].y = lo.y; v[2].z = lo.z; v[2].uv = g_fxModelUV[0];
    v[3].x = hi.x; v[3].y = hi.y; v[3].z = hi.z; v[3].uv = g_fxModelUV2;
    v[4].x = lo.x; v[4].y = lo.y; v[4].z = lo.z; v[4].uv = g_fxModelUV[0];
    v[5].x = rgt.x; v[5].y = rgt.y; v[5].z = rgt.z; v[5].uv = g_fxModelUV[1];
    BeginDebugDraw();
    g_debugQuadAlpha = 0.078125f;
    RwXbSetRenderState(0x3D, 0x13);
    BindShadowTexture(fx->m_texture);
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_shadowConst);
    RwXbDrawWithState(5, 6, (int)v, 0x20);
    ResetAlphaBlend();
}

// FUNCTION: 0x0017ce70
// Lays out the channel's 6 corner points (this+0x00..+0x50) around the target's frame: the front/back
// pair at +-h along row 2 and +-w along row 0, then two raised points; the extents depend on the
// target's mode (+0x40). Modes outside 0..3 leave them unset (the game reads uninitialised floats).
// this=EAX, rec=ECX; always returns true.
bool CEnvChannel::Setup(const char *rec)
{
    float h, up5, up4, w;
    const CEnvTarget *t = (const CEnvTarget *)rec;
    m_60 = (int)rec;
    int mode = t->m_40;
    if (mode == 0) {
        h = 4.0f; up5 = 1.2f; up4 = 1.2f; w = 3.0f;
    } else if (mode == 1) {
        h = 6.0f; up5 = 3.0f; up4 = 3.0f; w = 4.0f;
    } else if (mode == 2) {
        h = 7.0f; up5 = 1.0f; up4 = g_k3A3360; w = g_k3A3364;
    } else if (mode == 3) {
        h = 7.0f; up5 = g_k3A3360; up4 = 1.0f; w = g_k3A3364;
    }
    CVec4 *c = (CVec4 *)this;
    c[0] = Vec4Sub(Vec4Add(t->pos, t->row2 * h), t->row0 * w);
    t = (const CEnvTarget *)m_60;
    c[1] = Vec4Add(Vec4Add(t->pos, t->row2 * h), t->row0 * w);
    t = (const CEnvTarget *)m_60;
    c[2] = Vec4Sub(Vec4Sub(t->pos, t->row2 * h), t->row0 * w);
    t = (const CEnvTarget *)m_60;
    c[3] = Vec4Add(Vec4Sub(t->pos, t->row2 * h), t->row0 * w);
    t = (const CEnvTarget *)m_60;
    c[4] = Vec4Add(Vec4Sub(Vec4Add(t->pos, t->row2 * h), t->row0 * w), t->row1 * up4);
    t = (const CEnvTarget *)m_60;
    c[5] = Vec4Add(Vec4Add(Vec4Add(t->pos, t->row2 * h), t->row0 * w), t->row1 * up5);
    return true;
}

// FUNCTION: 0x0017d0f0 ?Update@CEnvChannel@@QAEXPAM0H@Z
void CEnvChannel::Update(float *a, float *b, int numRacers)
{
    for (int i = 0; i < numRacers; i++) {
        float *dst = (i == 0) ? a : b;
        CSlotCar *car = g_slotCars[i].car;
        CVec4 carPos = ((SFxCar *)car)->m_vecs->v30;
        CEnvTarget *t = (CEnvTarget *)m_60;
        CVec4 d;
        d.v = _mm_sub_ps(carPos.v, t->pos.v);
        float dist = d.Length();
        if (*dst > dist) {
            if (t->m_40 == 2)
                EnvChannelApply(true, this, car, t);
            else
                EnvChannelApply(false, this, car, t);
            g_envSlotValue[i] = ((CEnvTarget *)m_60)->m_40;
            *dst = dist;
        }
    }
}

// Raw byte/field access to the parts of CBreakerState fxtypes.h leaves as padding.
static inline char *BreakerFlags(CBreakerState *s) { return (char *)s + 0x4f4; }   // per-slot flag bytes
static inline bool &BreakerFlag4F8(CBreakerState *s) { return *(bool *)((char *)s + 0x4f8); }

static __forceinline int BreakerFindCar(const CBreakerState *state, int car)
{
    for (int i = 0; i < state->m_numCars; i++) {
        if (state->m_cars[i] == car)
            return i;
    }
    return -1;
}

// The session's host object (g_session+0x1b8): only vtable slots 39, 40 and 42 are used here.
class CSessionHost
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14();
    virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23(); virtual void V24();
    virtual void V25(); virtual void V26(); virtual void V27(); virtual void V28(); virtual void V29();
    virtual void V30(); virtual void V31(); virtual void V32(); virtual void V33(); virtual void V34();
    virtual void V35(); virtual void V36(); virtual void V37(); virtual void V38();
    virtual bool V39(); virtual bool V40(); virtual void V41(); virtual bool V42();
};
// The game re-reads g_session and the host pointer for each call.
#define SESSION_HOST() (*(CSessionHost **)((char *)g_session + 0x1b8))

extern SVec4Init g_fxModel2ColourData;  // 0x00416010 (vertex colour of the second debug box)
#define g_fxModel2Colour ((CVec4 &)g_fxModel2ColourData)

// The second debug-draw effect object (0x70 bytes): six corner points (CVec4 each, +0x00..+0x50) and a
// pointer at +0x60 to a record whose +0x40 selects the shape of the last quad.
struct SModelFx2Target { char pad[0x40]; int m_mode; };
struct SModelFx2Data { CVec4 m_p[6]; SModelFx2Target *m_target; };

static __forceinline void Fx2Vert(SModelFxVert &d, const CVec4 &p, float u, float v)
{
    d.x = p.x; d.y = p.y; d.z = p.z;
    d.uv.u = u; d.uv.v = v;
}

// FUNCTION: 0x0017d1f0 ?Update@CModelFx2@@QAEXH@Z
// f4b: 18 -> MATCH with the fourth quad written as six Fx2Vert calls in EACH arm (v[0]..v[5] in order); the
// set-up the game runs before the `cmp mode, 2` branch is VC hoisting the arms' common v[0]/v[2] code, and the
// hoisted p[3] temporary takes XMM3 because XMM2 belongs to the arms' 0.5f. CONV_ALIGN16_OBJ is needed for
// `and esp, -16`.
// Debug draw of the six corner points as three groups of triangles with the shadow texture (the pushed
// argument is the texture; this=EDI). The game interleaves the vertex stores with the xmm reloads.
void CModelFx2::Update(int texture)
{
    CONV_STACK(texture);
    CONV_ALIGN16_OBJ();
    if (g_752D81)
        return;
    SModelFx2Data *fx = (SModelFx2Data *)this;
    SModelFxVert v[6];
    for (int i = 0; i < 6; i++)
        v[i].colour.Set(g_fxModel2Colour);
    BeginDebugDraw();
    g_debugQuadAlpha = 0.5f;
    RwXbSetRenderState(0x3D, 0x7F);
    BindShadowTexture((void *)texture);
    Fx2Vert(v[0], fx->m_p[5], 1.0f, 0.5f);
    Fx2Vert(v[1], fx->m_p[3], 0.0f, 1.0f);
    Fx2Vert(v[2], fx->m_p[1], 1.0f, 1.0f);
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_shadowConst);
    RwXbDrawWithState(5, 3, (int)v, 0x20);
    Fx2Vert(v[0], fx->m_p[4], 0.0f, 0.5f);
    Fx2Vert(v[1], fx->m_p[0], 0.0f, 1.0f);
    Fx2Vert(v[2], fx->m_p[2], 1.0f, 1.0f);
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_shadowConst);
    RwXbDrawWithState(5, 3, (int)v, 0x20);
    Fx2Vert(v[0], fx->m_p[5], 0.0f, 0.5f);
    Fx2Vert(v[1], fx->m_p[0], 1.0f, 1.0f);
    Fx2Vert(v[2], fx->m_p[1], 0.0f, 1.0f);
    Fx2Vert(v[3], fx->m_p[0], 1.0f, 1.0f);
    Fx2Vert(v[4], fx->m_p[4], 1.0f, 0.5f);
    Fx2Vert(v[5], fx->m_p[5], 0.0f, 0.5f);
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_shadowConst);
    RwXbDrawWithState(5, 6, (int)v, 0x20);
    // Each arm sets all six vertices; the compiler hoists the two that are the same (v[0], v[2]) above the
    // branch, which is what keeps XMM2 free for the arms' 0.5f.
    if (fx->m_target->m_mode == 2) {
        Fx2Vert(v[0], fx->m_p[5], 1.0f, 0.0f);
        Fx2Vert(v[1], fx->m_p[2], 0.0f, 0.5f);
        Fx2Vert(v[2], fx->m_p[3], 0.0f, 0.0f);
        Fx2Vert(v[3], fx->m_p[5], 1.0f, 0.0f);
        Fx2Vert(v[4], fx->m_p[4], 1.0f, 0.5f);
        Fx2Vert(v[5], fx->m_p[2], 0.0f, 0.5f);
    } else {
        Fx2Vert(v[0], fx->m_p[5], 1.0f, 0.0f);
        Fx2Vert(v[1], fx->m_p[4], 1.0f, 0.5f);
        Fx2Vert(v[2], fx->m_p[3], 0.0f, 0.0f);
        Fx2Vert(v[3], fx->m_p[4], 1.0f, 0.5f);
        Fx2Vert(v[4], fx->m_p[2], 0.0f, 0.5f);
        Fx2Vert(v[5], fx->m_p[3], 0.0f, 0.0f);
    }
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_shadowConst);
    RwXbDrawWithState(5, 6, (int)v, 0x20);
    ResetAlphaBlend();
}

// FUNCTION: 0x0017d790 ?Init@C_vt_003B122C@@UAE_NXZ
// Resets the breaker tracker (see BreakerAddCar) for a new race: seeds the m_10/m_14 words, clears the 66 car
// slots, both players' times, awards (9 = none) and flags, the recent-car ring (times -1), and copies
// three rule flags from the current game mode (all false without one).
bool C_vt_003B122C::Init()
{
    m_14 = 0x2b9d6f8;
    m_10 = (int)0xfd462907;
    for (int i = 0; i < 0x42; i++) {
        m_cars[i] = 0;
        m_ids[i] = 0;
        m_hit[i] = false;
    }
    for (int k = 0; k < 2; k++) {
        memset(m_times[k], 0, sizeof(m_times[k]));
        for (int j = 0; j < 5; j++)
            m_awards[k][j] = 9;
        memset(m_flags3[k], 0, sizeof(m_flags3[k]));
        memset(m_flags3[k], 0, sizeof(m_flags3[k]));
        m_460[k] = 0;
        m_4f2[k] = 0;
        m_4f4[k] = 0;
        m_4f6[k] = 0;
    }
    m_08 = 0;
    m_numCars = 0;
    m_4fb = false;
    if (g_game.current->mode) {
        // matching: the first vcall goes through a local copy of the mode pointer (three direct
        // g_game.current->mode reads: 12, the mode loads take EAX)
        CB3GameMode *mode = g_game.current->mode;
        m_4f8 = mode->V42();
        m_4f9 = g_game.current->mode->V40();
        m_4fa = g_game.current->mode->V39();
    } else {
        m_4f8 = false;
        m_4f9 = false;
        m_4fa = false;
    }
    for (int i = 0; i < 8; i++)
        m_recentCars[i] = 0;
    for (int i = 0; i < 8; i++)
        m_recentTimes[i] = -1.0f;
    m_recentHead = 0;
    m_override = -1;
    return true;
}

// FUNCTION: 0x0017d980
void BreakerAddCar(CBreakerState *state, char *car)
{
    if (BreakerFindCar(state, (int)car) != -1)
        return;
    int n = state->m_numCars;
    char *prog = *(char **)(car + 0x13f4);
    int side = *(char *)(prog + 0x19bc);
    int lo = *(int *)(prog + 0x1970);
    int hi = *(int *)(prog + 0x1974);
    for (int i = 0; i < 128; i++) {
        if (lo == g_laneKeys[i].lo && hi == g_laneKeys[i].hi) {
            state->m_hit[n] = true;
            state->m_ids[state->m_numCars] = g_laneValues[i];
            state->m_times[0][side * 0x42 + state->m_numCars] = g_k3A2928;
            break;
        }
    }
    state->m_cars[state->m_numCars] = (int)car;
    state->m_numCars++;
}

// FUNCTION: 0x0017da40
void __stdcall BreakerAddTracked(CBreakerState *state, char *car, char *obj, bool hit)
{
    if (BreakerFindCar(state, (int)car) != -1)
        return;
    state->m_hit[state->m_numCars] = hit;
    state->m_cars[state->m_numCars] = (int)car;
    state->m_ids[state->m_numCars] = g_breakerIdBase[*(unsigned char *)(obj + 0x176)];
    state->m_numCars++;
}

// FUNCTION: 0x0017dab0
void BreakerHit(char *player, char *car, CBreakerState *state)
{
    int n = state->m_numCars;
    for (int i = 0; i < n; i++) {
        if (state->m_cars[i] == (int)car) {
            if (i == -1)
                return;
            int side;
            if (player)
                side = *(char *)(*(char **)(player + 0x13f4) + 0x19bc);
            else
                side = *(char *)(car + 0x218);
            state->m_hit[i] = true;
            float *t = &state->m_times[0][side * 0x42 + i];
            if (*t < g_k3A69C4)
                *t = g_k3A69C4;
            return;
        }
    }
}

// FUNCTION: 0x0017db20 ?BreakerSlotShare@@YGHPAUCBreakerState@@H@Z (w2c MATCH 25 -> 0 (permuter, 7 s): no `k` local, the compare written `(g_k3A69C4 > times) == 0` instead of `!(k > times)`, which puts the slot==0 sete before the comiss; history: NONMATCHING structure/stack slot and loop match; differs in total/pointer register roles (ebx/ebp swapped), (slot==0) lowered via neg/sbb vs xor/cmp-mem/sete, 0.1 constant load order; tried: 2D vs flat index, pointer vs index walk, local for slot==0, volatile slot, decl order. esc331: a plain `for (i < m_numCars)` loop indexing m_cars[i] (the pointer walk is the compiler's): the game's `jbe` entry test and the EBP push after it (EBP only lives in the loop) now match, 41 -> 25. Left: the time's address lands in ECX (game EDX) and the game computes slot==0 (xor/cmp/sete) before the 0.1 comiss where ours sinks it after the ja; tried: m_times[slot][i] at every use vs a pointer (same), k inline, ternary frac, a reused flat index variable (25 each), _mm_comigt_ss (86: and-esp frame). Class: register/sink tie)
int __stdcall BreakerSlotShare(CBreakerState *state, int slot)
{
    CONV_STACK(slot);
    int total = 0;
    for (int i = 0; i < state->m_numCars; i++) {
        {
            int id = BreakerId(state, state->m_cars[i]);
            if (id > 0) {
                bool add = true;
                if (BreakerFlag4F8(state)) {
                    float frac = 0.0f;
                    if (!(state->m_times[slot][i] > 0.0f)) {
                        add = false;
                    } else {
                        int sw = slot == 0;
                        if ((g_k3A69C4 > state->m_times[slot][i]) == 0)
                            frac = state->m_times[slot][i] / (state->m_times[sw][i] + state->m_times[slot][i]);
                        id = (int)((float)id * frac);
                    }
                }
                if (add)
                    total += id;
            }
        }
    }
    return total;
}

// FUNCTION: 0x0017dbe0 ?AwardTotal@CBreakerState@@QAEHH@Z
// The scores are the named .rdata const objects 0x3A3408/0x3A340C/0x3A35E4 (outside the LTCG float pool), not
// literals: with literals the hoisted loads took XMM1/XMM3 the other way round (sv63_03).
// Whole-program link (w51p, score 3): LTCG folds g_k3A3408 into the pool literal 5000.0f that trafficmodels.obj also
// holds while g_k3A340C / g_k3A35E4 stay objects, so the hoisted loads come out xmm1=10000 xmm2=20000 xmm3=5000 and
// the case blocks lay out [2,1,3] (game [3,2,1]). Literals in the source give 2 in the link and the harness; opaque
// non-/GL consts 21; case order 3,2,1 gives 2 in the harness.
// f38ab: the cause is outside this file. LTCG keeps one symbol per float value for the whole program, chosen by the
// first function compiled that uses it (highest address first). In our link that is CB3TrafficSystem::UpdateLoad
// 0x1A13F0 through CVehicleSprings::SetDefaults' literal 5000.0f, so `__real@459c4000` represents 5000 and this
// function's g_k3A3408 read is re-routed to it; in the game all 12 users of 5000 read the named object 0x3A3408.
// f39d: SetDefaults reads g_k3A3408 now (include/physics/vehiclestats.h); relink f39d_k1: this function matches in
// the link, 0 lost. Literals
// 5000.0f / 10000.0f here with g_k3A35E4 kept: 2 (loads 20000, 10000, 5000). docs/research/batches/f38ab.md.
int CBreakerState::AwardTotal(int slot)
{
    float total = 0.0f;
    int n = m_numAwards[slot];
    if (n > 0) {
        const int *p = m_awards[slot];
        do {
            switch (*p) {
            case 1: total += g_k3A3408; break;
            case 2: total += g_k3A340C; break;
            case 3: total += g_k3A35E4; break;
            }
            p++;
            n--;
        } while (n != 0);
    }
    return (int)total;
}

// FUNCTION: 0x0017dc40
int BreakerKind(const CBreakerState *state, unsigned char a, unsigned char b)
{
    if (a & 1)
        return 4;
    if (state->m_4fa) {
        if (b & 1)
            return 4;
        if ((a & 4) && (b & 4))
            return 6;
        if ((a & 2) && (b & 2))
            return 5;
        return 9;
    }
    if (a & 4)
        return 6;
    return (a & 2) == 2 ? 5 : 9;
}

// FUNCTION: 0x0017dca0
int BreakerScale(int b, int a, int mode)
{
    int r = a + b;
    switch (mode) {
    case 4:
        r = (int)((float)r * 4.0f);
        break;
    case 2:
        r = (int)((float)r * 2.0f);
        break;
    case -2:
        r = (int)((float)r * 0.5f);
        break;
    }
    if (g_breakerState.m_override != -1)
        r = g_breakerState.m_override;
    return r;
}

// FUNCTION: 0x0017dcf0
void CBreakerState::AddAward(int slot, int kind)
{
    if (m_numAwards[slot] < 5) {
        m_awards[slot][m_numAwards[slot]] = kind;
        m_numAwards[slot]++;
    }
}

// FUNCTION: 0x0017dd20 ?Func_17DD20@CBreakerState@@QAEXPADMM0@Z
void CBreakerState::Func_17DD20(char *car, float a, float b, char *other)
{
    CONV_STACK(other);
    int ia = BreakerFindCar(this, (int)car);
    int ib = BreakerFindCar(this, (int)other);
    float x1 = m_times[0][ia];
    float x2 = m_times[1][ia];
    float x3 = m_times[0][ib];
    float x4 = m_times[1][ib];
    m_times[0][ia] = 1.0f / (x4 + x3) * x3 * a + x1;
    m_times[1][ia] = 1.0f / (x4 + x3) * x4 * a + x2;
    m_times[0][ib] = 1.0f / (x2 + x1) * x1 * b + x3;
    m_times[1][ib] = 1.0f / (x2 + x1) * x2 * b + x4;
    if (m_times[0][ia] > 0.0f && 0.1f > m_times[0][ia])
        m_times[0][ia] = 0.1f;
    if (m_times[1][ia] > 0.0f && 0.1f > m_times[1][ia])
        m_times[1][ia] = 0.1f;
    if (m_times[0][ib] > 0.0f && 0.1f > m_times[0][ib])
        m_times[0][ib] = 0.1f;
    if (m_times[1][ib] > 0.0f && 0.1f > m_times[1][ib])
        m_times[1][ib] = 0.1f;
}

// FUNCTION: 0x0017deb0
unsigned char BreakerPlayedCount(CBreakerState *state, int slot)
{
    unsigned char n = 0;
    for (int i = 0; i < state->m_numCars; i++) {
        if (state->m_times[slot][i] > 0.0f)
            n++;
    }
    if (n > 0)
        n--;
    return n;
}


static __forceinline int BreakerFindCarN(const CBreakerState *state, int car)
{
    int n = state->m_numCars;
    for (int i = 0; i < n; i++) {
        if (state->m_cars[i] == car)
            return i;
    }
    return -1;
}

// FUNCTION: 0x0017df50 ?BreakerId@@YAHPAUCBreakerState@@H@Z
int BreakerId(CBreakerState *state, int car)
{
    int i = BreakerFindCarN(state, car);
    if (i == -1) {
        return 0;
    }
    float f = *(float *)(*(char **)(car + 0xcc4) + 0x370);
    if (f < 0.1f) {
        f = 0.1f;
    }
    f *= 1.69f;
    if (1.0f < f) {
        f = 1.0f;
    }
    int v = (int)(state->m_ids[i] * f);
    if (100000 < v) {
        v = 100000;
    }
    int a = state->m_10;
    a = (a << 16) + (a >> 16);
    a = state->m_10 = a + state->m_14;
    state->m_14 = a + state->m_14;
    float r = g_breakerRandScale * (unsigned)state->m_10;
    r *= -1.0f;
    r *= -25.0f;
    return v - (int)r;
}

// FUNCTION: 0x0017e030 ?CrashBreakersLeft@@
// match_m25: the game's [esi+ebx+0x4f4] (slot as the SIB base) needs slot declared before state: in
// [a + b + K] VC makes the earlier-declared variable the base. The parameter order is otherwise invisible
// (slot=ESI, state is the only stack argument).
int __stdcall CrashBreakersLeft(int slot, CBreakerState *state)
{
    CONV_STACK(state);
    if (g_game.IsShowingReplay() && !BreakerFlags(state)[slot]) {
        int left;
        if (state->m_4fa) {
            left = *(int *)((char *)g_735524 + 0x3ac) - state->m_numCars;
            if (*((char *)g_raceState.racers[0] + 0x18fa))
                left++;
            if (*((char *)g_raceState.racers[1] + 0x18fa))
                left++;
        } else {
            left = *(int *)((char *)g_735524 + 0x3ac) - BreakerPlayedCount(state, slot);
        }
        if (left >= 0)
            return left;
    }
    return 0;
}

// FUNCTION: 0x0017e0c0
void BreakerRefresh(CBreakerState *state)
{
    for (int i = 0; i < 0x42; i++) {
        if (state->m_cars[i])
            state->m_ids[i] = BreakerId(state, state->m_cars[i]);
    }
    state->m_4a8 = false;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/vec4init.h"
extern const float g_k3A3360 = 3.2f;                     // 0x003A3360
extern const float g_k3A3364 = 2.55f;                    // 0x003A3364
extern const float g_k3A3408 = 5000.0f;                  // 0x003A3408
extern const float g_k3A340C = 10000.0f;                 // 0x003A340C
extern const float g_k3A35E4 = 20000.0f;                 // 0x003A35E4
SVec4Init g_fxModelExtentData = { 0.0f, 1.4f, 0.0f, 0.0f }; // 0x00415EC0
SModelFxUV g_fxModelUV[3] = {                            // 0x00415ED0
    { 1.0f, 1.0f }, { 0.0f, 1.0f }, { 1.0f, 0.0f },
};
SVec4Init g_fxModelColourData = { 0.6f, 0.6f, 0.6f, 1.0f }; // 0x00415EF0
SVec4Init g_fxModel2ColourData = { 0.5f, 0.5f, 0.5f, 1.0f }; // 0x00416010
float g_debugQuadAlpha;                                  // 0x004A1D34
SModelFxUV g_fxModelUV2;                                 // 0x004A3ED0
// ==== end of data ====
