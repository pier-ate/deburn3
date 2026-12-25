// Player car simulation, small members (provisional; config/tu_split.csv tu 379, 0x117240-0x120800).
#include "core/hconst/h1.h"
#include "core/rdataconst.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h5.h"
#include "core/hconst/h4.h"
#include "net/netsession_min.h"
#include "vehicle/vehiclesim.h"
#include "cg1/math_001.h"
#include "vehicle/collisionhull.h"
#include "vehicle/vtcar.h"
#include "core/maths.h"
#include "gamemodes/modes007.h"
#include "audio/soundmgr.h"
#include "score/scoreshadow.h"
#include "debug/entitymgr.h"
#include <string.h>
#include <stddef.h>
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "vehicle/netsnapshot.h"
#include "cg1/cgsid.h"
#include "core/conv.h"
#include "cg1/memstream.h"
#include "core/random.h"
#include "vehicle/surfaces.h"
#include "vehicle/entitytable.h"
#include "traffic/c_vt_003b1188.h"
#define CPlayerCar CPlayerCarRaceView     // hud/racestate.h declares its own CPlayerCar (clashes with vehicle/playercar.h)
#include "hud/racestate.h"
#undef CPlayerCar
#include "vehicle/playercar.h"
#include "game/eventrequest.h"
#include "race/placement.h"
#include "vehicle/carstate.h"
#include "fx/fxtypes.h"
#include "race/playerflow.h"
#include "game/input.h"
#include "audio/sound3d.h"
#include "vehicle/carcontrols.h"
#include "score/boostbar.h"
#include "gamemodes/gamemode.h"
#include "render/graphicsmgr.h"
#include "vehicle/carentity.h"

// The tail of the network player record (CNetPlayer is 0x4DB0 bytes; netsession_min.h stops at +0x4D8C).
struct SPlayerTail
{
    char pad000[0x4D99];
    bool m_4D99;                // +0x4D99
    char pad4D9A[0x4DA0 - 0x4D9A];
    int  m_4DA0;                // +0x4DA0
};

// Componentwise |a| (the AbsVec helper of 0xFF090, expanded here).
// HAND-ASM: Criterion's inline asm; see AbsVec in net/C_vt_003AC6E8.cpp for the evidence.
static __forceinline CVec4 AbsOfQ(const CVec4 &a)
{
#if defined(_M_IX86)
    int mask = 0x7fffffff;
    CVec4 r;
    __asm {
        mov     esi, a
        movss   xmm0, mask
        shufps  xmm0, xmm0, 0
        andps   xmm0, [esi]
        movaps  r, xmm0
    }
    return r;
#else
    CVec4 r;
    r.v = _mm_andnot_ps(_mm_set1_ps(-0.0f), a.v);
    return r;
#endif
}

// FUNCTION: 0x00117240 PackQuat
// esc657: MATCH with t as a `double` local holding `azimuth * 0.63661975f` (the same pooled literal as p, as the
// game's two reads of 0x3B1A4C) and `(float)t * (k * 2)`: a double local is computed in x87 at its own statement
// (`fld az; fmul K` between p's two mulss) and the float cast keeps `fimul` (a double product is fild + fmulp, 7;
// a float t with the literal is forwarded into j after the 2k store, 23; the opaque g_k float swapped fld/fmul, 6).
// History (esc289: 15 -> 6 with the polar scale as literals through a float local `p` (literal * literal in one expression folds into one multiply; the opaque g_k form loads into a register): left: the x87 `fld az; fmul 2/pi` has its operands swapped (ours fld g_k; fmul az); the literal for t (which would fold as the memory operand) moves the x87 chain after the 2k store and uses fild+fmulp instead of fimul (score 23), tried literal t inline/before k/with (k*2)*t, k+k, (float) cast, t *= 2k, azimuth *= lit, unsigned j; esc259: 46 -> 15 with the pool constants as g_k externs (ddc's D_ form) and 1.0 read once into `one`; left: the tail computes 511 * (2/pi) first and multiplies polar last (game: polar * 2/pi * 511 left to right), tried p = polar * k first 17, 511 literal 17, all literals 21, t first 15; earlier: prologue, abs/sign/length block and the clamp/atan chain match; differs: the -1.0 clamp bound is loaded before the 1/len multiply in the game (xmm3, ours later in xmm2, so the clamp temps swap xmm3/xmm4/xmm2) and the final x87 chain is `fld az; fmul 2/pi; fimul 2k` where ours is `fild 2k; fld az; fmul 2/pi; fmulp`; tried: len>=/len< branch order (len< matches the layout), float cast vs int operand for 2k, named ring int, named t; esc300: `g_k3B1A4C[0] * azimuth` and `t = azimuth; t *= g_k` both 6 (cl canonicalises the x87 operands), t inline in j 19; esc569 (6 unless noted): `const float &c` / `const float *c` / value local c for the constant, `t = g_k; t *= azimuth`, an azimuth copy, k2 = k*2 / k+k first, a block-scope extern, a scalar extern const / non-const float (both operand orders), `(g_k3B1A4C - 1)[1]`, p through g_k too (17), literal t with g_k p (27), static const local (23), (double)t (13), permuter 600 s mix 215 variants; best score 6)
// Packs a unit quaternion into 32 bits (UnpackQuat is the inverse): bits 0..9 |w| * 1023, bits 10..13 the signs of
// x, y, z, w, and above bit 14 two angles of the direction (x, y, z)/|xyz| on a square-root grid
// (k = the polar angle in 0..511, then a position within the 2k+1 steps of that ring).
unsigned PackQuat(const CQuat *q)
{
    CVec4 v = AbsOfQ(*q);
    unsigned mag = (unsigned)(v.w * 1023.0f);
    if (mag > 0x3FF)
        mag = 0x3FF;
    if (q->x < 0.0f)
        mag |= 0x400;
    if (q->y < 0.0f)
        mag |= 0x800;
    if (q->z < 0.0f)
        mag |= 0x1000;
    if (q->w < 0.0f)
        mag |= 0x2000;
    CVec4 u;
    u.x = v.x;
    u.y = v.y;
    u.z = v.z;
    float len = u.Length();
    float polar, azimuth;
    if (len < g_k3B16D0) {
        polar = g_k39A25C;
        azimuth = 0.0f;
    } else {
        const float one = g_k3B168C[0];
        float inv = one / len;
        u = u * inv;
        u.x = ClampF(u.x, g_k3B16C0, one);
        u.y = ClampF(u.y, g_k3B16C0, one);
        u.z = ClampF(u.z, g_k3B16C0, one);
        float s = u.y;
        polar = g_k39A25C - ATan2(s, Sqrt(one - s * s));
        azimuth = ATan2(u.x, Sqrt(one - u.x * u.x));
    }
    float p = polar * 0.63661975f;
    int k = (int)(p * 511.0f);
    // esc657: a double local (x87 at its statement), narrowed for the ring multiply. m43x: `long double` (the same 8 bytes
    // in VC 7.1) and not `double`: a `double` local counts as an 8-aligned object, which makes LTCG compile the caller
    // 0x118410 in its stack-alignment mode, where the pops after cdecl calls are not joined (the game joins them, 0x118CD0).
    long double t = azimuth * 0.63661975f;
    int j = (int)((float)t * (k * 2));
    return (unsigned)(j + k * k) << 14 | mag;
}

// FUNCTION: 0x00117520 UnpackQuat
// (k2v 17 -> MATCH: every square through the by-value accessors, w's too. Earlier notes: esc292: variable re-use forms all 17 (zz written into ww, cos/sin results into a/b, q.w assigned directly), r *= ca for y 34; ~12 SSE ops:x*sin/y*cos multiply order and temp regs for x*x/y*y (orig xmm7 temps, y copy after comiss), ww squared as mulss xmm3,xmm3; tried: named q.xyzw fields, ka split, k2 hoist, ww forms, x/y source order, x/y float locals (41), ww=q.w*q.w, zz as if/else or -= steps, by-value inline square helper for w/x/y (all 17); esc124: sb*r/ca*r operand order, ww = q.w*w (17), ww first in zz (51); suspect: XMM interference tie, not source shape; esc580: permuter --gen mix 600 s (465 variants) 17; left: the game multiplies r*sb before r*ca, squares w as `mulss xmm3,xmm3` and builds x*x/y*y in XMM7; best score 17)
// f42a (17, 30 forms, build/agent_f42a/gen_117520.py, gen2_117520.py): reading: the game's y product stays in XMM0
// (r's register) until `movaps xmm5,xmm0` after the comiss, so x*x / y*y need XMM7; ours copies y to XMM5 at once
// and squares in XMM0. x / y as float locals with q.x / q.y stored after zz, before zz, or y only / x only
// (27-57), `r *= ca` with q.y = r before or after zz (34-41), y's statement first (27-37), `sb * r` / `ca * r`,
// zz as `-=` steps, named xx / yy squares (17, same code); w forms: q.w assigned first and re-read, ww before
// the q.w store, `ww = w * w` (17), one variable for w and ww (32). Leave out of near-miss pools.
// Unit quaternion from a 32-bit packed rotation (the packed word arrives in EDI, the return slot in
// EAX): the top 18 bits hold two angles (a square-root grid), the low 10 bits |w|, bits 10..13 the
// signs of x, y, z, w.
CQuat UnpackQuat(unsigned packed)
{
    unsigned n = packed >> 14;
    int k = (int)Sqrt((float)(int)n);
    float b;
    int k2 = k * 2;
    float ka = (float)k * 0.0019569471f;
    float a = ka * 1.5707964f;
    if (k2 > 0)
        b = (float)(int)(n - k * k) / (float)k2 * 1.5707964f;
    else
        b = 0.0f;
    float ca = Cos(a);
    float sb = Sin(b);
    CQuat q;
    float w = (float)(int)(packed & 0x3FF) * 0.0009775171f;
    q.w = w;
    float ww = q.GetW() * q.GetW();
    float r = Sqrt(1.0f - ww);
    if (r > 0.001f) {
        q.x = r * sb;
        q.y = r * ca;
        float zz = 1.0f - q.GetX() * q.GetX() - q.GetY() * q.GetY() - ww;
        q.z = zz > 0.0f ? Sqrt(zz) : 0.0f;
        if (packed & 0x400)  q.x = 0.0f - q.x;
        if (packed & 0x800)  q.y = 0.0f - q.y;
        if (packed & 0x1000) q.z = 0.0f - q.z;
        if (packed & 0x2000) q.w = 0.0f - q.w;
    } else {
        q.x = 0.0f;
        q.y = 0.0f;
        q.z = 0.0f;
    }
    return q;
}

// FUNCTION: 0x001176f0
void ResetPeerStates(CNetSession *session)
{
    for (int i = 0; i < session->m_numPlayers; i++) {
        SPlayerTail *p = (SPlayerTail *)session->m_players[i];
        if (p) {
            p->m_4DA0 = 5;
            p->m_4D99 = true;
        }
    }
}

// The racer a player car points at (+0x1580): the pad list and the "controls locked" flag.
struct CCtlRacerView
{
    char    pad0000[0x19BC];
    signed char m_slot;                 // +0x19BC racer slot (the AddAward argument, `movsx eax,[racer+0x19BC]`)
    char    pad19BD[0x2470 - 0x19BD];
    CPad  **m_pads;                     // +0x2470
    char    pad2474[0x27D0 - 0x2474];
    int     m_27D0;                     // +0x27D0 player index
    char    pad27D4[0x27D8 - 0x27D4];
    char    m_27D8;                     // +0x27D8
};

// The vehicle-manager object g_session points at (+0x1B8), reached through two of its virtual slots.
class CCtlSessionMgr
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14();
    virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23(); virtual void V24();
    virtual void V25(); virtual void V26(); virtual void V27(); virtual void V28(); virtual void V29();
    virtual void V30(); virtual void V31(); virtual void V32(); virtual void V33(); virtual void V34();
    virtual void V35(); virtual void V36();
    virtual int  V37();                 // +0x94
    virtual void V38(); virtual void V39(); virtual void V40(); virtual void V41(); virtual void V42();
    virtual void V43(); virtual void V44(); virtual void V45(); virtual void V46(); virtual void V47();
    virtual bool V48();                 // +0xC0
};
struct CCtlSessionView { char pad[0x1B8]; CCtlSessionMgr *m_mgr; };

// A player car as the control update reads it (placeholder view; the full class is vehicle/playercar.h's).
class CCtlCarView
{
public:
    virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void V5(); virtual void V6(); virtual void V7();
    virtual void V8(int arg);           // +0x20
    char            pad04[0xB0 - 0x04];
    struct { float x, y, z, w; } m_B0;  // +0xB0 (w = speed; plain floats: an aligned CVec4 here moves the whole view by 0x10)
    struct { float x, y, z, w; } m_C0;  // +0xC0 velocity direction (CDragView::m_C0)
    char            padD0[0x204 - 0xD0];
    CMatrix        *m_matrix;           // +0x204
    char            pad208[0x13FC - 0x208];
    CCarControls    m_controls;         // +0x13FC
    char            pad141C[0x1530 - 0x141C];
    float           m_boost;            // +0x1530
    char            pad1534[0x1540 - 0x1534];
    char            m_1540;             // +0x1540
    char            pad1541[0x1580 - 0x1541];
    CCtlRacerView *m_racer;          // +0x1580
    char            pad1584[0x3A74 - 0x1584];
    float           m_lastBoost;        // +0x3A74
    float           m_3A78;             // +0x3A78
    char            pad3A7C[0x4AC3 - 0x3A7C];
    char            m_4AC3;             // +0x4AC3
    char            pad4AC4;
    char            m_4AC5;             // +0x4AC5
    char            m_4AC6;             // +0x4AC6
    char            m_4AC7;             // +0x4AC7
};

// m43y (b6x's rule): members of the game's big objects. As a global of its own g_fe_5A3759 is a register candidate of 0x11D460 in the
// whole-program link and turns the two loads at 0x11DBB4 round.
#define g_fe_5A3759 IN_OBJECT(g_netSession, 0x30dd9, bool *)    // 0x005A3759 (app/racetask.h)
#define g_modeA IN_OBJECT(g_game, 0x2de5c, char (*)[])          // 0x004D4FFC (app/racetask.h)
#define g_modeB IN_OBJECT(g_game, 0x2ded0, char (*)[])          // 0x004D5070 (app/racetask.h)
#define g_hudShowIcon IN_OBJECT(g_game, 0x703c, bool *)         // 0x004AE1DC (hud/hudwidget.h)
#define g_racers IN_OBJECT(g_world, 0x12b7d0, char (*)[])       // 0x0073A1D0 (0x27E0 bytes each)

// esc65: this body is aligned (and esp); called directly from it, CMemStream::Write/Read 0x1C9500/0x1C9580
// lost their this=EBX in the final link (esc57). Wrappers that hold no aligned object.
static __forceinline int CtlStreamRead(CMemStream *s, void *data, int size) { return s->Read(data, size); }
static __forceinline int CtlStreamWrite(CMemStream *s, const void *data, int size) { return s->Write(data, size); }
// `s` by pointer: the temporary it points at lives until the end of the caller's statement.
static __forceinline void CopyXYZ(float *d, const CVec4 *s)
{
    d[0] = s->x;
    d[1] = s->y;
    d[2] = s->z;
}
// The bodies of CPad::Button17 0x21080 / Button18 0x210E0 (src/app/app_005.cpp), which LTCG expands in 0x118410
// but calls out of line in 0x117F90: the harness can't decide that per site, so 0x118410 uses these copies.
static __forceinline float PadButton17(CPad *pad) { float v = pad->Value(17); if (v > 1.0f) v = 1.0f; return v; }
static __forceinline float PadButton18(CPad *pad) { float v = pad->Value(18); if (v > 1.0f) v = 1.0f; return v; }

// m43x: d += v over x, y, z only (w keeps its value). Called once per arm of 0x118410's push: each arm has a sum of its
// own, and the two sums share one stack slot with fwd and pos as in the game.
static __forceinline void AddXYZ(CVec4 &d, const CVec4 &v)
{
    CVec4 t = Vec4Add(d, v);
    d.x = t.x;
    d.y = t.y;
    d.z = t.z;
}

// FUNCTION: 0x00118410 (m43x 238 -> 23 -> MATCH, also in a whole-program relink, with CVec4::Dot 0x13C60 in core/vec4.h as a caller-pop
// call (`float __cdecl Dot(..) const`): the game carries Cross's `add esp,4` over both Dot calls to 0x118BB6. What solved the rest is in
// docs/research/ltcg-matching.md "m43x". Older:
// h10v: one `q` and one `rot` at function scope, each used in two arms, give the game's frame. w16d, BEHAVIOUR FIX: the second steer-assist rotation
// (`m_3A78 += lim * -0.5f`, |d| <= 17) turns about the car matrix's row 2 (0x11900 with [car+0x204] + 0x20), not the world up vector. esc445,
// BEHAVIOUR FIX: the steer-assist angle is measured against the car's velocity direction (+0xC0), not the quaternion's fwd row)
// The per-frame control update of a player car: pad -> CCarControls (or the replayed/recorded packet), the boost
// and music hooks, then the steer-assist rotation of the velocity. car on the stack, ret 4.
void __stdcall UpdatePlayerControls(CCtlCarView *car)
{
    CVec4 up;
    CQuat q;                            // both at function scope: the game's frame gives each a slot of its own
    CMatrix rot;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    bool replay = g_game.IsShowingReplay();
    char hold = false;                // a char: `hold = car->m_4AC3` is a plain byte copy in the game (no setne)
    bool twoPlayerCrash = g_session && (void *)g_session == (void *)&g_game.crashSetup2P;
    bool showIcon;
    if (replay) {
        if (car->m_boost < 2.0f) {      // m43x: nested, so `showIcon = false` stands twice here (its byte goes first in the frame)
            if ((car->m_controls.buttons & 4) || g_hudShowIcon)
                showIcon = true;
            else
                showIcon = false;
        } else {
            showIcon = false;
        }
        if (car->m_lastBoost >= 0.0f) {
            if (g_worldTime - car->m_lastBoost < g_k3A69C0) {
                showIcon = true;
            } else {
                car->m_lastBoost = -1.0f;
                showIcon = false;
            }
        }
    } else {
        showIcon = false;
    }
    CCtlRacerView *racer = car->m_racer;
    CPad *pad = *racer->m_pads;
    if (racer->m_27D8)
        return;
    float accel = pad->Value(23);
    if (accel > 1.0f)
        accel = 1.0f;
    car->m_controls.pedal = accel;
    float brake = pad->Value(22);
    if (brake > 1.0f)
        brake = 1.0f;
    car->m_controls.shift = brake;
    car->m_controls.steer = pad->SteerX();
    car->m_controls.aux = pad->Axis0();
    car->m_controls.buttons = 0;
    if (!g_noFrontEndReturn) {
        int slot = car->m_racer->m_27D0;
#if defined(_M_IX86) && _MSC_VER < 1400
        const CMatrix *m = &((CQuatPos *)((char *)&g_playerFlows[slot] + 0x270))->ToMatrix();
#else
        const CMatrix &mRef = ((CQuatPos *)((char *)&g_playerFlows[slot] + 0x270))->ToMatrix();     // g6: keeps it alive
        const CMatrix *m = &mRef;
#endif
        CMatrix m2;
        m2.row[0].v = m->row[0].v;
        m2.row[1].v = m->row[1].v;
        m2.row[2].v = m->row[2].v;
        m2.row[3].v = m->row[3].v;
        GetQuatOf(q, m2);
        car->m_controls.value = PackQuat(&q);
    }
    // esc218: CPad::Button17/Button18 (0x21080/0x210E0) and the header Button16, expanded here by LTCG. Their
    // clamp is behind an inline return, so the > 1 path is not threaded to the `or` (an in-body `if (v > 1) v = 1;`
    // is: the game keeps `comiss; jbe; movaps xmm0,xmm5` and then compares).
    if (PadButton17(pad) > g_k3A69C4)
        car->m_controls.buttons |= 1;
    if (PadButton18(pad) > g_k3A69C4)
        car->m_controls.buttons |= 2;
    if (pad->Button16() != 0.0f)
        car->m_controls.buttons |= 4;
    CMemStream *s = (CMemStream *)&g_snapshot.f60;
    if ((unsigned)(s->m_size + (s->m_base - s->m_cur)) >= 8) {
        CControlPacket pkt;
        CtlStreamRead(s, &pkt, 8);
        if (!g_snapshot.f84) {
            s->m_cur -= 8;
            if (s->m_cur > s->m_high)
                s->m_high = s->m_cur;
            car->m_controls.PackFull(&pkt, 0);
            CtlStreamWrite(s, pkt.Data(), 8);
            g_snapshot.f80++;
        }
        memset(&car->m_controls, 0, sizeof(car->m_controls));     // esc218: all 0x20 bytes (8 stores in the game)
        car->m_controls.Unpack(&pkt);
        g_snapshot.f7c++;
    }
    bool music = false;
    if (!g_fe_5A3759) {
        music = true;
    } else if (((CCtlSessionView *)g_session)->m_mgr->V37() == 3) {
        music = true;
    }
    if (music && g_raceState.numLocal == 1) {
        // m43x: first `hold`, then one test of it (was gotos): VC knows `hold` and `replay` in each arm and jumps straight to
        // the right place, which puts the `4` arm behind the jump at 0x118984 as in the game.
        if (replay)
            hold = showIcon;
        else if (car->m_controls.buttons & 4)
            hold = true;
        else
            hold = false;
        if (hold) {
            if (replay) {
                if (car->m_lastBoost < 0.0f)
                    g_60EA24 = 3;
                else
                    g_60EA24 = 4;
            } else {
                g_60EA24 = 5;
            }
            g_audio3EBFD0 = g_k3A55F8;
            car->m_4AC7 = 1;
        } else if (car->m_4AC7) {
            g_60EA24 = 1;
            g_audio3EBFD0 = 1.0f;
            car->m_4AC7 = 0;
        }
    }
    if (car->m_4AC6 && replay && (car->m_controls.buttons & 1)) {
        car->V8(0);
        car->m_lastBoost = g_worldTime;
        g_breakerState.AddAward(car->m_racer->m_slot, 1);
        car->m_4AC6 = 0;
    }
    char boosting;
    if (!twoPlayerCrash && !(g_session && ((CCtlSessionView *)g_session)->m_mgr && ((CCtlSessionView *)g_session)->m_mgr->V48())) {
        if (!car->m_4AC3)
            return;
        boosting = hold;
    } else {
        boosting = car->m_4AC3;
    }
    if (boosting && (car->m_boost < 5.0f || showIcon) && 1.0f < car->m_B0.w &&
        0.5f < Abs(car->m_controls.steer) + Abs(car->m_controls.aux)) {
        q.v = UnpackQuat(car->m_controls.value).v;
        CMatrix m;                      // m43x: the whole matrix copied (the copy itself is optimised away): rows 0 and 2 are loaded
        m = q.ToMatrix();               // before either is stored (0x118A41)
        CVec4 fwd;
        CVec4 want;
        fwd.v = m.row[0].v;
        want.v = m.row[2].v;
        fwd.y = 0.0f;
        fwd.Normalise();
        want.y = 0.0f;
        want.Normalise();
        float st = 0.0f - car->m_controls.steer;
        float ax = car->m_controls.aux;
        want.v = _mm_add_ps(_mm_mul_ps(fwd.v, _mm_load1_ps(&st)), _mm_mul_ps(want.v, _mm_load1_ps(&ax)));
        want.Normalise();
        if (car->m_lastBoost > 0.0f && showIcon) {
            if (twoPlayerCrash)
                AddXYZ(*(CVec4 *)&car->m_B0, want * 0.25f);
            else
                AddXYZ(*(CVec4 *)&car->m_B0, want * 0.15f);
        }
        CVec4 side;
        side.v = Vec4Cross(up, want).v;
        const CVec4 *dir = (const CVec4 *)&car->m_C0;
        float s = dir->Dot(side);       // the direction in the wanted frame: sideways, ahead (0x118B92, 0x118B9D)
        float c = dir->Dot(want);
        float ang = ACosDeg(c);
        if (0.0f < s)
            ang = ang * -1.0f;
        if (Abs(ang) > 8.0f) {
            float div = car->m_boost + 1.0f;
            float cap = (twoPlayerCrash ? g_k3A55F8 : 0.4f) / div;
            ang = ClampF(ang, 0.0f - cap, cap);     // maxss/minss through stack slots (core/maths.h)
            rot = CMatrix::Rotation(up, ang);
            CVec4 vel;
            vel.v = ((const CVec4 *)&car->m_B0)->v;
            CopyXYZ(&car->m_B0.x, &TransformDirection(rot, vel));   // read through EAX, copied as dwords
            car->m_4AC5 = 1;
        }
        if (car->m_1540) {
            // b1x behaviour fix: the matrix turns by this frame's step (XMM0 still holds it at 0x118D76); the sum is only the
            // 17 degree limit's (0x118D30..0x118D5F) and the new m_3A78 (0x118DF5). Ours turned by the whole sum every frame.
            float step = ClampF(ang * -0.5f, -1.2f, 1.2f);
            float d = car->m_3A78 + step;
            if (Abs(d) <= 17.0f) {
                rot = CMatrix::Rotation(car->m_matrix->row[2], step);
                CVec4 pos;
                pos = car->m_matrix->row[3];
                *car->m_matrix *= rot;
                car->m_matrix->row[3] = pos;
                car->m_3A78 = d;
            }
        }
    }
}

// FUNCTION: 0x00118e10
void CVehicle::MarkRacerFlag()
{
    if (m_racer->m_1171)
        m_flags1353 |= 2;
}

// FUNCTION: 0x00118e30
void CVehicle::Func_118E30(int a, int b)
{
    *(CCarSimState *)m_3A80 = *(CCarSimState *)m_partState;     // 0x118E60: save the simulation state
    Func_11FC60(a, b);
}

// FUNCTION: 0x00118e60 ??4CCarSimState@@QAEAAU0@ABU0@@Z
// w1a: MATCH (esc654 40 -> 0): the two CCarSimSlot[2] loops copy the six fields as explicit `s[i].iNN = o.s[i].iNN`
// statements in the do-while; the slot's inlined operator= (a reference-taking member call) moved the induction
// pointers' anchors to field 1 / field 3 where the game's sit on field 0 / field 2.
// The member-wise copy of the 0x1040-byte simulation state (0x118E30 saves it, 0x119C00 restores it). Behaviour fix
// (esc654): the MVP draft was memcpy(dst, src, 0xF88) and left +0xF88..+0x1033 (the part target, mode and flag
// bytes) uncopied.
CCarSimState &CCarSimState::operator=(const CCarSimState &o)
{
    m000[0] = o.m000[0]; m000[1] = o.m000[1]; m000[2] = o.m000[2]; m000[3] = o.m000[3]; m000[4] = o.m000[4]; m000[5] = o.m000[5];
    m000[6] = o.m000[6]; m000[7] = o.m000[7]; m000[8] = o.m000[8]; m000[9] = o.m000[9]; m000[10] = o.m000[10]; m000[11] = o.m000[11];
    m300 = o.m300;
    v490 = o.v490;
    i4A0 = o.i4A0; i4A4 = o.i4A4; i4A8 = o.i4A8;
    c4AC[0] = o.c4AC[0]; c4AC[1] = o.c4AC[1]; c4AC[2] = o.c4AC[2]; c4AC[3] = o.c4AC[3]; c4AC[4] = o.c4AC[4]; c4AC[5] = o.c4AC[5];
    c4AC[6] = o.c4AC[6]; c4AC[7] = o.c4AC[7]; c4AC[8] = o.c4AC[8]; c4AC[9] = o.c4AC[9]; c4AC[10] = o.c4AC[10]; c4AC[11] = o.c4AC[11];
    i4B8[0] = o.i4B8[0]; i4B8[1] = o.i4B8[1]; i4B8[2] = o.i4B8[2]; i4B8[3] = o.i4B8[3]; i4B8[4] = o.i4B8[4]; i4B8[5] = o.i4B8[5];
    i4B8[6] = o.i4B8[6]; i4B8[7] = o.i4B8[7]; i4B8[8] = o.i4B8[8]; i4B8[9] = o.i4B8[9]; i4B8[10] = o.i4B8[10]; i4B8[11] = o.i4B8[11];
    i4B8[12] = o.i4B8[12]; i4B8[13] = o.i4B8[13]; i4B8[14] = o.i4B8[14]; i4B8[15] = o.i4B8[15]; i4B8[16] = o.i4B8[16]; i4B8[17] = o.i4B8[17];
    m500[0] = o.m500[0]; m500[1] = o.m500[1]; m500[2] = o.m500[2]; m500[3] = o.m500[3]; m500[4] = o.m500[4]; m500[5] = o.m500[5];
    m500[6] = o.m500[6]; m500[7] = o.m500[7]; m500[8] = o.m500[8]; m500[9] = o.m500[9]; m500[10] = o.m500[10]; m500[11] = o.m500[11];
    m500[12] = o.m500[12]; m500[13] = o.m500[13]; m500[14] = o.m500[14]; m500[15] = o.m500[15];
    for (int i = 0; i < 12; i++) m900[i] = o.m900[i];
    for (int i = 0; i < 12; i++) mC00[i] = o.mC00[i];
    // two-element arrays: a `for (i < 2)` is unrolled; the game keeps a counted loop (counter spilled to the
    // aligned frame's slot), which a do-while gives
    {
        int i = 0;
        do {
            sF00[i].i00 = o.sF00[i].i00; sF00[i].i04 = o.sF00[i].i04; sF00[i].i08 = o.sF00[i].i08;
            sF00[i].i0C = o.sF00[i].i0C; sF00[i].i10 = o.sF00[i].i10; sF00[i].i14 = o.sF00[i].i14;
        } while (++i < 2);
    }
    {
        int i = 0;
        do {
            sF30[i].i00 = o.sF30[i].i00; sF30[i].i04 = o.sF30[i].i04; sF30[i].i08 = o.sF30[i].i08;
            sF30[i].i0C = o.sF30[i].i0C; sF30[i].i10 = o.sF30[i].i10; sF30[i].i14 = o.sF30[i].i14;
        } while (++i < 2);
    }
    iF60[0] = o.iF60[0]; iF60[1] = o.iF60[1]; iF60[2] = o.iF60[2]; iF60[3] = o.iF60[3]; iF60[4] = o.iF60[4]; iF60[5] = o.iF60[5];
    iF60[6] = o.iF60[6]; iF60[7] = o.iF60[7]; iF60[8] = o.iF60[8]; iF60[9] = o.iF60[9]; iF60[10] = o.iF60[10]; iF60[11] = o.iF60[11];
    iF60[12] = o.iF60[12]; iF60[13] = o.iF60[13]; iF60[14] = o.iF60[14]; iF60[15] = o.iF60[15]; iF60[16] = o.iF60[16]; iF60[17] = o.iF60[17];
    iF60[18] = o.iF60[18]; iF60[19] = o.iF60[19]; iF60[20] = o.iF60[20]; iF60[21] = o.iF60[21]; iF60[22] = o.iF60[22]; iF60[23] = o.iF60[23];
    iF60[24] = o.iF60[24]; iF60[25] = o.iF60[25]; iF60[26] = o.iF60[26]; iF60[27] = o.iF60[27]; iF60[28] = o.iF60[28]; iF60[29] = o.iF60[29];
    iF60[30] = o.iF60[30]; iF60[31] = o.iF60[31]; iF60[32] = o.iF60[32]; iF60[33] = o.iF60[33]; iF60[34] = o.iF60[34]; iF60[35] = o.iF60[35];
    vFF0 = o.vFF0;
    v1000 = o.v1000;
    i1010 = o.i1010;
    c1014[0] = o.c1014[0]; c1014[1] = o.c1014[1]; c1014[2] = o.c1014[2]; c1014[3] = o.c1014[3];
    c1014[4] = o.c1014[4]; c1014[5] = o.c1014[5]; c1014[6] = o.c1014[6]; c1014[7] = o.c1014[7];
    c1014[8] = o.c1014[8]; c1014[9] = o.c1014[9]; c1014[10] = o.c1014[10]; c1014[11] = o.c1014[11];
    c1014[12] = o.c1014[12]; c1014[13] = o.c1014[13]; c1014[14] = o.c1014[14]; c1014[15] = o.c1014[15];
    i1024 = o.i1024; i1028 = o.i1028; i102C = o.i102C;
    c1030[0] = o.c1030[0]; c1030[1] = o.c1030[1]; c1030[2] = o.c1030[2]; c1030[3] = o.c1030[3];
    return *this;
}

// What 0x11A330 reads of the car: speed, the velocity direction (+0xC0), the spin (+0xD0) and the
// impulse accumulators.
struct CDragView
{
    char    pad000[0xBC];
    float   m_BC;                       // +0xBC speed
    CVec4   m_C0;                       // +0xC0 velocity direction
    CVec4   m_D0;                       // +0xD0 spin
    char    padE0[0xF0 - 0xE0];
    CVec4   m_impulse;                  // +0xF0
    CVec4   m_angImpulse;               // +0x100
    char    pad110[0x204 - 0x110];
    CMatrix *m_matrix;                  // +0x204
    char    pad208[0x216 - 0x208];
    char    m_216;                      // +0x216 section, -1 = none
};

// FUNCTION: 0x00119a10 ??4CCarStateBlock@@QAEAAU0@ABU0@@Z
CCarStateBlock &CCarStateBlock::operator=(const CCarStateBlock &o)
{
    i00 = o.i00;
    i04 = o.i04;
    i08 = o.i08;
    i0C = o.i0C;
    i10 = o.i10;
    i14 = o.i14;
    i18 = o.i18;
    i1C = o.i1C;
    i20 = o.i20;
    i24 = o.i24;
    i28 = o.i28;
    i2C = o.i2C;
    i30 = o.i30;
    i34 = o.i34;
    i38 = o.i38;
    i3C = o.i3C;
    i40 = o.i40;
    c44 = o.c44;
    c45 = o.c45;
    c46 = o.c46;
    c47 = o.c47;
    v50 = o.v50;
    v60 = o.v60;
    i70 = o.i70;
    v80 = o.v80;
    v90 = o.v90;
    cA0 = o.cA0;
    vB0 = o.vB0;
    vC0 = o.vC0;
    cD0 = o.cD0;
    vE0 = o.vE0;
    vF0 = o.vF0;
    c100 = o.c100;
    v110 = o.v110;
    v120 = o.v120;
    c130 = o.c130;
    v140 = o.v140;
    v150 = o.v150;
    i160 = o.i160;
    i164 = o.i164;
    i168 = o.i168;
    i16C = o.i16C;
    i170 = o.i170;
    i174 = o.i174;
    i178 = o.i178;
    i17C = o.i17C;
    i180 = o.i180;
    c184 = o.c184;
    c185 = o.c185;
    i188 = o.i188;
    i18C = o.i18C;
    return *this;
}

// FUNCTION: 0x0011a330
void CVehicle::Func_11A330(int a)
{
    CDragView *c = (CDragView *)this;
    if (c->m_216 == -1)
        return;
    CMatrix *m = c->m_matrix;
    CMatrix saved;
    saved = *m;
    float drag = c->m_BC * c->m_BC * -1.0f;
    c->m_impulse += c->m_C0 * drag;
    float spin = c->m_D0.Length() * -2.0f;
    c->m_angImpulse += c->m_D0 * spin;
    ((CVehicleBaseView *)this)->CVehicleBaseView::Func_109560(*(float *)&a);     // the base's slot 0 (esc681)
    m->row[0].w = saved.row[0].w;
    m->row[1].w = saved.row[1].w;
    m->row[2].w = saved.row[2].w;
    m->row[3].w = saved.row[3].w;
}

// FUNCTION: 0x0011a470
void CVehicle::ClearTarget()
{
    m_220 = 0;
    m_224 = -1.0f;
}

// FUNCTION: 0x0011a7b0
// w49e: `extern inline` (esc514's COMDAT form): Func_11ECF0 re-creates its zero XMM after the call (`xorps xmm4,xmm4`).
extern inline void CListCursor::Next()
{
    if (m_index >= 0 && m_index < m_count) {
        m_index++;
        m_5C = 1;
        m_58 = g_k39B2B0;
    }
}

// FUNCTION: 0x0011a7e0
extern inline void CListCursor::Prev()
{
    if (m_index >= 2) {
        m_index--;
        m_5C = 1;
        m_58 = g_k39B2B0;
    }
}

// FUNCTION: 0x0011a8b0
void CTuningBank::Release(CVehicleTuning *tuning)
{
    for (int i = 0; i < 6; i++) {
        if (m_slots[i] == tuning) {
            m_slots[i]->Unregister();
            m_slots[i] = 0;
            return;
        }
    }
}

// Player car reset onto the road: clears the force/steering state, looks for the ground under the car
// and, when found, stands the car on it (a = also set the velocity from the previous car b).
// 0x000FF270 CMatrix::Orthonormalise (core/matrix.h; src/net/C_vt_003AC6E8.cpp; this=ESI)
extern float g_5A8070;                  // 0x005A8070 lower bound of the follow speed

struct SGroundHit                       // QueryB result, 0x70 bytes (the rest is unnamed)
{
    CVec4 pos;
    CVec4 normal;
    char  rest[0x50];
};

struct CCarResetView
{
    char    pad000[0xC0];
    CVec4   m_c0;                       // +0xC0 copy of the matrix row 2
    CVec4   m_d0, m_e0, m_f0, m_100, m_110, m_120, m_130;
    char    pad140[0x204 - 0x140];
    CMatrix *m_matrix;                  // +0x204
    char    pad208[0x215 - 0x208];
    unsigned char m_215;                // +0x215
    char    m_216;                      // +0x216
    char    m_217;                      // +0x217
    char    pad218[0x1390 - 0x218];
    float   m_1390;                     // +0x1390 the drift blend's start value
    char    pad1394[0x141C - 0x1394];
    float   m_141C, m_1420, m_1424, m_1428, m_142C;
    float   m_1430;                     // +0x1430 = m_1390
    float   m_1434, m_1438, m_143C;
    float   m_1440;                     // +0x1440 = m_1390
    char    m_1444, m_1445, m_1446;
    char    pad1447[0x1524 - 0x1447];
    int     m_1524;                     // +0x1524
};

// h1c 89 -> 28: no matrix pointer locals after the section query (c->m_matrix re-read per use), the ride position as
// one intrinsic expression over `h`. Left: `mov ecx,eax` (the second copy of m_1390) and the second xorps before the
// 0x1440 store, and hit.normal's load above the matrix copy's first store. Tried on those: sub-object Reset(gear)
// helpers 35, a second local 28, a reference setter 35, direct member stores 38, `*p40 = *p30` worse, the normal in a
// __m128 or CVec4 local 28, Vec4Add over a temporary 53, row-by-row matrix copy 78.
// h5v 28 -> 20: the harness links the real QueryB 0x19D360 (playercarrumble.worldstream.cpp), the whole-program score. Left:
// the second copy of m_1390 in ECX and the xorps before the 0x1440 store: AssignRef on either store 20, m_1440 read
// back from m_1430 or m_1390 (also through an untyped access) 23-30.
// h12v 20 -> MATCH: the first six vector zeros are plain `.v =` stores (12), and +0x1390 / +0x1430 / +0x1440 are floats,
// each copied straight from +0x1390 (a float copied from memory to memory goes through an integer register; the second
// read of the same field becomes `mov ecx,eax`). A float local, or +0x1440 read from +0x1430: 24. The notes above and
// below are from before the match.
// FUNCTION: 0x0011f890 ?Func_11F890@CVehicle@@QAE_N_NH@Z (history: esc622 133 -> 123: m_1430/m_1440 through
// `int *` slots; left: the game copies t to ECX for m_1440 and loads m_matrix into EDX (ours m into ECX), the second
// xorps before m_1440; no effect: a float* over m_141C..m_142C, `*p40 = *p30` (127), `= c->m_1430` (134), a t2
// copy (123). History: esc445 417 -> 133: the QueryB failure path is the fall-through with its own `return false` (`if (!QueryB) {..; return false;} else {..}`: 197); CONV_EXPOSE(zero) keeps the zero local's store after m_120 (190); the vector stores are `_mm_store_ps` (an intrinsic store is a scheduling barrier for VC7.1: the game loads m_217/m_matrix and g_frameTime only after them, and `m_c0` reads the first m_matrix load: 145 -> 133 with the m_f0..m_130 and seg stores); `int t = m_1390` read first; left: the 0x1430/0x1440 int stores still go before the float zeros (with `_mm_store_ss` for the nine float zeros they keep the game's order: 130, not kept: one xorps short and the m_1440 copy comes from EAX where the game copies it to ECX), g_frameTime still loads before the m_f0.. stores; earlier tries: chained vs separate stores, CVec4 operator= vs .v, early m local, one view struct for m_216/m_217, `m_1440 = m_1430` (145), seg via operator= (137))
bool CVehicle::Func_11F890(bool a, int b)
{
    CCarResetView *c = (CCarResetView *)this;
    CMatrix *m = c->m_matrix;
    c->m_141C = 0.0f;
    c->m_1420 = 0.0f;
    c->m_1424 = 0.0f;
    c->m_1428 = 0.0f;
    c->m_142C = 0.0f;
    c->m_1430 = c->m_1390;
    c->m_1434 = 0.0f;
    c->m_1438 = 0.0f;
    c->m_143C = 0.0f;
    c->m_1440 = c->m_1390;
    c->m_1444 = 0;
    c->m_1445 = 0;
    c->m_1446 = 0;
    c->m_1524 = 0;
    c->m_d0.v = _mm_setzero_ps();
    c->m_e0.v = _mm_setzero_ps();
    c->m_f0.v = _mm_setzero_ps();
    c->m_100.v = _mm_setzero_ps();
    c->m_110.v = _mm_setzero_ps();
    c->m_120.v = _mm_setzero_ps();
    CVec4 zero;
    zero.v = _mm_setzero_ps();
    CONV_EXPOSE(zero);
    _mm_store_ps(&c->m_c0.x, m->row[2].v);
    c->m_216 = WorldSectionAt(&g_worldStreams[c->m_217], &c->m_matrix->row[3]);
    if (c->m_216 != -1 || (c->m_215 != 2 && c->m_215 != 3)) {
        CVec4 seg[2];
        seg[0] = c->m_matrix->row[3];
        seg[0].y = c->m_matrix->row[3].y + 4.0f;
        seg[1] = c->m_matrix->row[3];
        seg[1].y = c->m_matrix->row[3].y - 5.0f;
        SGroundHit hit;                 // hit position, surface normal
        if (!g_worldStreams[c->m_217].QueryB(c->m_216, seg, &hit)) {
            CVec4 t0;
            t0.v = zero.v;
            SetVelocityRatios(t0);
            Func_11BC60(0);
            Func_1239C0();
            for (int i = 0; i < m_numWheels; i++)
                *((int *)&m_wheels[i] + 4) = *((int *)&m_wheels[i] + 5);
            _mm_store_ps(&c->m_f0.x, zero.v);
            _mm_store_ps(&c->m_100.x, zero.v);
            _mm_store_ps(&c->m_110.x, zero.v);
            _mm_store_ps(&c->m_120.x, zero.v);
            _mm_store_ps(&c->m_130.x, zero.v);
            Func_123FD0(g_frameTime);
            return false;
        } else {
            float h = m_wheels[0].m_00;
            *c->m_matrix = LookAt(hit.normal, c->m_matrix->row[2]);
            c->m_matrix->row[3].v = _mm_add_ps(hit.pos.v, _mm_mul_ps(hit.normal.v, _mm_load1_ps(&h)));
            c->m_matrix->Orthonormalise();
            SetCarMatrix((CVtCar *)this, c->m_matrix);
            c->m_c0 = c->m_matrix->row[2];
            if (a) {
                float t = g_5A8070;
                if (b)
                    t = MaxF(((CVehicle *)b)->m_speed - 9.0f, t);
                Func_1204C0(t);
            } else {
                CVec4 t0;
                t0.v = zero.v;
                SetVelocityRatios(t0);
            }
            Func_11BC60(0);
            Func_1239C0();
            // suspension height: last (+0x880) = now (+0x884), i.e. wheel +0x10/+0x14 from m_wheels (+0x870).
            // (mvploop22: this copied +0x874 over +0x870, the wheel radius, which made the spin rate v/0 = inf.)
            for (int i = 0; i < m_numWheels; i++)
                *((int *)&m_wheels[i] + 4) = *((int *)&m_wheels[i] + 5);
            _mm_store_ps(&c->m_f0.x, zero.v);
            _mm_store_ps(&c->m_100.x, zero.v);
            _mm_store_ps(&c->m_110.x, zero.v);
            _mm_store_ps(&c->m_120.x, zero.v);
            _mm_store_ps(&c->m_130.x, zero.v);
            Func_123FD0(g_frameTime);
            return true;
        }
    }
    return false;
}

// FUNCTION: 0x0011fc10
void CVehicle::Refresh()
{
    m_216 = WorldSectionAt(&g_worldStreams[m_217], &m_matrix->row[3]);
    Func_11BC60(0);
    Func_1239C0();
    Func_123FD0(g_frameTime);
}

// FUNCTION: 0x00120470
void CVehicle::SetVelocityRatios(const CVec4 &v)
{
    SetVelocity(v);
    float speed = m_speed;
    for (int i = 0; i < m_numWheels; i++)
        m_wheels[i].m_0C = speed / m_wheels[i].m_00;
}

// The mesh surface record seen by the callback: type byte + flag byte (0x1000 = word bit 12).
struct CSurfaceFlags { char pad00[4]; unsigned short word; };
struct CContactItem { char pad00[0x10]; CVec4 normal; char pad20[0x60 - 0x20]; CSurfaceFlags *surface; };
struct CContactCar { char pad00[0xB0]; CVec4 m_b0; };

// FUNCTION: 0x0011abb0
// The game's callers pass the far corner second (set up first, in EAX), the near one first (ECX).
bool PointsClose(const CVec4 *b, const CVec4 *a)
{
    CVec4 d = Vec4Sub(*b, *a);
    if (Abs(d.y) < 0.5f && d.x * d.x + d.z * d.z < g_k3A69B4)
        return true;
    return false;
}

// Header/stand-in: 0x13C60 CVec4::Dot is called out of line here.
#pragma inline_depth(0)
// FUNCTION: 0x0011bbe0
bool PlayerContactCallback(CMeshItem *item, CVtCar *car)
{
    CContactItem *it = (CContactItem *)item;
    unsigned short word = it->surface->word;
    int type = word & 0xFF;
    if (type != 0x23 && type != 0x22 && !(word & 0x1000)) {
        if (type >= 0x15 && type <= 0x20) {
            CVec4 n;
            n.v = ((CContactCar *)car)->m_b0.v;
            if (n.Dot(it->normal) > 0.5f)
                return true;
        }
        if (g_k39B264 > it->normal.y)
            return true;
        return AddContactTri(item, car);
    }
    return true;
}
#pragma inline_depth()

// The parts of the player car that 0x11BC60 touches beyond vehiclesim.h's CVehicle view (placeholder names).
struct SPlayerCarView
{
    char          pad000[0xBC];
    float         m_speed;                  // +0xBC
    char          pad0C0[0x1D0 - 0xC0];
    CVec4         m_vel;                    // +0x1D0
    char          pad1E0[0x200 - 0x1E0];
    CContactList *m_contacts;               // +0x200
    CMatrix      *m_matrix;                 // +0x204
    char          pad208[0x216 - 0x208];
    char          m_section;                // +0x216
    char          m_stream;                 // +0x217
    char          pad218[0x11D0 - 0x218];
    CMatrix       m_hull[6];                // +0x11D0 the six hull corner poses
    char          pad1350;
    char          m_1351;                   // +0x1351 set while the hull poses are to be added
    char          pad1352[0x13F4 - 0x1352];
    struct CRacer *m_racer;                 // +0x13F4
};
typedef char CheckOffset_SPlayerCarView_racer[offsetof(struct SPlayerCarView, m_racer) == 0x13F4 ? 1 : -1];

void __stdcall WalkMesh(int mesh, void *pos, void *fn, void *ctx);      // 0x001AFF70 (ret 0x10)
extern char g_contactLock;              // 0x00478A30

// FUNCTION: 0x0011bc60 ?Func_11BC60@CVehicle@@ (h8v 17 -> MATCH: the id byte through CSurfaceId::SetType in each arm (3), then the stream
// taken once for the section query and again into `ws` after it. Older notes, NONMATCHING then: esc678 26 -> 17 with the real WalkMesh in the harness (playercarrumble.math001.cpp; = the whole-program score): `add eax,0x30` now sits before the q.z load as in the game; left: `lea edi,[edi+g_worldStreams]` vs our `add`, and the id address computed once before the branch; tried esc678 against the real callee: `char *id` local in three spellings (35 each), ws through an int local / byte arithmetic / `ws += stream` (17 each). esc540 46 -> 26:|vel| read into a local BEFORE the count store (the game loads [esi+0x1d0] above `mov [contacts],0`; a load cannot move above a store through another pointer); left: `add eax,0x30` before q.z (pos materialised between q.y and q.z), `lea edi,[edi+streams]` vs our `add`, and the id address computed once; tried esc540: `char *id` local (44), ternary (112), q.x/q.y off m_matrix (33), ws after q.w (26). esc398 134 -> 46: the id byte is an if/else with the store in each arm (the ternary became setge/dec/and/add and its extra register forced the EBX zero hoist and the 0x28 frame), q copied through a `CVec4 *pos = &row[3]` local; left: the game computes the id address once before the branch (`lea eax,[eax+edx*2]`; a short*/char* pointer local was worse, 64-74), materialises pos (`add eax,0x30`) for q.z only, and stores count = 0 after the vel square; tried esc398: for loop (387). Earlier: unrolled for, do-while loop)
// Collects the contact triangles around the player car: queries the world mesh of the streamed
// block under it (radius = speed this frame plus `a` frames' worth), then adds the six hull poses.
void CVehicle::Func_11BC60(int a)
{
    SPlayerCarView *v = (SPlayerCarView *)this;
    float step;
    if (v->m_racer->progress.kind == 0)
        step = v->m_speed * g_frameTime;
    else if (a > 0)
        step = (float)a * v->m_speed * g_frameTime;
    else
        step = 0.0f;
    CVec4 q;
    CVec4 *pos = &v->m_matrix->row[3];
    q.x = pos->x;
    q.y = pos->y;
    q.z = pos->z;
    float speed = v->m_vel.Length();    // esc540: read before the count store, as in the game (46 -> 26)
    v->m_contacts->count = 0;
    q.w = speed + step;
    g_contactLock = 0;
    v->m_section = WorldSectionAt(&g_worldStreams[v->m_stream], &v->m_matrix->row[3]);
    CWorldStream *ws = &g_worldStreams[v->m_stream];
    SStreamBlock *blk = ws->ReadyB(v->m_section);
    if (blk)
        WalkMesh(blk->m_A0, &q, (void *)PlayerContactCallback, this);
    if (v->m_1351) {
        if (v->m_contacts->count < 0x5A) {
            int i = 0;
            do {
                v->m_contacts->tris[v->m_contacts->count] = v->m_hull[i];
                v->m_contacts->ids[v->m_contacts->count] = 0;
                if (i < 2)
                    ((CSurfaceId &)v->m_contacts->ids[v->m_contacts->count]).SetType(0x26);
                else
                    ((CSurfaceId &)v->m_contacts->ids[v->m_contacts->count]).SetType(0x1A);
                v->m_contacts->count++;
                i++;
            } while (i < 6);
        } else {
            v->m_1351 = 0;
        }
    }
}

// FUNCTION: 0x00117730
void CVehicle::ResetNetState()
{
    Func_122500(this);
    int lead = g_netStampLead8;
    ((char *)this)[0x1169] = 4;
    ((char *)this)[0x116A] = 4;
    m_tuning = 0;
    ((char *)this)[0x215] = 2;
    if (lead == -1)
        g_netStampLead8 = 0;
    if (!g_netClockFlag)
        g_netClockFlag = true;
    ((char *)this)[0x215] = 1;
    *(int *)((char *)this + 0x3A50) = 0;
    *(int *)((char *)this + 0x3A54) = 0;
    *(int *)((char *)this + 0x3A58) = 0;
    ((char *)this)[0x3A69] = 0;
    ((char *)this)[0x4AC3] = 1;
    ((char *)this)[0x4AC2] = 0;
    ((char *)this)[0x4AC4] = 0;
}

// FUNCTION: 0x0011f800
// match_m25: no `CVec4 &vel` reference (a bound reference takes a register; same rule as 0x106630).
// match_m27: the scaled row is a named vector scaled in place (`s *= k`): the two splat temporaries then get
// their own slots (+0xC for d, +8 for k) and both splats load before the multiplies; `row * d * k` as one
// expression reuses one slot.
void CVehicle::ClipVelocity()
{
    float d = m_matrix->row[2].Dot(*(CVec4 *)((char *)this + 0xE0));
    CVec4 s = m_matrix->row[2] * d;
    s *= *(float *)((char *)this + 0x13D8);
    *(CVec4 *)((char *)this + 0xE0) -= s;
}

// Raw field access for the parts of the player car that vehiclesim.h doesn't name yet.
template <class T> static inline T &CarAt(void *base, int offset) { return *(T *)((char *)base + offset); }
struct CDefTable { char pad00[0xC]; signed char m_count; };     // the table at CarDef+0x40: count at +0xC

// FUNCTION: 0x00119c00
// esc654: MATCH kept with the plain flag test once 0x118E60 became the real CCarSimState::operator= (see below).
// esc562: 1 -> MATCH with an always-true `&& this` after the flag test (esc560's always-true-test lever on `this`:
// esc46_sib found a test on a direct field of `this` gives the game's SIB order). Also tried in esc562, all 1: `!= 0`,
// bool local + early return, `&sub`/`&ps`/`&state`/`&i` guards, a typed CCarObject view of the loop (0x115FC0's form),
// i at function scope, an m_1580 local; `&ps &&` in the loop condition 58, `if (sub)` 31.
// History (one instruction: the loop's `lea eax,[ecx+edx+0x4b2]` is [edx+ecx+0x4b2] here (base/index swapped); tried: ptr+int, int+ptr, array index, (char*)(i+K)+ptr, store/local order for g_60EA24 (fixed by escaping it in the driver); hk1_02: count local + do/++i (34), for with count local (1), unsigned i (4), ps local in body (50), for with (int) cast bound (1); hk1_02 session 2: signed-char bound in cond (1), while with re-read bound (1), ptr+0x4B2+i / 0x4B2+i+ptr / ptr+(i+0x4B2) with no ps local (1), ps as char* from the start (50), unsigned char ps (50), count local with guard (43: the game rotates the loop with a jmp into the bottom test)
// esc46_sib: the order is set by the branch around the loop, not by the loop: the same loop gives the game's [i+ptr] with no
// enclosing if, or an if on a direct field of `this` or on `ps[0]`, and ours under any if on this->x1580->flag (13 written forms:
// helper/inline accessor/bool local/early return/else arm), a global, or another loaded pointer. Also ruled out: index
// helpers with the index parameter first, a loop helper taking (i, car), a `car` copy declared after i, dead loads, for/do,
// unsigned i, struct member arrays. Loading ps before the branch gives the game's SIB but hoists the load (27 lines). See
// ltcg-matching.md esc46_sib. sv39_01 also tried, all score >= 1: i at function scope + for, m_racer member condition (2),
// early return (5), `0 < count`/`count > i` (3), ps+0x4B2+i, (int)(i+0x4B2+ps), reused ps local (10), per-pass dmg local (18),
// forced-inline loop helper (breaks other functions); sv63_02 also tried, all >= 1: no sub/ps locals (3), for with
// indexed compare+store, racer pointer local, `p = ps + 0x4B2; p += i`, (char *)(i + int + 0x4B2), while loop, `!= 0`
// condition + `++i <` test, `p = ps + 0x4B2; p[i]` (14); esc316: the driver must escape g_60EA24 (= g_raceClock.m_newRate, a field of an
// address-taken object; un-escaped by esc305 it scored 9); raw `*(char **)` / int leaves for the pointer in the loop or
// in ps, i first or last: all 1. Same SIB class as 0x115FC0, 0x12BEB0 (and the lea in 0xE6F60); esc559: the Func_118E60
// stand-in as a call-free SSE copy + CCarStateBlock::operator= like the game's 0x118E60 (no opaque g_clob): still 1,
// reverted; permuter --gen mix 600 s: 1; best score 1)
void CVehicle::Func_119C00()
{
    // esc654: with the real CCarSimState::operator= (0x118E60) as the callee the plain test gives the game's
    // `[ecx+edx+0x4b2]`; esc562's always-true `&& this` only compensated for the old clobber-all stand-in (with the
    // real callee it swaps base and index back)
    if (CarAt<char>(CarAt<void *>(this, 0x1580), 0x19BE)) {
        Func_11FE90();
        g_60EA24 = 1;
        void *ps = CarAt<void *>(this, 0xCC4);
        char *sub = &CarAt<char>(this, 0x3A80);
        g_audio3EBFD0 = 1.0f;
        *(CCarSimState *)ps = *(CCarSimState *)sub;     // 0x118E60
        for (int i = 0; i < CarAt<CDefTable *>(CarAt<char *>(this, 0xCC0), 0x40)->m_count; i++) {
            char *state = (char *)CarAt<void *>(this, 0xCC4) + 0x4B2 + i;
            if (*state == 3)
                *state = 4;
        }
        CarAt<char>(this, 0x4AC5) = 0;
    }
}

// FUNCTION: 0x0011c720
void CVehicle::Func_11C720()
{
    CarAt<float>(CarAt<void *>(this, 0xCC0), 0x54) = m_speed;
    CarAt<int>(CarAt<void *>(this, 0xCC4), 0x1028) = CarAt<int>(this, 0x14C8);
    CarAt<int>(CarAt<void *>(this, 0xCC4), 0x102C) = (int)(CarAt<float>(this, 0x149C) * 9.549296f);
    CarAt<char>(CarAt<void *>(this, 0xCC4), 0x1030) = CarAt<char>(this, 0x1168);
    bool drive = CarAt<int>(this, 0x1524) == 2 || CarAt<int>(this, 0x1524) == 1;
    CarAt<char>(CarAt<void *>(this, 0xCC4), 0x1032) = drive;
    CarAt<char>(CarAt<void *>(this, 0xCC4), 0x1031) = CarAt<char>(this, 0x1444);
    CarAt<char>(CarAt<void *>(this, 0xCC4), 0x1033) = CarAt<char>(this, 0x1446);
}

// The cross products are open-coded: inline_depth(0) keeps the out-of-line CVec4::Normalise (0x11640)
// call but would also stop the header inlines.
#define CROSS(r, a, b)     { __m128 a1 = _mm_shuffle_ps((a), (a), 0xC9);       __m128 b1 = _mm_shuffle_ps((b), (b), 0xD2);       __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);       __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);       (r) = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2)); }

#pragma inline_depth(0)
// FUNCTION: 0x0011a720
CMatrix LookAt(const CVec4 &fwd, const CVec4 &up)
{
    CMatrix m;
    m.row[1].v = fwd.v;
    m.row[2].v = up.v;
    CROSS(m.row[0].v, m.row[1].v, m.row[2].v);
    m.row[0].Normalise();
    CROSS(m.row[2].v, m.row[0].v, m.row[1].v);
    return m;
}
#pragma inline_depth()

// Racer record fields read by AcquireTuning: the id at +0x1970.
struct SRacerId { char pad000[0x1970]; CgsID m_id; };

// FUNCTION: 0x0011a810
// m12v (18 -> 0; m11v had the first two steps). The two reads through volatile give the game's own load of car on each path. The two
// ifs / ternaries with equal arms only add uses: `owner` one behind CopyTuning (callee-saved register), `t` one in front of the racer's load (EAX).
// Older attempts, all before that: f7b: 18, no change:car as a one-pointer struct by value (RULES esc688; VC
// scalarises it, same code), do/while, a racer local (18), `break` with the new-slot arm after the loop (66), the
// id compared as two halves (86); the game's car is two separate loads (EDI in the compare block, which dominates
// the found arm, EBX in the new-slot arm): loads CSE'd along dominator paths, not one enregistered parameter, the
// same thing as 0x242E0's late racer load. esc582: 18; car copies in the loop / in the new-slot arm, CONV_STACK_ASM(car),
// CONV_EXPOSE(car) (36) and permuter 600 s (15 only with a copy left uninitialised on the loop path: invalid) did not
// make car a per-block memory load; esc292: all 18, no change: id compare through an inline helper taking car by value or by `CVehicle *const &`, a `const CgsID &id` local in the loop, slots re-read with no t local, CONV_STACK(car) (optimised away in src); the game's car looks like a non-candidate param (loaded per block, CSE'd in-block) where ours is enregistered at entry; esc262: 20 -> 18 with CopyTuning declared (record, car) (R9: the game sets EAX=car before ECX=record); left: car loaded once into EBX at entry (game: re-read from its slot per path, EDI in the loop, EBX in the new-slot arm; id low word in EBX), tried copy local in the loop 18, slot pointer local 32; esc259: 33 -> 20 with ddc's body (i declared before the loop, &bank[i] repeated at each use, the id compare through a cast instead of an id local); left: car still loaded once at entry into EBX (the game reloads it from the stack per path, EDI in the loop, EBX in the new-slot arm) and CopyTuning's EAX/ECX setup order in the first arm; earlier: regalloc: game i=ESI, car reloaded into EDI/EBX per path, bank=EBP; RegisterTuning 0x132D10 stand-in takes car in EBX but re-homed from the stack; tried: volatile car (55), plain car + recipe-5 EBX stand-in (42), call from an unaligned driver entry HarnessEntryAcq (R11, 33); suspect: remaining regalloc of i/bank/car homes, check RegisterTuning --dump for direct EBX; best score 33)
// f8b lab (build/agent_f8b/toy/acq.cpp, acq2.cpp: the function alone, 18 like the TU; 45 builds): car stays one EBX
// web loaded at entry for every parameter TYPE (non-POD handle class, one-member union / array / bit-field struct,
// bank+car as one 8- or 12-byte struct by value, a union with __int64, a struct with a copy constructor, read
// through `&a`), every helper form (__forceinline / inline new-slot arm, found arm, id test; a __forceinline member
// of the bank, with car by value or by reference), dllexport / noinline instead of the pin, and with car's uses
// removed down to the id test + RegisterTuning. Only volatile gives memory loads (one per use, not the game's).
// The game's 0x11A810 is called once, its address is taken nowhere in the image, and it still has both parameters
// on the stack (ret 8); the game gives EBX to the id's low word in the loop and loads car twice.
CVehicleTuning * __stdcall AcquireTuning(CVehicleTuning *bank, CVehicle *car)
{
    CONV_STACK_ASM(car);        // i8t: the driver's pin only holds in the harness; in the link car came in EAX (0x11A8F0: 18 -> 0)
    CTuningBank *b = (CTuningBank *)bank;
    int i = 0;
    for (; i < 6; i++) {
        CVehicleTuning *t = b->m_slots[i];
        if (!t) {
            CVehicle *owner = *(CVehicle *MATCH_VOLATILE *)&car;
            b->m_slots[i] = &bank[i];
            RegisterTuning(&bank[i], owner);
            CopyTuning(&bank[i], owner);
            return b->m_slots[i];
        }
        CVehicle *owner = *(CVehicle *MATCH_VOLATILE *)&car;
        SRacerId *racer = (SRacerId *)((int)owner > (int)t ? owner->m_racer : owner->m_racer);   // equal arms (see above)
        if (t->m_id == racer->m_id) {
            CopyTuning(b->m_slots[i], owner);
            CVehicleTuning *slot = b->m_slots[i];
            if ((int)owner > (int)slot)     // same value either way (see above)
                return slot;
            return b->m_slots[i];
        }
    }
    return 0;
}

// FUNCTION: 0x001177b0
// (esc244, ddc: the [+0x3A78] store written before the [+0x4ACC] one, right after +0x3A74; the scheduler sinks
// both. Earlier: one swap, the game stores [+0x3A78]=0.0 before [+0x4ACC]=(int)m_217, ours after; tried: local slot, int copy local, 4ACC after 3A78/after memset/after 13FC/between 3A7C and 3A78 (39), int slot copy right after the if stored after 3A78, 3A78 before 3A7C/first/next to 3A74, 3A78 as int, memset before 3A78 - every late 4ACC store also moves the movsx late (21+); suspect: memset vs explicit clear loop or a struct-typed block at 0x3A78; best score 6)
bool CVehicle::InitRacerSlot(void *racer)
{
    char *p = (char *)this;
    *(void **)(p + 0x1580) = racer;
    Func_1049A0(racer);
    EntityMgr_ClearBuffers(p + 0x1590);
    *(float *)(p + 0x3A70) = 1.0f;
    if (*(void **)(p + 0x1580))
        m_217 = *(void **)(p + 0x1580) != g_racers;
    *(float *)(p + 0x3A70) = 1.0f;
    p[0x13FC] = 0;
    *(float *)(p + 0x3A74) = -1.0f;
    *(float *)(p + 0x3A78) = 0.0f;
    *(int *)(p + 0x4ACC) = m_217;
    p[0x4AC0] = 0;
    p[0x4AC1] = 0;
    p[0x4AC4] = 0;
    p[0x4AC6] = 0;
    p[0x4AC7] = 0;
    p[0x4AC8] = 0;
    *(int *)(p + 0x3A7C) = 0;
    memset(p + 0x3A80, 0, 0x410 * 4);
    return true;
}

// The racer's replay/crash timer block at racer+0x11F4, as 0x119C90 sees it.
struct CReplayTimers
{
    char  pad00[0x10];
    bool  m_10;                 // +0x10
    bool  m_11;                 // +0x11
    char  pad12[0x130 - 0x12];
    int   m_130;                // +0x130 frames in the state (0xCF = limit)
    int   m_134;                // +0x134
    int   m_138;                // +0x138 (the racer's race time when the limit was reached)
    char  pad13C[0x148 - 0x13C];
    char *m_148;                // +0x148 the opponent's racer record
};

// The session's mode object, as 0x119C90 calls it: slot 16 (+0x40) returns a flag.
struct ISessionMode16
{
    virtual void S00(); virtual void S01(); virtual void S02(); virtual void S03();
    virtual void S04(); virtual void S05(); virtual void S06(); virtual void S07();
    virtual void S08(); virtual void S09(); virtual void S10(); virtual void S11();
    virtual void S12(); virtual void S13(); virtual void S14(); virtual void S15();
    virtual int  Slot16();
};

// Max is called out of line here.
#pragma inline_depth(0)
// FUNCTION: 0x00119c90
void CVehicle::Func_119C90()
{
    CReplayTimers *t = (CReplayTimers *)((char *)m_racer + 0x11F4);
    *((char *)this + 0x4AC6) = 1;
    if (!g_game.IsShowingReplay() && t->m_130 > 0xCF) {
        if (((ISessionMode16 *)*(void **)((char *)g_session + 0x1B8))->Slot16())
            t->m_134 = Max(0, t->m_134);
    } else {
        t->m_11 = true;
        ((ISessionMode16 *)*(void **)((char *)g_session + 0x1B8))->Slot16();
        t->m_130 = 0xCF;
        t->m_134 = Max(0, t->m_134);
        t->m_138 = *(int *)(t->m_148 + 0x10DC);
        t->m_10 = true;
    }
    g_sfx.Play(g_sfx.m_channelA, 0x5975A035F95C0000ui64, 1.0f, 1.0f, false, 0.0f);
}
#pragma inline_depth()

// The racer record's virtual slot 4 (+0x10), as 0x11FE90 calls it.
struct IRacerSlot4
{
    virtual void S0(); virtual void S1(); virtual void S2(); virtual void S3();
    virtual void Slot4();
};

// The racer record's virtual slot 3 (+0xC), as 0x11FC60 calls it.
struct IRacerSlot3
{
    virtual void S0(); virtual void S1(); virtual void S2();
    virtual void Slot3(int arg);
};
// The player flow's virtual slot 3, as 0x11FC60 calls it (arguments 0x15, 0).
struct IFlowSlot3
{
    virtual void S0(); virtual void S1(); virtual void S2();
    virtual void Slot3(int what, int arg);
};
extern int g_rumbleCrashCrashJoltType0Samll1Large;     // 0x003C845C (0 = small motor, 1 = large)
extern float g_rumbleCrashCrashJoltAmount00To10;        // 0x003C8460
extern float g_rumbleCrashCrashJoltTimeS;               // 0x003C8464
extern float g_rumbleCrashCrashFadeTimeS;               // 0x003C8468

// CInput::JoltSmall / JoltLarge (0x17F00 / 0x17F60, src/game/game_004.cpp) as the game expands them here:
// they are header inlines in the original (their only out-of-line callers are 0x17EDE/0x17EEF).
static __forceinline void JoltSmallInline(CInput *in, char player, float time)
{
    if (in->rumbleOff || g_noFrontEndReturn || g_feCurrentScreen)
        return;
    if (in->CanRumble(player, 1) && time > in->smallTime[player])
        in->smallTime[player] = time;
}
// esc246 (ddc): time stored before the amount, the fade global read in the helper (the game loads the time
// before the amount store and the fade after it).
static __forceinline void JoltLargeInline(CInput *in, char player, float amount, float time)
{
    if (in->rumbleOff || g_noFrontEndReturn || g_feCurrentScreen)
        return;
    if (in->CanRumble(player, 1) && amount > in->largeAmount[player]) {
        in->largeTime[player] = time;
        in->largeAmount[player] = amount;
        in->largeFade[player] = g_rumbleCrashCrashFadeTimeS;
        if (in->largeAmount[player] > 0.999999f)
            in->largeAmount[player] = 0.999999f;
    }
}

// FUNCTION: 0x0011fc60 ?Func_11FC60@CVehicle@@
// The jolt reads the rumble tuning globals 0x3C8460/64/68 (sv52). esc246: matched with ddc's JoltLargeInline
// (fade read inside the helper, time stored before the amount; was 14).
void CVehicle::Func_11FC60(int a, int b)
{
    if (CarAt<char>(this, 0x210))
        return;
    CarAt<char>(this, 0x218) = (char)a;
    if (g_game.IsShowingReplay()) {
        BreakerAddCar(&g_breakerState, (char *)this);
        char name[13];
        CgsIDToTrimmedString(((SRacerId *)m_racer)->m_id, name);
        if (!strncmp(name, "HEVY", 4))
            CarAt<float>(this, 0x1F0) *= 3.0f;
    }
    if (CarAt<int>(m_racer, 0x1920) == 0) {
        ((IFlowSlot3 *)&g_playerFlows[CarAt<int>(m_racer, 0x27D0)])->Slot3(0x15, 0);
        g_netSession.Func_FE5C0();
        CarAt<float>(this, 0x1530) = 0.0f;
    }
    ((C_vt_003B1188 *)this)->Arm((char)a, b);
    CarAt<int>(this, 0x1524) = 0;
    CarAt<char>(this, 0x1444) = 0;
    CarAt<char>(this, 0x1446) = 0;
    ((IRacerSlot3 *)m_racer)->Slot3(b);
    Func_109BB0();
    if (CarAt<int>(m_racer, 0x1920) == 0) {
        int player = CarAt<int>(m_racer, 0x27D0);
        switch (g_rumbleCrashCrashJoltType0Samll1Large) {
        case 0:
            JoltSmallInline(&g_game.input, player, g_rumbleCrashCrashJoltTimeS);
            break;
        case 1:
            JoltLargeInline(&g_game.input, player, g_rumbleCrashCrashJoltAmount00To10, g_rumbleCrashCrashJoltTimeS);
            break;
        }
    }
}

// FUNCTION: 0x0011fe90
// esc657: MATCH with the racer pointer as a local used twice in the state-2 test (`rc = m_racer, rc->m_2440 &&
// rc->m_2440[0x1550]`): a two-use pointer local does not advance the EAX/ECX/EDX rotation (esc642 rule 2a), so
// the replay block's m_racer takes EAX. The same test with m_racer read twice, or an `other` local, scored 10.
// History (only the replay block's scratch registers: the game loads m_racer into EAX (hi/lo id in ECX/EDX) and m_tuning into ECX, ours rotates them (ECX, EDX/EAX; EDX), as before esc49; the `mov cl,1; jne; xor cl,cl` flag now matches (esc49_setcc: the flag's if tests its own load of the state, so it is not jump-threaded); sv50: dropping the top `racer` copy local is score-neutral (10), so it is gone; suspect: allocation order set by the rest of the body, the score-10 block is pure EAX/ECX/EDX rotation; best score 10; earlier tries: if(state==3) flag=false forms (fold into je), ternary, ||-form with hoisted load, nested/duplicated call, go-flag; esc574: the same replay block in Func_11FC60 0x11FC60 (MATCH) takes ECX/EDX/EAX like ours, so the rotation is set by the rest of this body; a CgsID local, name[] declared outside the if, a tuning local (all 10), a `RacerIsHevy` inline helper (237: not expanded); esc642: a /GL probe of this body (build/agent_esc642/p7.py) reproduces ours and the game's replay registers: under VC7.1's scratch rotation (ltcg-matching.md "esc642") the game's mid `m_racer` reload (+0x63, feeding m_2440) behaves as a non-advancing value; dropping the whole mid gives the game's registers, and so does a `racer` local read before the 0x215 tests (but it hoists the load: 15); 30 instruction-identical mid/head forms (helpers, goto, ok-flag, reused variable, ternary, char/int flag, else-arm null) all 10; best score 10)
void CVehicle::Func_11FE90()
{
    ((CEntityTable *)&g_carMgr)->ResetRacerSlot(CarAt<signed char>(m_racer, 0x19BC));
    if (!CarAt<char>(this, 0x210) || !CarAt<char>(m_racer, 0x19BE))
        return;
    ((C_vt_003B1188 *)this)->C_vt_003B1188::Reset();
    ((IRacerSlot4 *)m_racer)->Slot4();
    bool notThree = true;               // own load of the state: keeps the branch-built flag (esc49_setcc)
    if (CarAt<unsigned char>(this, 0x215) == 3)
        notThree = false;
    unsigned char state = CarAt<unsigned char>(this, 0x215);
    char *rc;
    if ((state != 2 || (rc = (char *)m_racer, *(char **)(rc + 0x2440) && (*(char **)(rc + 0x2440))[0x1550])) && notThree)
        Func_11F890(1, 0);
    if (g_game.IsShowingReplay()) {
        char name[13];
        CgsIDToTrimmedString(((SRacerId *)m_racer)->m_id, name);
        if (!strncmp(name, "HEVY", 4))
            CarAt<int>(this, 0x1F0) = CarAt<int>(m_tuning, 0xB8);
    }
    Func_1203A0();
    CarAt<float>(this, 0x152C) = 1.0f;
    CarAt<char>(this, 0x1350) = 0;
    CarAt<char>(this, 0x1351) = 0;
}

// One wheel record (0xC0 bytes at CVehicle+0x870) as 0x11FFA0 reads it: the surface state, the surface type and
// the in-contact flag; the contact point sits 0x40 bytes before the record.
struct SWheelView
{
    float         m_00;                 // +0x00
    char          pad04[8];
    float         m_0C;                 // +0x0C
    char          pad10[0x28 - 0x10];
    int           m_28;                 // +0x28 surface state (0 none, 1 spinning, 2 slipping, 3 skidding, 4 rolling, 6 special)
    char          pad2C[0x60 - 0x2C];
    char          m_60;                 // +0x60 surface type (Func_1202A0)
    char          pad61[2];
    char          m_63;                 // +0x63 in contact
    char          pad64[0xC0 - 0x64];
};

// CarAt without the call: inline_depth(0) would out-line the template.
#define FAT(T, base, off) (*(T *)((char *)(base) + (off)))
// The game expands Abs and CVec4::Length here but calls Normalise (0x11640) and Dot (0x13C60) out of line:
// inline_depth(1) expands the direct header inlines, and the two calls made from these inline wrappers sit at
// depth 2, so they stay out of line (the vehicle_surfaces SlotNormalise trick; esc265, from ddc: replaces the
// earlier inline_depth(0) + hand-expanded Length/__asm fabs form).
static inline void WheelNormalise(CVec4 *v)
{
    v->Normalise();
}

static inline float WheelDot(const CVec4 *a, const CVec4 &b)
{
    return a->Dot(b);
}

// FUNCTION: 0x0011ffa0 ?Func_11FFA0@CVehicle@@ (NONMATCHING block layout, branch conditions, Length/Abs sequences, Normalise/Dot out-of-line calls and VelocityAt result read through EAX all match; differs: the saved speed lives in xmm3 here (xmm0 in the game, reloaded from [esp+0x1c] at the 29.0 test, no reload at the loop bottom) so the slow test/constants shift registers, and the drag type argument is movzx here vs the game xor ecx/mov cl/and ecx,0xff; tried: speed local vs m_speed in the slow test (and no speed local at all: 65), reversed slow compare (54), slow as if/else with zero store (61), lim local (54), & 0xFF / unsigned char type, branch order, goto-shared A block, reading mode afresh, a VelocityAt stand-in with the real cross-product XMM0-4 clobbers (speed moved to xmm5 and this to EDX: 55, reverted); suspect: speed's XMM home is set by the callees' exact XMM clobbers (real VelocityAt clobbers xmm0-4, stand-in only xmm0-1) and the game spills it; esc265 (ddc's body): inline_depth(1) with Abs/Length as header inlines and Normalise/Dot behind inline wrappers (depth 2 stays out of line), `int slow = <cond>`, the drag type read as `*(unsigned short *)&m_60 & 0xFF` (the game's xor/mov cl/and): 54 -> 27; left: speed in xmm5 vs the game's xmm0 (register shift through the slow test); best score 27)
// Classifies each wheel's surface state from its slip (|wheel speed ratio| against the ground speed), the player's
// gear/handbrake state and the speed, then adds the drag of the surface type.
#pragma inline_depth(1)
void CVehicle::Func_11FFA0()
{
    float speed = m_speed;
    int i = 0;
    if (FAT(int, m_racer, 0x179C) != 0) {
        int slow = speed < FAT(float, this, 0x13AC) * 0.44694445f || FAT(int, this, 0x14C8) == -1;
        for (i = 0; i < m_numWheels; i++) {
            SWheelView *w = (SWheelView *)&m_wheels[i];
            w->m_28 = 0;
            if (!w->m_63)
                continue;
            CVec4 vel;
            vel.v = ((CPlayerCar *)this)->VelocityAt((const CVec4 *)((char *)w - 0x40)).v;
            float len = vel.Length();
            if (slow) {
                if (Abs(w->m_00 * w->m_0C) - len > 2.0f)
                    w->m_28 = 2;
            } else if (FAT(char, m_racer, 0x19AB)) {
                w->m_28 = 6;
            } else {
                if (FAT(int, this, 0x1524) == 2)
                    goto surfaceA;
                if (FAT(int, this, 0x1524) == 1) {
                surfaceA:
                    w->m_28 = 4;
                    if (FAT(float, this, 0x1420) > 0.8f) {
                        w->m_28 = 3;
                    } else if (i < 2) {
                        if ((FAT(int, this, 0x1524) == 1 && FAT(float, this, 0x1424) < 0.0f) ||
                            (FAT(int, this, 0x1524) == 2 && FAT(float, this, 0x1424) > 0.0f))
                            w->m_28 = 3;
                    } else if (FAT(float, this, 0x141C) > 0.8f) {
                        w->m_28 = 3;
                    }
                } else {
                    if (m_speed * 2.2369363f < FAT(float, this, 0x13D4) - 2.0f) {
                        if (Abs(w->m_00 * w->m_0C) - len > 2.0f) {
                            w->m_28 = 3;
                            goto drag;
                        }
                    }
                    if (speed > 29.0f && i < 2) {
                        WheelNormalise(&vel);
                        if (WheelDot(&FAT(CVec4, this, 0x1500), vel) < 0.99f)
                            w->m_28 = 4;
                    }
                }
            }
        drag:
            Func_1202A0(*(unsigned short *)&w->m_60 & 0xFF);
        }
    } else {
        FAT(char, this, 0x1529) = 0;
        for (i = 0; i < m_numWheels; i++) {
            if (Abs(m_wheels[i].m_0C * m_wheels[i].m_00) > 2.0f) {
                ((SWheelView *)&m_wheels[i])->m_28 = 1;
                FAT(char, this, 0x1529) = 1;
            }
        }
    }
}
#pragma inline_depth()

// FUNCTION: 0x001202a0
// esc59: `imp += c0 * f` (CVec4::operator+=, which returns a CVec4 by value) only matched while the harness
// module was small; with any ~20 more statements anywhere in the module (the 0x123000 draft, or an unrelated
// probe function in another harness file) LTCG kept one of the four += out of line (type moved to EDX, `lea
// ecx,[eax+0xF0]` for the thiscall), which is also what the final link built. Vec4Add inlines at every size.
void CVehicle::Func_1202A0(int type)
{
    float f = m_speed;
    CVec4 &c0 = CarAt<CVec4>(this, 0xC0);
    CVec4 &imp = CarAt<CVec4>(this, 0xF0);
    switch (type) {
    case 17:
        f = f * 0.0223693624f;
        f = f * CarAt<float>(this, 0x1F0);
        f = f * g_k39B264;
        imp = Vec4Add(imp, c0 * f);
        break;
    case 12: case 13:
        f = f * 0.0223693624f;
        f = f * CarAt<float>(this, 0x1F0);
        f = f * g_k39B260;
        imp = Vec4Add(imp, c0 * f);
        break;
    case 14: case 15:
        f = f * 0.0223693624f;
        f = f * CarAt<float>(this, 0x1F0);
        f = f * -1.2f;
        imp = Vec4Add(imp, c0 * f);
        break;
    case 16: case 18: case 19: case 20:
        f = f * 0.0223693624f;
        f = f * CarAt<float>(this, 0x1F0);
        f = f * g_k39B258;
        imp = Vec4Add(imp, c0 * f);
        break;
    }
}

// FUNCTION: 0x001203a0
void CVehicle::Func_1203A0()
{
    Func_109190(0.0008f, 0.0011f, 0.0013f);
    if (!m_racer)
        return;
    char name[13];
    CgsIDToTrimmedString(((SRacerId *)m_racer)->m_id, name);
    if (strcmp(name, "HEVYCAR5") == 0 || strcmp(name, "HEVYCAR6") == 0)
        Func_109190(0.00075f, 0.0008f, 0.0011f);
    else if (!strncmp(name, "HEVY", 4))
        Func_109190(g_hevyTuning[2], g_hevyTuning[1], g_hevyTuning[0]);
}

// ---- 0x119F40: resets one 0x780-byte slot record (the 0x20-entry array walked by 0x110280) ----
// The two work areas inside the record: a counted buffer (+0x230) and a table of five pointers (+0x570).
struct CRumbleBufA
{
    int   m_head;                       // +0x00 (-1 = empty)
    char *m_lo;                         // +0x04 start of the data (+0x10)
    char *m_hi;                         // +0x08 end of the data (+0x310)
    char  m_data[0x330 - 12];
};
struct CRumbleBufB
{
    char *m_0;                          // +0x00 (+0x1C)
    char *m_4;                          // +0x04 (+0x40)
    char *m_8;                          // +0x08 (+0x100)
    char *m_c;                          // +0x0C (+0x180)
    char *m_10;                         // +0x10 (+0x1A4)
    char  m_data[0x210 - 20];
};
struct CRumbleSlot
{
    char         pad000[0x200];
    void        *m_200;                 // +0x200
    void        *m_204;                 // +0x204
    char         pad208[0x215 - 0x208];
    char         m_215;                 // +0x215
    char         pad216[0x220 - 0x216];
    int          m_220;                 // +0x220
    float        m_224;                 // +0x224
    char         pad228[0x230 - 0x228];
    CRumbleBufA  m_230;                 // +0x230
    int          m_560[4];              // +0x560
    CRumbleBufB  m_570;                 // +0x570
};
struct CRumbleHead
{
    int   m_0;
    char *m_4;
    char *m_8;
};
extern CRumbleHead g_rumbleHead;        // 0x005A3AA0 (the pools sit right behind it)
extern char g_rumblePoolA[];            // 0x005A3AB0
extern char g_rumblePoolB[];            // 0x005A52B0
bool __stdcall Func_109270(CRumbleSlot *s);     // 0x00109270 (C_vt_003B1108.cpp)

struct CZero4 { int a, b, c, d; void Clear() { a = 0; b = 0; c = 0; d = 0; } };

// FUNCTION: 0x00119f40
void ResetRumbleSlot(CRumbleSlot *s)
{
    s->m_215 = 0;
    s->m_204 = 0;
    s->m_200 = &g_rumbleHead;
    g_rumbleHead.m_0 = 0;
    g_rumbleHead.m_4 = g_rumblePoolA;
    g_rumbleHead.m_8 = g_rumblePoolB;
    Func_109270(s);
    s->m_220 = 0;
    s->m_215 = 6;
    s->m_224 = -1.0f;
    CRumbleBufA *a = &s->m_230;
    memset(a, 0, sizeof(CRumbleBufA));
    memset(s->m_560, 0, sizeof(s->m_560));
    CRumbleBufB *b = &s->m_570;
    memset(b, 0, sizeof(CRumbleBufB));
    b->m_4 = (char *)b + 0x40;
    b->m_0 = (char *)b + 0x1C;
    b->m_8 = (char *)b + 0x100;
    b->m_c = (char *)b + 0x180;
    b->m_10 = (char *)b + 0x1A4;
    a->m_head = 0;
    a->m_lo = (char *)a + 0x10;
    a->m_hi = (char *)a + 0x310;
    s->m_230.m_head = -1;
    s->m_200 = a;
}

// ---- 0x11A020: CCrashObj::Init (this=EAX, model=EDI, vec=EBX, cue on the stack, ret 4) ----
// What Init touches of the object (the class itself has a vtable; surfaces.h).
struct CCrashObjView
{
    char         pad000[0x1CC];
    float        m_1cc;                 // +0x1CC |vec[0]|
    CVec4        m_1d0;                 // +0x1D0 vec[0]
    CVec4        m_1e0;                 // +0x1E0 vec[1]
    float        m_1f0;                 // +0x1F0
    float        m_1f4;                 // +0x1F4
    char         pad1f8[0x200 - 0x1F8];
    CRumbleBufA *m_200;                 // +0x200
    CMatrix     *m_204;                 // +0x204 the model matrix
    CRumbleBufB *m_208;                 // +0x208
    char         pad20c;                // +0x20C (1)
    char         pad20d[0x220 - 0x20D];
    unsigned    *m_220;                 // +0x220
    float        m_224;                 // +0x224
    char         pad228[0x230 - 0x228];
    CRumbleBufA  m_230;                 // +0x230
    char         pad560[0x570 - 0x230 - sizeof(CRumbleBufA)];
    CRumbleBufB  m_570;                 // +0x570
};

// The box set-up of Init without an aligned object in the direct caller (esc44: keeps MakeBox's
// this in EAX; Init's own CVec4/CMatrix locals would push it to the stack, R11).
static __forceinline void CrashMakeBox(CHull *h, const CVec4 *v)
{
    h->MakeBox(*(const CHullVec *)&v[1], *(const CHullVec *)&v[0]);
}

// FUNCTION: 0x0011a020 ?Init@CCrashObj@@QAE_NPBUCMatrix@@PBMPAI@Z
// esc125: each random velocity component is assigned scaled and then offset in its own statement
// (`vel.x = r * scale; vel.x -= 0.5f;`): the one-expression form scheduled the x87 fsub/fmul 0.5 one
// integer op too early (21 -> MATCH). Also esc44's MakeBox wrapper and the reloaded m_200 buffer init.
bool CCrashObj::Init(const CMatrix *model, const float *vec, unsigned *cue)
{
    CCrashObjView *o = (CCrashObjView *)this;
    Func_109270((CRumbleSlot *)this);
    CMatrix m;
    m.row[0] = model->row[0];
    m.row[1] = model->row[1];
    m.row[2] = model->row[2];
    m.row[3] = model->row[3];
    o->m_220 = cue;
    o->m_204 = (CMatrix *)model;
    SetCarMatrix((CVtCar *)this, model);
    ((CMatrix *)model)->row[0].w = m.row[0].w;
    ((CMatrix *)model)->row[1].w = m.row[1].w;
    ((CMatrix *)model)->row[2].w = m.row[2].w;
    ((CMatrix *)model)->row[3].w = m.row[3].w;
    CRumbleBufB *b = &o->m_570;
    o->m_208 = b;
    const CVec4 *v = (const CVec4 *)vec;
    o->m_1d0 = v[0];
    o->m_1e0 = v[1];
    o->m_1cc = v[0].Length();
    b->m_4 = (char *)b + 0x40;
    b->m_0 = (char *)b + 0x1C;
    b->m_8 = (char *)b + 0x100;
    b->m_c = (char *)b + 0x180;
    b->m_10 = (char *)b + 0x1A4;
    o->pad20c = 1;
    CrashMakeBox((CHull *)b, v);
    o->m_1f0 = MaxF((o->m_1d0.x - o->m_1e0.x) * (o->m_1d0.z - o->m_1e0.z) * 200.0f, 100.0f);
    ((CVehicle *)this)->Func_109BB0();
    o->m_224 = g_worldTime + 10.0f;
    CRumbleBufA *a = &o->m_230;
    a->m_head = -1;
    o->m_200 = a;
    CRumbleBufA *p = o->m_200;
    p->m_head = 0;
    p->m_lo = (char *)p + 0x10;
    p->m_hi = (char *)p + 0x310;
    CRandom &rng = *(CRandom *)g_64ACE8;
    CVec4 vel;
    vel.x = (float)(unsigned)rng.Int() * g_breakerRandScale;
    vel.x -= 0.5f;
    vel.y = (float)(unsigned)rng.Int() * g_breakerRandScale;
    vel.y *= 0.5f;
    vel.z = (float)(unsigned)rng.Int() * g_breakerRandScale;
    vel.z -= 0.5f;
    float t = ((float)(unsigned)rng.Int() * g_breakerRandScale + 1.0f) * 5.0f;
    vel *= t;
    ((CVehicle *)this)->SetVelocity(vel);
    float top = o->m_1d0.y;
    o->m_1f4 = top - (top - o->m_1e0.y) * 0.5f;
    return true;
}

// ---- 0x1205E0: impulse with the angular part dropped while the spin and the induced torque agree ----
// What it reads of the car beyond CCarEntity.
struct CCarSpinView
{
    char  pad000[0xD0];
    CVec4 m_d0;                         // +0xD0
    char  pad0E0[0x1524 - 0xE0];
    int   m_1524;                       // +0x1524 state (1 and 2 take the plain path)
};

// True when a and b have the same sign: each is turned into +-1 (the sign bit kept, the magnitude
// bits of 1.0f forced) through one union that stays in memory, as the game does (esc180).
static __forceinline bool SameSign(float a, float b)
{
    MATCH_VOLATILE union { float f; unsigned int u; } s;   // MATCH_VOLATILE: one memory slot for both signs; plain (union, pointer pun, by-value helper, float[1]) packs two slots and folds the compare (0x1206D0 58)
    s.f = a;
    s.u = (s.u & 0xbf800000) | 0x3f800000;
    float sa = s.f;
    s.f = b;
    s.u = (s.u & 0xbf800000) | 0x3f800000;
    return sa == s.f;
}

// The game calls TorqueAt and ApplyImpulse (0x1064B0) out of line here: only these forwarding wrappers sit under
// inline_depth(0), so Abs and SameSign expand as the header / file inlines.
#pragma inline_depth(0)
static __forceinline void TorqueAtOutOfLine(CCarEntity *e, CVec4 &out, const CVec4 &point, const CVec4 &force)
{
    e->TorqueAt(out, point, force);
}
static __forceinline void ApplyImpulseOutOfLine(CCarEntity *e, const CVec4 &impulse, const CVec4 &point)
{
    e->ApplyImpulse(impulse, point);
}
#pragma inline_depth()

// (b4x) The spin (rad/s) above which a push adds no more turn, .data of the game (0x120645 / 0x12077D read them from there).
float g_forceCapSpin = 3.0f;            // 0x003EBF64
float g_impulseCapSpin = 2.0f;          // 0x003EBF68

// FUNCTION: 0x001205e0 (w61c: Abs / SameSign are the header / file inlines; TorqueAt and ApplyImpulse go through depth-0 wrappers, still 0)
// esc180: the add-then-call layout needs the bool flag, the one-slot sign round trip the in-memory union.
// esc519: `extern inline` (esc514/esc516): 0x1121F0 spills XMM values across both its calls (a COMDAT).
// s3x: no CONV_STACK_ASM(point): the game's callers put point on the stack by themselves (two callers in the driver), and the pin let the
// callers' vectors escape (0x112E70's slots).
extern inline void CCarEntity::ApplyImpulseCapped(const CVec4 &impulse, const CVec4 &point)
{
    const CCarSpinView *v = (const CCarSpinView *)this;
    CVec4 d = v->m_d0;
    CVec4 t;
    TorqueAtOutOfLine(this, t, point, impulse);
    bool plain = v->m_1524 == 2 || v->m_1524 == 1;
    if (!plain)
        plain = Abs(d.y) > g_impulseCapSpin && SameSign(d.y, t.y);
    if (plain)
        m_impulse.v = _mm_add_ps(m_impulse.v, impulse.v);
    else
        ApplyImpulseOutOfLine(this, impulse, point);
}

// ---- 0x1204C0: set the velocity along the up row, refresh the wheel ratios and the gear ----
#include "traffic/carview.h"
// What it touches of the car beyond CVehicle (CPlayerCar offsets).
struct CCarDriveView
{
    char     pad000[0x9F0];
    float    m_9F0;                     // +0x9F0 (the gearbox's y argument)
    char     pad9F4[0x148C - 0x9F4];
    float    m_148C;                    // +0x148C
    float    m_1490;                    // +0x1490
    char     pad1494[0x149C - 0x1494];
    float    m_149C;                    // +0x149C
    float    m_14A0;                    // +0x14A0
    int      m_14A4;                    // +0x14A4
    char     pad14A8[0x14C8 - 0x14A8];
    int      m_gear;                    // +0x14C8
    char     pad14CC[0x14D0 - 0x14CC];
    float    m_14D0;                    // +0x14D0
    float    m_14D4;                    // +0x14D4
};

// FUNCTION: 0x001204c0
void CVehicle::Func_1204C0(float t)
{
    CCarDriveView *c = (CCarDriveView *)this;
    if (IsNearZero(t))
        t = 0.0f;
    CVec4 v = m_matrix->row[2] * t;
    SetVelocity(v);
    float speed = m_speed;
    for (int i = 0; i < m_numWheels; i++)
        m_wheels[i].m_0C = speed / m_wheels[i].m_00;
    c->m_149C = (c->m_1490 + c->m_148C) * 0.5f;
    c->m_gear = ((CGearbox *)((char *)this + 0x1448))->Select(c->m_149C, 0.0f, m_speed, c->m_9F0);
    c->m_14D0 = -1.0f;
    c->m_14D4 = 1.0f;
    c->m_14A0 = -1.0f;
    c->m_14A4 = 0;
}

// ---- 0x1206D0: force with the angular part dropped while the spin and the induced torque agree ----
// The force twin of 0x1205E0 (car=EDX, force=ECX, point=ESI): the torque is taken about the matrix position.
struct CCarForceView
{
    char     pad000[0xD0];
    CVec4    m_d0;                      // +0xD0 spin
    char     padE0[0x110 - 0xE0];
    CVec4    m_force;                   // +0x110
    char     pad120[0x204 - 0x120];
    CMatrix *m_matrix;                  // +0x204
    char     pad208[0x1524 - 0x208];
    int      m_1524;                    // +0x1524 state (1 and 2 take the plain path)
};

// FUNCTION: 0x001206d0
// esc180: `bool plain = ...; if (plain)` gives the game's add-then-call layout (an if on the || chain always
// put the call first); SameSign's in-memory union gives the one shared slot and the reg-reg ucomiss.
// h18v: declared (car, point, force): 0x11AEF0 sets up the force (ECX) before the point (ESI).
void ApplyForceCapped(CCarForceView *car, const CVec4 &point, const CVec4 &force)
{
    CVec4 d = car->m_d0;
    CVec4 pos = car->m_matrix->row[3];
    int state = car->m_1524;
    CVec4 t = Vec4Cross(Vec4Sub(point, pos), force);
    bool plain = state == 2 || state == 1 || (Abs(d.y) > g_forceCapSpin && SameSign(d.y, t.y));
    if (plain)
        car->m_force = Vec4Add(car->m_force, force);
    else
        ((CCarEntity *)car)->ApplyForce(force, point);
}

// ---- p227_veh: 0x11A490 (slot 4), 0x11A8F0 (SetInput helper) and 0x11C490 (multi-step update) ----

// FUNCTION: 0x0011a490 ?Func_11A490@CVehicle@@
// esc657: MATCH with the matrix pointer as the local of the section-lookup arm and `&m->row[3]` written at both
// calls (a pointer local with two uses stays a temp in EAX and the CSE'd `lea edi,[eax+0x30]` is computed first;
// a `p = &m_matrix->row[3]` local coalesced the load with p: `mov edi,[..]; add edi,0x30` after the m_217 load).
// History (esc259: 184 -> 10: ddc's branch order (`head == -1` gather arm first, section lookup in the else), the new radius computed before `old` is read (the game loads +0x1CC twice), and the driver pins CVtCar::Func_109EA0 so its call keeps this=ECX; left: `p = &m_matrix->row[3]` is computed after the m_217 load (game: lea edi,[eax+0x30] first), tried p uninitialised/row + 3/stream local/inner q local: all 10; esc280: CMatrix *m local, char idx after p, stream pointer local after p, char sec result, byte-offset p: all 10; p initialised at the top (68); earlier: ESI/EDI roles swapped: the game keeps the saved list in ESI and the section-lookup position in EDI (lea edi,[eax+0x30]), ours the reverse, and it hoists the row-3 add into a callee-saved register instead of reloading m_204 per block; tried: int section, saved at top vs lazy, p declared early, p=0 init, inline &row[3] x2)
// Keeps the contact triangles around the car: while the car stays inside the anchor radius they are kept,
// otherwise the anchor moves to the car and the triangles are gathered again (into the scratch list at
// 0x5A3AA0, the saved list receives a copy when it fits).
void CVehicle::Func_11A490()
{
    int section = m_216;
    CContactList *saved = CarAt<CContactList *>(this, 0x200);
    int &head = CarAt<int>(this, 0x230);
    CVec4 &anchor = CarAt<CVec4>(this, 0x560);
    float &radius = CarAt<float>(this, 0x1CC);
    if (head != -1) {
        CVec4 pos = m_matrix->row[3];
        float dist = Vec4Sub(anchor, pos).Length();
        if (radius + dist > anchor.w)
            CarAt<int>(this, 0x230) = -1;
    }
    if (CarAt<int>(this, 0x230) == -1) {
        CVec4 pos = m_matrix->row[3];
        anchor.x = pos.x;
        anchor.y = pos.y;
        anchor.z = pos.z;
        float nw = radius + g_rumbleAnchorPad;
        float old = CarAt<float>(this, 0x1CC);
        radius = anchor.w = nw;
        CarAt<CContactList *>(this, 0x200) = (CContactList *)&g_rumbleHead;
        g_rumbleHead.m_0 = 0;
        g_rumbleHead.m_4 = g_rumblePoolA;
        g_rumbleHead.m_8 = g_rumblePoolB;
        ((CVtCar *)this)->CollectSurfaces();
        int n = CarAt<CContactList *>(this, 0x200)->count;
        if (n <= 12) {
            saved->count = n;
            memcpy(saved->tris, CarAt<CContactList *>(this, 0x200)->tris, n * 64);
            memcpy(saved->ids, CarAt<CContactList *>(this, 0x200)->ids, saved->count * 2);
        }
        radius = old;
    } else {
        const CMatrix *m = m_matrix;    // esc657: the matrix pointer is the local, `&m->row[3]` written twice
        m_216 = WorldSectionAt(&g_worldStreams[m_217], &m->row[3]);
        if ((void *)g_session == (void *)&g_game.crashSetup2P && m_216 == -1) {
            m_217 = 1 - m_217;
            m_216 = WorldSectionAt(&g_worldStreams[m_217], &m->row[3]);
        }
    }
    if (section == -1) {
        if (m_216 == -1)
            return;
        CarAt<CVec4>(this, 0xF0) = CVec4(_mm_setzero_ps());
        CarAt<CVec4>(this, 0x100) = CVec4(_mm_setzero_ps());
        CarAt<CVec4>(this, 0x110) = CVec4(_mm_setzero_ps());
        CarAt<CVec4>(this, 0x120) = CVec4(_mm_setzero_ps());
        CarAt<CVec4>(this, 0x130) = CVec4(_mm_setzero_ps());
    }
    if (m_216 != -1)
        ((CVehicleBaseView *)this)->CVehicleBaseView::Func_109EA0();     // the base's slot 4 (esc681)
}

// The identity basis as the game writes it: through a CVec4 temporary inside an inline helper (the
// temporary gives the caller its 16-byte aligned frame without limiting the callees' conventions).
static __forceinline void SetIdentityRows(char *basis)
{
    CVec4 row;
    row = g_vecX;
    *(CVec4 *)basis = row;
    row = g_vecY;
    *(CVec4 *)(basis + 0x10) = row;
    row = g_vecZ;
    *(CVec4 *)(basis + 0x20) = row;
    row = g_vecOrigin;
    *(CVec4 *)(basis + 0x30) = row;
}

// A 64-bit car id compared as two words (the id the input record carries at +0x1970).
static __forceinline bool IdIs(unsigned lo, unsigned hi, unsigned kLo, unsigned kHi)
{
    return lo == kLo && hi == kHi;
}

// FUNCTION: 0x0011a8f0 ?Func_11A8F0@CCarSlot9Base@@
// (h12v 6 -> MATCH: +0x1430 and +0x1440 are two float copies, both read from +0x1390, and the +0x13FC byte is cleared in
// front of the first one (after it, the second read is a reload: 44). VC moves a float from memory to memory through an
// integer register, and the second read of the same field becomes the `mov ecx,eax` copy. History: only the [+0x1440] store differs: the game stores it after the 0x152B byte store via a mov ecx,eax copy, ours next to [+0x1430]; the car-id chain matched once written as one unsigned __int64 compare (two 32-bit words were jump-threaded), and moving the 0x1F4 store after 0x1540 fixed its placement; tried for 0x1440: = 0x1390 re-read, = 0x1430, before/after memset; esc135: writing +0x1440 through a pointer taken after the +0x1430 store puts the store after the 0x152B bytes as in the game (13 -> 6; the same store through the late `basis` pointer, 11); left: the game's `mov ecx,eax` copy before it (a local v, a re-read of 0x1390, a forceinline store helper: all 6); esc323: the 0x40 clear as a byte loop (esc318 lea-first rule; 6), an int loop (153), a 4-byte struct copy for +0x1440 (6), a float copy (38); class: register-copy tie (a pointless `mov ecx,eax`), skip; best score 6; esc566: no-op casts on the value
// (void *, (__int64), float pun, char *), a local + unsigned copy, an inline ResetBasisRows(basis, v) store+memset
// helper (11), a read through state - 0xB0 (39): all >= 6; the ui64 suffixes dropped so the permuter parses
// the body (same code), permuter 600 s mix: 6; esc657 (6 unless noted; the value is a float, so is +0x1390, but
// float-typed copies give movss: 19-45): an inline getter, the store inside any memset argument (comma), a
// 1-iteration loop (39), memcpy 4, a 4-byte struct for both copies (direct 13, through state 6, temp, by-value
// getter, by-value setter 13, copy-ctor temp), the store after the memset or after the identity rows (45), through
// memset's result (62), through `basis` before the memset (11); f2c (the three fields are floats, see 0x11B5C0's
// uses): the store in its natural place after +0x143C is hoisted next to +0x1430 (19: VC groups the stores of
// one value); both copies float-typed = one movss value with two stores (24, also with the store inside the
// memset argument); float copy then an int re-read of +0x1430 = a real reload `mov eax,[esi+0x1430]`, hoisted
// (45); the four +0x1528 bytes as a loop (int index, unsigned char index, counted pointer) become one dword
// store and a real barrier: the store stays late but reloads +0x1430 (44). So the game's value is forwarded
// (no reload) yet is a second int-class temporary defined late: no source form found)
// Attaches the car to its input record: matrices, tuning record, gearbox, per-car steering limits, and
// clears every per-run state field.
bool CCarSlot9Base::Func_11A8F0(CPlayerInput *in)   // esc681: the car base's own slot 6 (virtual: thiscall without a pin)
{
    CVehicle *car = (CVehicle *)this;
    car->Func_122830((char *)in + 0x10, (char *)in + 0x90);
    CarAt<CPlayerInput *>(this, 0x13F4) = in;
    CarAt<CVehicleTuning *>(this, 0x13F8) = AcquireTuning(g_vehicleTuning, car);
    ((CGearbox *)((char *)this + 0x1448))->Init((CCarView *)this);
    CarAt<char>(this, 0x218) = -1;
    unsigned __int64 id = CarAt<unsigned __int64>(in, 0x1970);
    float limit;
    if (id == 0x790798FBA1182C00) {     // no ui64 suffix: same code, and the permuter's parser reads it
        CarAt<float>(this, 0x1E0) = -1.2f;
        limit = 1.2f;
        goto setLimit;
    }
    if (id == 0x790798FBA1192600 || id == 0x790798FBA11A2000) {
        CarAt<float>(this, 0x1E0) = -1.015f;
        limit = 1.015f;
    setLimit:
        CarAt<float>(this, 0x1D0) = limit;
    }
    car->Func_1203A0();
    CarAt<char>(this, 0x13FC) = 0;
    CarAt<float>(this, 0x1430) = CarAt<float>(this, 0x1390);
    CarAt<float>(this, 0x1400) = 0.0f;
    CarAt<float>(this, 0x1404) = 0.0f;
    CarAt<float>(this, 0x1408) = 0.0f;
    CarAt<float>(this, 0x1414) = 0.0f;
    CarAt<int>(this, 0x1410) = 0;
    CarAt<int>(this, 0x1418) = 0;
    CarAt<float>(this, 0x141C) = 0.0f;
    CarAt<float>(this, 0x1420) = 0.0f;
    CarAt<float>(this, 0x1424) = 0.0f;
    CarAt<float>(this, 0x1428) = 0.0f;
    CarAt<float>(this, 0x142C) = 0.0f;
    CarAt<float>(this, 0x1434) = 0.0f;
    CarAt<float>(this, 0x1438) = 0.0f;
    CarAt<char>(this, 0x1444) = 0;
    CarAt<float>(this, 0x143C) = 0.0f;
    CarAt<char>(this, 0x1445) = 0;
    CarAt<char>(this, 0x1446) = 0;
    CarAt<char>(this, 0x1528) = 0;
    CarAt<char>(this, 0x1529) = 0;
    CarAt<char>(this, 0x152A) = 0;
    CarAt<char>(this, 0x152B) = 0;
    char *basis = (char *)this + 0x14E0;
    CarAt<float>(this, 0x1440) = CarAt<float>(this, 0x1390);
    memset(basis, 0, 0x40);
    SetIdentityRows(basis);
    CarAt<float>(this, 0x152C) = -1.0f;
    CarAt<float>(this, 0x1534) = 1.0f;
    CarAt<float>(this, 0x1520) = 0.0f;
    CarAt<int>(this, 0x1524) = 0;
    CarAt<char>(this, 0x217) = 0;
    CarAt<float>(this, 0x1538) = 0.0f;
    CarAt<char>(this, 0x153D) = 0;
    CarAt<char>(this, 0x153E) = 0;
    CarAt<char>(this, 0x153F) = 0;
    CarAt<char>(this, 0x1540) = 0;
    CarAt<float>(this, 0x1F4) = (CarAt<float>(this, 0x1D4) - CarAt<float>(this, 0x1E4)) * 0.1f;
    CarAt<int>(this, 0x13D4) = CarAt<int>(CarAt<CVehicleTuning *>(this, 0x13F8), 0x1A4);
    CarAt<char>(this, 0x153C) = 0;
    CarAt<float>(this, 0x1530) = 0.0f;
    CarAt<float>(CarAt<void *>(this, 0xCC0), 0x54) = 0.0f;
    CarAt<int>(CarAt<void *>(this, 0xCC4), 0x1028) = 0;
    CarAt<int>(CarAt<void *>(this, 0xCC4), 0x102C) = 0;
    CarAt<char>(CarAt<void *>(this, 0xCC4), 0x1030) = 0;
    CarAt<char>(CarAt<void *>(this, 0xCC4), 0x1031) = 0;
    CarAt<char>(CarAt<void *>(this, 0xCC4), 0x1032) = 0;
    CarAt<char>(CarAt<void *>(this, 0xCC4), 0x1033) = 0;
    if (g_3EBF60 == -1)
        g_3EBF60 = 0;
    return true;
}

// m43x: AddContactTriangle stands here, in the game's address order (it was above 0x11BBE0). The compiler works through one call depth from the
// end of the file to its start, and a function's first register round still uses the register set of the function before it: with this one (EBX is
// its frame register) compiled right before UpdatePlayerControls 0x118410, that function lost EBX (238 instead of 114, in the link too).
// A contact triangle: three corners and its plane (the normal's y is at +0x34).
struct CContactTri
{
    CVec4 v[3];                         // +0x00
    CVec4 n;                            // +0x30
};
// What the contact collector fills: the matrix mapping the triangle into the car's frame, running sums of the
// contact centroids (flat ground at +0x40/+0x60, walls at +0x50) with the min/max of the wall normals, a clip box at
// +0xB0, and the counts and the lowest non-zero surface id.
struct CContactAccum
{
    CMatrix        m;                   // +0x00
    CVec4          sumFlat;             // +0x40
    CVec4          sumWall;             // +0x50
    CVec4          nWall;               // +0x60
    CVec4          nLo;                 // +0x70
    CVec4          nHi;                 // +0x80
    CVec4          pad90[2];            // +0x90 (zeroed by Func_11AEF0, unused here)
    CAabb          box;                 // +0xB0 (0x20 bytes)
    int            countFlat;           // +0xD0
    int            countWall;           // +0xD4
    CVehicle      *car;                 // +0xD8 the colliding car (set by Func_11AEF0)
    union {
        unsigned short surface;         // +0xDC
        struct { unsigned short type : 8, flags : 8; };     // Func_11AEF0 clears only the type byte
    };
};

// FUNCTION: 0x0011ac30
// esc256 (6 -> MATCH): ClipTriangleAabb 0x1B0C00 is declared (out, tri, box): the call sets up tri (EAX) before
// out (EDI), i.e. right to left in declaration order (R9). esc252 (ddc's form, 116 -> 6): clipped[15] (the
// game's frame), `long flat`, the sum as a CVec4 copy of clipped[0], CVec4 += for the sums, `acc > surface` and
// PointsClose(near, far) with PointsClose's parameters swapped (b, a: d = *b - *a). esc120: the EBP frame and
// the transform block are the inlined asm TransformPointsInline (core/matrix.h).
// Adds one world-mesh triangle to the car's contact sums: skipped in the replay when the surface or any wheel is
// surface 0x26, when its corners are all close together, or when the clip against the box leaves less than a triangle.
void __stdcall AddContactTriangle(CVehicle *car, const CContactTri *tri, unsigned short surface, CContactAccum *acc)
{
    if (g_game.IsShowingReplay()) {
        if ((char)surface == 0x26)
            return;
        for (int i = 0; i < car->m_numWheels; i++) {
            if (((char *)car)[0x8D0 + i * 0xC0] == 0x26)
                return;
        }
    }
    CVec4 p[3];
    TransformPointsInline(&acc->m, p, tri->v, 3);       // the game inlines the SSE asm transform
    if (Abs(tri->n.y) < g_k3A69B4) {
        CVec4 d = Vec4Sub(p[0], p[1]);
        if (Abs(d.y) < 0.5f && d.x * d.x + d.z * d.z < g_k3A69B4)
            return;
        if (PointsClose(&p[0], &p[2]))
            return;
        if (PointsClose(&p[1], &p[2]))
            return;
    }
    CVec4 clipped[15];
    int n = ClipTriangleAabb(clipped, p, &acc->box);
    if (n < 3)
        return;
    long flat = tri->n.y > 0.7f;
    CVec4 sum = clipped[0];
    for (int i = 1; i < n; i++)
        sum.v = _mm_add_ps(sum.v, clipped[i].v);
    CVec4 c = sum * (1.0f / (float)n);
    if (flat) {
        if (c.y > g_k39B2B0)
            return;
        acc->nWall += tri->n;
        acc->sumWall += c;
        acc->countWall++;
    } else {
        acc->nLo = Vec4Min(acc->nLo, tri->n);
        acc->nHi = Vec4Max(acc->nHi, tri->n);
        acc->sumFlat += c;
        acc->countFlat++;
    }
    if ((acc->surface & 0xFF) == 0 || (acc->surface & 0xFF) > (surface & 0xFF))
        acc->surface = surface;
}

// FUNCTION: 0x0011c490 ?Func_11C490@CPlayerCar@@
// esc244 ported ddc's loop (score 1: `this` for the 0x11AEF0 call in EAX, game ECX); esc246: MATCH once the
// callee 0x11AEF0 has ddc's body too (its convention follows its body: this=ECX).
// Advances the car by `steps` physics steps of dt (the first argument is a float passed as raw bits: the
// caller, vehicle_005.cpp, declares it int). Steps run two at a time while more than one remains.
void CPlayerCar::Func_11C490(int a, int steps)
{
    float dt = *(float *)&a;
    CVehicle *car = (CVehicle *)this;
    CCarObject *obj = (CCarObject *)this;
    int i = steps;                      // esc244 (ddc): the counter copied first, the step test on `steps`
    car->Func_11BC60(steps);
    Slot9();
    car->Func_1239C0();
    for (int w = 0; w < m_numWheels; w++)
        m_wheels[w].m_10 = m_wheels[w].m_14;
    CVec4 d0;
    d0 = m_impulse;
    CVec4 d1;
    d1 = m_angImpulse;
    Func_11D460(car, dt);
    d0 = Vec4Sub(m_impulse, d0);
    d1 = Vec4Sub(m_angImpulse, d1);
    bool two = i > 1;
    if (steps > 0) {
        do {
            if (i < steps) {
                m_impulse = d0;
                m_angImpulse = d1;
            }
            m_212 = 0;
            CarAt<char>(this, 0x213) = 0;
            if (car->Func_11AEF0()) {
                m_1524 = 3;
                m_212 = 1;
            } else if (m_1524 == 3) {
                m_1524 = 0;
            }
            if (i < steps)
                car->Func_1239C0();
            if (two)
                car->Func_123FD0(dt * 2.0f);
            else
                car->Func_123FD0(dt);
            if ((m_BC < 0.5f && m_1400 <= 0.1f) || CarAt<int>(m_racer, 0x179C) == 0 || CarAt<int>(m_racer, 0x179C) == 2) {
                m_B0 = 0.0f;
                m_B4 = 0.0f;
                m_B8 = 0.0f;
                m_BC = 0.0f;
                m_impulse.x = 0.0f;
                m_impulse.z = 0.0f;
            }
            if (two)
                ((CVehicleBaseView *)car)->CVehicleBaseView::Func_109560(dt * 2.0f);
            else
                ((CVehicleBaseView *)car)->CVehicleBaseView::Func_109560(dt);
            i--;
            if (two) {
                i--;
                if (i == 1) {
                    two = false;
                    continue;
                }
            }
        } while (i > 0);
    }
    if (CarAt<float>(this, 0x152C) >= -0.0001f)
        CarAt<float>(this, 0x152C) = CarAt<float>(this, 0x152C) - (float)steps * dt;
    for (int p = 0; p < obj->model->parts->count; p++) {
        if (obj->partState->state[p] == 2) {
            car->Func_126D40(p);
            Func_126520(car, p, dt);
        }
    }
    Func_18DA00(m_racer);
    car->Func_11C720();
    car->Func_11FFA0();
}

// ---- p301_vehi: 0x117F90 ----
// The racer record (CRacer) as the player-car input update sees it.
struct CPadHolder
{
    CPad *pad;                          // +0x00
};
struct CRacerInputView
{
    char          pad0000[0x119C];
    char          m_boostBar[0x11EE - 0x119C];   // +0x119C CBoostBar (its tail holds the flags below)
    bool          m_11EE;               // +0x11EE
    bool          m_11EF;               // +0x11EF
    char          pad11F0;
    bool          m_11F1;               // +0x11F1
    char          pad11F2[0x18FD - 0x11F2];
    bool          m_18FD;               // +0x18FD
    char          pad18FE[0x19BC - 0x18FE];
    signed char   m_19BC;               // +0x19BC racer slot
    bool          m_19BD;               // +0x19BD
    char          pad19BE[0x2470 - 0x19BE];
    CPadHolder   *m_pads;               // +0x2470
    unsigned char m_pack[3];            // +0x2474 packed throttle/brake, steering, flags
    char          pad2477[0x27D8 - 0x2477];
    bool          m_out;                // +0x27D8
};
// The racer the car follows (+0x1198 of the car's racer): two floats.
struct CRacerMark
{
    char  pad0000[0x10DC];
    float m_time;                       // +0x10DC
    char  pad10E0[0x1598 - 0x10E0];
    float m_1598;                       // +0x1598
};
// The racer the car points at (+0x13F4).
struct CRacerRefView
{
    char        pad0000[0x10D0];
    char        m_progress[1];          // +0x10D0 CRaceProgress (embedded, runs to the end of the racer)
    char        pad10D1[0x1198 - 0x10D1];
    CRacerMark *m_followed;             // +0x1198
    char        pad119C[0x11EE - 0x119C];
    bool        m_11EE;                 // +0x11EE
    char        pad11EF[2];
    bool        m_11F1;                 // +0x11F1
};
// The player car at 0x117F90 (the vehicle with vtable C_vt_003B1160).
struct CRumbleCarView
{
    char             pad0000[0x13BC];
    float            m_13BC;            // +0x13BC
    char             pad13C0[0x13F4 - 0x13C0];
    CRacerRefView   *m_racer;           // +0x13F4
    char             pad13F8[0x13FC - 0x13F8];
    unsigned char    m_13FC;            // +0x13FC CCarControls
    char             pad13FD[3];
    float            m_1400;            // +0x1400
    float            m_1404;            // +0x1404
    float            m_1408;            // +0x1408
    char             pad140C[0x1414 - 0x140C];
    float            m_1414;            // +0x1414
    char             pad1418[0x14C8 - 0x1418];
    int              m_gear;            // +0x14C8
    char             pad14CC[0x1534 - 0x14CC];
    float            m_boostScale;      // +0x1534
    char             pad1538[0x1580 - 0x1538];
    CRacerInputView *m_racerIn;         // +0x1580
    char             pad1584[0x4AC0 - 0x1584];
    char             m_4AC0;            // +0x4AC0
    char             pad4AC1;
    bool             m_4AC2;            // +0x4AC2
    char             pad4AC3;
    bool             m_4AC4;            // +0x4AC4
};

// esc685 (esc568 wrappers): the crash-start calls of this TU sit in aligned (CVec4-holding) bodies; made from
// those bodies they re-homed the EBX `this` of CSlotCar::Func_10DD20 0x10DD20 (and Func_10DCA0's ESI) on the
// stack in the whole-program link.
static __forceinline void CrashStartRacer(void *car, int slot, int zeroB, int zeroA)
{
    Func_10DCA0(g_64ACE8, (CSlotCar *)car, slot, zeroB, zeroA);
}

// The followed racer as the race progress block (racer +0x10D0) reaches it: +0xC8 of the block = racer +0x1198.
struct CRaceProgressMarkView { char pad[0x1198 - 0x10D0]; CRacerMark *m_followed; };

// FUNCTION: 0x00117f90 (f4a 14 -> MATCH. (1) The two packs: the converted value in an unsigned char local that is tested twice (`if (!(thr < 1) || !(thr >= 1))`, always true, folded late): with one use VC forwards the conversion into the add and rewrites `b + (uchar)(x * 31.0f)` as `b - (uchar)(x * -31.0f)` (esc262); a second use keeps the add and +31.0 / +7.0 (14 -> 8; lab build/agent_f4a/neg3.cpp; `unsigned` local the same; `thr ? thr : 0` 62, Max(thr, 0) 68, value before the pk pointer 54). (2) The draft test reads the followed racer THROUGH the progress pointer (one `prog` set in the condition, used for m_followed and TimeSinceMarkC): two uses keep `add eax,0x10d0` where the game has it, above the compares (8 -> 0; the progress cast repeated per use 8, an inline bool helper 55-56). Earlier notes: esc262: the add->sub rewrite happens for every cast type, operand order, int/float temp and for `- (int)(x * -K)` written out (lab build/agent_esc262/neg.cpp); only a non-const global K keeps add, loaded first; esc259 27 -> 14: the gear bits in an unsigned char local set to 7 when gear < 0 (mov cl,7, ddc's form) and (int) casts on the two packs; left: the two `sub cl/dl,al`: VC rewrites `b + (int)(x * 31.0f)` as `b - (int)(x * -31.0f)` (our pool holds -31.0, checked in case.dll), the game keeps +31.0 at 0x3B1E24 and adds; an opaque g_k3B1E24/g_k3B1708 stops the rewrite but loads the constant first (fld k; fmul [m], 23, ddc's 22 form); and the TimeSinceMarkC `add eax,0x10d0` placement; esc40: the Button16 reload is fixed: the call goes to the plain CPad::ClampedButton16 0x211B0 (R6e), and 0.1f stays in xmm2 across it as in the game (no inline_depth(0)); left, also present with inline_depth(0) as of esc40: Receive 0x18FFB0 gets this in ESI (game EAX, stand-in convention), two `sub cl/dl,al` where the game adds, `(int)(m_1408 * 127.0f)` goes through _ftol (game mulss + cvttss2si), and the TimeSinceMarkC 0x198210 call pushes this (game EAX=this); tried earlier: reload of racer locals, CCarControls pointer vs member bytes, unsigned ftol casts; sv27_07: (char) cast on the steer store - same score 33; suspect: ftol paths are an unsigned-char/bitfield packet type, see CControlPacket in carcontrols.h; esc150: the steer byte stored as signed char gives the game's mulss+cvttss2si (33 -> 27; float->unsigned char goes through x87 _ftol, float->signed char through cvttss2si); still `sub` for the game's `add` in both 5/3-bit packs (tried value-first, `&=` then `+=` (66), uchar local, (int) casts: all keep sub), `mov ecx,7` for `mov cl,7` (tried ternary, uchar gear with else (33)), TimeSinceMarkC `add eax,0x10d0` not hoisted (tried &m_progress[0], CRacerMark local (34)); best score 27)
void CVehicle::Func_117F90()
{
    CRumbleCarView *c = (CRumbleCarView *)this;
    CRacerInputView *r = c->m_racerIn;
    if (!r->m_19BD) {
        c->m_1404 = 0.0f;
        c->m_1400 = 0.0f;
        c->m_1414 = 0.0f;
        ((CCarSlot9Base *)this)->CCarSlot9Base::Slot9();
        return;
    }
    if (r->m_out) {
        ((CPlayerCar *)this)->CPlayerCar::Func_104D30();
        return;
    }
    CPad *pad = r->m_pads->pad;
    c->m_1414 = pad->Accelerate();
    c->m_1404 = pad->Brake();
    c->m_1408 = pad->SteerX();
    c->m_13FC = 0;
    if (c->m_racer->m_11EE)
        c->m_1414 = 1.0f;
    if (pad->Button17() > 0.1f)
        c->m_13FC |= 1;
    if (pad->Button18() > 0.1f)
        c->m_13FC |= 2;
    if (pad->Button18() > 0.1f)
        c->m_13FC |= 0x10;
    if (*((char *)&g_graphicsManager + 0xC))
        c->m_1408 = 0.0f - c->m_1408;
    bool boosting = c->m_4AC4;
    if (c->m_racer->m_11F1 && c->m_racer->m_11EE)
        boosting = true;
    if ((pad->ClampedButton16() > 0.1f && c->m_gear > 0) || boosting)
        c->m_13FC |= 4;
    if (pad->Button14() > 0.1f)
        c->m_13FC |= 8;
    ((CCarControls *)&c->m_13FC)->Receive(&g_snapshot, false);
    if (c->m_13FC & 4) {
        if (!c->m_racerIn->m_11EE)
            ((CBoostBar *)c->m_racerIn->m_boostBar)->TryStart((CCarEntity *)this);
    } else if (c->m_racerIn->m_11EE && !c->m_racerIn->m_11F1) {
        c->m_racerIn->m_11EF = true;
    }
    if (!(c->m_13FC & 8))
        c->m_4AC0 = 0;
    CRacerInputView *ri = c->m_racerIn;
    if (!ri->m_11EE)
        c->m_13FC &= 0xFB;
    c->m_1400 = c->m_13BC * c->m_1414;
    if (c->m_1400 > 1.0f)
        c->m_1400 = 1.0f;
    if (c->m_4AC2) {
        if (c->m_13FC & 4) {
            CrashStartRacer(this, ri->m_19BC, 0, 0);
            ((CSlotCar *)this)->Func_125100(9, 0.6f, (char *)m_matrix + 0x10);
        } else if (c->m_13FC & 0x10) {
            CrashStartRacer(this, ri->m_19BC, 0, 0);
            ((CSlotCar *)this)->Func_125100(5, 0.6f, (char *)m_matrix + 0x10);
        } else if (c->m_13FC & 1) {
            CrashStartRacer(this, ri->m_19BC, 0, 0);
            ((CSlotCar *)this)->Func_125100(10, 0.6f, (char *)m_matrix + 0x10);
        } else if (c->m_13FC & 2) {
            CrashStartRacer(this, ri->m_19BC, 0, 0);
            ((CSlotCar *)this)->Func_125100(6, 0.6f, (char *)m_matrix + 0x10);
        }
    }
    if (c->m_13FC & 8)
        c->m_racerIn->m_18FD = true;
    else
        c->m_racerIn->m_18FD = false;
    // Throttle in the low 5 bits, brake in the top 3. Each converted value is tested twice before the add (an
    // always-true test VC folds late): with a single use VC rewrites the add as `- (uchar)(x * -31.0f)`, the
    // siblings CCarControls::Pack/PackFull's form; the game adds +31.0 / +7.0 here.
    unsigned char *pk = c->m_racerIn->m_pack;
    unsigned char thr = (unsigned char)(c->m_1414 * 31.0f);
    if (!(thr < 1) || !(thr >= 1))
        pk[0] = (unsigned char)((pk[0] & 0xE0) + thr);
    pk = c->m_racerIn->m_pack;
    unsigned char brk = (unsigned char)(c->m_1404 * 7.0f);
    if (!(brk < 1) || !(brk >= 1))
        pk[0] = (unsigned char)((pk[0] & 0x1F) + (brk << 5));
    ((signed char *)c->m_racerIn->m_pack)[1] = (signed char)(c->m_1408 * 127.0f);
    pk = c->m_racerIn->m_pack;
    if (c->m_13FC & 8)
        pk[2] |= 0x10;
    else
        pk[2] &= 0xEF;
    pk = c->m_racerIn->m_pack;
    if (c->m_13FC & 4)
        pk[2] |= 8;
    else
        pk[2] &= 0xF7;
    pk = c->m_racerIn->m_pack;
    int gear = c->m_gear;
    unsigned char bits = (unsigned char)gear;
    if (gear < 0)
        bits = 7;
    pk[2] = (pk[2] & 0xF8) | bits;
    CB3GameMode *mode = *(CB3GameMode **)((char *)g_session + 0x1B8);
    float boost;
    // The progress pointer is set once the mode asks for the draft test and serves both the followed racer's
    // times and TimeSinceMarkC (f4a: its two uses keep `add eax,0x10d0` above the compares).
    CRaceProgress *prog;
    if (!mode->V35() ||
        (prog = (CRaceProgress *)c->m_racer->m_progress, 0.0f > ((CRaceProgressMarkView *)prog)->m_followed->m_1598) ||
        ((CRaceProgressMarkView *)prog)->m_followed->m_time > ((CRaceProgressMarkView *)prog)->m_followed->m_1598 + 1.0f ||
        prog->TimeSinceMarkC(1.0f)) {
        if (c->m_racer->m_11F1 && c->m_racer->m_11EE)
            boost = 0.25f;
        else
            boost = mode->V45() ? 0.5f : 1.0f;
    } else {
        boost = 0.3f;
    }
    c->m_boostScale = boost;
    ((CCarSlot9Base *)this)->CCarSlot9Base::Slot9();
}

// Small helpers of the drafts below and of Func_123FD0 (harness-visible since mvploop88).
struct CImpulseBody;
float __stdcall Func_106720(CImpulseBody *car, const CVec4 *n, const CVec4 *point, const CVec4 *vel, float e, CVec4 *out);
static inline float MvpSinPoly(float x)
{
    float x2 = x * x;
    return (((((x2 * 1.589691e-10f - 2.505076e-08f) * x2 + 2.7557314e-06f) * x2 - 0.0001984127f) * x2
             + 0.008333334f) * x2 - 0.16666667f) * x2 * x + x;
}
static inline float MvpDot3(const CVec4 &a, const CVec4 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline CVec4 MvpAdd(const CVec4 &a, const CVec4 &b) { CVec4 r; r.v = _mm_add_ps(a.v, b.v); return r; }

// ---- (p564: declarations and Func_11BE50 harness-visible; the slot-0 draft below stays MVP-only)
// MVP drafts (round 19, physics): the player car's per-frame update and physics step. Only built for the MVP
// link (the harness driver has no stand-ins for these callees). Offsets are raw (CarAt); the per-wheel record is
// 0xC0 bytes from +0x820 (+0x820 world position, +0x830 contact point, +0x840 contact normal, +0x850/+0x860 the
// previous two, +0x870 radius, +0x878 spin angle, +0x87C spin rate, +0x880/+0x884 suspension height last/now,
// +0x88C/+0x890 model scale, +0x894 rest height, +0x8D0 surface id, +0x8D2 bump flag, +0x8D3 contact,
// +0x8D4 impulse flag). Per-axle tuning: +0xCA4 damping, +0xCA8 stiffness, +0xCAC travel (front), +0xCB4..+0xCBC (rear).
struct CCtlCarView;
void __stdcall UpdatePlayerControls(CCtlCarView *car);         // 0x00118410 (above)
#define g_envSlotValue IN_OBJECT(g_world, 0x1269e8, int (*)[])  // 0x007353E8 (world/worldenv.h) per racer slot: the finish kind (2, 3: crash finishes; dword: w22c)
bool IntersectSegmentTriangle(const CVec4 *seg, const CVec4 *v0, const CVec4 *v1, const CVec4 *v2,
                              float *t, float *u, float *v);  // 0x001B2230 (src/cg1/math/math_001.cpp)
// Engine/gearbox step of the block at car+0x1448 (0x00121560, MVP draft below: ESI = block, EDI = boost flag,
// three stack dwords, ret 0xC, result in ST0). Called by the crash step here and by Func_11ECF0 (drive force).
// Not decompiled (trap; reached only while the car is crashed, +0x210).
// 0x123000 is CVehicle::CrashStep (vehiclesim.h; h1c).
// esc661/esc663/esc665: Func_11BE50 and traffic_001's PoolCarUpdate have aligned frames and call 0x123000 directly, as
// the game does. That context has to reach DetachPart 0x125A50 (its `car` stays on the stack) but must stop before
// CarMgrFind 0x111340 -> BindMgrObj 0x1069C0 (game: part=EAX, car=ECX). So the cut is at the two CarMgrFind calls
// below 0x123000 (CrashFindWheel here, DetachFindPart in C_vt_003B1188.cpp), not at 0x123000's callers: esc661's
// CrashPartsCall wrapper around this call is gone (with both callers wrapped DetachPart took car in EBX).
void __fastcall CarGatherContacts(CVehicle *car);                  // 0x00122D00

// The car's vtable as an interface with no definitions: CPlayerCar's own Slot7/Slot9 are defined (vehicle_005.cpp,
// the C_vt_003B1138 bodies), so LTCG binds `Slot9()` straight to 0x10F670 even for a C_vt_003B1160 car, whose slot 9
// is 0x117F90 (the pad reader). Calling through this interface keeps a real virtual call.
struct CMvpCarSlots
{
    virtual void S0(); virtual void S1(); virtual void S2(); virtual void S3(); virtual void S4();
    virtual void S5(); virtual void S6(); virtual void S7(); virtual void S8(); virtual void S9();
};

// w43b: the rumble tail of 0x117870 (the tuning sets are the ValueDB variables of Input/rumble.cfg, input/rumbletuning.cpp;
// 0x41A4D4..0x41A4E8 and 0x7547C4/0x7547C8 are two more jolt sets registered elsewhere).
extern int   g_rumbleKerbKerbJoltType0Samll1Large;                      // 0x004A1CA0
extern float g_rumbleKerbKerbJoltTimeS;                                 // 0x003C8440
extern int   g_rumbleBoostBoostJoltType0Samll1Large;                    // 0x003C8414
extern float g_rumbleBoostBoostJoltAmount00To10;                        // 0x003C8418
extern float g_rumbleBoostBoostJoltTimeS;                               // 0x003C841C
extern float g_rumbleBoostBoostFadeTimeS;                               // 0x003C8420
extern float g_rumbleBoostStartBoostStartAcceleratorRumble00To10;       // 0x003C8424
extern float g_rumbleBoostStartBoostStartBrakesReleasedRumble00To10;    // 0x003C8428
// .data in the image (initial values as dumped from it); the harness driver escapes them (harness/vehicle/playercarrumble.rumble.cpp).
int   g_rumble41A4E8 = 1;                                               // 0x0041A4E8 jolt type
float g_rumble41A4E0 = 1.0f, g_rumble41A4E4 = 1.0f, g_rumble41A4DC = 0.3f;     // 0x0041A4E0 / E4 / DC: amount, time, fade
int   g_rumble7547C8 = 0;                                               // 0x007547C8 jolt type
float g_rumble41A4D4 = 3.0f, g_rumble41A4D8 = 0.3f, g_rumble7547C4 = 0.0f;     // 0x0041A4D4 / D8 / 0x007547C4: amount, time, fade
struct SDebugWallBuffer { void GatherWalls(int player); };              // 0x001AB820 (this=ECX, player pushed, ret 4)

// CInput::JoltLarge with the fade as an argument and SetLargeHold (0x17F60 / 0x17FF0, src/game/game_004.cpp, game_005.cpp)
// as the game expands them (header inlines).
static __forceinline void RumbleJoltSmall(CInput *in, char player, float time, unsigned mask)
{
    if (in->rumbleOff || g_noFrontEndReturn || g_feCurrentScreen)
        return;
    if (in->CanRumble(player, mask) && time > in->smallTime[player])
        in->smallTime[player] = time;
}
static __forceinline void RumbleJoltLarge(CInput *in, char player, float amount, float time, float fade,
                                          unsigned mask = 1)
{
    if (in->rumbleOff || g_noFrontEndReturn || g_feCurrentScreen)
        return;
    if (in->CanRumble(player, mask) && amount > in->largeAmount[player]) {
        in->largeTime[player] = time;
        in->largeAmount[player] = amount;
        in->largeFade[player] = fade;
        if (in->largeAmount[player] > 0.999999f)
            in->largeAmount[player] = 0.999999f;
    }
}
// The same with the clamp's test on the amount, as in the out-of-line JoltLarge 0x17F60.
static __forceinline void RumbleJoltLargeAmount(CInput *in, char player, float amount, float time, float fade,
                                                unsigned mask = 1)
{
    if (in->rumbleOff || g_noFrontEndReturn || g_feCurrentScreen)
        return;
    if (in->CanRumble(player, mask) && amount > in->largeAmount[player]) {
        in->largeTime[player] = time;
        in->largeAmount[player] = amount;
        in->largeFade[player] = fade;
        if (amount > 0.999999f)
            in->largeAmount[player] = 0.999999f;
    }
}
static __forceinline void RumbleKerb(CInput *in, char player, unsigned mask)
{
    switch (g_rumbleKerbKerbJoltType0Samll1Large) {
    case 0:
        RumbleJoltSmall(in, player, g_rumbleKerbKerbJoltTimeS, mask);
        break;
    case 1:
        RumbleJoltLarge(in, player, g_rumbleKerbKerbJoltTimeS, g_rumbleKerbKerbJoltTimeS, 0.2f, mask);
        break;
    }
}
static __forceinline void RumbleHold(CInput *in, char player, float level)
{
    if (in->rumbleOff || g_noFrontEndReturn || g_feCurrentScreen)
        return;
    if (in->CanRumble(player, 1) && level != in->largeHold[player])
        in->largeHold[player] = level * 0.9f;
}

// FUNCTION: 0x00117870 Mvp_PlayerCarUpdate_117870
// MATCH h10v (395 -> 0): &g_game.input passed at each call instead of a local, amount / time / fade by value and
// largeAmount[player] indexed at every use (426 -> 320, the game's lea); the last two jolt sets compare the amount itself
// (RumbleJoltLargeAmount, 295); g_feCurrentScreen escaped in the driver again (161: the game reloads it after the +0x4AC1 byte
// stores); the boost-start arms in the game's order (0). Notes from before the match (superseded): (w48g 437 -> 395 (insns 379 of 392):RumbleJoltLarge takes amount/time/fade as `const float &` (the game loads each tuning global where it is used: amount after the three gates and the pad check, time after the compare, fade after the amount store; by-value parameters hoist the amount load above the first gate) and copies the amount into a local right after `CanRumble` (`float a = amount;`: with the bare reference the clamp re-reads the global after the stores, 414; the local gives the game's single amount load, 398), stores time, then level = a, then fade, then clamps `level > 0.999999f` (the game's re-read of [ecx] for the clamp at the kerb and boost sites; at the 0x41A4E0 site it compares xmm0 directly). Still open: the game keeps `&largeAmount[player]` in ECX (`lea ecx,[eax*4+0x4aed78]` after the compare; stores of amount and the clamp go through it, time/fade through [eax*4+..]) at all five large-jolt sites: ours addresses the array directly in every form tried this wave (`float *level`, `float &level`, pointer arithmetic, level declared inside the if, compare through the array and stores through a pointer; a mini case without /GL builds an LEA only when the pointer escapes); the boost site's time store comes after the clamp compare in the game (xmm1 holds time from the early load); layout: the game places the `else` (boost-start hold) block after the 0x1015 & 8 block and reloads EDI = g_feCurrentScreen after every `+0x4AC1` byte store (a char store through `this` kills the cached global: harness escape of g_feCurrentScreen gives 671, reverted); older (f31a 444 -> 437): RumbleJoltLarge stores time, amount, fade; the out-of-line CInput::JoltLarge 0x17F60 stores time, fade, amount. Earlier notes: ours loads amount (and fade) above the gates and addresses the array directly. `const float &` parameters give the lazy loads (397) but reload the amount after the largeTime store (fixed by the `a` local above). A CInput::Jolt-style wrapper (type switch inside) scored 453 / 641. w43b 1525 -> 444: was a reduced draft; now the wall gather (SDebugWallBuffer::GatherWalls 0x1AB820, pinned this=ECX), the kerb jolt in a BARE `for` over the wheels (bound re-read: 590), the kerb jolt twice by wheel parity (`if (i & 1) RumbleKerb(..,1) else RumbleKerb(..,3)`: the game has the large-jolt block twice, the arms differ only in a mask the compiler folds: 575 -> 444; a `mask = (i & 1) ? ..` ternary gives arithmetic, not arms), boost jolt (the game passes +0x3C841C as the amount and +0x3C8418 as the time) / boost-start hold, and the two jolt sets of the +0x1015 & 8 block; harness: the driver pins the function (this=ECX, arg pushed) and g_feCurrentScreen is no longer escaped in playercarrumble.fc60.cpp (the game keeps it in EDI from before the wheel loop: 652 -> 601, 0x11FC60 and the other MATCHes unchanged); left: the game loads the jolt time AFTER the three gates (ours hoists the load above them), xmm2/xmm3 swapped (game zero = xmm3, 0.999999 = xmm2), ours `mov ecx,1` CSE of the constant 1 shared by the `!= 1` compare and the +0x4AC1 store, the edi reload after +0x4AC1 = 1; the 0x41A4D4..E8 / 0x7547C4/C8 jolt variables are unnamed (not in config/subsystems/vdb_entries.csv); was: reduced draft, harness-visible since p565; left out: the contact gather and rumble tail)
// Slot 0 of C_vt_003B1160 (this=ECX, dt bits on the stack, ret 4): the player car's per-frame update: the wall
// gather 0x1AB820, the crash or driving step, slot 7, then the pad rumble: the kerb jolt (a wheel on a rumble strip
// above 20 mph), the boost jolt / boost-start hold, and two more jolt sets while a flag of the damage block is set.
void __fastcall Mvp_PlayerCarUpdate_117870(CPlayerCar *car, int, int arg)
{
    char *c = (char *)car;
    char *racer = CarAt<char *>(c, 0x1580);
    int slot = CarAt<int>(racer, 0x27D0);
    if (CarAt<int>(racer, 0x134C) != 3)
        ((SDebugWallBuffer *)(c + 0x1590))->GatherWalls(slot);
    else
        CarAt<int>(c, 0x3A50) = 0;
    if (CarAt<char>(CarAt<char *>(c, 0x1580), 0x27D8))
        car->Func_104A90(arg);
    else
        ((CCarSlot9Base *)car)->CCarSlot9Base::Func_11BE50(arg);
    ((CMvpCarSlots *)car)->S7();
    for (int i = 0; i < CarAt<signed char>(c, 0x1169); i++) {
        const char *w = c + 0x8D2 + i * 0xC0;
        if (w[1] && w[0] && 20.0f < CarAt<float>(c, 0xBC) * 2.2369363f) {
            if (i & 1)
                RumbleKerb(&g_game.input, (char)slot, 1);
            else
                RumbleKerb(&g_game.input, (char)slot, 3);
            break;
        }
    }
    RumbleHold(&g_game.input, (char)slot, 0.0f);
    if (CarAt<int>(CarAt<char *>(c, 0x13F4), 0x179C) != 1) {
        if (CarAt<char>(c, 0x1446)) {
            if (!CarAt<char>(c, 0x4AC1)) {
                switch (g_rumbleBoostBoostJoltType0Samll1Large) {
                case 0:
                    JoltSmallInline(&g_game.input, (char)slot, g_rumbleBoostBoostJoltAmount00To10);
                    break;
                case 1:
                    RumbleJoltLarge(&g_game.input, (char)slot, g_rumbleBoostBoostJoltTimeS,
                                    g_rumbleBoostBoostJoltAmount00To10, g_rumbleBoostBoostFadeTimeS);
                    break;
                }
                CarAt<char>(c, 0x4AC1) = 1;
            }
        } else {
            CarAt<char>(c, 0x4AC1) = 0;
            if (CarAt<char>(c, 0x1529)) {
                if (!CarAt<char>(c, 0x152A))
                    RumbleHold(&g_game.input, (char)slot, g_rumbleBoostStartBoostStartAcceleratorRumble00To10);
                else if (!CarAt<char>(c, 0x152B))
                    RumbleHold(&g_game.input, (char)slot, g_rumbleBoostStartBoostStartBrakesReleasedRumble00To10);
                else
                    RumbleHold(&g_game.input, (char)slot, 0.0f);
            } else {
                RumbleHold(&g_game.input, (char)slot, 0.0f);
            }
        }
    }
    if (CarAt<unsigned char>(CarAt<char *>(c, 0xCC4), 0x1015) & 8) {
        switch (g_rumble41A4E8) {
        case 0:
            JoltSmallInline(&g_game.input, (char)slot, g_rumble41A4E4);
            break;
        case 1:
            RumbleJoltLargeAmount(&g_game.input, (char)slot, g_rumble41A4E0, g_rumble41A4E4, g_rumble41A4DC);
            break;
        }
        switch (g_rumble7547C8) {
        case 0:
            JoltSmallInline(&g_game.input, (char)slot, g_rumble41A4D8);
            break;
        case 1:
            RumbleJoltLargeAmount(&g_game.input, (char)slot, g_rumble41A4D4, g_rumble41A4D8, g_rumble7547C4);
            break;
        }
    }
}

// Used by Func_1239C0 (harness-visible since p563).
static inline CVec4 MvpTransformFull(const CMatrix *m, const CVec4 &p)
{
    CVec4 r;
    r.x = p.x * m->row[0].x + m->row[3].x + p.y * m->row[1].x + p.z * m->row[2].x;
    r.y = p.x * m->row[0].y + m->row[3].y + p.y * m->row[1].y + p.z * m->row[2].y;
    r.z = p.x * m->row[0].z + m->row[3].z + p.y * m->row[1].z + p.z * m->row[2].z;
    r.w = p.x * m->row[0].w + m->row[3].w + p.y * m->row[1].w + p.z * m->row[2].w;
    return r;
}

void __fastcall CarGatherContacts(CVehicle *car);                  // 0x00122D00 (car=ECX; MVP draft below)
bool IntersectSegmentTriangle(const CVec4 *seg, const CVec4 *v0, const CVec4 *v1, const CVec4 *v2,
                              float *t, float *u, float *v);  // 0x001B2230 (seg=EAX, v0=ECX; src/cg1/math/math_001.cpp)

// FUNCTION: 0x0011be40 ?PlayerCar_GatherCrashContacts@@
// Slot 4 of C_vt_003B1160 (this=ECX): the contact gather of a crashed car (tail jump to 0x122D00).
void __fastcall PlayerCar_GatherCrashContacts(CVehicle *car)
{
    if (CarAt<char>(car, 0x210))
        CarGatherContacts(car);
}

// The racer's rumble block (racer + 0x11F4).
struct CRacerRumbleBlock
{
    char     pad00[0x10];
    bool     m_10;                  // +0x10
    bool     m_11;                  // +0x11
    char     pad12[0x130 - 0x12];
    int      m_130;                 // +0x130
    int      m_134;                 // +0x134
    int      m_138;                 // +0x138
    char     pad13C[0x148 - 0x13C];
    void    *m_148;                 // +0x148 (its +0x10DC int is copied to m_138)
};
extern CRandom g_random478A40;      // 0x00478A40
extern CVec4 g_40ADE0;              // 0x0040ADE0 (1,0,0,0)

// FUNCTION: 0x00119d60 ?Func_119D60@CVehicle@@QAEXH@Z
// Slot 8 of C_vt_003B1160 (this=ECX, one stack argument, ret 4): the car's crash jolt. Hits the car with a 'bump'
// impulse (0x10), then a random one of four (1/2 | 4/8) along the up (or X) axis, tells the player's flow (state 6),
// resets the peer states, runs the CCarView part (0x120800) and clamps the racer's jolt counter.
void CVehicle::Func_119D60(int arg)
{
    CRumbleCarView *c = (CRumbleCarView *)this;
    float amount = g_session && (void *)g_session == (void *)& g_game.crashSetup2P ? 1.0f : 0.75f;
    CRacerInputView *ri = c->m_racerIn;
    __m128 dv;
    int player = CarAt < int > (ri, 0x27D0);
    int slot = ri->m_19BC;
    {
        CVec4 up;
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        ((CSlotCar *)this)->Func_125100(0x10, amount * 2.0f, &up);
    }
    unsigned t = (unsigned)(g_worldTime * 300.0f);
    g_random478A40.a = ~t;
    g_random478A40.b = t;
    unsigned k = g_random478A40.Int() & 3;
    int flags = (unsigned char) k & 1 ? 1 : 2;
    if (k & 2)
        flags |= 4;
    else
        flags |= 8;
    {
        dv = g_40ADF0.v;
        if (flags & 0x60) {
            dv = g_40ADE0.v;
        }
        ((CSlotCar *)this)->Func_125100(flags, amount, &CVec4(dv));
    }
    {
        ((CStateMachine *)((char *)g_playerFlows + player * sizeof (CPlayerFlow)))->Notify(6, 0);
    }
    ResetPeerStates(&g_netSession);
    ((CCarView *)this)->Func_120800(arg);
    {
        CRacerRumbleBlock *blk = (CRacerRumbleBlock *)((char *)c->m_racer + 0x11F4);
        if (!g_game.IsShowingReplay()) {
            if (blk->m_130 > 0) {
                if ((*(CB3GameMode * *)(0x1B8 + (char *)g_session))->ScoreFlags()) {
                    blk->m_134 = Max(0, blk->m_134);
                }
            } else {
                blk->m_11 = true;
                (*(CB3GameMode * *)((char *)g_session + 0x1B8))->ScoreFlags();
                blk->m_130 = 0;
                blk->m_134 = Max(0, blk->m_134);
                blk->m_138 = CarAt < int > (blk->m_148, 0x10DC);
                blk->m_10 = true;
            }
        }
    }
    if ((char) arg == 0)
        g_breakerState.m_numAwards[slot + 4] = 1;
}

// FUNCTION: 0x00123790 ?CastWheelRay@CVehicle@@
// h1c 92 -> MATCH: the three triangle corners are written as car->list->tris[i].row[k] in the call's arguments. A named
// `tri` pointer let c2 share the loop's +0x200 load and the i * 0x40 offset across the Dot (EAX / EDX stayed live, `ok`
// spilled, this / id in the wrong registers); with the argument form it reloads the list, keeps the offset in memory
// and every home follows (this ESI, id EDI, ok CL). 0x1239C0 171 -> 148 with the `this` home.
// Earlier notes (superseded): (regalloc: frame, ret 0x10, block layout, the Dot/Length
// sequences and the call match; the game homes this/id/i in ESI/EDI/EBX (ours EBX/ESI/EDI), keeps the 0x40 tri offset
// in memory only (ours caches it in EDX, so `ok` spills), and loads the id as xor edx,edx/mov dl/and edx,0xff (ours
// movzx; same unsolved idiom as 0x11FFA0); tried: __stdcall free function (same body), skip flag, locals at the top,
// count re-read in the loop test, tri pointer/CMatrix local, short/ushort/uchar id forms; esc409: score 164 and `this` now arrives on the STACK in ours (ret 0x14; game ESI, ret 0x10): not the driver (HarnessEntry62 removed: no score changes) and not Func_1239C0's CONV_STACK_THIS (removed: no change), so the body decides; the game keeps `ok` in CL, i*0x40 in [esp+0xc], and re-reads [esi+0x200] for the tri pointer where ours reuses cl; esc456: ROOT CAUSE of the stack `this`: ours homed
// `this` in EBX, and a callee-saved param homed in EBX is never passed in a register when the caller is an aligned
// (CVec4-local) function (Func_1239C0); in a call-free-context mini case (build/agent_esc456/mini*.cpp) the same body
// takes `this` in EBX directly. Dropping the `cl` local (every access re-reads car+0x200, as the game's loop does) moves
// `this` to EDI and i to EBX (game's EBX): register `this`, ret 0x10, 164 -> 113, 0x1239C0 594 -> 588. Left: this EDI/id
// ESI (game ESI/EDI), `ok` spilled (game CL), and the tri's car+0x200 re-read that the game does after the Dot (ours
// CSEs it with the loop's load; t/u/v at function scope and an out-of-line Dot did not give the reload; the out-of-line
// Dot did produce the game's `xor edx,edx; mov dl; and edx,0xff; mov edi,edx` id load, so that idiom is regalloc-driven))
// this=ESI, four stack arguments, ret 0x10 (caller 0x123CEF, CVehicle::Func_1239C0).
// Casts top -> bottom through the car's contact triangles (+0x200); keeps the nearest hit (index, distance along the
// segment in metres). While the car is driven (+0x215 in 1..3) only road surfaces (ids 0..20, 0x26) count; a crashed
// car ignores triangles facing away from its up row. Surface 0x26 sets the part state's +0x324 to 0.2.
bool CVehicle::CastWheelRay(const CVec4 *top, const CVec4 *bot, int *idx, float *dist)
{
    CVehicle *car = this;
    char st = CarAt<char>(car, 0x215);
    bool driven = st == 1 || st == 2 || st == 3;
    CVec4 seg[2];
    seg[0] = *top;
    seg[1] = *bot;
    *dist = 999.0f;
    *idx = -1;
    for (int i = 0; i < CarAt<CContactList *>(car, 0x200)->count; i++) {
        int id = ((const CSurfaceId *)CarAt<CContactList *>(car, 0x200)->ids)[i].Type();
        bool ok = !driven || CarAt<char>(car, 0x210) || id == 0x26 || (id >= 0 && id <= 0xB) || (id >= 0xC && id <= 0x14);
        if ((!CarAt<char>(car, 0x210) || !(CarAt<CContactList *>(car, 0x200)->tris[i].row[3].Dot(car->m_matrix->row[1]) < 0.25f)) && ok) {
            // each corner is reached through +0x200 again (no local pointer to the triangle: see h1c above)
            float t, u, v;
            if (IntersectSegmentTriangle(seg, &CarAt<CContactList *>(car, 0x200)->tris[i].row[0],
                                         &CarAt<CContactList *>(car, 0x200)->tris[i].row[1],
                                         &CarAt<CContactList *>(car, 0x200)->tris[i].row[2], &t, &u, &v) && t < *dist) {
                *dist = t;
                *idx = i;
            }
        }
        if (id == 0x26) {
            CarAt<float>(CarAt<char *>(car, 0xCC4), 0x324) = g_k3A69B4;
        } else {
            char *ps = CarAt<char *>(car, 0xCC4);
            if (CarAt<float>(ps, 0x324) == g_k3A69B4)
                CarAt<float>(ps, 0x324) = 1.2f;
        }
    }
    CVec4 d = Vec4Sub(*top, *bot);
    *dist *= d.Length();
    return *idx >= 0;
}

struct CRow3                            // the xyz view of a CVec4 row (a triangle normal copied member by member)
{
    float x, y, z;
    CRow3 &operator=(const CRow3 &o) { x = o.x; y = o.y; z = o.z; return *this; }
};
struct SWheelRide                       // a wheel record's ride values (car + 0x870 + w * 0xC0)
{
    float radius;                       // +0x00
    char  pad04[0x24 - 4];
    float restHeight;                   // +0x24
};

// FUNCTION: 0x001239c0 ?Func_1239C0@CVehicle@@
// h1c 171 -> MATCH: CastWheelRay 0x123790 (this=ESI) 148; no `tri` / `cl` / `p` pointer locals: every access goes through
// this->list->tris[i] or this->parts again (148 -> 76), the shadow normal is a memberwise operator= of a 3-float vector
// (the game's fold of .x plus `lea` for .y/.z; a plain struct copy forms the address first: 76 -> 6), radius / rest height read
// through one wheel record pointer (6 -> 0: as car + 0x870 / 0x894 accesses the sum loads +0x894 first in either order).
// Earlier notes (superseded): (w57b 218 -> 171:the surface id is a type/flags union (`union { unsigned short w; struct { unsigned short type : 8, flags : 8; }; } sid`, `b = sid.type`, final test `(char)sid.w == 0x26`): the game's word store into a stack slot, dword read and `cmp byte [slot],0x26` (218 -> 173 -> 171, same view as 0x11AEF0's surf); the up-row select as if/else with a store in each arm (the ternary picked a pointer and loaded once), the ids re-read from a fresh [this+0x200] (218 -> 200 with these two); left: the spill slot ranking (game [ebp-0xc]=ecx wheel loop counter / [-8]=... ours numbered another way), CastWheelRay homes, the segment loop's list/offset registers. Earlier w49ac 219 -> 218: the hit's normal copy `*(CRow3 *)(p + 0x490) = *(const CRow3 *)&tri[3]` (a 12-byte struct copy: the game's `mov esi,[edx]; mov [eax],esi` x3 through two pointers, not three float stores); the game also RE-READS the list in the hit arm (`mov edx,[ecx+0x200]; mov eax,[edx+4]; lea edx,[eax+i*0x40+0x30]`): writing that (`CarAt<CContactList *>(this, 0x200)->tris[i].row[3]`) makes the arm identical bar ECX/EAX but scores 226 (380 insns vs 394), so it is not kept; tried w49ac, no gain: CastWheelRay `ok` as int (91 vs 92: dword slot, i*0x40 slot moves) or as if(driven) ok = ... (145), top.y = B + A (same), the loop test through a fresh [this+0x200] read without the tail `cl =` (244). Root of the `ok` spill in CastWheelRay (0x123790): the game keeps `ok` in CL because its Dot block takes EDX/EAX scratch (rule 6 scratch rotation), ours takes ECX; `this` ends in EDI because ours CSEs the [+0x200] list read across the Dot (one this-use fewer than id: w16a rule 1), the game re-reads it after the Dot (EAX was clobbered by `mov eax,[eax+4]`); the three frame spill slots [ebp-4/-8/-0xc] are ranked wm > n > ps in the game, ps > wm > n in ours; earlier w22c 588 -> 219: no `n` local (the game re-reads m_numWheels in every loop test and
// bound), up0 copied first, MaxF/MinF (the inline-asm header helpers) for hi/lo, no `ps` local (the part-state pointer is re-read
// per use), rad/rest read straight from memory in the two Y expressions (no register locals), the state-2 droop as a CVec4
// temp (zero + .y) added with Vec4Add, topY/botY [6] (slot order of the game's frame), the ray direction length as
// dir.Length() (CVec4's inline sqrt, not Sqrt(Dot)), the id range test with its `b >= 0` halves, `best = 1000` before the segment,
// the segment end from m_matrix->row[3].y; left: CastWheelRay 0x123790 takes `this` in EDI in ours (game ESI) so the wheel
// pointer is ESI/EDI swapped function-wide, the three spill slots [ebp-4/-8/-0xc] are numbered the other way round, the id is
// a word stack local in the game (mov [ebp-8],dx; mov eax,[ebp-8]; cmp byte [ebp-8],0x26); tried: if/else for the up-row select
// (shape matches the game but 384 > 369), chained topY[w] = top[w].y = .. (311), dist/idx declaration order (0))
// Draft from the disassembly, harness-visible since p563.
// Wheel ground contacts: keeps last frame's position/contact (+0x850/+0x860), casts each wheel from the top of its
// travel to full droop (CastWheelRay); a hit stores the contact point, normal (the car's up row on steep triangles),
// surface id and the compressed height +0x884, a miss hangs the wheel. Then a 30 m drop probe under the car for the
// shadow (part state +0x490 normal, +0x49C height).
void CVehicle::Func_1239C0()
{
    CONV_STACK_THIS();      // this on the stack, ret 4 (as the old stand-in; keeps the callers' matches)
    char *c = (char *)this;
    CVec4 up0 = m_matrix->row[1];
    for (int w = 0; w < m_numWheels; w++) {
        *(CVec4 *)(c + 0x850 + w * 0xC0) = *(CVec4 *)(c + 0x820 + w * 0xC0);
        *(CVec4 *)(c + 0x860 + w * 0xC0) = *(CVec4 *)(c + 0x830 + w * 0xC0);
    }
    // A car has up to six wheels (+0x820 + w*0xC0 ends at +0xCA0; trucks have 6). The game's frame holds top[6] at
    // ebp-0x140, bot[6] at ebp-0xE0, topY[6] at ebp-0x78, botY[6] at ebp-0x58 (w22c: [6], not [8], reproduces the game's slot order). With [4] here a crashed six-wheel
    // truck wrote top[4]/top[5] over the saved EBP and the return address (round 71: ret into a float at race+150).
    CVec4 top[6], bot[6];
    float topY[6], botY[6];
    for (int w = 0; w < m_numWheels; w++) {
        const CMatrix *wm = CarAt<CMatrix *>(this, 0xCC8 + w * 4);
        top[w] = wm->row[3];
        bot[w] = top[w];
        float travel = w < 2 ? CarAt<float>(this, 0xCAC) : CarAt<float>(this, 0xCBC);
        const SWheelRide *ride = &CarAt<SWheelRide>(this, 0x870 + w * 0xC0);
        top[w].y = ride->radius + ride->restHeight;
        bot[w].y = ride->restHeight - travel * 0.75f - ride->radius;
        topY[w] = top[w].y;
        botY[w] = bot[w].y;
        if (CarAt<char *>(this, 0xCC4)[0x4AC + w] == 2) {
            CVec4 droop;
            droop.v = _mm_setzero_ps();
            droop.y = CarAt<float>(this, 0x870 + w * 0xC0) * 0.25f;
            bot[w] = Vec4Add(bot[w], droop);
        }
    }
    TransformPointsInline(m_matrix, top, top, m_numWheels);
    TransformPointsInline(m_matrix, bot, bot, m_numWheels);
    float hi = MaxF(topY[1], topY[m_numWheels - 1]);
    float lo = MinF(botY[1], botY[m_numWheels - 1]);
    CVec4 dir = up0 * (0.0f - (hi - lo));
    for (int w = 0; w < m_numWheels; w++) {
        char *W = c + 0x820 + w * 0xC0;
        int idx;
        float dist;
        if (CarAt<char *>(this, 0xCC4)[0x4AC + w] != 3 && CastWheelRay(&top[w], &bot[w], &idx, &dist)) {
            W[0xB3] = 1;
            if (CarAt<CContactList *>(this, 0x200)->tris[idx].row[3].y < g_k3A69B4)
                *(CVec4 *)(W + 0x20) = m_matrix->row[1];
            else
                *(CVec4 *)(W + 0x20) = CarAt<CContactList *>(this, 0x200)->tris[idx].row[3];
            CSurfaceId sid = ((const CSurfaceId *)CarAt<CContactList *>(this, 0x200)->ids)[idx];
            int b = sid.Type();
            if ((b >= 0 && b <= 0xB) || (b >= 0xC && b <= 0x14) || sid.Type() == 0x26)
                *(CSurfaceId *)(W + 0xB0) = sid;
            float len = dir.Length();
            *(CVec4 *)(W + 0x10) = MvpAdd(top[w], dir * (dist / len));
            *(float *)(W + 0x64) = (topY[w] - dist) + *(float *)(W + 0x50);
        } else {
            float r = *(float *)(W + 0x50);
            W[0xB3] = 0;
            W[0xB4] = 0;
            *(CVec4 *)(W + 0x10) = Vec4Sub(*(CVec4 *)W, m_matrix->row[1] * r);
            *(CVec4 *)(W + 0x20) = m_matrix->row[1];
        }
    }
    CarAt<unsigned short>(this, 0x1160) = CarAt<unsigned short>(this, 0x8D0);
    float best = 1000.0f;
    CVec4 seg[2];
    seg[0] = m_matrix->row[3];
    seg[1] = seg[0];
    seg[1].y = m_matrix->row[3].y - 30.0f;
    CarAt<float>(CarAt<char *>(this, 0xCC4), 0x49C) = 9999.0f;
    for (int i = 0; i < CarAt<CContactList *>(this, 0x200)->count; i++) {
        float t, u, v;
        if (IntersectSegmentTriangle(seg, &CarAt<CContactList *>(this, 0x200)->tris[i].row[0],
                                     &CarAt<CContactList *>(this, 0x200)->tris[i].row[1],
                                     &CarAt<CContactList *>(this, 0x200)->tris[i].row[2], &t, &u, &v) && t < best) {
            best = t;
            CarAt<float>(CarAt<char *>(this, 0xCC4), 0x49C) = t * 30.0f;
            CarAt<CRow3>(CarAt<char *>(this, 0xCC4), 0x490) =
                *(const CRow3 *)&CarAt<CContactList *>(this, 0x200)->tris[i].row[3];
            CarAt<unsigned short>(this, 0x1160) = (unsigned short)CarAt<CContactList *>(this, 0x200)->ids[i];
        }
    }
    CarAt<char>(this, 0x1352) = 1;
}


// Func_123FD0 0x123FD0 (annotated below SuspensionStep). Suspension and wheels. Per wheel on the ground (+0x8D3): a spring/damper force along the contact normal from the
// compression (stiffness +0xCA8/+0xCB8, damping +0xCA4/+0xCB4, travel +0xCAC/+0xCBC; the velocity term divides by
// 1.2 * dt when the 0x4D617E flag is set), penetration below a quarter of the travel pushes the car out (+0x130,
// averaged) and becomes a contact impulse along the car's up row (0x106720, averaged over the hit wheels); a crashed
// car's hard front-wheel landing (impulse > 2000) feeds the part-damage object at +0xCC4 +0x300 (0x12C670, 0x12E450,
// AddHit 0x12F9B0, 0x12E4D0); a crashed car's tyres drag against the direction of travel (0x1248EA). Airborne
// wheels droop. Then each wheel's spin and its model matrix (front wheels steered by +0x1164 degrees, state-2
// wheels tilted 20 degrees about z, then scaled).
// The game calls CVec4 operator*= 0x115C0, Normalise 0x11640, Length 0x13C10, Dot 0x13C60, operator= 0x116A0,
// operator*=(CVec4) 0x328B0 and IsNearZero 0x3B060 out of line here, but expands `v * s` and the Dot after the loop.
#include "physics/partfx.h"         // CPartDyn / CPartFx (the part-damage object at +0xCC4 +0x300), AddHit
#include "render/water.h"           // NormaliseLook 0x40AE0
// The spin/scale view of a wheel record (c + 0x878 + w * 0xC0): member accesses keep the record pointer as the loop's
// induction pointer (raw `pf[5]` float indexing made the compiler walk pf + 0x14 instead).
struct CWheelSpin
{
    float angle;                // +0x00 spin angle (radians, wrapped to +-100 turns)
    float rate;                 // +0x04 spin rate
    int   hub;                  // +0x08 copied into the wheel matrix (+0x34)
    float unk0C, unk10;
    float scaleY;               // +0x14
    float scaleX;               // +0x18
    char  pad1C[0x5B - 0x1C];
    char  locked;               // +0x5B
    char  pad5C[0xC0 - 0x5C];
};
// The sine as the game computes it: P(x2) * (x2 * x) + x (0x124C3F, 0x124DF4). (m43y: `x` by reference in one of the helpers turns a tie of symbol
// numbers in SuspensionStep the right way round, the operands of `dt * rate` at 0x124D73; all by value scores 2.)
static inline float SinSeries(float x2, const float &x)
{
    return (((((x2 * 1.589691e-10f - 2.505076e-08f) * x2 + 2.7557314e-06f) * x2 - 0.0001984127f) * x2
             + 0.008333334f) * x2 - 0.16666667f) * (x2 * x) + x;
}
static inline float WheelSinPoly(float x)
{
    return SinSeries(x * x, x);
}
// m43y: the steering angle is read by value from a vector member, so the square multiplies one copy by itself (`mulss xmm0,xmm0` at 0x124C3B), as in
// 0x1792F0 and 0x117520. A plain float gives `mulss xmm0,xmm1`.
static inline float SteerSin(float angle)
{
    CVec4 v;
    v.z = angle;
    return SinSeries(v.GetZ() * v.GetZ(), angle);
}
extern bool g_fe_4D617E;                // 0x004D617E (frame-time flag: the suspension velocity divides by 1.2 * dt)
extern CVec4 g_debrisScaleA;            // 0x0040AF40 (also declared in src/physics/physics_002.cpp)
extern CVec4 g_debrisScaleB;            // 0x0040AF50
struct CWheelBlock { char b[0xC0]; };       // one wheel record (this + 0x820 + w * 0xC0)
// m43x: SpawnDebrisPiece 0x12FA40 (src/physics/physics_002.cpp) as the game expands it in SuspensionStep: the same statements. The constants of the
// call fold the piece class test (`c`, 6..10) and the parts for `one` != 2.
static __forceinline void SpawnDebrisPieceInl(SPartPoseDyn *damage, int c, CPartDyn *D, CVehicle *car, SPartOwner *def, unsigned __int64 id,
                                              int two, int one, const CVec4 *at, const CVec4 *dir, float dist, bool one2)
{
    D->m_pose = damage;
    if (!damage)
        return;
    D->m_owner = def;
    if (!def)
        return;
    D->m_model = (SPartModelDyn *)D->m_owner->m_40;
    if (!D->m_model)
        return;
    if (0.0f >= dist)
        return;
    if (CarAt<char>(D, 0x46) && one == 2)
        return;
    CVec4 d;
    d.v = dir->v;
    d.Normalise();
    if (dist < 1500.0f && d.y > 0.9f) {
        d *= dist;
        d.y = 0.0f;
        dist = d.Length();
        if (IsNearZero(dist))
            return;
        d.Normalise();
    }
    float height = *(float *)((char *)def->m_40 + 0xE88) - *(float *)((char *)def->m_40 + 0xE98);
    if (c >= 6 && c <= 10) {
        CarAt<int>(D, 0x38) = 3;
    } else {
        if (height > 5.5f)
            CarAt<int>(D, 0x38) = 1;
        else
            CarAt<int>(D, 0x38) = 0;
        if (id == 0x7704283867D5A000ui64 || id == 0x7704283867FCB000ui64 || id == 0x770428386823C000ui64
            || id == 0x7704283866EE2E00ui64 || id == 0x790798FBA1422A00ui64)
            CarAt<int>(D, 0x38) = 1;
        else if (id == 0x77042838671E0800ui64)
            CarAt<int>(D, 0x38) = 2;
    }
    CarAt<int>(D, 0x3C) = two;
    CarAt<int>(D, 0x40) = one;
    D->m_17c = dist;
    CarAt<CVehicle *>(D, 0x1C) = car;
    CarAt<unsigned __int64>(D, 0x8) = id;
    CarAt<int>(D, 0x188) = 0;
    // case 1 and default are separate labels with the same body: the game keeps the `dec; je` test for 1 (0x1245DE; esc492)
    switch (CarAt<int>(D, 0x38)) {
    case 1:
        D->m_17c *= 0.00015625f;
        break;
    case 2:
        D->m_17c *= 0.00020833334f;
        break;
    case 0:
        D->m_17c *= 0.0003125f;
        break;
    default:
        D->m_17c *= 0.00015625f;
        break;
    }
    if (CarAt<char>(D, 0x46))
        D->m_17c *= 1.5f;
    const CMatrix *om = (const CMatrix *)D->m_owner;
    CMatrix inv;
    inv.row[0].v = om->row[0].v;
    inv.row[1].v = om->row[1].v;
    inv.row[2].v = om->row[2].v;
    inv.row[3].v = om->row[3].v;
    NormaliseLook(&inv);
    D->m_140 = TransformPoint(inv, *at);
    *(CVec4 *)D->m_150 = TransformDirection(inv, d);
    for (int i = 0; i < CarAt<signed char>(D->m_owner->m_40, 0xC); i++)
        D->m_160[i] = D->m_pose->m_f90[i];
    if (D->m_17c > 5.0f)
        D->Func_12C670(D->m_17c);
    CVec4 *hd = (CVec4 *)D->m_150;
    if (D->Func_12E450()) {
        CarAt<float>(D, 0x17C) = CarAt<float>(D, 0x24) * D->m_17c;
    } else {
        float mag17c = D->m_17c;
        hd->v = _mm_mul_ps(hd->v, _mm_load1_ps(&mag17c));
        if (CarAt<char>(D, 0x46))       // a push per arm (0x124776 / 0x12477D)
            *hd *= g_debrisScaleB;
        else
            *hd *= g_debrisScaleA;
        if (1.52587890625e-05f > D->m_17c)      // esc630: 1/65536 (0x384208 = 0x37800000, read at 0x124787); was 0.01f
            return;
        if (IsNearZero(*hd))
            return;
        hd->Normalise();
        if (CarAt<int>(D->m_model, 0xAC0)) {
            ((CPartFx *)D)->NearestParts(&D->m_140, (char *)&D->m_184, (char *)&D->m_185, &D->m_178);
            D->Func_12F8E0(D->m_184);
            D->Func_12F8E0(D->m_185);
        }
    }
    if (CarAt<float>(D, 0x24) <= 1.0f)
        CarAt<float>(D, 0x24) = 3.0f;
    D->m_17c *= 0.0125f;
    D->m_17c = ClampF(D->m_17c, 0.0f, 1.0f);
    D->m_180 = D->m_17c;
    if (!one2) {
        float lim = g_frameTime * 20.0f;
        if (D->m_17c > lim) {
            AddHit(D->m_150, D, &D->m_140, D->m_17c - lim);
            D->m_17c = lim;
        }
    }
    D->Func_12E4D0();
}
__forceinline void CVehicle::SuspensionStep(float dt)
{
    char *c = (char *)this;
// i7v: the wheel record (its contact normal at +0x840) is indexed at every use, no walked pointer (372 -> 357)
#define N ((char *)&((CWheelBlock *)((char *)this + 0x840))[w])
#define y0 (*(float *)(N + 0x40))
#define y1 (*(float *)(N + 0x44))
#define pos (*(CVec4 *)(N - 0x20))
    int w;                              // m12v: one counter for all three wheel loops (one stack slot in the game)
    int hits = 0;
    CVec4 sumN;
    sumN.x = 0.0f;
    sumN.y = 0.0f;
    sumN.z = 0.0f;
    int pen = 0;
    CVec4 zAxis;                        // the state-2 wheel tilt axis
    zAxis.x = 0.0f;
    zAxis.y = 0.0f;
    zAxis.z = 1.0f;
    CVec4 imp[6];                       // one per wheel, up to six (see Func_1239C0)
    CVec4 lp;                           // the wheel mount, lifted to the spring's top (both loops)
    CMatrix t;                          // the wheel model's scale (last loop)
    if (m_numWheels <= 0)
        return;
    const CVec4 *up = (m_matrix ? m_matrix : 0)->row + 1;   // the fold takes a scratch register (EAX / ECX / EDX rotation)
    for (w = 0; w < m_numWheels; w++) {
        CVec4 &nrm = *(CVec4 *)N;
        N[0x92] = 0;
        N[0x94] = 0;
        if (CarAt<char *>(this, 0xCC4)[0x4AC + w] == 3)
            continue;
        float rest = *(float *)(N + 0x54);
        float k, travel, damp;
        if (w < 2) {
            k = CarAt<float>(this, 0xCA8);
            travel = CarAt<float>(this, 0xCAC);
            damp = CarAt<float>(this, 0xCA4);
        } else {
            travel = CarAt<float>(this, 0xCBC);
            k = CarAt<float>(this, 0xCB8);
            damp = CarAt<float>(this, 0xCB4);
        }
        if (N[0x93]) {
            int doImp = 0;
            N[0x92] = 0;
            if (y1 - y0 > 0.12f)
                N[0x92] = 1;
            float comp = rest - y1;
            if (travel * 0.25f > comp) {
                float p = travel * 0.25f - comp;
                comp = travel * 0.25f;
                y1 = rest - travel * 0.25f;
                if (CarAt<float>(this, 0xBC) > 1.0f || !CarAt<char>(this, 0x210))
                    doImp = 1;
                if (p > 0.001f) {
                    lp = nrm * p;       // the game stores the product in lp's slot (0x1241D4)
                    sumN = Vec4Add(sumN, lp);
                    pen++;
                }
            } else if (CarAt<char>(this, 0x210) && comp > travel * 0.75f) {
                comp = travel * 0.75f;
            }
            float x = comp - travel;
            float dy = y1 - y0;
            float vel;
            if (g_fe_4D617E)
                vel = dy / (dt * 1.2f);
            else
                vel = dy / dt;
            y0 = y1;
            float ycur = y0;
            {
                lp.v = CarAt<CMatrix *>(this, 0xCC8 + w * 4)->row[3].v;
                lp.y = ycur;
                pos = TransformPoint(*m_matrix, lp);
            }
            float F = (0.0f - x * k) + vel * damp;
            CVec4 f = nrm * F;
            if (CarAt<char>(this, 0x210)) {
                // 0x1242E5: a wreck's spring gives way when deeply compressed: above half of the usable travel
                // (0.75 * travel) the force is scaled by (1 - t) * 2 (mvploop88).
                float t = comp / (travel * 0.75f);
                if (t > 0.5f)
                    f *= (1.0f - t) * 2.0f;
            }
            CarAt<CVec4>(this, 0xF0) = Vec4Add(CarAt<CVec4>(this, 0xF0), f);
            CVec4 tq;
            ((CCarEntity *)this)->TorqueAt(tq, pos, f);
            CarAt<CVec4>(this, 0x100) = Vec4Add(CarAt<CVec4>(this, 0x100), tq);
            N[0x94] = 0;
            if (doImp) {
                CVec4 v;
                v.v = ((CPlayerCar *)this)->VelocityAt(&pos).v;
                // esc490 behaviour fix: the impulse normal is the car's up row (ECX = [esp+0xa4] = m_matrix + 0x10
                // at 0x1243AD), not the wheel's contact normal.
                float j = Func_106720((CImpulseBody *)this, up, &pos, &v, 0.0f, &imp[w]);
                if (j > 0.0f) {
                    N[0x94] = 1;
                    hits++;
                    // 0x1243DB: a crashed car's hard landing on a front wheel damages the parts (esc490: was left out).
                    if (CarAt<char>(this, 0x210) && CarAt<char>(this, 0x215) == 1 && w < 2 && j > 2000.0f) {
                        unsigned __int64 id = *(unsigned __int64 *)(CarAt<char *>(this, 0x13F4) + 0x1970);
                        SpawnDebrisPieceInl(CarAt<SPartPoseDyn *>(this, 0xCC4), 0, (CPartDyn *)(CarAt<char *>(this, 0xCC4) + 0x300), this,
                                            CarAt<SPartOwner *>(this, 0xCC0), id, 2, 2, &pos, &nrm, j * 0.5f, false);
                    }
                }
            }
            // 0x1248EA: the wreck's tyre friction (mvploop88). A crashed car (+0x210) whose wheels are not all gone
            // (+0x116B clear) and that is moving faster than 0.1 gets, per wheel on the ground, an impulse against its
            // direction of travel at the wheel's contact point (+0x830): -0.75 * mass * wheels * (|lateral| + 1),
            // halved for a car not driven (+0x215 not 1..3) unless the damage block's +0x101B is set.
            char st2 = CarAt<char>(this, 0x215);
            bool drv = st2 == 1 || st2 == 2 || st2 == 3;
            if (CarAt<char>(this, 0x210) && !CarAt<char>(this, 0x116B)) {
                *(int *)(N + 0x58) = 5;
                if (CarAt<float>(this, 0xBC) > 0.1f) {
                    CVec4 *cp = (CVec4 *)(N - 0x10);
                    CVec4 dirv;
                    dirv.v = ((CPlayerCar *)this)->VelocityAt(cp).v;
                    dirv.Normalise();
                    float lat = dirv.Dot(m_matrix->row[0]);
                    // float literals in double arithmetic: fadd/fmul dword (0x1249AB, 0x1249C2)
                    float s = (float)((fabs(lat) + 1.0f) * CarAt<float>(this, 0x1F0) * (int)m_numWheels * -0.75f);
                    dirv *= s;
                    if (!drv && !CarAt<char>(CarAt<char *>(this, 0xCC4), 0x101B))
                        dirv *= 0.5f;
                    ((CCarEntity *)this)->ApplyImpulse(dirv, *cp);
                }
            }
        } else {
            float maxd = travel * 0.75f;
            y0 = rest - maxd;
            float fr = ClampF(1.0f - travel / (rest - y0), 0.0f, 1.0f);
            float lo = travel * 0.25f;
            y0 = y0 - fr * k * dt * dt * dt;
            float d = rest - y0;
            if (lo > d)
                y0 = rest - lo;
            else if (d > travel * 0.75f)
                y0 = rest - travel * 0.75f;     // (written out: the game computes the difference again, 0x124A8B)
            lp.v = CarAt<CMatrix *>(this, 0xCC8 + w * 4)->row[3].v;
            lp.y = y0;
            pos = TransformPoint(*m_matrix, lp);
        }
    }
    if (pen > 0)
        CarAt<CVec4>(this, 0x130) = Vec4Add(CarAt<CVec4>(this, 0x130), sumN * (1.0f / (float)pen));
    if (hits > 0) {
        CVec4 upr;
        upr.v = m_matrix->row[1].v;
        float d = CarAt<CVec4>(this, 0x110).Dot(upr);
        upr *= d;
        CarAt<CVec4>(this, 0x110) -= upr;
        for (w = 0; w < 4; w++) {
            CVec4 &force = imp[w];          // m43x: named first, the game steps this pointer first (0x124C18)
            char *W = c + 0x820 + w * 0xC0;
            if (W[0xB4]) {
                force *= 1.0f / (float)hits;
                ((CCarEntity *)this)->ApplyForce(force, *(CVec4 *)W);
            }
        }
    }
    float s = SteerSin(CarAt<float>(this, 0x1164) * -0.017453292f);
    float cs = Sqrt(MaxF(0.0f, 1.0f - s * s));
    for (w = 0; w < m_numWheels; w++) {
        // h18v: indexed from the car at every use, no wheel pointer local (494 -> 465)
#define pf (&((CWheelSpin *)(c + 0x878))[w])
        if (CarAt<char *>(this, 0xCC4)[0x4AC + w] == 3)
            continue;
        char st = CarAt<char>(this, 0x215);
        bool driven = st == 1 || st == 2 || st == 3;
        if (CarAt<char>(this, 0x210) || !driven) {
            pf->rate *= 0.99f;
            if (pf->locked)
                pf->rate *= 0.8f;
        }
        pf->angle += dt * pf->rate;
        float a = pf->angle;
        if (a > 628.31854f)
            pf->angle = a - 628.31854f;
        else if (-628.31854f > a)
            pf->angle = a + 628.31854f;
        float r = pf->angle;
        r = r - (float)(int)(r * 0.15915494f) * 6.2831855f;
        if (r > 3.1415927f)
            r -= 6.2831855f;
        float sa = WheelSinPoly(r);
        float ca = MaxF(0.0f, 1.0f - sa * sa);
        ca = Sqrt(ca);
        if (fabs(r) > 1.5707964f)
            ca *= -1.0f;
        float sy = s, cy = 1.0f;
        if (w < 2)
            cy = cs;
        else
            sy = 0.0f;
        CMatrix *wm = CarAt<CMatrix *>(this, 0xCC8 + w * 4);
        CVec4 sc;
        if (w & 1) {                    // m43y: each arm sets the whole vector (the right wheels mirrored); VC joins the equal beginnings
            sc.x = pf->scaleX;
            sc.y = pf->scaleY;
            sc.z = 0.0f - pf->scaleY;
        } else {
            sc.x = pf->scaleX;
            sc.y = pf->scaleY;
            sc.z = pf->scaleY;
        }
        CVec4 *r0 = &wm->row[0];        // i3v: through row pointers the stores keep the source order, as in the game
        CVec4 *r1 = &wm->row[1];
        CVec4 *r2 = &wm->row[2];
        r0->x = cy;
        r0->y = 0.0f;
        r0->z = sy;
        r1->x = 0.0f - sy * sa;
        r1->y = ca;
        r1->z = cy * sa;
        r2->x = 0.0f - sy * ca;
        r2->y = 0.0f - sa;
        r2->z = cy * ca;
        CarAt<int>(wm, 0x34) = pf->hub;
        // 0x124F53 (esc490: was left out): a state-2 wheel is tilted 20 degrees about z.
        if (CarAt<char *>(this, 0xCC4)[0x4AC + w] == 2) {
            CMatrix rot;
            rot = CMatrix::Rotation(zAxis, 20.0f);
            *wm = rot * *wm;
        }
        t.row[0].v = g_vecX.v;
        t.row[1].v = g_vecY.v;
        t.row[2].v = g_vecZ.v;
        t.row[3].v = g_vecOrigin.v;
        t.row[0].x = sc.x;
        t.row[1].y = sc.y;
        t.row[2].z = sc.z;
        CMatrix scaled = t * *wm;
        *wm = scaled;
        CarAt<int>(CarAt<char *>(this, 0xCC4), 0x4E8 + w * 4) = *(int *)&pf->rate;
    }
#undef pf
#undef N
#undef y0
#undef y1
#undef pos
}

// m12v 338 -> 332: one counter for the wheel loops and the push product in lp. i7v 372 -> 349: indexed wheel records, `dy` named for both
// velocity arms, the up row through a null fold, comp set before y1. (m43x: what both notes listed as left followed from the landing block.)
// FUNCTION: 0x00123fd0 ?Func_123FD0@CVehicle@@QAEXM@Z (MATCH m43y: 475 -> 23 with the landing block as SpawnDebrisPiece 0x12FA40 expanded (SpawnDebrisPieceInl, m43x), 0 with SteerSin and the wheel's scale set as a whole in each arm. Older: m2v 345 -> 338: the harness links the real body of 0x12F8E0, which keeps ECX; i3v 407 -> 372: the last loop's matrix written through row pointers, m_17c clamped in place, `ca` in two steps (240 climbed forms; sumN's product in lp's slot is right for the code but moves the slots: 94.5 against 87.6 on the climb's measure; `bool doImp` fixes many slots but the game stores an int). h18v 555 -> 407 (link 528 -> 377): the spin records indexed at each use, the final wheel product copied from its own matrix, 0.25f / 0.75f of the travel written out where they are used again, the impulse's up part as `upr *= d; m -= upr`. Left: sumN's product in lp's slot (0x1241D4; that form alone moves the 0x40 slot, 431), two extra low scalar slots in ours, the N set-up after the loop test. h11v 616 -> 555: the scale matrix t at function scope (its slot is above the wheel loop's), `imp[w] *= ..`, `force -= upr * upr.Dot(force)`, `sumN += nrm * p`, travel * 0.25f written at each use, the part record's id stored after its car; a local for y0 in the airborne arm scores 546, but the game stores y0 at each step. Left: `lea edi,[ebx+0x840]` after the loop's second trip test (N computed from w inside the loop: 598), XMM order of rest / travel / comp; w53c 650 -> 616 (insns 943 of 938, skeleton diff 45, frame 0x2e4 = the game's): BEHAVIOUR FIX: the per-wheel flag bytes are N[0x92] (bump) / N[0x93] (contact) / N[0x94] (impulse) = this + 0x8D2..0x8D4 as the game (the draft wrote N[0x72..0x74] = this + 0x8B2.., 650 -> 619); `lp = nrm * p; sumN = Vec4Add(sumN, lp)` now reproduces the game's product store into lp's slot (619 -> 609; it scored worse in w48b before the flag fix); AddHit stand-in clobbers exactly XMM0/XMM1/EAX/ECX/EDX (xmmclobber.py MORE!: the game keeps `lim` in XMM2 across AddHit, ours spilled it; the region now matches, the score rises 609 -> 616 only because the freed slot shifts the slot numbering of the later rows); tried and reverted: `up` declared before N (620, no change), `depth` / `comp` split into two variables (626); left: xmm numbering (game rest/travel/comp = xmm1/xmm2/xmm3 and entry zero/one = xmm4/xmm5, ours xmm2/xmm3/xmm1 and xmm5/xmm6: comp wins the first XMM register in ours; the airborne arm then CSEs `rest - maxd` in xmm1 where the game recomputes it and stores y0 once at the join), `lea edi,[ebx+0x840]` after the loop's second zero-trip test, scalar slot ranks (game wm-IV slot 9 refs / N 8, ours 5 / 9); w48b 797 -> 650 (insns 943 of 938, frame 0x2e4 = the game's): the six part-damage callees (0x12C670 this=EAX, 0x12E450 this=ESI, 0x128A20 this=EDI, 0x12F8E0 type=EAX this=ECX, 0x12F9B0 dir=EDI hits=ESI, 0x12E4D0 this=EAX; all aligned but 0x12E450) and NormaliseLook 0x40AE0 were opaque cdecl calls in the harness (conv lines UNRES-REGS): stand-ins with the game's conventions in harness/vehicle/playercarrumble.callees.cpp, 797 -> 660; `CVec4 lp` at function scope for both wheel loops (the game's two TransformPoint arguments share one slot: frame 0x2f4 -> 0x2e4, 660 -> 655); `N = this + 0x840` declared after the early return (the prologue now matches, 650); tried and reverted: `lp = nrm * p; sumN = Vec4Add(sumN, lp)` reproduces the game's dead product store `movaps [esp+0x50], xmm1` (insns 942) but scored 663 and reuses a vector for two things; left: the game's `lea edi,[ebx+0x840]` sits after the loop's second zero-trip test (a compiler-made induction pointer; our explicit N is set before it), slot order of dir (game S=0x34) and lp (0x44), xmm numbering of rest/travel/comp (game xmm1/xmm2/xmm3, ours xmm2/xmm3/xmm1) and the zero/constant registers (xmm4/xmm5 vs xmm5/xmm6); older: w12c 1064 -> 801 (938 insns = the game's 938): the wheel loop walks an explicit pointer (`char *N = c + 0x840; ... w++, N += 0xC0`) so the induction pointer is nrm exactly (a compiler-made one picked the most-referenced field's address: y0/y1/pos), y0/y1/pos are macros over N (a named `float &y0` is an address value and became the candidate; 968), `float ycur = y1; y0 = ycur; lp.y = ycur` (float copy through xmm0, not an int mov: 897), the debris `hd` scale as `_mm_mul_ps(hd.v, _mm_load1_ps(&t))` (the header operator* call was out of line there: 882), ClampF for the two [0,1] clamps (822), `sumN` store before `pen++` (820), `wm` loaded before the scale locals (809), `p = lo - comp; comp = lo; y1 = ...` order (801); left: register permutation (game this=EBX, wheel pointer EDI, part object ESI; ours ESI/EBX/EDI: ~700 of the remaining rows are that and the displacements/frame slots that follow), frame 0x2f4 vs 0x2e4, the product temp `[esp+0x50]` the game stores before the sumN add, the loop-entry `jmp` over the alignment pad, the 2nd wheel loop's IV (game pf = c+0x878, ours exact pf with EBX); earlier w4c 1080 -> 1064: y0/y1 addressed from the wheel normal (`(char *)&nrm + 0x40/0x44`) moves the loop pointer from W+0x60 to W+0xB2 (the game's is nrm = W+0x20); all W[] fields through nrm (1078), bool/CONV_EXPOSE doImp (1094/1089: the game keeps doImp in a byte stack slot [esp+0x1b] and this in EBX, ours in a register and ESI) are worse; esc493 1134 -> 1119: operator*=(CVec4) 0x328B0 now has the game's convention (aligned, o pushed, ret 4) because the harness gives it a second caller (playercarrumble.callees.cpp HarnessDebrisScale, SpawnDebrisPiece's site shape), so the debris-scale argument is the game's push per arm; esc492 1143 -> 1134: float literals in the tyre-drag double expression give the game's fadd/fmul dword + fimul, case 1 and default as separate labels give its dec/je chain; open: operator*=(CVec4) 0x328B0 convention DIFF in this harness (game: aligned frame, o on the stack, ret 4; ours: o in EDX, caller-pop), so the debris-scale push stays a select; esc490 2467 -> 1139: rewritten from the disassembly (body = SuspensionStep above); left: frame 0x314 vs 0x2e4 (the game shares slots between the landing block's inverse matrix and the wheel loop's rotation, and returns T * wm into imp's dead slot 0x250), this in ESI where the game has EBX (wheel pointer EDI, part object ESI), `fild; fmulp` where the game has `fimul`, the debris-scale push selected into EAX, the switch compared against the CSE'd 2)
// The game's this is on the stack (ret 8) but loaded once into EBX. CONV_STACK_THIS's dead asm pins `this` in memory
// for the whole function (every use re-read [ebp+8]: 1439); with the body in a forceinline member the pinned `this`
// is read once into a register (1139) and the callers keep their MATCH (without the pin it arrives in EAX and
// 0x11FC10 / 0x11C490 lose theirs).
void CVehicle::Func_123FD0(float dt)
{
    CONV_STACK_THIS();
    SuspensionStep(dt);
}

// (mvploop20: round 19's ScoreUpdate 0x1935F0 stand-in is replaced by the MVP draft in src/score/score.cpp.)

// mvploop27: the round-19 stand-in here reported "no body contact", so the car drove straight through walls and
// barriers and fell off the edge of the collision mesh (round 24 r3: y -561 at 380 s). This is the MVP draft.
#define g_racerSlots73A1A8 IN_OBJECT(g_world, 0x12b7a8, char (*)[])       // 0x0073A1A8 racer pointers
#define g_racerSlotObjs64B38C IN_OBJECT(g_world, 0x3c98c, char (*)[])     // 0x0064B38C g_racerSlots[i].m_object (stride 0x30)
// The session mode's vtable as an interface with no definitions (slot 25 = +0x64: the scrape/contact event).
struct CMvpModeSlots
{
    virtual void S0(); virtual void S1(); virtual void S2(); virtual void S3(); virtual void S4();
    virtual void S5(); virtual void S6(); virtual void S7(); virtual void S8(); virtual void S9();
    virtual void S10(); virtual void S11(); virtual void S12(); virtual void S13(); virtual void S14();
    virtual void S15(); virtual void S16(); virtual void S17(); virtual void S18(); virtual void S19();
    virtual void S20(); virtual void S21(); virtual void S22(); virtual void S23(); virtual void S24();
    virtual void S25(int kind, int obj, void *car, float scale);
};
// The crash record 0x11AEF0 builds on its stack for 0x10DD20 (passed in ESI through 0x10DCA0's zeroA).
struct CMvpWallCrash
{
    char kind;          // +0 1
    char b1;            // +1 0
    char pad[2];
    int  surface;       // +4 the contact surface's low byte
    int  z8;            // +8
    int  zC;            // +C
};

// m14v 144 -> 10, m15v 10 -> 0. m15v: the vector copied in front of the +0x194 store is read as `CarAt<CVec4>(c, 0x170)`, not through the
// reference n: both addresses then start from the same base, so the compiler sees they do not overlap and moves the store between the
// loads. Needed as well, each tested alone: the volatile store of the flat count (without it 352), equal arms on the extra triangles'
// count (75) and on the racer's +0x15CC byte (33), the volatile last read (1); the mass in `fr` read through `this` (through c: 6).
// FUNCTION: 0x0011aef0 ?Func_11AEF0@CVehicle@@
// Older notes, from before the match (m9v 144, 15 forms: the volatile store with equal arms on `self`'s count / the racer test / `before` 116-156, with the
// crash arms 242, with a do-while 364; the count stored through equal arms of its address 150-163. m6v unchanged, 53 builds: a volatile store of `acc.countFlat = 0` gives the
// game's single zero and its reloads of the count (116); with the first contact loop as `if (n > 0) do {} while` 100, and `crash` as the
// condition of equal arms on the two reads behind the crash test 94 (not kept). Left: the EAX / ECX / EDX turn from that loop on. i5v 168 -> 144: the contact counter declared first and stored as the
// counts' zero, the self factor of vel.w loaded first. Left: the game uses ONE zero register (ESI, the counter) for the compare
// and the counts, ours EAX and ESI, which rotates EAX/ECX/EDX to the end of the second loop; h18v 168 (link 558 -> 168): the driver's VelocityAt pinned a pointer the real one does not, which hid a crash record declared one scope too deep; ApplyForceCapped takes (point, force); TransformPoint kept a call at the contact point. Before: 189 (w57b: re-examined, no change: the only diff above the first loop is f23a's forwarded zero / ECX-EAX head swap; no struct-aliasing lead as in 0x104E20 since acc escapes through every AddContactTriangle call); f23a: ONE cause for the top of the function: our build forwards the `acc.countFlat = 0` store along the first loop's skip edge (its own `xor eax,eax` zero, kept in EAX to the join after the loop, a load only on the loop-exit path), the game does not (the store takes the shared ESI zero and countFlat is loaded at 0x11B04F and 0x11B0F9); the extra zero is one more scratch temp, which is what pushes the head pointer to ECX and swaps EAX/ECX through both loops. Diagnostic only, not kept: `*(volatile int *)&acc.countFlat = 0` makes every row up to +0x151 equal (156, 722 insns = the game's); left then: n ([self+0x3A50]) EAX / countFlat ECX swapped, the slot groups. No plain form blocks the forwarding: counts stored through a `CContactAccum *` local (all init through it 186, counts only 208), `int count[2]`, long / unsigned / union views (189-214), `__int64` and memset zeroing (189-236), chained or swapped stores (189-190), acc.type = 0 after the counts (186 but `and byte [..],al`), i declared outside or used as the zero (189, 194), `before` read after CONV_EXPOSE (189), self computed after the counts (217); docs/research/batches/f23a.md; w10d 189 (251 -> 189: the extra-triangle surface is a word store through a type/flags union view (247), the -1000 force and the a/b products broadcast named floats from their own stack slots, `_mm_load1_ps(&x)` (220, 189; the game's CVec4 * float t-copies are all stored before either product), the a/b sum in the game's operand order; left: head pointer [edi+0x200] loaded into ECX at the top where the game loads it into EAX after `cmp eax,esi` (the cascade of EAX/ECX swaps through both loops), `xor eax,eax` zero for countFlat where the game shares ESI, the countFlat load hoisted above `test self` (game reloads at the join: 9 bytes, every later jcc operand), slot groups (game rec own slot 0x30, point shares the TransformPoint buffer slot 0x40, imp 0x50, pv shares the VelocityAt buffer 0x70; ours point own 0x30, pv 0x40, rec 0x50, imp 0x70: no declaration/type/reference form moves them), crash bool AL vs CL, vel4.w operand order, the 0x194 store position; tried w10d: stmtsweep (40 moves, 0 gain), self/before/rec/loop forms, do-while, reference-bound point/pv (209), char-array rec, countFlat/countWall init order (190); w7c 251 (253 w4c; the -1000 force through named `mass`/`k` locals: 253 -> 251; left: the game stores both float temps before either multiply, the Dot temp copies (game a: temp 0xc -> local 0x10, b in place) come from MvpAdd's right-to-left argument order evaluating row2*b first, rec shares a slot with the 0x44 object in ours but has its own at the lowest address in the game (S 0x24); the head-pointer load [edi+0x200] is hoisted to ECX at the top, the game loads it after `cmp eax,esi` into EAX and reloads per iteration); w4c 392 -> 253: the first dir.Normalise() is out of line as in the game (per-statement inline_depth(0): 330; it moved this to EAX, so the driver pins the method, this=ECX as at both game callers: 321), pt.y stored through the car (c + 0x164: 313), the surface TYPE byte cleared through a bit-field view (`and byte [esp+0x15c],0`), surf kept in a stack slot (CONV_EXPOSE) and the extra-triangle test written `countFlat > before` (255); left: surf is stored as a dword (game `mov word`), the -1000 force's two float temps (game stores both before either multiply), the a/b Dot temp slots, rec/point/imp/pv slot order (game rec 0x30, point 0x40, imp 0x50, pv 0x70), `w *= k` operand order, crash bool in AL vs CL; tried: stack slot order of rec/imp/pv declarations (347), MvpAdd(row2*b, row0*a) (281) or named products (273), `vel4.w = vel4.w * k`, zero/mode declaration moves, CONV_STACK_ASM(surf) via `mov ax, surf` (312), permuter 480 s: 239 only with an extra copy `c0 = nHi` (not kept); draft from the disassembly, harness-visible since p563; esc183: first VelocityAt .v form 2042 -> 2038, the second (pv) makes it 2046 so it stays a slot read; esc193: driver at the game's inliner thresholds (-inlT57), TransformPoint 0x13CA0 now out of line as in the game: 2038 -> 1798; esc246: ddc's body (one if block, acc.car, MinF, Dot members) 1798 -> 400; best score 400; esc442 (392): the game
// clears only the surface TYPE byte (`and byte ptr [esp+0x15c],0`, read back as a word at 0x11BB74): a bit-field view
// `struct { unsigned short type : 8, flags : 8; }` with `->type = 0` produces that instruction (393, reverted: it lands
// before the game's `mov eax,[edi+0x200]`, which ours hoists to the top as ECX; the game also reuses its zero register
// ESI as the loop counter); the self loop's surf the game keeps in a stack word and pushes from it (`mov word ptr
// [esp+0xc],0x20`): CONV_EXPOSE(surf) stores it as a dword, 405 with the bit-field)
// Body contact: every contact triangle (+0x200 list) and, while the racer is player-driven (racer+0x1920 == 0), the
// car's extra triangles (+0x1590, count +0x3A50, surface 0x20) are clipped against the body box by AddContactTriangle
// 0x11AC30. Flat hits (countFlat) give a side contact: kind 1 at +0x198, point +0x160 (box height 1/3), normal +0x170
// = the horizontal wall direction, the push-out (+0x130) by the smallest box overlap, speed loss, the scrape friction
// (+0x194, applied through +0x110 or ApplyForceCapped 0x1206D0) and the crash test (0x10DCA0). Only wall hits give
// kind 2 with the impulse magnitude in +0x194. Returns the flat count.
int CVehicle::Func_11AEF0()
{
    char *c = (char *)this;
    CMvpModeSlots *mode = *(CMvpModeSlots **)((char *)g_session + 0x1B8);
    // esc246 (ddc body): the work inside one `if (!(flags & 5))` block, acc.car = this, the reserved +0x90
    // vectors zeroed, the flat/wall arms in game order.
    if (!(CarAt<unsigned char>(c, 0x1353) & 5)) {
        int i = 0;                      // i5v: set first and stored as the counts' zero (168 -> 144)
        CContactAccum acc;
        char *racer = CarAt<char *>(c, 0x13F4);
        char *self = (CarAt<int>(racer, 0x1920) != 0) ? 0 : c;
        acc.m = CarAt<CMatrix>(c, 0x70);
        acc.type = 0;
        CVec4 zero;
        zero.v = _mm_setzero_ps();
        acc.sumFlat = zero;
        acc.sumWall = zero;
        acc.nWall = zero;
        acc.nLo = zero;
        acc.nHi = zero;
        acc.pad90[0] = zero;
        acc.pad90[1] = zero;
        acc.box = CarAt<CAabb>(c, 0x1D0);
        *(MATCH_VOLATILE int *)&acc.countFlat = i;      // the game loads the count again behind the loop
        acc.countWall = i;
        acc.car = this;
        for (; i < *CarAt<int *>(c, 0x200); i++)
            AddContactTriangle(this, (const CContactTri *)(CarAt<char **>(c, 0x200)[1] + i * 0x40),
                               ((unsigned short **)CarAt<char **>(c, 0x200))[2][i], &acc);
        // equal arms: they only give the count its register
        if (self && ((int)self > (int)c ? CarAt<int>(self, 0x3A50) : CarAt<int>(self, 0x3A50)) > 0) {
            // the game stores this word into a stack slot (`mov word [esp+0xc],0x20`) and pushes the dword; the
            // type/flags view (as CContactAccum::surface) gives the word store (251 -> 247)
            union { unsigned short w; struct { unsigned short type : 8, flags : 8; }; } surf;
            surf.w = 0x20;
            int before = acc.countFlat;
            CONV_EXPOSE(surf);
            for (int i = 0; i < CarAt<int>(self, 0x3A50); i++)
                AddContactTriangle(this, (const CContactTri *)(self + 0x1590 + i * 0x40), surf.w, &acc);
            if (acc.countFlat > before) {
                CVec4 &f = CarAt<CVec4>(c, 0xF0);
                float mass = CarAt<float>(c, 0x1F0);
                float k = -1000.0f;
                // both scalars live in their own stack slots and are broadcast from there (the game's two
                // `lea; movss; shufps` loads come before either multiply: 247 -> 220)
                CVec4 t;
                t.v = _mm_mul_ps(_mm_mul_ps(CarAt<CVec4>(c, 0xC0).v, _mm_load1_ps(&mass)), _mm_load1_ps(&k));
                f.v = _mm_add_ps(f.v, t.v);
            }
        }
        CarAt<int>(c, 0x198) = 0;
        if (acc.countFlat != 0) {
            CVec4 s;
            // Horizontal wall direction: nLo + nHi, or the one facing the car's right row when they cancel.
            CVec4 dir = MvpAdd(acc.nLo, acc.nHi);
            if (dir.Dot(dir) < 2.3283064e-10f) {
                if (0.0f > m_matrix->row[0].Dot(acc.nHi))
                    dir = acc.nLo;
                else
                    dir = acc.nHi;
            }
            acc.sumFlat = acc.sumFlat * (1.0f / (float)acc.countFlat);
            dir.y = 0.0f;
#pragma inline_depth(0)
            dir.Normalise();
#pragma inline_depth()
            CVec4 &pt = CarAt<CVec4>(c, 0x160);
            pt = acc.sumFlat;
            CarAt<float>(c, 0x164) = (CarAt<float>(c, 0x1D4) - CarAt<float>(c, 0x1E4)) * 0.33f + CarAt<float>(c, 0x1E4);
#pragma inline_depth(0)
            pt.v = TransformPoint(*m_matrix, pt).v;     // (called as in the game; the link expanded it here)
#pragma inline_depth()
            CVec4 &n = CarAt<CVec4>(c, 0x170);
            n = dir;
            CarAt<float>(c, 0x194) = 0.0f;
            CarAt<unsigned short>(c, 0x190) = acc.surface;
            CarAt<int>(c, 0x198) = 1;
            CVec4 row0 = m_matrix->row[0];
            CVec4 row2 = m_matrix->row[2];
            s = acc.sumFlat;
            float pen = Abs(s.x - CarAt<float>(c, 0x1D0));
            pen = MinF(pen, Abs(s.x - CarAt<float>(c, 0x1E0)));
            pen = MinF(pen, Abs(s.z - CarAt<float>(c, 0x1D8)));
            pen = MinF(pen, Abs(s.z - CarAt<float>(c, 0x1E8)));
            float a = dir.Dot(row0);
            float b = dir.Dot(row2);
            CVec4 v;
            // a and b broadcast from their own stack slots (the t copies of CVec4 * float in the game: both are stored
            // before either product); the sum's operand order is the game's (251 -> 189 with the force above)
            v.v = _mm_add_ps(_mm_mul_ps(row2.v, _mm_load1_ps(&b)), _mm_mul_ps(row0.v, _mm_load1_ps(&a)));
            if (v.Dot(v) < 2.3283064e-10f)
                return 0;
            n = v;
            n.Normalise();
            CVec4 &push = CarAt<CVec4>(c, 0x130);
            push = MvpAdd(push, v * (pen * 1.5f));
            float along = Abs(dir.Dot(CarAt<CVec4>(c, 0xC0)));
            float head = Abs(dir.Dot(row2));
            CVec4 &vel4 = CarAt<CVec4>(c, 0xB0);
            if (Abs(head) > 0.707f) {
                float k = 1.0f - (head - 0.707f) * 0.1f;
                CVec4 t = vel4 * k;
                vel4.x = t.x; vel4.y = t.y; vel4.z = t.z;
                vel4.w *= k;
            }
            if (self) {
                CVec4 t = vel4 * CarAt<float>(self, 0x13A8);
                vel4.x = t.x; vel4.y = t.y; vel4.z = t.z;
                float w = CarAt<float>(self, 0x13A8);       // the factor is loaded first
                w *= vel4.w;
                vel4.w = w;
                if (CarAt<int>(self, 0x14C8) == -1)
                    CarAt<float>(c, 0x1434) *= -1.0f;
            } else if (!CarAt<char>(c, 0x153E)) {
                CVec4 t = vel4 * 0.99f;
                vel4.x = t.x; vel4.y = t.y; vel4.z = t.z;
                vel4.w *= 0.99f;
            }
            s = acc.sumFlat;
            CVec4 point;
            CVec4 imp;
            CVec4 pv;
            point.v = TransformPoint(*m_matrix, s).v;
            pv.v = ((CPlayerCar *)this)->VelocityAt(&point).v;
            float jm = Func_106720((CImpulseBody *)this, &n, &point, &pv, 0.0f, &imp) / CarAt<float>(c, 0x1F0);
            if (jm > 0.0f) {
                float spd = MinF(CarAt<float>(c, 0xBC), 89.408f);
                float g = MinF(0.9f, along * 1.75f);
                float fr = ((1.0f - spd * 0.011184681f) * 0.9f + (1.0f - g)) * jm * CarAt<float>(this, 0x1F0) * 0.175f;
                CVec4 tg = CarAt<CVec4>(c, 0x170);      // n, reached from c like the next store (see above)
                CarAt<float>(c, 0x194) = fr;
                float d = m_matrix->row[1].Dot(tg);
                tg.v = _mm_sub_ps(tg.v, (m_matrix->row[1] * d).v);
                tg.Normalise();
                if (CarAt<float>(c, 0x1404) > 0.1f) {
                    CVec4 &f = CarAt<CVec4>(c, 0x110);
                    f = MvpAdd(f, tg * fr);
                } else {
                    ApplyForceCapped((CCarForceView *)this, point, tg * fr);
                }
            }
            CMvpWallCrash rec;          // (declared outside its if: it has a stack slot of its own in the game)
            bool crash;
            if (g_game.IsShowingReplay())
                crash = jm > CarAt<float>(c, 0x1534) * 10.0f && head > CarAt<float>(c, 0x1534) * 0.303f;
            else
                crash = CarAt<char>(c, 0x190) != 0x20 && !(CarAt<unsigned char>(c, 0x1353) & 8)
                        && jm > CarAt<float>(c, 0x1534) * 27.5f && head > CarAt<float>(c, 0x1534) * 0.707f;
            if (CarAt<int>(CarAt<char *>(c, 0x13F4), 0x1920) != 2 && crash) {
                unsigned short sf = CarAt<unsigned short>(c, 0x190);
                rec.b1 = 0;
                rec.kind = 1;
                rec.surface = sf & 0xFF;
                rec.z8 = 0;
                rec.zC = 0;
                // equal arms: they only keep sf in EAX
                if ((int)sf > 0)
                    CarAt<unsigned char>(CarAt<char *>(c, 0x13F4), 0x15CC) = (unsigned char)((sf >> 15) & 1);
                else
                    CarAt<unsigned char>(CarAt<char *>(c, 0x13F4), 0x15CC) = (unsigned char)((sf >> 15) & 1);
                CrashStartRacer(this, CarAt<signed char>(CarAt<char *>(c, 0x13F4), 0x19BC), 0, (int)&rec);
                return acc.countFlat;
            }
            CVec4 rel;
            rel.v = _mm_sub_ps(CarAt<CVec4>(c, 0x150).v, point.v);
            if (CarAt<char>(c, 0x211) == 1 && n.Dot(rel) >= 0.0f) {
                racer = CarAt<char *>(c, 0x13F4);
                int slot = CarAt<signed char>(racer, 0x19BC);
                int other = CarAt<int>(racer, 0x1650);
                char *o = other != -1 ? ((char **)g_racerSlots73A1A8)[other] : 0;
                if (o && (o[0x162E + slot] || o[0x1628 + slot])) {
                    mode->S25(2, *(int *)(g_racerSlotObjs64B38C + CarAt<signed char>(o, 0x19BC) * 0x30), c, 1.0f);
                    return acc.countFlat;
                }
            }
            return acc.countFlat;
        }
        if (acc.countWall != 0) {
            acc.sumWall = acc.sumWall * (1.0f / (float)acc.countWall);
            CarAt<int>(c, 0x198) = 2;
            CarAt<CVec4>(c, 0x160) = TransformPoint(*m_matrix, acc.sumWall);
            CarAt<CVec4>(c, 0x1A0) = CarAt<CVec4>(c, 0x160);
            CarAt<CVec4>(c, 0x1B0) = CarAt<CVec4>(c, 0x160);
            CVec4 &n = CarAt<CVec4>(c, 0x170);
            n = acc.nWall;
            n.Normalise();
            CarAt<unsigned short>(c, 0x190) = acc.surface;
            CVec4 vel;
            vel.v = ((CPlayerCar *)this)->VelocityAt(&CarAt<CVec4>(c, 0x160)).v;
            CVec4 imp;
            CarAt<float>(c, 0x194) = Func_106720((CImpulseBody *)this, &n, &CarAt<CVec4>(c, 0x160), &vel, 0.0f, &imp);
            return acc.countFlat;
        }
        return *(MATCH_VOLATILE int *)&acc.countFlat;   // 0 here; the game jumps to the wall arm's return (0x11BAD4 je 0x11BBB5), not to `return 0`
    }
    CarAt<int>(c, 0x198) = 0;
    return 0;
}

struct CRaceProgress;
void ScoreShuntAward(CRaceProgress *p);     // 0x00197AD0 (score/score.cpp; progress=EDI)

// Car fields: +0xB0 velocity (w = speed +0xBC), +0xC0 velocity direction, +0xD0 angular velocity, +0xE0 angular
// momentum, +0xF0 force and +0x100 torque accumulators, +0x1F0 mass, +0x24 inverse yaw inertia; pad/drive state
// +0x1400 throttle, +0x1404 brake, +0x1408 steer, +0x1414 raw accelerate; +0x1164 front wheel angle (degrees),
// +0x1520 drive force (engine 0x121560), +0x1524 powerslide state (0 none, 1 left, 2 right), +0x142C slide time,
// +0x1440 slide blend; the gearbox/engine block at +0x1448 (CListCursor: gear +0x80, gear count +0x84).
// Wheel records (0xC0 each from +0x820): +0x870 radius, +0x874 drive torque, +0x87C spin rate, +0x894 rest height,
// +0x8D3 contact; wheel mounts (matrices) at +0xCC8[i].

// Slot9 calls CVec4::Dot (0x13C60) out of line: only this forwarding wrapper sits under inline_depth(0).
#pragma inline_depth(0)
static __forceinline float SlotDotOutOfLine(const CVec4 &a, const CVec4 &b) { return a.Dot(b); }
#pragma inline_depth()

// The rival's distance record at `at` (+0x1598 or +0x1690 of the racer it points to): unset, or passed by more than `slack`.
// One test with its own returns, used four times: the game reads racer->+0x1198 again for each compare (esc427).
static __forceinline bool InGap(const char *racer, int at, float slack)
{
    if (0.0f > FAT(float, FAT(char *, racer, 0x1198), at))
        return false;
    if (FAT(float, FAT(char *, racer, 0x1198), 0x10DC) > FAT(float, FAT(char *, racer, 0x1198), at) + slack)
        return false;
    return true;
}
// How far the gap still is from its far end: 1 at `edge`, 0 at `edge` + `span`.
static __forceinline float GapShare(float edge, const float &span, const float &gap) { return 1.0f - (gap - edge) / span; }
// The gearbox shifts by itself (an int: the game pushes `xor eax,eax; sete al`, 0x11F38C).
static __forceinline int AutoBox(const char *racer) { return FAT(int, racer, 0x179C) == 0; }
// A float field read by value: VC then loads the field first and multiplies the copy.
static __forceinline float FieldValue(const float &v) { return v; }

// m12v (23 unchanged, 8 builds): the +0x152A flag stored in equal arms 23-69.
// m21s (15 forms with m20s, 2 holds): unsigned / bool flags, the order of the `and` 2; the flags as a struct 4, compare order 12, helpers 72-81.
// FUNCTION: 0x0011ecf0 ?Slot9@CCarSlot9Base@@UAEXXZ (MATCH, t4x 2 -> 0, plain C++: +0x13C0 stored in each arm, found with tools/scratchorder.py. Older: m16v 23 -> 2: CGearbox::Step takes (pedal, wheel, boost, autoBox), so
// boost is evaluated in front of wheel (16), and `gearbox` is named right in front of the two Step calls (2). Left: `setne dl` for the +0x152A flag, ours AL.
// The game takes one more single-use scratch value in front of the setne and none behind it: 43 forms of the flag and of the tests above it, 2-127. m9v unchanged, 63 forms: equal arms on single values 23-131, the box forms 96-191; `setne` stays in AL (game DL). m5v unchanged, 37 forms: the +0x152A flag in other
// spellings 23-154, the gear compare through helpers 23-101, gearbox named in each Step arm 30. m2v 39 -> 23: GapShare called in each arm of the
// choice of record, which places the gap read and `cc - a` in front of it. Left: `setne dl` (ours al) and the EAX / ECX / EDX turn after it. k1p 46 -> 39: gearbox named at the top; i6v 123 -> 46: the +0x152A flag stored as `a && b` inside the test of a (the second test costs no
// code but takes one scratch register, which turns the whole EAX / ECX / EDX rotation back), x in two steps, +0x13C4 read by value. Left: the gap read before
// the choice of record (12 forms with by-value helpers, edge / gap / b changed in place: worse), `setne dl` and the pad register at the two Step calls. h15v 246 -> 123: every gap test through InGap, the interpolation's share as its own value, AutoBox as an int, `MaxF(0.1f, brakeTh)`, an int `held`, the steering step inside each arm. The instructions are the game's except the gap read and `cc - a`, which the game does before the choice of record (locals for them move a / b / cc to other registers: 174). The other rows are one rotation of EAX / ECX / EDX from 0x11F18C on (`setne dl`, ours al; writing the +0x152A flag as a `?:` rotates it back but isn't the game's code: 120) and the branch offsets. Older: h12v 292 -> 246: spd read after the flags, nearB's
// two arms written whole (no shared tail, no goto), the first gap test through NoGap / PastGap; older: 292 (h9v: the flags are not volatile); older: w60g 392 -> 319 (insns 571 of 573): the function-wide inline_depth(0) is gone: the first Dot (0x13C60 out of line in the game) goes through the depth-0 forwarding wrapper SlotDotOutOfLine, and the brakeTh clamp (`MaxF(brakeTh, 0.1f)`), the two fabs (`Abs`) and the powerslide dot product (`CVec4::Dot`) are the maths.h / vec4.h inlines instead of `__asm` / intrinsics copies; left: the flag bytes sit at [esp+0xd..0xf] in ours vs the game's 0xd/0xe/0xf with another meaning (nearB/nearA/useAlt order), spd is loaded into XMM3 before the gear loads in the game, the rival pointer is kept in a register (`mov ecx,eax`) where the game reloads it; w49e 594 -> 392 (insns 548 -> 569 of 573): (1) the Step call written whole in BOTH wheel arms, `if (9fc > abc) Step(.., 9fc, autoBox) else Step(.., abc, autoBox)` with autoBox computed inside each (the game pushes each wheel value from its own integer register and jumps to a shared `push ecx; movss [esp],xmm0; call` tail: 594 -> 513), plus the harness Step stand-in (harness/vehicle/playercarrumble.p517.cpp) returning in ST0 like the game's `fstp [+0x1520]` (an unsigned -> float conversion of m_result: -> 507); (2) arms in the game's polarity: steer slew `if (steer > last) {d > rate} else if (d < -rate)` (495), `steer > 0.9f && c1400 > 30/spd` += frameTime else 0, `held = spd > 43 && t > th` (450); (3) `int lockMax` (the game copies the three lock values 0x13F0/0x190 through EAX), the +0x141C store as an if/else with a bit copy arm (the ternary forced XMM; 426); (4) the 0x152A/0x152B launch tests as `if (left < 0.5f) { if (A && !B) {..} else if (A && B && x > 0.8f) {..} }` (the game re-tests A and B in the else-if: 487 -> 469); (5) CListCursor::Next/Prev `extern inline` (esc514: the game re-creates xmm4 with `xorps` after both calls, ours kept it: 426 -> 392). (w60g: the brakeTh clamp, the two Abs and the powerslide Dot are plain header inlines now (`MaxF`, `Abs`, `CVec4::Dot`) because the function-wide inline_depth(0) is gone; only the first Dot sits behind a depth-0 forwarding wrapper); left: flag byte slots and their init order (game stores 0xd/0xe/0xf, ours 0x11/0x12/0x13 plus a different spd/mph load order at entry), `cmp [0x14c0],edx` vs the game's load + test in the gear buttons. Older: this arrives in EDI where the game keeps it in EBX with the constant 1 hoisted into ESI at entry; xmm4/xmm5 (0 and 0.8) swapped; the three flag bytes and the slide dword are stack slots as in the game but nearA/nearB take the other bytes (game nearB=+0xd, nearA=+0xe); tried: volatile flags + int slide, flag declaration orders, fabsf for the Abs asm, hand-expanded second Dot, FAT instead of CarAt under inline_depth(0); esc450 940 -> 810: the two fabsf were calls under inline_depth(0), the game expands maths.h Abs (fld/fabs/fstp through a stack copy): written out; left: the game re-reads [this+0x1198] per use (esc427), ours caches it; esc467 810 -> 786: racer->+0x1198 re-read
// per use (RIVAL), nearB's two arms tested on useAlt first as the game does. Left: xmm4/xmm5 swapped, the flag byte
// slots;
// w18a 770 -> 594 (this is in EBX now): the shift stores written in both arms (no thr/brk locals; the game lays the
// shared tail out after the forward arm), mph read before spd (two [0xBC] loads, same value: no store in between),
// `nearB = false; if (!(..)) nearB = true`, nearA as a three-way if/else (the false store duplicated, 461 vs 451 with a
// `goto` past the tail), the gearbox box/powerslide arms as `if (bit) {..} else store 0`, the gear compare through the
// CGearbox members (m_80 == m_count), the 0x152A if/else, no prev/rate locals in the steer slew. Forms measured and
// removed as unreadable: `goto shifted` into the `else if` arm (451; both arms writing the stores: 451, no cost),
// the `goto nearADone` form (451 -> 461 structured), inline `__asm maxss` MaxF (461 at that point; plain
// `if (x < 0.1f)` 533; a MaxF() call was 74 worse than `if` earlier), the Step call written in both wheel arms with
// the arguments pushed from memory (533 -> 461 with the asm MaxF; one call with a local `wheel` 594, `wheel` and
// `autoBox` set in each arm 571). Tried, no change: a struct or array for the three flags (registerised:
// 705), `volatile` on every FAT read (889: 572 insns vs the game's 573, but the loads are then never shared),
// CVehicle* typed re-read of racer->+0x1198.
// Left: the game never shares a field load across a branch (the rival pointer [racer+0x1198], [1424], [1388] are
// reloaded per use) where ours keeps them in registers; the c[0x152A]/c[0x152B] re-tests of the else-if arm are
// kept by the game and folded by ours; stores of 0x14C8 vs the +0xB0 zeroing order)
// (this=ECX; callers 0x104E1B, 0x10F762, 0x117FC5, 0x1183FF): after the pad update, the
// steering lock against speed and the rival gap (+0x137C/+0x1384/+0x13C0), the gear direction (+0x14C8: -1 reverse,
// 0 neutral, 1.. forward) and manual shifts, the start-line launch (+0x1446), steer slew (+0x1408 toward the last
// +0x1424 at rate +0x1388), the wheel angle +0x1164, the drive force +0x1520 from the engine, and the powerslide
// entry (+0x1524) and blend (+0x1440).
// The first dot product (0x13C60) is the out-of-line CVec4::Dot: only this forwarding wrapper sits under
// inline_depth(0); the second (powerslide blend) is the same helper expanded in place.
// esc680: the car family base's own slot 9 (playercar.h CCarSlot9Base): virtual, so thiscall in the whole program.
void CCarSlot9Base::Slot9()
{
    char *c = (char *)this;
    float mph = FAT(float, c, 0xBC) * 2.2374146f;
    float a = FAT(float, c, 0x13E0);
    float b = FAT(float, c, 0x13E8);
    float cc = FAT(float, c, 0x13E4);
    // MATCH_VOLATILE: the game keeps this in a stack slot; a plain int scores 363 (h9v). The three flags are plain:
    // 319 -> 292.
    MATCH_VOLATILE int slide = 0;
    bool nearB = false;
    bool nearA = false;
    bool useAlt = false;
    float spd = FAT(float, c, 0xBC);
    if (c[0x215] != 3) {
        char *racer = FAT(char *, c, 0x13F4);
        if (!InGap(racer, 0x1598, cc)) {
            a *= 0.6f;
            cc *= 0.6f;
            nearA = InGap(FAT(char *, c, 0x13F4), 0x1690, cc);
            if (nearA) {
                useAlt = true;
                b *= 0.8f;
            }
        } else {
            nearA = true;
        }
        char contact = c[0x212];
        if (!contact) {
            if (!useAlt)
                nearB = InGap(FAT(char *, c, 0x13F4), 0x1598, a);
            else
                nearB = InGap(FAT(char *, c, 0x13F4), 0x1690, a);
        }
        if (nearA && !contact) {
            if (nearB)
                FAT(float, c, 0x137C) = FAT(float, c, 0x13E8);
            else {
                float share;                // the call in each arm: VC joins the common start and end (m2v 39 -> 23)
                if (!useAlt)
                    share = GapShare(FAT(float, racer, 0x1598) + a, cc - a, FAT(float, racer, 0x10DC));
                else
                    share = GapShare(FAT(float, racer, 0x1690) + a, cc - a, FAT(float, racer, 0x10DC));
                char *t = FAT(char *, c, 0x13F8);
                FAT(float, c, 0x137C) = (b - FAT(float, t, 0x14C)) * share + FAT(float, t, 0x14C);
            }
            FAT(float, c, 0x1384) = FAT(float, c, 0x13EC);
            FAT(float, c, 0x13C0) = FAT(float, c, 0x13F0);  // t4x: stored in each arm (VC joins the stores): each load is then a scratch value
            goto haveLock;
        }
    }
    {
        char *t = FAT(char *, c, 0x13F8);
        FAT(float, c, 0x137C) = FAT(float, t, 0x14C);
        FAT(float, c, 0x1384) = FAT(float, t, 0x154);
        FAT(float, c, 0x13C0) = FAT(float, t, 0x190);
    }
haveLock:
    char *racer = FAT(char *, c, 0x13F4);
    if (FAT(int, racer, 0x179C) == 1) {
        if (c[0x1446]) {
            FAT(float, c, 0x1404) = 0.0f;
            FAT(float, c, 0x1400) = 1.0f;
            FAT(float, c, 0x1414) = 1.0f;
            if (c[0x215] != 3 && g_worldTime - FAT(float, racer, 0x1350) > 3.0f)
                c[0x1446] = 0;
        }
        int g = FAT(int, c, 0x14C8);
        if (g <= 1 && FAT(int, c, 0x14A4) == 0) {
            const CMatrix *m = ((CVehicle *)this)->m_matrix;
            CVec4 v;
            v.v = FAT(CVec4, c, 0xB0).v;
            float fwd = SlotDotOutOfLine(v, m->row[2]);
            if (g != -1 && FAT(float, c, 0x1404) > FAT(float, c, 0x1400) && FAT(float, c, 0x1404) > 0.1f && 0.5f > fwd
                && !c[0x1446]) {
                FAT(int, c, 0x14C8) = -1;
                FAT(int, c, 0x14A4) = 1;
                FAT(float, c, 0x14A0) = g_k39B2B0;
            } else if (g != 1 && FAT(float, c, 0x1400) > FAT(float, c, 0x1404) && FAT(float, c, 0x1400) > 0.1f
                       && fwd > -10.5f) {
                FAT(int, c, 0x14C8) = 1;
                FAT(int, c, 0x14A4) = 1;
                FAT(float, c, 0x14A0) = g_k39B2B0;
            } else if (g == 0 && FAT(float, c, 0xBC) > 0.1f) {
                FAT(float, c, 0x1404) = 1.0f;
            }
        }
        if (FAT(int, c, 0x14B8) != 0) {
            if (c[0x13FC] & 1) {
                if (FAT(int, c, 0x14C0) == 0) {
                    ((CListCursor *)(c + 0x1448))->Next();
                    FAT(int, c, 0x14C0) = 1;
                }
            } else
                FAT(int, c, 0x14C0) = 0;
            if (c[0x13FC] & 2) {
                if (FAT(int, c, 0x14C4) == 0) {
                    ((CListCursor *)(c + 0x1448))->Prev();
                    FAT(int, c, 0x14C4) = 1;
                }
            } else
                FAT(int, c, 0x14C4) = 0;
        }
    } else if (c[0x215] != 3) {
        // Countdown: the launch. Throttle held through the last second and released/re-pressed at "go" sets +0x1446.
        float left = FAT(float, racer, 0x1350) - g_worldTime;
        if (FAT(float, c, 0x1404) > 0.5f)
            c[0x1528] = 1;
        if (c[0x1528] && FAT(float, c, 0x1400) < 0.5f && FAT(float, c, 0x1400) < FAT(float, c, 0x141C))
            c[0x1528] = 0;
        if (left <= 1.0f && left >= 0.5f) {
            if (c[0x1528])
                c[0x152A] = c[0x1529] != 0;
            else
                c[0x152A] = 0;
        }
        if (left < 0.5f) {
            if (c[0x152A] && !c[0x152B]) {
                if (FAT(float, c, 0x1400) < g_k3A69B4)
                    c[0x152B] = 1;
            } else if (c[0x152A] && c[0x152B] && FAT(float, c, 0x1400) > 0.8f) {
                if (!c[0x1446])
                    ScoreShuntAward((CRaceProgress *)(racer + 0x10D0));
                c[0x1446] = 1;
            }
        }
        FAT(int, c, 0x14A8) = 1;
        FAT(int, c, 0x14C8) = c[0x1528] != 0;
        float *vel = &FAT(float, c, 0xB0);
        vel[0] = 0.0f;
        vel[1] = 0.0f;
        vel[2] = 0.0f;
        vel[3] = 0.0f;
    }
    if (FAT(int, c, 0x14C8) < 0) {
        float t = FAT(float, c, 0x1404);
        FAT(float, c, 0x1404) = FAT(float, c, 0x1400);
        FAT(float, c, 0x1400) = t;
    }
    float lock = FAT(float, c, 0x1384) - (spd - FAT(float, c, 0x1380)) * 1.4f;
    if (lock < FAT(float, c, 0x1378))
        lock = FAT(float, c, 0x1378);
    if (lock > FAT(float, c, 0x137C))
        lock = FAT(float, c, 0x137C);
    if (FAT(float, c, 0x1408) > FAT(float, c, 0x1424)) {
        float d = FAT(float, c, 0x1408) - FAT(float, c, 0x1424);
        if (d > FAT(float, c, 0x1388))
            FAT(float, c, 0x1408) = FAT(float, c, 0x1424) + FAT(float, c, 0x1388);
    } else {
        float d = FAT(float, c, 0x1408) - FAT(float, c, 0x1424);
        if (d < 0.0f - FAT(float, c, 0x1388))
            FAT(float, c, 0x1408) = FAT(float, c, 0x1424) - FAT(float, c, 0x1388);
    }
    if (nearA && nearB)
        FAT(float, c, 0x1408) = c[0x153C] ? 1.0f : -1.0f;
    float turn = FAT(float, c, 0x1408);
    turn *= lock;
    FAT(float, c, 0x1164) = 0.0f - turn;
    CGearbox *gearbox = (CGearbox *)(c + 0x1448);   // m16v: named here, not at the top (16 -> 2 with Step's new parameter order)
    if (FAT(float, c, 0x9FC) > FAT(float, c, 0xABC))
        FAT(float, c, 0x1520) = gearbox->Step(FAT(float, c, 0x1400) - FAT(float, c, 0x1404), FAT(float, c, 0x9FC),
                                              c[0x13FC] & 4, AutoBox(FAT(char *, c, 0x13F4)));
    else
        FAT(float, c, 0x1520) = gearbox->Step(FAT(float, c, 0x1400) - FAT(float, c, 0x1404), FAT(float, c, 0xABC),
                                              c[0x13FC] & 4, AutoBox(FAT(char *, c, 0x13F4)));
    if (c[0x13FC] & 4)
        c[0x1444] = 1;
    else
        c[0x1444] = 0;
    if (c[0x1444] && FAT(float, c, 0x1520) < 0.0f && gearbox->m_80 == gearbox->m_count
        && spd < FAT(float, c, 0x13D4) * 0.44704f)
        FAT(float, c, 0x1520) *= -0.5f;
    if (FAT(float, c, 0x13D4) * 0.44704f < spd)
        FAT(float, c, 0x1520) = 0.0f;
    float k = (FAT(float, c, 0x13C8) - 1.0f) / (130.0f - FAT(float, c, 0x13C4));
    float brakeTh = (1.0f - FieldValue(FAT(float, c, 0x13C4)) * k) + k * mph;
    FAT(int, c, 0x14A8) = 0;
    brakeTh = MaxF(0.1f, brakeTh);
    if (FAT(int, FAT(char *, c, 0x13F4), 0x134C) != 3
        && (brakeTh < FAT(float, c, 0x1404) || (FAT(float, c, 0x1400) > g_k3A69B4 && FAT(float, c, 0x1404) > g_k3A69B4)))
        slide = 1;
    float blend;
    int st = FAT(int, c, 0x1524);
    if (st == 2 || st == 1) {
        const CMatrix *m = ((CVehicle *)this)->m_matrix;
        float side = Abs(FAT(CVec4, c, 0xC0).Dot(m->row[0]));
        float x = (1.0f - side /FAT(float, c, 0x13D0)) * (FAT(float, c, 0x1390) - FAT(float, c, 0x1394))
                  + FAT(float, c, 0x1394);
        x += FAT(float, c, 0x1404);
        FAT(float, c, 0x1440) = x;
        if (FAT(float, c, 0x1414) > 0.5f)
            FAT(float, c, 0x1440) = x - (FAT(float, c, 0x1414) - 0.5f);
        if (FAT(float, c, 0x1440) < FAT(float, c, 0x1394))
            FAT(float, c, 0x1440) = FAT(float, c, 0x1394);
        if (FAT(float, c, 0x1440) > FAT(float, c, 0x1390))
            FAT(float, c, 0x1440) = FAT(float, c, 0x1390);
        blend = FAT(float, c, 0x1440);
    } else
        blend = FAT(float, c, 0x1390);
    FAT(float, c, 0x1440) = (blend - FAT(float, c, 0x1430)) * g_frameTime + FAT(float, c, 0x1430);
    if (FAT(int, c, 0x1524) == 0) {
        float steer = Abs(FAT(float, c, 0x1408));
        if (steer > 0.9f && FAT(float, c, 0x1400) > 30.0f / spd)
            FAT(float, c, 0x1438) = g_frameTime + FAT(float, c, 0x1438);
        else
            FAT(float, c, 0x1438) = 0.0f;
        float th = ((1.5f - FAT(float, c, 0x1400)) - (spd - 43.0f) * 0.04f) + FAT(float, c, 0x13A0);
        if (th < g_k3A69B4)
            th = g_k3A69B4;
        int held = spd > 43.0f && FAT(float, c, 0x1438) > th;
        if (slide || held) {
            if (FAT(float, c, 0x1408) > 0.1f) {
                FAT(int, c, 0x1524) = 2;
                FAT(float, c, 0x142C) = 0.0f;
                FAT(float, c, 0x1430) = FAT(float, c, 0x1390);
            } else if (FAT(float, c, 0x1408) < -0.1f) {
                FAT(int, c, 0x1524) = 1;
                FAT(float, c, 0x142C) = 0.0f;
                FAT(float, c, 0x1430) = FAT(float, c, 0x1390);
            }
        }
    } else {
        FAT(float, c, 0x1438) = 0.0f;
        FAT(float, c, 0x142C) += g_frameTime;
    }
    if (FAT(int, c, 0x14C8) == 0)
        FAT(float, c, 0x141C) = 0.0f;
    else
        FAT(float, c, 0x141C) = FAT(float, c, 0x1400);
    FAT(float, c, 0x1420) = FAT(float, c, 0x1404);
    FAT(float, c, 0x1424) = FAT(float, c, 0x1408);
    FAT(float, c, 0x1430) = FAT(float, c, 0x1440);
}

// The four trig values of a bicycle sub-step (wheel yaw sin/cos, steer sin/cos) as one vector built from a temporary.
struct CBicycleTrig : CVec4
{
    CBicycleTrig(float yaw, float steerRad)
    {
        x = Sin(yaw);
        y = Cos(yaw);
        z = Sin(steerRad);
        w = Cos(steerRad);
    }
};

// The front wheels' steer angle, degrees to radians.
static inline float SteerRadians(float deg) { return deg * g_k3A1248; }

// m61x: the wheel angle read as a member: a load through the car's own pointer sorts in front of the constant (0x11C960, 0x11CEDD) whatever the
// symbol numbers are; CarAt's computed address has one of four keys. TODO(merge): CPlayerCar +0x1164.
struct CSteeredCar { char pad0[0x1164]; float m_steerAngle; };

// m61x: a matrix row times a scalar as a plain value, the same helper as render_022's.
static __forceinline __m128 ScaleRow(__m128 v, float s) { return _mm_mul_ps(v, _mm_load1_ps(&s)); }

// m61x: 0x001066A0 (CPlayerCar::VelocityAt; PS2: GetPointVelocity), which the game expands here: m_B0 + m_D0 x (p - position).
static __forceinline CVec4 PointVelocity(const CPlayerCar *car, const CVec4 &p)
{
    CVec4 turn;
    turn = Vec4Cross(car->m_D0, Vec4Sub(p, ((const CCarEntity *)car)->GetPosition()));
    CVec4 r;
    r.v = _mm_add_ps(turn.v, *(const __m128 *)&car->m_B0);
    return r;
}

// FUNCTION: 0x0011c7c0 ?CPlayerCar_TyreBicycle@@YGXPAUCVehicle@@M@Z (MATCH, m61x 71 -> 0: the wheel loop reads the mount's velocity through the
// expanded GetPointVelocity, the push and both torques add ScaleRow's values, the push's scalars go through CVec2's constructor; what was left then hung on two
// symbol numbers of the four-step loop (0x11CB9F, 0x11C960); how: ltcg-matching.md "m61x". m43y 599 -> 71: the head, the four-step loop and the stack slots.
// Older notes describe earlier sources. i9p 687 -> 599.
// h11v 959 -> 687: `front` and `force` as CVec2 locals at function scope (the front axle's velocity; the rear tyre's force in the car's frame, summed BEFORE the front part is added: rounding fix), `vel` written member by member, slipMag without an initialiser (734 with one), the `spin < 0` arm first, at / f / the torque sums as separate statements, the parking tail through a scaled copy (`slow`) stored by component; left: XMM allocation and slots of the four-step loop; the game forms (1 / slipMag * g) twice, ours once; older: w48b 1067 -> 959 (insns 585 of 609, skeleton 297 -> 226): the sideways/forward velocity is a CVec2 pair `vel` built by a by-value helper (GroundVelocity: named local copied out through two integer registers) and advanced in place by the sub-steps, `const CVec2 vel0 = vel`, the force `dv = vel - vel0` (CVec2 operator-: its result copy gives the game's `mov ecx,[esp+0x8c]; mov [esp+0x9c],ecx` moves) then `dz = dv.y * k` (1067 -> 987); the four trig values built member by member in the temporary's constructor (`x = Sin(yaw); y = Cos(yaw); z = Sin(steerRad); w = Cos(steerRad)`: each fstp result moves to its member before the next call as the game: 959; the earlier argument-list form stored all four after the calls); the lever arm r as `(GetPosition() - up * arm) - GetPosition()` (two by-value row-3 copies through integer registers, insns 579; alone it scored worse until) the torque as `T += Vec4Cross(r, f)` (SIMD shufps form: 1074 -> 1015); the wheel mount point transformed in place (`p = TransformPoint(*m, p)`: the game's dead copy of the result into p's slot, 1015 -> 999); left: h / w / yaw slots (game h=[esp+0x18], w=[0x84], yaw=[0x58]; ours h at 0x100), the loop's xmm allocation, the first loop's scalar order (skeleton blocks at insns 126-330), frame; (older: w36a 1115 -> 1067 (wheel loop: mount row 3 copied as a `.v` (movaps) then lp.y, and the car position copied by value (`const CVec4 pos`) before `p - pos`, as in the game); tried w36a, worse: `ent->GetPosition()` twice in the torque arm (1123, skeleton 304 -> 320); left: calls 1 = 1 (TransformDirection), insns 554 vs 609: the game keeps dz/dx and the trig members in memory (int moves `mov eax,[esp+0x88]; mov [esp+0x98],eax`), frame 0x124; loop allocation differs; w9b 1124 -> 1115: the four trig values are ONE CVec4 built from a temporary, `CVec4 trig = CBicycleTrig(..)`: the game's slots 0x30..0x3c are the temporary's members, 0x60..0x6c the copy (the integer-move copies and the movss reload are the memberwise CVec4 copy); the constructor lists its arguments in reverse because they are evaluated right to left (sin yaw, cos yaw, sin steer, cos steer as the game); left: the game stores each fstp result straight into the temporary's member (`fstp [0xc4]; movss xmm1,[0xc4]; movss [0x30],xmm1`), the frame (0x124 vs ours) and the loop's register allocation)
// (score 1129 -> prologue, Dot/TransformDirection call and first lines agree; frame is 0x20 smaller than the game's
// 0x124; the game keeps sin/cos/steer values in 4-byte stack slots and re-copies them with integer moves
// (`mov edx,[esp+0x34]; mov [esp+0x64],edx; movss xmm4,[esp+0x64]`) where ours holds them in XMM registers, so the
// whole 4-step loop allocates differently; tried: raw draft translation, Dot/Length/Vec4Cross helpers, int flag,
// dot-direct vs copied v, -inlT56 -inlfcsw20 link flag)
// 0x0011C7C0 (car and dt on the stack, ret 8; called only from Func_11D460): the low-speed bicycle tyre model in the
// car's frame, four sub-steps: front slip (clamped 8 degrees) from the wheel angle, rear slip (clamped 3 degrees)
// against the rear wheel spin +0xABC driven by +0x1520 * throttle and braked by +0x138C * brake; writes the
// force/torque, the rear spins, and the front wheels' free-rolling spins.
// TODO(merge): the car's fields at +0x24 +0x9FC +0xAB0 +0xABC +0xB7C +0xC3C +0xCC8 +0x1370 +0x138C +0x13B0..+0x13CC
// +0x1480 +0x149C +0x14A8 +0x14C8 +0x1520 are unnamed in CVehicle/CCarFields; CarAt reads them by offset.
void __stdcall CPlayerCar_TyreBicycle(CVehicle *car, float dt)
{
    char *c = (char *)car;
    const CMatrix *m = car->m_matrix;
    int backwards = m->row[2].Dot(CarAt<CVec4>(c, 0xB0)) < 0.0f;
    float inertia = CarAt<float>(c, 0x24);
    float invMass = 1.0f / CarAt<float>(c, 0x1F0);
    float h = dt * 0.25f;
    float yaw = 0.0f;
    ((CSteeredCar *)car)->m_steerAngle = 0.0f - CarAt<float>(c, 0x13B0) * CarAt<float>(c, 0x1408);
    CarAt<int>(c, 0x1524) = 0;
    float w0 = CarAt<CVec4>(c, 0xD0).Dot(m->row[1]);
    float w = w0;
    CVec4 lv;
    {
        CVec4 v;
        v = CarAt<CVec4>(c, 0xB0);
        lv.v = TransformDirection(*(const CMatrix *)(c + 0x70), v).v;
    }
    CVec2 vel(lv.x, lv.z);              // sideways / forward velocity, advanced by the four sub-steps
    const CVec2 vel0 = vel;
    CVec4 p;                            // the wheel mount, then its world position; m43y: declared here, it counts for every asm block of the loop (slot 0x20)
    float slipMag;                      // the rear slip speed of the last sub-step
    // m43y: declared here, not in the loop: their numbers then lie below those of the trig values, which come first in the game's products
    float rlat = 0.0f, rlon = 0.0f;     // the rear axle's slip: sideways, lengthways
    float g = 0.0f;                     // the rear tyre's force at this slip
    float frl = 0.0f, frn = 0.0f;       // the rear tyre's force: sideways, lengthways
    float ff = 0.0f;                    // the front tyre's force
    for (int i = 0; i < 4; i++) {
        float steerRad = SteerRadians(((CSteeredCar *)car)->m_steerAngle) + yaw;
        CVec4 trig = CBicycleTrig(yaw, steerRad);
        // m43y: the sideways speeds get their first value between s and co (no code): their numbers then lie below those of co, ss and cs, as
        // the game's products have them (co * rx 0x11CBE0, cs * front.x 0x11CE1A)
        float s = trig.x;
        CVec2 front;                    // the front axle's velocity
        float rx = 0.0f;                // the rear axle's: sideways, forward
        front.x = 0.0f;
        float co = trig.y, ss = trig.z, cs = trig.w;
        float ns = 0.0f - s;
        float nss = 0.0f - ss;
        front.x = vel.x + co * w;
        front.y = vel.y + ns * w;
        rx = vel.x - co * w;
        float rz = vel.y - ns * w;
        float drive = CarAt<float>(c, 0x1520) * CarAt<float>(c, 0x1400);
        float engine = 0.0f;            // the engine's drag torque, off the throttle
        if (CarAt<float>(c, 0x1400) < 0.1f && CarAt<float>(c, 0xBC) > 1.0f)
            engine = ((CarAt<float>(c, 0x149C) * 9.549296f) / CarAt<float>(c, 0x1480)) * CarAt<float>(c, 0x13CC) * 0.5f;
        float tq;
        if (CarAt<float>(c, 0xABC) < 0.0f)
            tq = (CarAt<float>(c, 0x138C) * CarAt<float>(c, 0x1404) * 6000.0f + drive) - engine;
        else
            tq = (drive - CarAt<float>(c, 0x138C) * CarAt<float>(c, 0x1404) * 5000.0f) + engine;
        float spin = tq * h * 0.04f + CarAt<float>(c, 0xABC);
        CarAt<float>(c, 0xABC) = spin;
        rlat = rx * co + rz * ns;
        float wv = spin * CarAt<float>(c, 0xAB0);
        rlon = (rx * s + rz * co) - wv;
        slipMag = Sqrt(rlat * rlat + rlon * rlon);
        if (slipMag == 0.0f)
            slipMag = 1e-12f;
        float mc = MinF(CarAt<float>(c, 0x1F0), 2000.0f) * 16.0f;
        float ra = MinF(Abs(ATan2(slipMag, wv) * 57.29578f), 3.0f) * 0.33333334f;
        g = ra * mc;
        frl = 0.0f - rlat * g / slipMag;    // m43y: two divisions in the source: one 1 / slipMag, but g times it twice (0x11CCF2, 0x11CCF9)
        frn = 0.0f - rlon * g / slipMag;
        CVec2 force;                    // the rear tyre's force
        force.x = s * frn + co * frl;
        force.y = ns * frl + co * frn;
        spin = CarAt<float>(c, 0xABC);
        float grab = frn * CarAt<float>(c, 0xAB0);      // the ground's torque on the wheel; m43y: a product of its own (0x11CDCA)
        spin = spin - grab * h * 0.04f;
        float nfrl = 0.0f - frl;
        CarAt<float>(c, 0xABC) = spin;
        CarAt<float>(c, 0x9FC) = spin;
        if (c[0x1169] > 4) {
            CarAt<float>(c, 0xB7C) = spin;
            CarAt<float>(c, 0xC3C) = spin;
        }
        float flat = front.x * cs + front.y * nss;
        float flong = front.x * ss + front.y * cs;
        float mc2 = MinF(CarAt<float>(c, 0x1F0), 2000.0f);
        float fa = MinF(Abs(ATan2(flat, flong) * 57.29578f), 8.0f);
        fa *= 0.125f;
        mc2 *= 12.0f;
        ff = fa * mc2;
        if (flat > 0.0f)
            ff = ff * -1.0f;
        // m43y: the sums first, then the four steps, in the game's order
        CVec2 total(cs * ff + force.x, nss * ff + force.y);
        float tz = Cos(SteerRadians(((CSteeredCar *)car)->m_steerAngle)) * ff + nfrl;
        vel.x = total.x * h * invMass + vel.x;
        vel.y = total.y * h * invMass + vel.y;
        w = tz * h * inertia + w;
        yaw = w * h + yaw;
    }
    if (!(g_k384208 >= Abs(vel.y)) && Abs(slipMag / vel.y) > 0.5f)
        CarAt<int>(c, 0x14A8) = 1;
    const CVec2 dv = vel - vel0;
    float k = CarAt<float>(c, 0x1F0) / dt;
    CVec2 push(dv.x * k, dv.y * k);     // m61x: through the constructor: both products are values of their own (0x11D02C, y's in XMM2)
    // m61x: ScaleRow, not operator*: the products are temporaries and get their registers last (0x11D06F, 0x11D165)
    CVec4 f;
    f.v = _mm_add_ps(ScaleRow(m->row[0].v, push.x), ScaleRow(m->row[2].v, push.y));
    // m43y: the push at the axle's height, and both divisions by the inertia (0x11D169, 0x11D1C5), as in the game
    CVec4 off = m->row[1] * (CarAt<float>(c, 0x1370) * -0.5f);
    CVec4 at = ((CCarEntity *)car)->GetPosition();
    CarAt<CVec4>(c, 0xF0) += f;
    at -= off;
    CVec4 r = Vec4Sub(at, ((CCarEntity *)car)->GetPosition());
    CarAt<CVec4>(c, 0x100) += Vec4Cross(r, f);
    float inertiaDt = inertia * dt;
    CarAt<CVec4>(c, 0x100).v = _mm_add_ps(CarAt<CVec4>(c, 0x100).v, ScaleRow(m->row[1].v, (w - w0) / inertiaDt));
    float damp = (CarAt<float>(c, 0x13B4) - Abs(CarAt<float>(c, 0x1408))) * CarAt<float>(c, 0x13B8) * w;
    damp /= inertia * dt;
    damp = 0.0f - damp;
    CarAt<CVec4>(c, 0x100).v = _mm_add_ps(CarAt<CVec4>(c, 0x100).v, ScaleRow(m->row[1].v, damp));
    char *wr = c + 0x820;               // m61x: a walking pointer (0x11D202: the wheel's address first, then the mount's)
    for (int i = 0; i < 2; i++, wr += 0xC0) {
        const CMatrix *mount = CarAt<const CMatrix *>(c, 0xCC8 + i * 4);
        p.v = mount->row[3].v;
        p.y = CarAt<float>(wr, 0x74);
        p = TransformPoint(*car->m_matrix, p);
        float len = PointVelocity((const CPlayerCar *)car, p).Length();
        if (backwards)
            CarAt<float>(wr, 0x5C) = 0.0f - len / CarAt<float>(wr, 0x50);
        else
            CarAt<float>(wr, 0x5C) = len / CarAt<float>(wr, 0x50);
    }
    if (CarAt<float>(c, 0xBC) < g_k3A69B4 && !c[0x211] && CarAt<int>(c, 0x14C8) == 0) {
        for (int i = 0; i < c[0x1169]; i++)
            CarAt<float>(c, 0x87C + i * 0xC0) = 0.0f;
        CVec4 slow = CarAt<CVec4>(c, 0xB0) * 0.9f;
        CarAt<float>(c, 0xB0) = slow.x;
        CarAt<float>(c, 0xB4) = slow.y;
        CarAt<float>(c, 0xB8) = slow.z;
        CarAt<float>(c, 0xBC) *= 0.9f;
        CarAt<CVec4>(c, 0xD0) = CarAt<CVec4>(c, 0xD0) * 0.9f;
    }
}

static inline CVec4 MvpScale(const CVec4 &a, float s) { return a * s; }                          // mulps by a splat (shufps 0)
static inline void MvpAddTo(CVec4 &acc, const CVec4 &a) { acc.v = _mm_add_ps(acc.v, a.v); }    // addps
// 0x005A8054: runtime-initialised normaliser of the slip curve, 1 / (2 sin 0.4 - 0.8 cos 0.4) = 23.8164 (0x41BE87FD,
// dumped from the original at the race start; the .data image holds 0). h18v: not const: the game reads .data (0x11E0D4);
// its dynamic initialiser 0x2BA3C0 copies the folded value from .rdata 0x3B2338.
static float kMvpSlipNorm = 23.8164005279541f;

// n15x: the constants of Func_11D460's wheel model. That they have names is part of the match in the whole-program link (see the
// note there); the names themselves are ours.
static const float kMvpMpsToMph = 2.2374146f;
static const float kMvpMphToMps = 0.44704f;
static const float kMvpRadsToRpm = 9.549296f;
static const float kMvpSlipAngle = 0.4f;                    // the slip curve's peak, in radians, with its cosine and sine
static const float kMvpSlipRange = 0.8f;                    // from +0.4 to -0.4
static const float kMvpSlipCos = 0.921061f;
static const float kMvpSlipSin = 0.38941833f;
static const float kMvpFrontSlipForce = 60.0f;              // front and rear wheels: force that uses the whole curve, stiffness, grip
static const float kMvpRearSlipForce = 12.0f;
static const float kMvpFrontStiffness = 150000.0f;
static const float kMvpRearStiffness = 500000.0f;
static const float kMvpRearSpeedScale = 0.025f;             // the rear tyres are at their full stiffness from 40 m/s
static const float kMvpFrontGrip = 2.3f;
static const float kMvpFrontGripGain = 2.5f;
static const float kMvpRearGrip = 6.0f;
static const float kMvpRearGripGain = 7.0f;
static const float kMvpLaunchPull = 8.0f;
static const float kMvpLaunchPullSpecial = 4.0f;            // in the two special session modes
static const float kMvpDriftPush = 4200.0f;
static const float kMvpDriftPushGain = 6400.0f;
static const float kMvpDriftLoss = 0.6666667f;

extern CVec4 g_gravity4;                                    // 0x0040A8A0 (0, -20, 0, 0), .data

// The powerslide's yaw target from the steer input (slide grip left after the blend, +0x1440, times the tuning
// +0x13A4); the game expands the grip at every use.
static __forceinline float MvpSlideTarget(char *c, const float &steer, float k)
{
    float a = Abs(steer);
    float t = (1.0f - CarAt<float>(c, 0x1440) * 0.75f) * CarAt<float>(c, 0x13A4);
    t = t * steer;
    t = t * a;
    return t * k;
}
// (the state-2 left-steer arm multiplies the magnitude before the signed input)
static __forceinline float MvpSlideTargetAbsFirst(char *c, const float &steer, float k)
{
    float a = Abs(steer);
    return (1.0f - CarAt<float>(c, 0x1440) * 0.75f) * CarAt<float>(c, 0x13A4) * a * steer * k;
}

// One damping probe of Func_11D460: a point on the car's length axis (z; x/y 0), the damped direction (the up
// row, or the sideways row) and the damping rate; the 4th lane of p and d stays unset as in the game.
struct MvpProbe { CVec4 p, d; float k, pad[3]; };
static __forceinline void MvpInitProbe(MvpProbe &pr, float z, bool side)
{
    pr.p.x = 0.0f;
    pr.p.y = 0.0f;
    pr.p.z = z;
    pr.d.x = side ? 1.0f : 0.0f;
    pr.d.y = side ? 0.0f : 1.0f;
    pr.d.z = 0.0f;
    pr.k = side ? 10.0f : 1000.0f;
}

// The drive fields of a wheel record (it starts at car+0x820 + i * 0xC0; this part at +0x50).
struct MvpWheel
{
    float radius;           // +0x50
    float torque;           // +0x54 this step's drive torque
    float unk58;
    float spin;             // +0x5C
    void AddTorque(float t) { torque = t + torque; }
    // m25p: one factor per statement: in one expression VC multiplies by dt first, the game by 0.04 (0x11E245), another rounding
    void Step(float dt) { float s = torque; s *= 0.04f; s *= dt; spin = s + spin; torque = 0.0f; }
};

// m43y: a yaw torque in the direction of a yaw momentum above the limit is cut to a tenth. A function of its own: written out in
// both arms the register of the constant 0 is another one (XMM6 for XMM5, 19 rows).
static __forceinline float MvpLimitYaw(float target, float yaw, float lim)
{
    if (target > 0.0f && yaw > lim)
        target *= 0.1f;
    if (target < 0.0f && yaw < 0.0f - lim)
        target *= 0.1f;
    return target;
}

// m43y 592 -> 0. What the game does (i3v, l3v, m43y): the airborne point is flipped and transformed in place; the wheel mount
// and its world point are one vector `p` at function scope, as are the airborne point and the wheel angle's rotation; the drag
// and every force go through `fl`; lat is scaled in place, the force along the wheel is a variable of its own; the yaw target is
// the dot itself; T = T0 + (dT + up * target), in that order. Its slots follow the reference counts: sumLat is added to at the
// end of each arm, the car's name has 13 bytes. Two forms are only there for the match and are marked: `i < 2 ? pull : pull`
// and the yaw limit in both arms of a test of `sl` (the game compares and uses the result for nothing, 0x11EAC4). The operand
// orders at 0x11D5C2, 0x11DE91, 0x11E231 and 0x11E3F9 go by the number of an address temporary modulo 4 (ltcg-matching.md
// "m43y"): a new named variable anywhere in this function changes them.
// FUNCTION: 0x0011D460 Func_11D460 (m43y 592 -> MATCH)
// n15x: also in the whole-program link (was 6: the reloads of 0.0f and M.row[1] at 0x11DB7A exchanged). Reload order = symbol order from the top down; the globals and
// constants a function names share one chunk of 32 numbers. With 17 or more kMvp.. names in it 0.0f gets a number behind the locals', as in the game (ltcg-matching.md "n15x").
// Older notes, all superseded: m25p 602 -> 592, the wheel spin's rounding (MvpWheel::Step); the slip sum first and then `g = (-1 / m2) * sum`, one variable for lon and slon, the zero tests: 600-622. m15s unchanged, 10 builds: M as an assigned or row by row copy 691-695, rot / fwd / sdr at
// function scope 604; the slot of the wheel's fwd (game 0x110) is also the first arm's product, 0x11D944, ours has two slots. i9p unchanged: ~510 of the 674 are stack-slot rows. The callees
// agree with the game's (no clobber difference; 678 in the link). The game's frame is 0x2F4 (ours 0x2E4) with six more vectors
// before the matrix copy (0x160, ours 0x100). ~1,300 annealed forms: 658 at best but with a 0x2D4 frame (not kept); the load clamp as
// MinF gives 0x2F4 but 723. In the slip curve the game takes -1 / m2 first, then multiplies the sum in (0x11E0F0). h18v 1128 (the old 1100 with the real VelocityAt) -> 1040: `a` computed before the clamp of s, then scaled; the signed push as its own local; +0x1440 read at each use; strcmp for the two car names; the normaliser not const. h11v 1289 -> 1100, frame the game's: the wheel's contact offset is built in pt itself (zeroed, scaled up row, then += p), pt and fl at function scope, TorqueAt's result a local of each arm (the game has two slots for it), sumLat declared before M; in the game the wheel mount and its world position are one vector too ([esp+0x40]: `p = TransformPoint(m, p)`), which scores a few more here; left: M / upAxis / sumLat above pt / fl in the game, below in ours, zero in XMM5 vs XMM7, induction pointer c+0x874 vs +0x87C; w48g 1228 -> 1289 BUT frame 0x344 -> 0x304 (game 0x2f4), insns 1285 of 1291: the game shares compiler-visible vector slots between the wheel loop's by-reference arguments: the application point (pA of the first ApplyImpulse, the wheel's `off + p` in both force arms, the tail's `pl`) is ONE slot ([esp+0x60]) and the force (the first impulse, `fl`, the tail's `flo`) ONE slot ([esp+0x90]) and TorqueAt's result `t` one slot, so `pt` / `fl` / `t` are declared once before the loop and reused (three slots saved: 0x344 -> 0x314 with pt and fl, -> 0x304 with t); the stack-slot rows rise (142 -> 192) because every slot above the shared ones moves, the frame is still one slot (0x10) high: ours has three more 4-byte dot temps (n=2: 20 vs 17 in the 0x0A4..0x100 band) and the game's rot (CMatrix Rotation return temp + copy) sits below v/M ([esp+0x110..0x150]) while ours puts it above M ([esp+0x180]); `CMatrix rot = Rotation(..)` (no temp) drops 10 instructions: 1318, reverted; also: the game's sdr/pt and fwd/flo share slots 0x60 / 0x70 (the int-copied fwd/sdr arms), the state-arm `t` lies in the airborne probe table's slots (disjoint scopes: [esp+0x1d0]) while ours keeps it above; older: w41a 1878 -> 1228 (insns 1284 of 1291, skeleton diff 390 -> 191; w41a kept: spd / steer / drive (+0x1520) as `const float &` re-read at every use, mph after the two entry dots, v as a `.v` copy, the dir arms written out twice (state 2 / state 1) with +0x13DC read in place, sq as if/else with `sq *= steer; sq *= steer`, the rolling drag as `if (drag off) rollF = 0 else rollF = v * k; F += rollF` (the game adds a zero vector; inverted condition `X > spd` gives its jbe), the probe table's z stores of entries 0/1 before zr, the probe loop's TransformPoint in two arms (`flipped.v = entry.p.v; flipped.z *= -1` / the entry address: the compiler tail-merges them into the game's ONE call, calls 14 = 14 in order) with `p = ..` and `pv = ..` copy forms in both loops, the powerslide yaw target as the game's decision tree (`-0.05f > steer` first, state 1 `steer > 0.05f` first, the compares as `a > b`) with MvpSlideTarget{,AbsFirst}: abs-before-steer only in the state-2 left arm, one statement per product elsewhere, `off` set in two arms (`if (i < 2) {if (c8d3 || c993) ..} else if (own) ..`, no bool `on`), `m2 = Sqrt(..); if (wv == 0) wv = 1e-6f; if (m2 == 0) m2 = 1e-7f`, `0.5f > s` clamp, the tail's `across = Vec4Cross(row1, dir)` before `back`; tried and reverted: a TU-local helper returning the probe point (RVO, 1673 -> 1711); left: frame 0x344 vs 0x2f4 (zero register xmm7 vs the game's xmm5, M at esp+0x130 vs 0x160), the game's dead `comiss sl, 0` before the yaw-limit tests, slot numbers of the dot temps, scheduling) (older: NONMATCHING w36a 2565 -> 1878 (insns 1264 -> 1249 of 1291, skeleton diff 536 -> 390), BEHAVIOUR FIX: the tail's nose-up test reads matrix row 2's y (+0x24) not row 1's, and its first gravity term is the vector F -= g_gravity4 * mass; kept: probe loop = TransformDirection(*m, d) (inline asm expansion) + the entry's address passed to TransformPoint (flipped copy only in the reverse arm) + `T += Vec4Cross(r, f)`; the probe table written by four forceinline MvpInitProbe calls (unrolled xyz-only stores; a for loop stays rolled), air drag as an (0,-drag,0) vector addps, maths.h Abs (x87 fabs through a slot) for rr and the slide target (`MvpSlideTarget`, expanded at all four sites, no hoisted slideK), steer re-read at every use (const reference), wheel loop: lp = mount row 3 as a `.v` copy then lp.y, radius read at its uses, T0 `.v` copy, latF = sdr * fLat inside the state arm and `fl = sdr*gd + latF*rest`, off zeroed BEFORE the `on` test in both arms, `own` byte tested in place, row 3 copied by value (`ent->GetPosition()`: pA and pl, 1996 -> 1878 with the pA arm); no gain: `TransformPoint` still EXPANDED in the probe loop (game: call 0x13CA0 at both loops, -inlT 30..200 and a two-call-site form do not change it; the game's two arms share one call instruction, two result slots), probe-loop `GetPosition` copy for pos, ent->GetPosition() in TyreBicycle's torque arm (1115 -> 1123); left: frame 0x304 vs 0x2f4, steer/mph/side scheduling at entry, stack-slot rows, the state-arm `pA` int copy, register homes; esc193: TransformPoint out of line at the game's inliner thresholds (driver -inlT57): 2738 -> 2576; older note: frame 0x344 vs 0x2f4 and every vector expression differs after the prologue: the game computes the whole body with CVec4 SIMD ops (mulps/addps, Dot expansion), keeps the car's +0xB0 velocity by reference and spills side/mph; the draft keeps scalar per-lane forms in the probe/wheel loops and has no out-of-line Dot (0x13C60 at 0x11E1E9, HEVYCAR block) / CMatrix operator* / Rotation shapes; score 2973 -> 2763; tried: SIMD MvpScale/MvpAddTo, Dot-expansion MvpDot3 macro, hoisted reverse flag, v by reference, xyz-only sumLat/upAxis))
// Draft of 0x0011D460 (car and dt on the stack, ret 8; the body runs on past its `ret 8` at 0x11DB52 into the
// chunk 0x11DB55..0x11ECEF). Air: rolling drag, then (all wheels off the ground) four damping probes and the
// air-time bookkeeping; slow (below +0x13AC mph, or in reverse): the bicycle model 0x11C7C0; otherwise the
// per-wheel slip model (front wheels in the steered frame), the powerslide yaw control, and a final gravity
// re-aim along the car's up row.
// The game's xyz dots are the CVec4::Dot expansion (mulps, shufps/addss chain, result stored through a slot).
#define MvpDot3(a, b) ((a).Dot(b))
void __stdcall Func_11D460(CVehicle *car, float dt)
{
    char *c = (char *)car;
    CCarEntity *ent = (CCarEntity *)car;
    float pull = 0.0f;                          // m43y: the slip formula's sum and its scale, first used here: VC numbers them
    float g = 0.0f;                             // before the rest, which gives the operand orders at 0x11E0FC..0x11E104
    CVec4 fl;                                   // a force and its application point, reused by every push
    const CMatrix M = *car->m_matrix;
    CVec4 pt;
    CVec4 sumLat;
    CVec4 upAxis;
    CVec4 p;                                    // a wheel's mount, then its world point
    CVec4 airP;                                 // an airborne probe point (at function scope: it shares no slot)
    CMatrix rot;                                // m43y: the wheel angle's rotation, at function scope too (its slot stands before M's)
    sumLat.x = 0.0f;                           // (the game stores only xyz of these two)
    sumLat.y = 0.0f;
    sumLat.z = 0.0f;
    upAxis.x = 0.0f;
    upAxis.y = 1.0f;
    upAxis.z = 0.0f;
    bool leftOn = c[0x8D3] || c[0xA53];
    bool rightOn = c[0x993] || c[0xB13];
    CVec4 v;
    v.v = CarAt<CVec4>(c, 0xB0).v;
    const float &spd = CarAt<float>(c, 0xBC);       // the game re-reads the speed and the steer input at every use
    const float &steer = CarAt<float>(c, 0x1408);
    const float &drive = CarAt<float>(c, 0x1520);   // the engine force: re-read at both wheel-spin updates
    int reverse = 0.0f > MvpDot3(M.row[2], v);
    float mph = spd * kMvpMpsToMph;
    float side = MvpDot3(CarAt<CVec4>(c, 0xC0), M.row[0]);
    char wasAir = c[0x1168];
    c[0x1445] = wasAir;
    if (!c[0x8D3] && !c[0x993] && !c[0xA53] && !c[0xB13]) {
        if (!wasAir)
            CarAt<float>(c, 0x143C) = 0.0f;
        c[0x1168] = 1;
        float airT = dt + CarAt<float>(c, 0x143C);
        CarAt<float>(c, 0x143C) = airT;
        CarAt<int>(c, 0x14A8) = 1;
    } else {
        if (wasAir == 1) {
            CarAt<int>(c, 0x14A8) = 0;
            if (CarAt<float>(c, 0x143C) > 0.1f) {
                if (side > CarAt<float>(c, 0x13DC)) {
                    if (CarAt<int>(c, 0x1524) == 0) {
                        CarAt<float>(c, 0x142C) = 0.0f;
                        CarAt<float>(c, 0x1430) = CarAt<float>(c, 0x1390);
                    }
                    CarAt<int>(c, 0x1524) = 2;
                } else if (side < 0.0f - CarAt<float>(c, 0x13DC)) {
                    if (CarAt<int>(c, 0x1524) == 0) {
                        CarAt<float>(c, 0x142C) = 0.0f;
                        CarAt<float>(c, 0x1430) = CarAt<float>(c, 0x1390);
                    }
                    CarAt<int>(c, 0x1524) = 1;
                }
            }
        }
        c[0x1168] = 0;
    }
    // Rolling/steering drag (off while the boost or the launch pulls, below the top speed).
    float sq;
    if (CarAt<int>(c, 0x1524) == 0 && !c[0x153D]) {
        sq = CarAt<float>(c, 0x13C0) * spd;
        sq *= steer;
        sq *= steer;
    } else
        sq = 0.0f;
    CVec4 rollF;                                    // the game adds a zero vector when the drag is off
    if ((c[0x1444] || c[0x1446]) && CarAt<float>(c, 0x13D4) * kMvpMphToMps > spd
        && (CarAt<int>(c, 0x14C8) == CarAt<int>(c, 0x14CC)
            || CarAt<float>(c, 0x1470) > CarAt<float>(c, 0x149C) * kMvpRadsToRpm)) {
        rollF.v = _mm_setzero_ps();
    } else {
        float k = (0.0f - CarAt<float>(c, 0x1360) * spd) - sq;
        rollF = MvpScale(v, k);
    }
    MvpAddTo(CarAt<CVec4>(c, 0xF0), rollF);
    if (c[0x1168]) {
        // Airborne: four probes (front/rear along the length, up and sideways) damp the point velocities.
        MvpProbe probes[4];
        float zf = CarAt<float>(c, 0x1D8) * 0.5f;
        MvpInitProbe(probes[0], zf, false);
        MvpInitProbe(probes[1], zf, true);
        float zr = CarAt<float>(c, 0x1E8) * 2.0f;
        MvpInitProbe(probes[2], zr, false);
        MvpInitProbe(probes[3], zr, true);
        for (int i = 0; i < 4; i++) {
            const MvpProbe *pr = &probes[i];            // m43y: named: the operand orders of the wheel loop go by symbol number
            if (reverse) {
                airP.v = pr->p.v;
                airP.z = airP.z * -1.0f;
                airP = TransformPoint(*car->m_matrix, airP);
            } else
                airP = TransformPoint(*car->m_matrix, pr->p);
            CVec4 dw;
            dw = TransformDirection(*car->m_matrix, pr->d);
            CVec4 pv;
            pv = ((const CPlayerCar *)car)->VelocityAt(&airP);
            fl = MvpScale(dw, 0.0f - probes[i].k * MvpDot3(dw, pv));
            MvpAddTo(CarAt<CVec4>(c, 0xF0), fl);
            const CVec4 pos = car->m_matrix->row[3];
            CVec4 r = Vec4Sub(airP, pos);
            CarAt<CVec4>(c, 0x100) += Vec4Cross(r, fl);
        }
        car->ClipVelocity();
        float down = (CarAt<float>(c, 0x1364) * mph * 0.1f + 10.0f) * CarAt<float>(c, 0x1F0);
        fl.x = 0.0f;                                    // the drag: the game adds it as a vector (addps)
        fl.y = 0.0f - down;
        fl.z = 0.0f;
        MvpAddTo(CarAt<CVec4>(c, 0xF0), fl);
        CarAt<float>(c, 0x9F4) += drive * 0.5f;
        CarAt<float>(c, 0xAB4) += drive * 0.5f;
        for (int i = 0; i < c[0x1169]; i++) {
            // m43y: indexed from the car, as the numbers of the address temporaries ask (0x11D5C2, 0x11DE91, 0x11E3F9)
            CarAt<float>(c, 0x87C + i * 0xC0) = dt * (CarAt<float>(c, 0x874 + i * 0xC0) * 0.04f) + CarAt<float>(c, 0x87C + i * 0xC0);
            CarAt<float>(c, 0x874 + i * 0xC0) = 0.0f;
        }
        return;
    }
    if (!c[0x1446] && (mph < CarAt<float>(c, 0x13AC) || CarAt<int>(c, 0x14C8) == -1)) {
        CPlayerCar_TyreBicycle(car, dt);
        goto tail;
    }
    {
        CarAt<float>(c, 0x9F4) += drive * 0.5f;
        CarAt<float>(c, 0xAB4) += drive * 0.5f;
        pt = MvpScale(M.row[1], CarAt<float>(c, 0x1368));
        MvpAddTo(pt, ent->GetPosition());
        int st = CarAt<int>(c, 0x1524);
        float coast = (st == 2 || st == 1 || CarAt<float>(c, 0x1400) > 0.1f) ? 0.0f : 1.0f;
        float fA = (CarAt<float>(c, 0x13CC) * coast - CarAt<float>(c, 0x138C) * CarAt<float>(c, 0x1404) * 20000.0f)
                   * (spd + 1.0f) * 0.014285714f;
        if (st == 2 || st == 1) {
            if (CarAt<float>(c, 0x142C) < 0.3f)
                fA = 0.0f;
            pt = ent->GetPosition();
        }
        fl = MvpScale(CarAt<CVec4>(c, 0xC0), fA);
        ent->ApplyImpulse(fl, pt);
        // The front wheels' frame: the car rotated about its up axis by the wheel angle (+0x14E0..+0x151C).
        CarAt<CVec4>(c, 0x14E0).v = M.row[0].v;     // m43y: the first row before the matrix's address is formed (0x11DD04)
        CMatrix &steered = CarAt<CMatrix>(c, 0x14E0);
        steered.row[1].v = M.row[1].v;
        steered.row[2].v = M.row[2].v;
        steered.row[3].v = M.row[3].v;
        rot = CMatrix::Rotation(upAxis, CarAt<float>(c, 0x1164));
        steered = rot * steered;
        CVec4 T0;
        T0.v = CarAt<CVec4>(c, 0x100).v;
        // m43y: both walked as pointers, set up before the counter as in the game (0x11DDBD)
        const CMatrix *const *mnt = &CarAt<const CMatrix *>(c, 0xCC8);
        char *wr = c + 0x874;                         // a wheel: +0x874 drive torque; radius at -4, spin at +8
        for (int i = 0; i < 4; i++, mnt++, wr += 0xC0) {
            float mass5 = CarAt<float>(c, 0x1F0) * 5.0f;
            p.v = (*mnt)->row[3].v;
            p.y = CarAt<float>(wr, 0x20);
            p = TransformPoint(*car->m_matrix, p);
            CVec4 pv;
            pv = ((const CPlayerCar *)car)->VelocityAt(&p);
            CVec4 fwd, sdr;
            if (i < 2) {
                fwd.v = steered.row[2].v;
                sdr.v = steered.row[0].v;
            } else {
                fwd.v = M.row[2].v;
                sdr.v = M.row[0].v;
            }
            float wv = CarAt<float>(wr, 8) * CarAt<float>(wr, -4);
            float lat = MvpDot3(sdr, pv);
            float lon = MvpDot3(fwd, pv);
            if (i < 2)
                CarAt<float>(wr, 8) = lon / CarAt<float>(wr, -4);
            float slon = lon - wv;
            float m2 = Sqrt(lat * lat + slon * slon);
            if (wv == 0.0f)
                wv = 1e-06f;
            if (m2 == 0.0f)
                m2 = 1e-07f;
            float c1, a, kk;
            if (i < 2) {
                c1 = kMvpFrontSlipForce;
                a = (1.0f - CarAt<float>(c, 0x1400)) * kMvpFrontGripGain + kMvpFrontGrip;
                kk = kMvpFrontStiffness;
            } else {
                float s = CarAt<float>(c, 0xBC) * kMvpRearSpeedScale;
                c1 = kMvpRearSlipForce;
                a = (1.0f - CarAt<float>(c, 0x1400)) * kMvpRearGripGain + kMvpRearGrip;
                if (0.5f > s)
                    s = 0.5f;
                else if (s > 1.0f)
                    s = 1.0f;
                kk = s * kMvpRearStiffness;
                a = s * a;
            }
            float rr = kk * m2 / (c1 * wv * mass5);
            rr = Abs(rr);
            if (rr > 1.0f)
                rr = 1.0f;
            float x = kMvpSlipAngle - rr * kMvpSlipRange;
            float sx = Sin(x);
            float h = ((x - -kMvpSlipAngle) / wv) * kk * m2 * 0.5f;
            pull = ((x - kMvpSlipAngle) * kMvpSlipCos + (kMvpSlipSin - sx)) * a * mass5 * kMvpSlipNorm + h;
            g = -1.0f / m2;
            g *= i < 2 ? pull : pull;                 // m43y, for the match: read twice, the sum stays a value of its own and -1 / m2 keeps the product (0x11E0FC)
            lat *= g;                                 // m43y: before slon, as in the game (0x11E100)
            float lonF = slon * g;                    // m43y: a variable of its own gives the order of the two reloads at 0x11E215
            if (c[0x1446] && lonF > 0.0f) {
                // Launch: the tyres pull harder (x4 in the two special session modes, else x8).
                void *mode = g_fe_5A3759 ? *(void **)((char *)g_session + 0x1B8) : 0;
                if (mode && (mode == (void *)g_modeA || mode == (void *)g_modeB))
                    lonF *= kMvpLaunchPullSpecial;
                else
                    lonF *= kMvpLaunchPull;
                char name[13];                    // m43y: 12 characters and the end, as the slot order asks
                char *racer = CarAt<char *>(c, 0x13F4);
                CgsIDToTrimmedString(CarAt<CgsID>(racer, 0x1970), name);
                if ((strcmp(name, "HEVYCAR9") == 0 || strcmp(name, "HEVYCAR36") == 0)
                    && g_worldTime - CarAt<float>(CarAt<char *>(c, 0x13F4), 0x1350) < g_k3A69B4) {
                    CVec4 &L = CarAt<CVec4>(c, 0xE0);
                    const CMatrix *m = car->m_matrix;
                    L = Vec4Sub(L, MvpScale(m->row[1], MvpDot3(m->row[1], L)));
                }
            }
            ((MvpWheel *)(wr - 4))->AddTorque(0.0f - lonF * CarAt<float>(wr, -4));
            ((MvpWheel *)(wr - 4))->Step(dt);
            st = CarAt<int>(c, 0x1524);
            if (st == 2 || st == 1) {
                CVec4 latF = MvpScale(sdr, lat);
                float cosSlip = MvpDot3(CarAt<CVec4>(c, 0xC0), M.row[2]);
                float blend = CarAt<float>(c, 0x1440);
                float gd = (1.0f - blend * kMvpDriftLoss) * (cosSlip * kMvpDriftPushGain + kMvpDriftPush);
                float push = lat > 0.0f ? gd : 0.0f - gd;
                const float &grip = CarAt<float>(c, 0x142C);     // m43y: two references, so that `push` stands in front (0x11E3F9, 0x11E40C)
                if (grip < 1.0f)
                    push = push * grip;
                const float &slide = CarAt<float>(c, 0x1440);
                push = push * slide;
                fl = MvpAdd(MvpScale(sdr, push), MvpScale(latF, 1.0f - slide));
                pt.x = 0.0f;
                pt.y = 0.0f;
                pt.z = 0.0f;
                if (i < 2) {
                    if ((c[0x8D3] || c[0x993]) && leftOn && rightOn)
                        pt = MvpScale(M.row[1], CarAt<float>(c, 0x1374));
                } else if (wr[0x5F] && leftOn && rightOn)
                    pt = MvpScale(M.row[1], CarAt<float>(c, 0x1374));
                MvpAddTo(pt, p);
                MvpAddTo(CarAt<CVec4>(c, 0xF0), fl);
                CVec4 t;
                ent->TorqueAt(t, pt, fl);
                MvpAddTo(CarAt<CVec4>(c, 0x100), t);
                MvpAddTo(sumLat, fl);                 // m43y: summed in each arm (VC joins the ends; the slot order counts both)
            } else {
                fl = MvpScale(sdr, lat);
                pt.x = 0.0f;
                pt.y = 0.0f;
                pt.z = 0.0f;
                if (i < 2) {
                    if (c[0x8D3] || c[0x993])
                        pt = MvpScale(M.row[1], CarAt<float>(c, 0x1370));
                } else if (wr[0x5F])
                    pt = MvpScale(M.row[1], CarAt<float>(c, 0x1370));
                MvpAddTo(pt, p);
                ent->ApplyImpulse(fl, pt);
                MvpAddTo(sumLat, fl);
            }
            fl = MvpScale(fwd, lonF);
            pt = MvpScale(M.row[1], CarAt<float>(c, 0x136C));     // m43y: the height first, then the position (fl in XMM1, 0x11E570)
            CVec4 at = ent->GetPosition();
            pt = MvpAdd(at, pt);
            if (!c[0x1446]) {
                MvpAddTo(CarAt<CVec4>(c, 0xF0), fl);
                CVec4 t;
                ent->TorqueAt(t, pt, fl);
                MvpAddTo(CarAt<CVec4>(c, 0x100), t);
            } else
                MvpAddTo(CarAt<CVec4>(c, 0xF0), fl);
        }
        if (c[0x1169] > 4) {
            CarAt<float>(c, 0xB7C) = CarAt<float>(c, 0x9FC);
            CarAt<float>(c, 0xC3C) = CarAt<float>(c, 0xABC);
        }
        // Powerslide exit.
        st = CarAt<int>(c, 0x1524);
        float sl = MvpDot3(CarAt<CVec4>(c, 0xC0), M.row[0]);
        if ((st == 2 || st == 1) && CarAt<float>(c, 0x142C) > 0.5f) {
            if (st == 1) {
                if (sl >= -0.01f && CarAt<float>(c, 0x1408) >= -0.005f)
                    CarAt<int>(c, 0x1524) = 0;
            } else if (sl <= 0.01f && CarAt<float>(c, 0x1408) <= 0.005f)
                CarAt<int>(c, 0x1524) = 0;
        }
        st = CarAt<int>(c, 0x1524);
        if ((st == 2 || st == 1) && CarAt<float>(c, 0x1400) < 0.5f && CarAt<float>(c, 0x1404) < 0.5f
            && CarAt<float>(c, 0x1408) == 0.0f && mph < 40.0f)
            CarAt<int>(c, 0x1524) = 0;
        // Yaw control: replace this step's yaw torque by the slide's target, limited by the yaw momentum.
        CVec4 &T = CarAt<CVec4>(c, 0x100);
        CVec4 dT = Vec4Sub(T, T0);
        float target = MvpDot3(dT, M.row[1]);
        dT = Vec4Sub(dT, MvpScale(M.row[1], target));
        float yawL = MvpDot3(CarAt<CVec4>(c, 0xE0), M.row[1]);
        if (CarAt<int>(c, 0x1524) == 2) {
            if (-0.05f > steer)
                target = MvpSlideTargetAbsFirst(c, steer, -10000.0f);
            else if (CarAt<float>(c, 0x13D0) > sl) {
                if (steer > 0.05f)
                    target = MvpSlideTarget(c, steer, -5000.0f);
                else
                    target = CarAt<float>(c, 0x1414) * 1000.0f;
            } else
                target = 1000.0f;
        } else if (CarAt<int>(c, 0x1524) == 1) {
            if (steer > 0.05f)
                target = MvpSlideTarget(c, steer, -10000.0f);
            else if (sl > 0.0f - CarAt<float>(c, 0x13D0)) {
                if (-0.05f > steer)
                    target = MvpSlideTarget(c, steer, -5000.0f);
                else
                    target = CarAt<float>(c, 0x1414) * -1000.0f;
            } else
                target = -1000.0f;
        }
        float lim;
        if (mph < 60.0f)
            lim = 800.0f;
        else if (mph < 110.0f) {
            float t = (mph - 60.0f) * 0.02f;
            lim = (1.0f - t) * CarAt<float>(c, 0x139C) + CarAt<float>(c, 0x1398) * t;
        } else
            lim = CarAt<float>(c, 0x139C);
        if (CarAt<float>(c, 0x142C) < 0.25f)
            lim *= CarAt<float>(c, 0x142C) + 0.75f;
        // m43y: the game compares sl with 0 here (0x11EAC4) and uses the result for nothing: the two arms are equal, VC joins them.
        if (sl > 0.0f)
            target = MvpLimitYaw(target, yawL, lim);
        else
            target = MvpLimitYaw(target, yawL, lim);
        MvpAddTo(dT, MvpScale(M.row[1], target));
        T = MvpAdd(T0, dT);
        // While sliding with throttle, cancel the lateral force's pull against the direction of travel.
        CVec4 across = Vec4Cross(M.row[1], CarAt<CVec4>(c, 0xC0));
        const CVec4 &dir = CarAt<CVec4>(c, 0xC0);
        float back = MvpDot3(sumLat, dir);
        if (back < 0.0f && (CarAt<int>(c, 0x1524) == 2 || CarAt<int>(c, 0x1524) == 1) && CarAt<float>(c, 0x1400) > 0.1f) {
            MvpAddTo(CarAt<CVec4>(c, 0xF0), MvpScale(dir, 0.0f - back));
            CVec4 x = MvpScale(across, back);
            if (MvpDot3(dir, M.row[0]) < 0.0f)
                x *= -1.0f;
            MvpAddTo(CarAt<CVec4>(c, 0xF0), x);
        }
    }
tail:
    // Above 1 m/s and nose-up (BEHAVIOUR FIX: the test is the matrix row 2's y, +0x24, not row 1's): the world
    // gravity g_gravity4 (0x40A8A0 = (0,-20,0,0)) is taken out of the force and re-applied along the car's up row.
    if (CarAt<float>(c, 0xBC) > 1.0f && car->m_matrix->row[2].y > 0.0f) {
        CarAt<CVec4>(c, 0xF0) = Vec4Sub(CarAt<CVec4>(c, 0xF0), MvpScale(g_gravity4, CarAt<float>(c, 0x1F0)));
        MvpAddTo(CarAt<CVec4>(c, 0xF0), MvpScale(M.row[1], CarAt<float>(c, 0x1F0) * -20.0f));
    }
}
#undef MvpDot3

#define g_teamRules2 IN_OBJECT(g_game, 0x2db54, CB3GameMode *)            // 0x004D4CF4
#define g_crashRules2P IN_OBJECT(g_game, 0x2dc04, CB3GameMode *)          // 0x004D4DA4

// Func_10DCA0 0x10DCA0's body (crashprops.cpp), which the game expands in 0x11BE50: starts the car's crash for `slot`,
// or for the racer's own slot in a replay and in the shared-crash modes. (esc685: it also keeps the 0x10DD20 call out
// of the aligned caller's own body, which would re-home that function's EBX `this` in the whole-program link.)
static __forceinline void StartCrashInline(void *table, CSlotCar *car, int slot, int zeroB, int zeroA)
{
    CB3GameMode *mode = *(CB3GameMode **)((char *)g_session + 0x1B8);
    if (!mode->V40()) {
        if (g_session) {
            void *m = *(void **)((char *)g_session + 0x1B8);
            if (m == (void *)&g_teamRules2 || m == (void *)&g_crashRules2P || m == (void *)g_modeA)
                goto usePlayerSlot;
        }
        car->Func_10DD20(table, zeroB, slot, zeroA);
        return;
    }
usePlayerSlot:
    car->Func_10DD20(table, zeroB, CarAt<signed char>(CarAt<char *>(car, 0x13F4), 0x19BC), zeroA);
}

// True (and `half` set) when the physics runs as two half steps: the normal race state, and state 2 in the two
// slow-motion modes. The early return gives the game's jump over the re-test of `half`.
static __forceinline bool StepsInHalves(void *car, bool &half)
{
    if (CarAt<int>(CarAt<char *>(car, 0x13F4), 0x1920) == 0)
        half = true;
    if (CarAt<int>(CarAt<char *>(car, 0x13F4), 0x1920) == 2) {
        void *mode = *(void **)((char *)g_session + 0x1B8);
        if (mode && (mode == (void *)g_modeA || mode == (void *)g_modeB))
            return half = true;
    }
    return half;
}

// FUNCTION: 0x0011be50 ?Func_11BE50@CCarSlot9Base@@
// h1c 64 -> MATCH: the slot choice before the 0x10DD20 call is Func_10DCA0 0x10DCA0 expanded inline (push order; 34 -> 28);
// 0x123000 is a member (no `xor edx,edx`; 28 -> 18); the half-step test is an inline helper that sets `half` through a
// reference and returns it (18 -> 0: the second arm's `jmp` over the re-test); +0x1530 written as `x = x + dt` (the
// game's late addss), the lit flag set in both arms, the +0x1920 state re-read through the racer (64 -> 34).
// History: (esc448 494 -> 247; MVP draft (p564: harness-visible) from the pseudo-C/disassembly)
// esc448: driver pins 0x11BE50 and 0x123000 (both plain thiscall/fastcall in the game: 463), stand-in for 0x10DD20
// (harness/vehicle/playercarrumble.p10dd20.cpp; ours still pushes `this`, game EBX), model/racer pointers re-read per
// statement (365), the crash record + slot re-read tail (BEHAVIOUR FIX, 328), `float &dt` on the argument slot
// (266), the 0.6 s test as `> 0.6f` first and `half` as false/if-true (248), the lit test as one ternary condition (247).
// w22c 233 -> 66: g_finishKind read as a dword array (the game's `mov eax,[edx*4+0x7353E8]`; BEHAVIOUR FIX: the byte read saw
// only the low byte), the finish tail's mode tests in the game's order (session, mode, V36/V37 tests, then the +0x215 == 3
// exit), the slot choice as `if (!(mode->V40() || (session && mode is one of three))) slot = idx; else slot = re-read`
// with V40 called on a fresh g_session->mode read (the inverted if gives the game's else-first layout, 187 -> 175), `steps`
// set in both arms of if (half) and copied to the loop counter (`left`: the game moves esi -> edi, 167 -> 78), the 0x179C
// state read inside the || chain (91), the finish kind read once into a local (66).
// Left: `half` store merge (ours jumps from the rs == 0 arm over the rs == 2 test), the lit test's polarity (game `jbe skip; jmp`,
// ours `ja`), the push order of g_64ACE8 vs the record lea at the 0x10DD20 call, the 0x1530 += dt placement, the extra `xor edx,edx`
// before the 0x123000 call (its second register argument; the game passes none), `sete` forms of `half = rs == 0` (worse: 167).
// The player car's physics step (dt as float bits): crashed cars run the crash step 0x121560/0x123000; otherwise
// contacts (0x11BC60), input (slot 9), the light/brake flags of the model, then one step (two half steps in the
// normal race state, restoring the wheel positions) of drive, body contact, wheel contacts, suspension and
// integration; wheel parts, the model, the definition copy, then the finish checks of the crash modes.
void CCarSlot9Base::Func_11BE50(int arg)    // esc680: the car base's own slot 0 (virtual: thiscall without a pin)
{
    float &dt = *(float *)&arg;         // esc448: the game reads and halves/doubles dt in its argument slot [ebp+8]
    CVehicle *car = (CVehicle *)this;
    char *racer = CarAt<char *>(this, 0x13F4);
    if (!CarAt<char>(racer, 0x19A8))
        return;
    if (CarAt<char>(this, 0x210)) {
        CarAt<float>(this, 0x1530) = CarAt<float>(this, 0x1530) + dt;
        if (CarAt<int>(this, 0x14C8) != 0) {
            CarAt<int>(this, 0x14C8) = 0;
            CarAt<int>(this, 0x14A4) = 1;
            CarAt<float>(this, 0x14A0) = g_k39B2B0;
        }
        ((CGearbox *)((char *)this + 0x1448))->Step(0.0f, 0.0f, 0, 0);     // m16v: parameter order
        if (CarAt<int>(CarAt<char *>(this, 0x13F4), 0x1920) == 0)
            UpdatePlayerControls((CCtlCarView *)this);
        car->CrashStep(dt);
        car->Func_11C720();
        return;
    }
    if (CarAt<char>(this, 0x153F)) {
        if (g_worldTime - CarAt<float>(this, 0x1538) > 0.6f)
            CarAt<char>(this, 0x153F) = 0;
        else
            CarAt<unsigned char>(this, 0x1353) |= 0x10;
    }
    car->Func_11BC60(0);
    ((CMvpCarSlots *)this)->S9();
    // esc448: the model pointer (+0xCC0) and the racer (+0x13F4) are re-read per statement: the game reloads both
    // after every byte store through the model (char stores alias this) and keeps each `or` (no folding into
    // the zero store).
    CarAt<char *>(this, 0xCC0)[0x58] = 0;
    if (!CarAt<char>(this, 0x210) && !CarAt<char>(CarAt<char *>(this, 0xCC4), 0x101B)) {
        if (CarAt<int>(this, 0x14C8) != 0) {
            racer = CarAt<char *>(this, 0x13F4);
            int rs = CarAt<int>(racer, 0x1920);
            if (rs != 1 && (rs != 0 || !CarAt<char>(racer, 0x27D8))) {
                if (CarAt<float>(this, 0x1420) > 0.1f)
                    CarAt<char *>(this, 0xCC0)[0x58] |= 0x10;
            } else if (CarAt<char>(this, 0x1552)) {
                CarAt<char *>(this, 0xCC0)[0x58] |= 0x10;
            }
        }
        if (CarAt<int>(this, 0x14C8) == -1)
            CarAt<char *>(this, 0xCC0)[0x58] |= 0x80;
        CarAt<char *>(this, 0xCC0)[0x58] |= CarAt<unsigned char>(CarAt<char *>(this, 0x13F4), 0x18FF);
    }
    bool half = false;
    __m128 saveA[6], saveB[6];          // per wheel, up to six: the game's are 0x60 apart at esp+0x20/+0x80
    int steps;
    if (StepsInHalves(this, half)) {
        dt *= 0.5f;
        steps = 2;
        for (int w = 0; w < m_numWheels; w++) {
            saveA[w] = CarAt<CVec4>(this, 0x820 + w * 0xC0).v;
            saveB[w] = CarAt<CVec4>(this, 0x830 + w * 0xC0).v;
        }
    } else {
        steps = 1;
    }
    int left = steps;
    do {
        Func_11D460(car, dt);
        m_212 = 0;
        CarAt<char>(this, 0x213) = 0;
        if (car->Func_11AEF0()) {
            m_1524 = 3;
            m_212 = 1;
        } else if (m_1524 == 3) {
            m_1524 = 0;
        }
        car->Func_1239C0();
        car->Func_123FD0(dt);
        if ((m_BC < 0.5f && m_1400 <= 0.1f) || CarAt<int>(CarAt<char *>(this, 0x13F4), 0x179C) == 0
            || CarAt<int>(CarAt<char *>(this, 0x13F4), 0x179C) == 2) {
            m_B0 = 0.0f;
            m_B4 = 0.0f;
            m_B8 = 0.0f;
            m_BC = 0.0f;
            m_impulse.x = 0.0f;
            m_impulse.z = 0.0f;
        }
        ((CVehicleBaseView *)car)->CVehicleBaseView::Func_109560(dt);
    } while (--left);
    if (half) {
        for (int w = 0; w < m_numWheels; w++) {
            CarAt<CVec4>(this, 0x850 + w * 0xC0).v = saveA[w];
            CarAt<CVec4>(this, 0x860 + w * 0xC0).v = saveB[w];
        }
        dt *= 2.0f;
    }
    if (CarAt<float>(this, 0x152C) >= -0.0001f)
        CarAt<float>(this, 0x152C) -= dt;
    for (int p = 0; p < *(char *)(*(char **)(CarAt<char *>(this, 0xCC0) + 0x40) + 0xC); p++) {
        if (CarAt<char>(CarAt<char *>(this, 0xCC4), 0x4B2 + p) == 2) {
            car->Func_126D40(p);
            Func_126520(car, p, dt);
        }
    }
    Func_18DA00(CarAt<void *>(this, 0x13F4));
    car->Func_11C720();
    car->Func_11FFA0();
    racer = CarAt<char *>(this, 0x13F4);
    if (m_matrix->row[1].y < 0.5f && CarAt<char>(this, 0x215) != 3)
        CrashStartRacer(this, CarAt<signed char>(racer, 0x19BC), 0, 0);
    if (!g_session)
        return;
    CB3GameMode *mode = *(CB3GameMode **)((char *)g_session + 0x1B8);
    if (!mode)
        return;
    if (!(mode->V36() == 6 || mode->V37() == 3 || mode->V37() == 4 || mode->V37() == 5))
        return;
    if (CarAt<char>(this, 0x215) == 3)
        return;
    if (!CarAt<char>(this, 0x1540)) {
        for (int w = 0; w < m_numWheels; w++) {
            if (CarAt<char>(this, 0x8D0 + w * 0xC0) == 0x26) {
                CarAt<char>(this, 0x1540) = 1;
                return;
            }
        }
        return;
    }
    car->Func_109BB0();
    for (int w = 0; w < m_numWheels; w++)
        if (CarAt<char>(this, 0x8D3 + w * 0xC0))
            return;
    // esc448 BEHAVIOUR FIX: the game passes a crash record (kind 1, surface 0x26) as zeroA (lea eax,[esp+0x14]
    // at 0x11C3F0), not 0, and takes the slot index re-read after V40 / the mode test (0x11C3B0-0x11C3EF).
    CMvpWallCrash rec;
    rec.b1 = 0;
    rec.kind = 1;
    rec.surface = 0x26;
    rec.z8 = 0;
    rec.zC = 0;
    StartCrashInline(g_64ACE8, (CSlotCar *)this, CarAt<signed char>(CarAt<char *>(this, 0x13F4), 0x19BC), 0, (int)&rec);
    int finish = g_envSlotValue[CarAt<signed char>(CarAt<char *>(this, 0x13F4), 0x19BC)];
    if (finish == 2) {
        ((CSlotCar *)this)->Func_125100(0x10, 0.65f, (char *)m_matrix + 0x10);
        ((CSlotCar *)this)->Func_125100(8, 0.9f, (char *)m_matrix + 0x10);
    } else if (finish == 3) {
        ((CSlotCar *)this)->Func_125100(0x10, 0.65f, (char *)m_matrix + 0x10);
        ((CSlotCar *)this)->Func_125100(4, 0.9f, (char *)m_matrix + 0x10);
    }
}
// (Func_109EA0 below is harness-visible, p563)

// ---- Round 51: the wreck step of a crashed car (+0x210), drafted from the disassembly. ----
#include "gamemodes/carparts.h"
#include "vehicle/crashprops.h"
#include "audio/trackaudio.h"
// .data read by 0x123000: 0x5A80B8 (settle spin^2) and 0x5A80C8 (part break load) are 0 in the image and set by
// the dynamic initialisers 0x2BA7A0 and 0x2BA780. 0x3EBF88 is 5 in the image.
// g1 BEHAVIOUR FIX: the break load is 999 (.rdata 0x3B1A24), not 36: 36 is 0x5A80D0's value (a wrong dump row,
// mvploop51). A part is torn off here only when its wear was set to 1000 (physics_002.cpp); with 36 parts of a
// wreck came off early. Not const: the game reads .data, as with kMvpSlipNorm.
static float g_crashSettleSpin = 0.25f;                 // 0x005A80B8
static float g_crashPartBreak = 999.0f;                 // 0x005A80C8
signed char g_crashSettleFrames = 5;                    // 0x003EBF88 (.data: read at run time, w43b)
// 0x00125E20 is Func_125E20 (vehicle/vehiclesim.h, traffic/C_vt_003B1188.cpp).
bool BuildContactManifold(CCollisionPair *pair, CVec4 *scratch);   // 0x0010B500 (vehicle_004.cpp)
extern CVec4 g_contactScratch;                                      // 0x005A62D0
// 0x00107950 (ten stack arguments, caller-pop; src/traffic/C_vt_003B1188.cpp). Only for +0x20C == 1 with 0x4A52B2 set.
bool BoxContactTriangles(void *box, CMatrix *m, void *prev, void *list, CVec4 *point, CVec4 *normal, void *surf,
                         CVec4 *a, CVec4 *b, CVec4 *push);
// 0x004A52B2 (.data byte, 0 in the image; no writer checked). esc466: a plain global, not `static const`: the
// game tests it at run time, and a constant 0 deleted the whole BoxContactTriangles branch.
char g_4A52B2 = 0;
// .data read by 0x109EA0, 0 in the image, dumped from the running original (mvploop51 o3).
// g1: not const, as above (dynamic initialisers 0x2B92A0, 0x2B9280).
static float g_contactSlideImpulse = 1440000.0f;           // 0x005A538C
static float g_contactRestSpin = 0.09f;                    // 0x005A3A94
extern CVec4 g_gravity4;                                    // 0x0040A8A0 (0, -20, 0, 0), .data

// FUNCTION: 0x00109ea0 ?Func_109EA0@CVehicleBaseView@@
// h2c 139 -> MATCH: `driven` is one bool expression tested after it (139 -> 86; an if/else that sets it keeps the
// driven arm in line), `v` is reused for gravity, friction impulse and scaled velocities, the first spin damping goes
// through the object and not through `w` (86 -> 59), so does the speed +0xBC (59 -> 16), push + pair buffer are one
// record accessed directly (16 -> 8; through a reference 46), and +0x170 is a struct assignment (8 -> 0).
// esc466: real SetupPairFromBody 0x10AAD0 linked (harness playercarrumble.setuppair.cpp; hit flag in AL), 0x4A52B2 a
// plain global, `n.Dot(row)` out of line with the matrix re-read per row, maths.h Abs. esc626: +0x212/+0x214/+0x190
// are written through char/short slots, else they sink below the CVec4 copies.
// Body contact of a car against its gathered triangle list (+0x200): SetupPairFromBody + BuildContactManifold
// (0x10AAD0; its AL result is the hit flag +0x212) fill the contact point +0x160, normal +0x170, surface +0x190,
// +0x140/+0x1A0/+0x1B0/+0x214 and the push-out. A hit applies the restitution impulse of 0x106720 (e = +0x1F8) at
// the point, then friction: the tangential velocity (plus gravity for a car not driven, +0x215 not 1..3) times
// mass * -0.6 as an impulse when large enough, else a plain velocity damping (0.95, or 0.7/0.6/0.9/0.875 by state);
// spin damping, the at-rest test (+0x20E) when slow and resting flat on a face, and the push-out added to +0x130.
// esc681: the function is the rigid-body base's own virtual slot 4 (vehiclesim.h CVehicleBaseView); the body is a
// forceinline member of the struct that has the fields.
void CVehicleBaseView::Func_109EA0()
{
    ((CVtCar *)this)->BodyContactStep();
}
__forceinline void CVtCar::BodyContactStep()
{
    char *c = (char *)this;
    CarAt<char>(c, 0x213) = 0;
    if (CarAt<int *>(c, 0x200)[0] == 0) {
        CarAt<char>(c, 0x212) = 0;
        CarAt<int>(c, 0x198) = 0;
        CarAt<float>(c, 0x194) = 0.0f;
        return;
    }
    // One record: the push-out sits directly below the pair buffer in the game's frame (two locals swap it with imp).
    struct {
        CVec4                      push;
        __declspec(align(16)) char pair[0x140];     // esc466: the game's frame (0x174) holds only 0x140 bytes here
    } contact;
    if (CarAt<char>(c, 0x20C) == 1 && g_4A52B2) {
        CarAt<char>(c, 0x212) = BoxContactTriangles(c + 0x1D0, CarAt<CMatrix *>(c, 0x204), c + 0x70,
                                                    CarAt<void *>(c, 0x200), &CarAt<CVec4>(c, 0x160),
                                                    &CarAt<CVec4>(c, 0x170), c + 0x190, &CarAt<CVec4>(c, 0x1A0),
                                                    &CarAt<CVec4>(c, 0x1B0), &contact.push);
    } else {
        char *buf = contact.pair;
        char *hit = &CarAt<char>(c, 0x212);
        *hit = SetupPairFromBody((CCollisionPair *)buf, (CCollisionBody *)c);
        CarAt<CVec4>(c, 0x140).v = CarAt<CVec4>(buf, 0x100).v;
        char *b214 = &CarAt<char>(c, 0x214);
        *b214 = CarAt<char>(buf, 0x111);
        CarAt<CVec4>(c, 0x160).v = CarAt<CVec4>(buf, 0xB0).v;
        CarAt<CVec4>(c, 0x170) = CarAt<CVec4>(buf, 0xC0);
        short *s190 = &CarAt<short>(c, 0x190);
        *s190 = CarAt<short>(buf, 0xE0);
        CarAt<CVec4>(c, 0x1A0).v = CarAt<CVec4>(buf, 0x120).v;
        CarAt<CVec4>(c, 0x1B0).v = CarAt<CVec4>(buf, 0x130).v;
        contact.push.v = CarAt<CVec4>(buf, 0xD0).v;
    }
    if (!CarAt<char>(c, 0x212)) {
        CarAt<int>(c, 0x198) = 0;
        CarAt<float>(c, 0x194) = 0.0f;
        return;
    }
    const CVec4 &point = CarAt<CVec4>(c, 0x160);
    const CVec4 &n = CarAt<CVec4>(c, 0x170);
    CVec4 v;
    v.v = ((CPlayerCar *)c)->VelocityAt(&point).v;
    CVec4 imp;
    float j = Func_106720((CImpulseBody *)c, &n, &point, &v, CarAt<float>(c, 0x1F8), &imp);
    if (j > 0.0f) {
        ((CCarEntity *)c)->ApplyForce(imp, point);
        CarAt<float>(c, 0x194) = j;
        CarAt<char>(c, 0x213) = 1;
    } else {
        CarAt<float>(c, 0x194) = 0.0f;
    }
    // esc466: vector code as the game's (addps gravity, operator*(float) splats, LengthSq 0x38BC0 per arm,
    // xyz-only stores of a scaled velocity, operator*= on the spin).
    // h2c: `v` is the one work vector (friction impulse, then each scaled velocity); the speed +0xBC and the first
    // spin damping go through the object, not through vel / w.
    bool driven = CarAt<char>(c, 0x215) == 1 || CarAt<char>(c, 0x215) == 2 || CarAt<char>(c, 0x215) == 3;
    if (!driven)
        v = Vec4Add(v, g_gravity4);
    float d = v.Dot(n);
    v = Vec4Sub(v, n * d) * CarAt<float>(c, 0x1F0) * -0.6f;
    CVec4 &vel = CarAt<CVec4>(c, 0xB0);
    if (driven) {
        if (LengthSq(v) > 1.0f) {
            ((CCarEntity *)c)->ApplyImpulse(v, point);
        } else {
            float k = 0.95f;
            v = vel * k;
            vel.x = v.x; vel.y = v.y; vel.z = v.z;
            CarAt<float>(c, 0xBC) *= k;
        }
    } else if (LengthSq(v) > g_contactSlideImpulse) {
        ((CCarEntity *)c)->ApplyImpulse(v, point);
    } else {
        float k;
        if (CarAt<char>(c, 0x215) == 6)
            k = 0.7f;
        else if (CarAt<char>(c, 0x215) == 7)
            k = CarAt<char>(c, 0x2BA) == 2 ? 0.6f : 0.9f;
        else
            k = 0.875f;
        v = vel * k;
        vel.x = v.x; vel.y = v.y; vel.z = v.z;
        CarAt<float>(c, 0xBC) *= k;
    }
    CVec4 &w = CarAt<CVec4>(c, 0xE0);
    CarAt<CVec4>(c, 0xE0) *= 0.99f;
    if (CarAt<char>(c, 0x215) == 6 || CarAt<char>(c, 0x215) == 7) {
        float k = 0.95f;
        w.v = (w * k).v;
        v = vel * k;
        vel.x = v.x; vel.y = v.y; vel.z = v.z;
    }
    if (1.0f > vel.w) {
        if (Abs(n.Dot(CarAt<CMatrix *>(c, 0x204)->row[1])) > 0.99f
            || Abs(n.Dot(CarAt<CMatrix *>(c, 0x204)->row[2])) > 0.99f
            || Abs(n.Dot(CarAt<CMatrix *>(c, 0x204)->row[0])) > 0.99f) {
            w *= 0.5f;
            if (0.3f > vel.w) {
                if (g_contactRestSpin > LengthSq(CarAt<CVec4>(c, 0xD0)))
                    CarAt<char>(c, 0x20E) = 1;
            }
        }
    }
    if (1.0f > vel.w)
        w *= 0.9f;
    CarAt<CVec4>(c, 0x180).v = contact.push.v;
    CarAt<CVec4>(c, 0x130) += contact.push;
    CarAt<int>(c, 0x198) = 1;
}

#include "vehicle/crashprops.h"

// FUNCTION: 0x00122d00 CarGatherContacts
// h1c 96 -> MATCH: the surface byte is written by the surface id's setter `word &= 0xFF00; word |= type` (CSurfaceId,
// vtcar.h): after constant folding only `lea eax,[eax+edx*2]; mov byte ptr [eax],0x26` is left, the address kept in a
// register by the (deleted) second access. All four copies are struct assignments; loop 2 steps `src` after the tail,
// loop 1 before it (`add ecx,0x40` last / first in the game).
// Earlier notes (superseded where they differ): (w57b 187 -> 96: the game's four copies are NOT one form: loop 1 (4 triangles) and the two extra lists are 64-byte STRUCT assignments (`((CContactTri *)h->m_4)[n] = src` with the list index `n` read once for the 0x60 test: loop 1 gives `add eax,[edx+4]` + the walk pointer's early `add ecx,0x40`, the lists give `[eax+ebx]` first), loop 2 (6 triangles) stays RumbleCopy64 (`mov ebx,[edx+4]`; [eax+ebx]); left: the four surface byte stores are `lea eax,[eax+edx*2]; mov byte [eax]` in the game (a typed CRumbleSurf element or a named element pointer folds the same: tried), loop 1 / loop 2 head pad (jmp over a pad in the game's loop 1, ours in loop 2), loop 2's count increment in EBX (ours EDX), the last loop's `[eax+edi+0x4b2]` operand order. Earlier esc463 867 -> 187: every statement re-reads the head at +0x200 (RUMBLE_HEAD/RUMBLE_TAIL), the fixed 4/6-triangle loops as `int i = N; do { .. } while (--i);` walking a src pointer (a counted for loop was unrolled: 4x, 6 by 3), the walk pointer biased +0x20 as the game's (c + 0x11F0, rows from src - 0x20), `count > 0` guards before the extra-list for loops; left: ours pushes EBP and keeps h->m_4 in EBP in loop 1 (the game adds [edx+4] straight into the destination there and uses EBX only in loop 2), the surface byte store is `lea eax,[eax+edx*2]; mov byte [eax]` in the game (ours folds it), loop-head pad/jmp (follows code size); car=ECX)
// The contact gather of a crashed car (slot 4 of the car vtable, while +0x210 and not (+0x1353 & 5)): collects the
// world triangles into the rumble list, adds the car's own front (+0x1350: 4) / full (+0x1351: 6) triangles at
// +0x11D0 (surface 0x26) and, while +0x215 == 1, the extra lists +0x1590 (+0x3A50) and +0x2010 (+0x3A58) up to 0x60
// (surface 0x21); then the contact pass 0x109EA0, the broken parts (state 2) 0x126D40, the wheels 0x1239C0 and
// (+0x212) the part target 0x10ED30.
void __fastcall CarGatherContacts(CVehicle *car)
{
    char *c = (char *)car;
    if (!CarAt<char>(c, 0x210) || (CarAt<unsigned char>(c, 0x1353) & 5))
        return;
    CarAt<void *>(c, 0x200) = &g_rumbleHead;
    g_rumbleHead.m_0 = 0;
    g_rumbleHead.m_4 = g_rumblePoolA;
    g_rumbleHead.m_8 = g_rumblePoolB;
    ((CVtCar *)c)->CollectSurfaces();
    // esc463: every statement re-reads the list head at +0x200 (the game reloads it after each store); the entry
    // is a surface id word, cleared and then given its type.
#define RUMBLE_HEAD (CarAt<CRumbleHead *>(c, 0x200))
#define RUMBLE_TAIL(surf_) \
    ((CSurfaceId *)RUMBLE_HEAD->m_8)[RUMBLE_HEAD->m_0].word = 0; \
    ((CSurfaceId *)RUMBLE_HEAD->m_8)[RUMBLE_HEAD->m_0].SetType(surf_); \
    RUMBLE_HEAD->m_0++
    int n0 = RUMBLE_HEAD->m_0;
    if (CarAt<char>(c, 0x1350)) {
        if (n0 < 0x5C) {
            const char *src = c + 0x11F0;   // the game's walk pointer sits 0x20 into each triangle
            int i = 4;
            do {
                CRumbleHead *h = RUMBLE_HEAD;
                ((CContactTri *)h->m_4)[h->m_0] = *(const CContactTri *)(src - 0x20);
                src += 0x40;
                RUMBLE_TAIL(0x26);
            } while (--i);
        } else {
            CarAt<char>(c, 0x1350) = 0;
        }
    }
    if (CarAt<char>(c, 0x1351)) {
        if (n0 < 0x5A) {
            const char *src = c + 0x11F0;
            int i = 6;
            do {
                CRumbleHead *h = RUMBLE_HEAD;
                ((CContactTri *)h->m_4)[h->m_0] = *(const CContactTri *)(src - 0x20);
                RUMBLE_TAIL(0x26);
                src += 0x40;
            } while (--i);
        } else {
            CarAt<char>(c, 0x1350) = 0;     // sic: the original clears +0x1350 here too
        }
    }
    if (CarAt<char>(c, 0x215) == 1) {
        if (CarAt<int>(c, 0x3A50) > 0) {
            for (int i = 0; i < CarAt<int>(c, 0x3A50); i++) {
                CRumbleHead *h = RUMBLE_HEAD;
                int n = h->m_0;
                if (n >= 0x60)
                    break;
                ((CContactTri *)h->m_4)[n] = ((const CContactTri *)(c + 0x1590))[i];
                RUMBLE_TAIL(0x21);
            }
        }
        if (CarAt<int>(c, 0x3A58) > 0) {
            for (int i = 0; i < CarAt<int>(c, 0x3A58); i++) {
                CRumbleHead *h = RUMBLE_HEAD;
                int n = h->m_0;
                if (n >= 0x60)
                    break;
                ((CContactTri *)h->m_4)[n] = ((const CContactTri *)(c + 0x2010))[i];
                RUMBLE_TAIL(0x21);
            }
        }
    }
#undef RUMBLE_TAIL
#undef RUMBLE_HEAD
    ((CVehicleBaseView *)c)->CVehicleBaseView::Func_109EA0();
    char *obj = CarAt<char *>(c, 0xCC0);
    for (int p = 0; p < CarAt<signed char>(CarAt<char *>(obj, 0x40), 0xC); p++) {
        if (CarAt<char>(CarAt<char *>(c, 0xCC4), 0x4B2 + p) == 2)
            car->Func_126D40(p);
        obj = CarAt<char *>(c, 0xCC0);
    }
    if (CarAt<char>(c, 0x1169))
        car->Func_1239C0();
    if (CarAt<char>(c, 0x212))
        Func_10ED30((CRecordTable *)g_64ACE8, car);
}

// esc665: the CarMgrFind call in an inline candidate (see the note at the declaration of 0x123000 above).
static __forceinline CCarView *CrashFindWheel(CCarView *car, int wheel)
{
    return CarMgrFind((CCarMgr *)&g_carMgr, car, wheel, 0);
}

// 0x123000 history (r1 5 -> MATCH: the part loop and the wheel loop are `i = 0; if (count > 0) { int off = K; do { ..
// i++; off += 4; } while (i < count); }`: a SOURCE byte offset declared inside the zero-trip guard gives `[eax+ebx]`
// (pointer, offset), `[ebx+ecx]` at the single-use load, and `mov ebx,K` after the `jle`; `off += 4` before `i++` or
// `++i` in the condition: 12; a guarded `for` with off in its init: 94; docs/research/batches/r1.md. Earlier: f32a 5 -> 5: 37 more forms of the `[eax+ebx]` rows, none moves them (pointer name / type, struct and 2-D array views, element pointers, sum order, inline offset helper, in-loop `int off` even when read after the loop); a SOURCE induction variable gives the game's order at all three kinds of site (`[eax+ebx]`, `[eax+ebx+0x30]`, `[ebx+ecx]`) but its `mov ebx,0xf90` stays before the zero-trip test wherever it is declared (9); 0x12C860's wear loop has the same rows; docs/research/batches/f32a.md. f31a 16 -> 5 (insns 446 of 446):the drag force is a named CVec4 assigned with operator= (`dragForce = dir * drag; force += dragForce`): spd gets the game's xmm1 and the vector xmm2 (an unnamed temporary or a `CVec4 x = ..` initialiser gives the reverse), and the `[edx+esi+0x4ac]` row follows (that row flips with the number of locals declared before it); left, 5 rows of one kind: the float reads at pointer + strength-reduced offset are `[eax+ebx]` in the game (pointer first) and `[ebx+eax]` in ours at the three multi-use sites (the single-use site `[ebx+ecx]` matches); 25 source forms did not move them, only a second source induction variable does (`mov ebx,0xf90` then sits before the zero-trip test: not the game's); see docs/research/batches/f31a.md. Earlier (f30a/w44) 87 -> 16: the +0x1354 increment as `x = x + 1` on a signed char and `steps = 2; dt *= 0.5f` order. w43b 839 -> 87 (skeleton diff 248 -> 16): `f += d * k` and the 0.95f / 0.9f damps as CVec4 operators (the game's aligned frame, mulps), CVec4::Dot members + maths.h Abs + LengthSq in the settle tests, the matrix pointer re-read per use, all four counted loops as BARE `for` (the bound is a field of this: one entry test, the bound re-read at the bottom; `if (n > 0) do {} while` hoisted it: 179 -> 87), no `integrate` flag (`if (!+0x20E) Func_123FD0(dt)` after the big if: VC threads the 20E stores), `if (half) {dt *= 0.5f; steps = 2;} else steps = 1;`, g_crashSettleFrames a real global, `!(0.05f >= x)` for the game's `comiss c,x; jae`; left: spd in xmm1 (game) vs xmm2 (ours) at the head (~25 rows of register numbers), `[eax+ebx]` vs `[ebx+eax]` address order in the damage-load loops (3 sites, tried dmg+constant expressions: no change), `+0x1354++` is load/inc cl/store in the game (ours `inc byte [m]`; char/signed char same), steps merged through EAX in the game; earlier: MVP draft from the disassembly; esc485 850 -> 839: CCarView::Func_125CF0 real leaf (this=ESI) and g_trackAudio defined + escaped in harness/vehicle/playercarrumble.callees.cpp, conventions now all SAME; car=ECX, dt on the stack; harness-visible since esc59: it used to cost 0x1202A0 its match, which was a module-size effect on 0x1202A0's own inlining, fixed there with Vec4Add; see that function)
// FUNCTION: 0x00123000 ?CrashStep@CVehicle@@QAEXM@Z
// h1c: a thiscall member (was __fastcall with a dummy EDX argument, which its callers loaded with an extra
// `xor edx,edx` the game does not have: 0x11BE50, 0x120F30).
// The wreck step of a crashed car: wheel/part damage states (0x4AC wheels, 0x4B2 parts; detach, CarMgrFind),
// quadratic air drag on +0xF0, then one step (two half steps in the 0x4D4FFC/0x4D5070 modes with 0x5A3759 set):
// damping of the spin/velocity, the settle test (slow, low spin, resting on wheels or on a face for more than
// 0x3EBF88 frames: +0x20E set, car alarm), else the rigid-body step 0x123FD0; the integration 0x109560; finally the
// broken-part steps 0x126520.
void CVehicle::CrashStep(float dt)
{
    char *c = (char *)this;
    bool half = false;
    if (g_fe_5A3759) {
        void *mode = *(void **)((char *)g_session + 0x1B8);
        if (mode && (mode == g_modeA || mode == g_modeB))
            half = true;
    }
    CarAt<char>(c, 0x1168) = 1;
    bool allDown = true;
    bool allGone = true;
    int i;
    for (i = 0; i < CarAt<signed char>(c, 0x1169); i++) {
        if (CarAt<char>(CarAt<char *>(c, 0xCC4), 0x4AC + i) != 3) {
            allGone = false;
            if (CarAt<char>(c, 0x8D3 + i * 0xC0))
                CarAt<char>(c, 0x1168) = 0;
            else
                allDown = false;
        }
    }
    if (allGone)
        allDown = false;
    float spd = CarAt<float>(c, 0xBC);
    float drag = spd * spd * -1.0f;
    CVec4 dragForce;
    dragForce = CarAt<CVec4>(c, 0xC0) * drag;
    CarAt<CVec4>(c, 0xF0) += dragForce;
    // r1: both damage loops walk the wear floats with a byte offset of their own (`off`), set up inside the
    // zero-trip guard and stepped with i: the game's `mov ebx,0xf90` after the `jle` and its `[eax+ebx]` reads
    // (pointer first). A compiler-made strength-reduction temp for `0xF90 + i * 4` comes out `[ebx+eax]`.
    i = 0;
    if (CarAt<signed char>(CarAt<char *>(CarAt<char *>(c, 0xCC0), 0x40), 0xC) > 0) {
        int off = 0xF90;    // part wear; the part's limit is 0x30 above it
        do {
            char *dmg = CarAt<char *>(c, 0xCC4);
            if (CarAt<float>(dmg, off) > CarAt<float>(dmg, off + 0x30)) {
                char s = dmg[0x4B2 + i];
                if (s == 0 || s == 1)
                    dmg[0x4B2 + i] = 2;
            }
            if (CarAt<float>(CarAt<char *>(c, 0xCC4), off) > g_crashPartBreak)
                DetachPart((CCarEntity *)c, i);
            i++;
            off += 4;
        } while (i < CarAt<signed char>(CarAt<char *>(CarAt<char *>(c, 0xCC0), 0x40), 0xC));
    }
    i = 0;
    if (CarAt<signed char>(c, 0x1169) > 0) {
        int off = 0xF78;    // wheel wear
        do {
            char *dmg = CarAt<char *>(c, 0xCC4);
            if (CarAt<float>(dmg, off) > 0.3f) {
                char s = dmg[0x4AC + i];
                if (s == 0 || s == 1)
                    dmg[0x4AC + i] = 2;
            }
            dmg = CarAt<char *>(c, 0xCC4);
            if (CarAt<float>(dmg, off) > 0.5f && dmg[0x4AC + i] == 2 && !(0.05f >= CarAt<float>(dmg, off - 0xAA8))) {
                dmg[0x4AC + i] = 3;
                CCarView *found = CrashFindWheel((CCarView *)c, i);
                if (!found)
                    CarAt<char>(CarAt<char *>(c, 0xCC4), 0x4AC + i) = 2;
                else
                    found->Func_106F20();
            }
            i++;
            off += 4;
        } while (i < CarAt<signed char>(c, 0x1169));
    }
    if (CarAt<char>(c, 0x116B)) {
        char *dmg = CarAt<char *>(c, 0xCC4);
        if (!dmg[0x4AC] && !dmg[0x4AD] && spd > 5.0f)
            Func_125E20(this);
        else
            CarAt<char>(c, 0x116B) = 0;
    }
    int steps;
    if (half) {
        steps = 2;
        dt *= 0.5f;
    } else {
        steps = 1;
    }
    for (; steps > 0; steps--) {
        if (!CarAt<char>(c, 0x211) && allDown && 1.0f > spd) {
            CarAt<float>(c, 0xE4) = CarAt<float>(c, 0xE4) * 0.95f;
            CVec4 d = CarAt<CVec4>(c, 0xB0) * 0.95f;
            CarAt<float>(c, 0xB0) = d.x;
            CarAt<float>(c, 0xB4) = d.y;
            CarAt<float>(c, 0xB8) = d.z;
            CarAt<float>(c, 0xBC) *= 0.95f;
        } else if (CarAt<char>(c, 0x1168)) {
            CarAt<float>(c, 0xE0) *= 0.99f;
            CarAt<float>(c, 0xE4) *= 0.99f;
            CarAt<float>(c, 0xE8) *= 0.97f;
        }
        if (1.0f > spd && (((CCarView *)c)->Func_125CF0(true) || CarAt<char>(c, 0x20E))) {
            CarAt<CVec4>(c, 0xE0) *= 0.9f;
            CVec4 d = CarAt<CVec4>(c, 0xB0) * 0.95f;
            CVec4 &vel = CarAt<CVec4>(c, 0xB0);
            vel.x = d.x;
            vel.y = d.y;
            vel.z = d.z;
            CarAt<float>(c, 0xBC) = CarAt<float>(c, 0xBC) * 0.95f;
            CarAt<signed char>(c, 0x1354) =CarAt<signed char>(c, 0x1354) + 1;
            bool flat = true;
            if (CarAt<char>(c, 0x212)) {
                const CVec4 &n = CarAt<CVec4>(c, 0x170);
                if (!(Abs(n.Dot(CarAt<CMatrix *>(c, 0x204)->row[1])) > 0.99f)
                    && !(Abs(n.Dot(CarAt<CMatrix *>(c, 0x204)->row[2])) > 0.99f)
                    && !(Abs(n.Dot(CarAt<CMatrix *>(c, 0x204)->row[0])) > 0.99f))
                    flat = false;
            } else {
                for (int w = 0; w < CarAt<signed char>(c, 0x1169); w++) {
                    const char *wh = c + 0x840 + w * 0xC0;
                    if (wh[0x93] && 0.98f > CarAt<CMatrix *>(c, 0x204)->row[1].Dot(*(const CVec4 *)wh)) {
                        flat = false;
                        break;
                    }
                }
            }
            if (0.5f > spd && g_crashSettleSpin > LengthSq(CarAt<CVec4>(c, 0xD0))
                && g_worldTime > CarAt<float>(CarAt<char *>(c, 0xCC4), 0xFFC) && (flat || allDown)
                && CarAt<signed char>(c, 0x1354) > g_crashSettleFrames) {
                for (int w = 0; w < CarAt<signed char>(c, 0x1169); w++)
                    CarAt<float>(c, 0x87C + w * 0xC0) = 0.0f;
                if (CarAt<char>(c, 0x215) != 1)
                    g_trackAudio.AddCarAlarm((CCarEntity *)c);
                CarAt<char>(c, 0x20E) = 1;
            }
        } else {
            CarAt<char>(c, 0x20E) = 0;
            CarAt<char>(c, 0x1354) = 0;
        }
        if (!CarAt<char>(c, 0x20E))
            Func_123FD0(dt);
        ((CVehicleBaseView *)this)->CVehicleBaseView::Func_109560(dt);
    }
    if (half)
        dt *= 2.0f;
    for (i = 0; i < CarAt<signed char>(CarAt<char *>(CarAt<char *>(c, 0xCC0), 0x40), 0xC); i++) {
        if (CarAt<char>(CarAt<char *>(c, 0xCC4), 0x4B2 + i) == 2)
            Func_126520(this, i, dt);
    }
}

#ifdef B3_WHOLE_PROGRAM
// g16 (g9 / g11 link-only form): CVehicle::Func_11AEF0 0x11AEF0 has a plain thiscall entry in the game (this = ECX,
// `mov edi,ecx`, both callers 0x11C0B7 / 0x11C571 `mov ecx,edi`). Nothing in the image explains ECX: no dword
// equals the address (g12's scan: not address-taken, no vtable), and LTCG's own choice for this body is not ECX
// (unpinned harness: this = EAX, w4c; whole-program link: this on the stack, loaded into EBX). So it is the
// declared convention kept (R1) by something the linker removed. With this pin and the one for Func_126520 in
// traffic/C_vt_003B1188.cpp, CPlayerCar::Func_11C490 0x11C490 MATCHes in the whole-program link (28 -> 0;
// 0x11BE50 111 -> 60). Whole-program link only: the harness driver pins the method itself (PIN_METHOD).
void LinkOnly_Pin11AEF0(int (CVehicle::**f)())
{
    *f = &CVehicle::Func_11AEF0;
}
#endif
