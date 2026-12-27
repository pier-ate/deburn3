// fx_r477. Part of C_vt_003B122C.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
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

// The file's own constants, in the game's order (row 477 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krEnvSlotRange     = 15.0f;
const float krEnvSlotSeconds   = 30.0f;
const float krEnvRadiusB       = 2.5f;
const float krEnvRadiusC       = 2.7f;
const float krEnvRadiusA       = 1.3f;
const float krModelFxHalfWidth = 1.4f;
const float krModelFxAlpha     = 0.078125f;                             // 10 / 128
const float krModelFxHeight    = 1.2f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants477(float r) { return r * krModelFxHeight + r * krHalfFrame; }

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
            if (krEnvSlotRange > dist) {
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
                    sphere.w = krEnvRadiusA;
                else if (!(g_session && (void *)g_session == (void *)&g_game.crashSetup2P) && !g_fe_5A3759)
                    sphere.w = krEnvRadiusB;
                else
                    sphere.w = krEnvRadiusC;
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
                if (krEnvSlotSeconds > time - *(float *)&m_04)
                    *(bool *)(car + 0x4ac4) = true;
                else
                    *(bool *)(car + 0x4ac4) = false;
            }
        }
        cur = i + 1;
        *(MATCH_VOLATILE int *)&i = cur;    // only this form keeps i in memory without two walked pointers
    } while (cur < g_raceState.numRacers);
}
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
struct SModelFxUVInit : SModelFxUV { SModelFxUVInit(float au, float av) { u = au; v = av; } };     // (q34x) LTCG runs this constructor itself
extern SModelFxUVInit g_fxModelUV[3];   // 0x00415ED0 (u, v of the lo and left/right corners)
extern SModelFxUVInit g_fxModelUV2;     // 0x004A3ED0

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
    off = right * krModelFxHalfWidth;
    left = Vec4Sub(centre, off);
    off = right * krModelFxHalfWidth;
    rgt = Vec4Add(centre, off);
    v[0].x = hi.x; v[0].y = hi.y; v[0].z = hi.z; v[0].uv = g_fxModelUV2;
    v[1].x = left.x; v[1].y = left.y; v[1].z = left.z; v[1].uv = g_fxModelUV[2];
    v[2].x = lo.x; v[2].y = lo.y; v[2].z = lo.z; v[2].uv = g_fxModelUV[0];
    v[3].x = hi.x; v[3].y = hi.y; v[3].z = hi.z; v[3].uv = g_fxModelUV2;
    v[4].x = lo.x; v[4].y = lo.y; v[4].z = lo.z; v[4].uv = g_fxModelUV[0];
    v[5].x = rgt.x; v[5].y = rgt.y; v[5].z = rgt.z; v[5].uv = g_fxModelUV[1];
    BeginDebugDraw();
    g_debugQuadAlpha = krModelFxAlpha;
    RwXbSetRenderState(0x3D, 0x13);
    BindShadowTexture(fx->m_texture);
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_shadowConst);
    RwXbDrawWithState(5, 6, (int)v, 0x20);
    ResetAlphaBlend();
}
// (dp1: from C_vt_003B122C.cpp, two files later; the addresses follow this file's header vectors, which end at 0x415EC0)
SVec4Init g_fxModelExtentData(0.0f, 1.4f, 0.0f, 0.0f);   // 0x00415EC0
SModelFxUVInit g_fxModelUV[3] = {                        // 0x00415ED0
    SModelFxUVInit(1.0f, 1.0f), SModelFxUVInit(0.0f, 1.0f), SModelFxUVInit(1.0f, 0.0f),
};
SVec4Init g_fxModelColourData(0.6f, 0.6f, 0.6f, 1.0f);   // 0x00415EF0
SModelFxUVInit g_fxModelUV2(0.0f, 0.0f);                 // 0x004A3ED0
