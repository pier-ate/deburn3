// Player car simulation, small members (provisional; config/tu_split.csv tu 379, 0x117240-0x120800).
#include "core/hconst/h1.h"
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
// surfaces.h (CCrashObj) defines its own CCollisionPair, which clashes with collisionhull.h's: rename it here.
#define CCollisionPair CCollisionPairSurf
#include "vehicle/surfaces.h"
#undef CCollisionPair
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

// FUNCTION: 0x00117240 PackQuat (NONMATCHING prologue, abs/sign/length block and the clamp/atan chain match; differs: the -1.0 clamp bound is loaded before the 1/len multiply in the game (xmm3, ours later in xmm2, so the clamp temps swap xmm3/xmm4/xmm2) and the final x87 chain is `fld az; fmul 2/pi; fimul 2k` where ours is `fild 2k; fld az; fmul 2/pi; fmulp`; tried: len>=/len< branch order (len< matches the layout), float cast vs int operand for 2k, named ring int, named t)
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
    if (len < 0.001f) {
        polar = 1.5707964f;
        azimuth = 0.0f;
    } else {
        u = u * (1.0f / len);
        u.x = ClampF(u.x, -1.0f, 1.0f);
        u.y = ClampF(u.y, -1.0f, 1.0f);
        u.z = ClampF(u.z, -1.0f, 1.0f);
        polar = 1.5707964f - ATan2(u.y, Sqrt(1.0f - u.y * u.y));
        azimuth = ATan2(u.x, Sqrt(1.0f - u.x * u.x));
    }
    int k = (int)(polar * 0.63661975f * 511.0f);
    float t = azimuth * 0.63661975f;
    int j = (int)(t * (k * 2));
    return (unsigned)(j + k * k) << 14 | mag;
}

// FUNCTION: 0x00117520 UnpackQuat (NONMATCHING ~12 SSE ops: x*sin/y*cos multiply order and temp regs for x*x/y*y (orig xmm7 temps, y copy after comiss), ww squared as mulss xmm3,xmm3; tried: named q.xyzw fields, ka split, k2 hoist, ww forms, x/y source order)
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
    float ww = w;
    ww *= ww;
    float r = Sqrt(1.0f - ww);
    if (r > 0.001f) {
        q.x = r * sb;
        q.y = r * ca;
        float zz = 1.0f - q.x * q.x - q.y * q.y - ww;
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
    char    pad0000[0x2470];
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
    char            padC0[0x204 - 0xC0];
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

extern bool g_fe_5A3759;                // 0x005A3759 (app/racetask.h)
extern bool g_hudShowIcon;              // 0x004AE1DC (hud/hudwidget.h)

// FUNCTION: 0x00118410 (NONMATCHING instruction mix agrees up to the pad/button reads, but the game keeps car in ESI and the pad in EBX (ours the reverse; the game loads the car argument late, after IsShowingReplay and the session test) and its frame is 0x124 vs ours 0xd8 (more live locals: the quaternion/matrix temporaries are separate slots); the AddAward slot argument (EAX, hidden in the pseudo-C) is a guess (racer+0x27D0); tried: plain-float m_B0 (an aligned CVec4 in the view shifted every field by 0x10), pad/car local order)
// The per-frame control update of a player car: pad -> CCarControls (or the replayed/recorded packet), the boost
// and music hooks, then the steer-assist rotation of the velocity. car on the stack, ret 4.
void __stdcall UpdatePlayerControls(CCtlCarView *car)
{
    CVec4 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    bool replay = g_race.IsShowingReplay();
    bool twoPlayerCrash = false;
    bool showIcon;
    if (g_session && (void *)g_session == (void *)&g_crashSetup2P)
        twoPlayerCrash = true;
    if (!replay) {
        showIcon = false;
    } else {
        if (car->m_boost < 2.0f && ((car->m_controls.buttons & 4) || g_hudShowIcon))
            showIcon = true;
        else
            showIcon = false;
        if (car->m_lastBoost >= 0.0f) {
            if (g_worldTime - car->m_lastBoost < 0.9f) {
                showIcon = true;
            } else {
                car->m_lastBoost = -1.0f;
                showIcon = false;
            }
        }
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
    if (!g_752D33) {
        CMatrix m = ((CQuatPos *)((char *)&g_playerFlows[racer->m_27D0] + 0x270))->ToMatrix();
        CMatrix m2;
        m2.row[0].v = m.row[0].v;
        m2.row[1].v = m.row[1].v;
        m2.row[2].v = m.row[2].v;
        m2.row[3].v = m.row[3].v;
        CQuat q;
        m2.GetQuat(q);
        car->m_controls.value = PackQuat(&q);
    }
    float b17 = pad->Value(17);
    if (b17 > 1.0f)
        b17 = 1.0f;
    if (b17 > 0.1f)
        car->m_controls.buttons |= 1;
    float b18 = pad->Value(18);
    if (b18 > 1.0f)
        b18 = 1.0f;
    if (b18 > 0.1f)
        car->m_controls.buttons |= 2;
    float b16 = pad->Value(16);
    if (b16 > 1.0f)
        b16 = 1.0f;
    if (b16 != 0.0f)
        car->m_controls.buttons |= 4;
    CMemStream *s = (CMemStream *)&g_snapshot.f60;
    if ((unsigned)(s->m_size + (s->m_base - s->m_cur)) > 7) {
        CControlPacket pkt;
        s->Read(&pkt, 8);
        if (!g_snapshot.f84) {
            s->m_cur -= 8;
            if (s->m_cur > s->m_high)
                s->m_high = s->m_cur;
            car->m_controls.PackFull(&pkt, 0);
            s->Write(&pkt, 8);
            g_snapshot.f80++;
        }
        memset(&car->m_controls, 0, 0x1C);
        car->m_controls.Unpack(&pkt);
        g_snapshot.f7c++;
    }
    bool music = false;
    if (!g_fe_5A3759) {
        music = true;
    } else if (((CCtlSessionView *)g_session)->m_mgr->V37() == 3) {
        music = true;
    }
    bool hold = false;
    if (music && g_raceState.numLocal == 1) {
        if (!replay) {
            if (!(car->m_controls.buttons & 4)) {
                hold = false;
                goto clearMark;
            }
            hold = true;
            g_60EA24 = 5;
        } else {
            hold = showIcon;
            if (!showIcon) {
clearMark:
                if (car->m_4AC7) {
                    g_60EA24 = 1;
                    g_audio3EBFD0 = 1.0f;
                    car->m_4AC7 = 0;
                }
                goto afterMark;
            }
            if (car->m_lastBoost >= 0.0f)
                g_60EA24 = 4;
            else
                g_60EA24 = 3;
        }
        g_audio3EBFD0 = 0.75f;
        car->m_4AC7 = 1;
    }
afterMark:
    if (car->m_4AC6 && replay && (car->m_controls.buttons & 1)) {
        car->V8(0);
        car->m_lastBoost = g_worldTime;
        g_breakerState.AddAward(racer->m_27D0, 1);
        car->m_4AC6 = 0;
    }
    if (!twoPlayerCrash) {
        CCtlSessionMgr *mgr = g_session ? ((CCtlSessionView *)g_session)->m_mgr : 0;
        if (!(mgr && mgr->V48())) {
            if (!car->m_4AC3)
                return;
            goto haveHold;
        }
    }
    hold = car->m_4AC3;
haveHold:
    if (hold && ((car->m_boost <= 5.0f && car->m_boost != 5.0f) || showIcon) && 1.0f < car->m_B0.w &&
        0.5f < Abs(car->m_controls.aux) + Abs(car->m_controls.steer)) {
        CQuat uq = UnpackQuat(car->m_controls.value);
        CMatrix um = uq.ToMatrix();
        CVec4 fwd;
        CVec4 want;
        fwd.x = um.row[0].x;
        fwd.y = 0.0f;
        fwd.z = um.row[0].z;
        fwd.w = um.row[0].w;
        want.x = um.row[2].x;
        want.y = um.row[2].y;
        want.z = um.row[2].z;
        want.w = um.row[2].w;
        fwd.Normalise();
        want.y = 0.0f;
        want.Normalise();
        float st = 0.0f - car->m_controls.steer;
        float ax = car->m_controls.aux;
        want.x = fwd.x * st + want.x * ax;
        want.y = fwd.y * st + want.y * ax;
        want.z = fwd.z * st + want.z * ax;
        want.w = fwd.w * st + want.w * ax;
        want.Normalise();
        if (car->m_lastBoost > 0.0f && showIcon) {
            float k = twoPlayerCrash ? 0.25f : 0.15f;
            CVec4 t;
            t.x = car->m_B0.x + want.x * k;
            t.y = car->m_B0.y + want.y * k;
            t.z = car->m_B0.z + want.z * k;
            t.w = car->m_B0.w + want.w * k;
            car->m_B0.x = t.x;
            car->m_B0.y = t.y;
            car->m_B0.z = t.z;
        }
        CVec4 side = Vec4Cross(fwd, want);
        float cosA = fwd.Dot(want);
        float turn = side.Dot(up);
        float ang = ACosDeg(cosA);
        if (0.0f < turn)
            ang = ang * -1.0f;
        float lim = ang;
        if (Abs(ang) > 8.0f) {
            float cap = twoPlayerCrash ? 0.75f : 0.4f;
            cap = cap / (car->m_boost + 1.0f);
            float neg = 0.0f - cap;
            if (ang <= neg)
                lim = neg;
            if (cap <= lim)
                lim = cap;
            CMatrix rot = CMatrix::Rotation(up, lim);
            CVec4 vel;
            vel.x = car->m_B0.x;
            vel.y = car->m_B0.y;
            vel.z = car->m_B0.z;
            vel.w = car->m_B0.w;
            CVec4 turned = TransformDirection(rot, vel);
            car->m_B0.x = turned.x;
            car->m_B0.y = turned.y;
            car->m_B0.z = turned.z;
            car->m_4AC5 = 1;
        }
        if (car->m_1540) {
            float d = lim * -0.5f;
            if (d <= -1.2f)
                d = -1.2f;
            if (1.2f <= d)
                d = 1.2f;
            d = car->m_3A78 + d;
            if (Abs(d) <= 17.0f) {
                CMatrix rot = CMatrix::Rotation(up, d);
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
    Func_118E60(m_partState, m_3A80);
    Func_11FC60(a, b);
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
    Func_109560(a);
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
void CListCursor::Next()
{
    if (m_index >= 0 && m_index < m_count) {
        m_index++;
        m_5C = 1;
        m_58 = 0.35f;
    }
}

// FUNCTION: 0x0011a7e0
void CListCursor::Prev()
{
    if (m_index >= 2) {
        m_index--;
        m_5C = 1;
        m_58 = 0.35f;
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
void Orthonormalise(CMatrix *m);        // 0x000FF270 (src/net/C_vt_003AC6E8.cpp; this=ESI)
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
    int     m_1390;                     // +0x1390
    char    pad1394[0x141C - 0x1394];
    float   m_141C, m_1420, m_1424, m_1428, m_142C;
    int     m_1430;                     // +0x1430 = m_1390
    float   m_1434, m_1438, m_143C;
    int     m_1440;                     // +0x1440 = m_1390
    char    m_1444, m_1445, m_1446;
    char    pad1447[0x1524 - 0x1447];
    int     m_1524;                     // +0x1524
};

// FUNCTION: 0x0011f890 ?Func_11F890@CVehicle@@QAE_NHH@Z (NONMATCHING frame size, convention and the callee set agree; the scheduling differs: the game stores the 0x141C..0x1524 fields in order, then the six zero vectors, the zero local and m_c0 before it computes &g_worldStreams[m_217], ours hoists that index above the stores and puts the 0x1430/0x1440 copies first; tried: chained vs separate stores, CVec4 operator= vs .v, early m local, one view struct for m_216/m_217, a copy local for 0x1390)
bool CVehicle::Func_11F890(int a, int b)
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
    c->m_c0.v = m->row[2].v;
    m = c->m_matrix;
    c->m_216 = WorldSectionAt(&g_worldStreams[c->m_217], &m->row[3]);
    if (c->m_216 != -1 || (c->m_215 != 2 && c->m_215 != 3)) {
        CVec4 seg[2];
        seg[0].v = m->row[3].v;
        seg[0].y = m->row[3].y + 4.0f;
        seg[1].v = m->row[3].v;
        seg[1].y = m->row[3].y - 5.0f;
        SGroundHit hit;                 // hit position, surface normal
        if (g_worldStreams[c->m_217].QueryB(c->m_216, seg, &hit)) {
            CMatrix *mat = c->m_matrix;
            float h = m_wheels[0].m_00;
            *mat = LookAt(hit.normal, mat->row[2]);
            c->m_matrix->row[3] = Vec4Add(hit.pos, hit.normal * h);
            Orthonormalise(c->m_matrix);
            SetCarMatrix(c->m_matrix, (CVtCar *)this);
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
            for (int i = 0; i < m_numWheels; i++)
                *(int *)&m_wheels[i] = *((int *)&m_wheels[i] + 1);
            c->m_f0.v = zero.v;
            c->m_100.v = zero.v;
            c->m_110.v = zero.v;
            c->m_120.v = zero.v;
            c->m_130.v = zero.v;
            Func_123FD0(g_frameTime);
            return true;
        }
        CVec4 t0;
        t0.v = zero.v;
        SetVelocityRatios(t0);
        Func_11BC60(0);
        Func_1239C0();
        for (int i = 0; i < m_numWheels; i++)
            *(int *)&m_wheels[i] = *((int *)&m_wheels[i] + 1);
        c->m_f0.v = zero.v;
            c->m_100.v = zero.v;
            c->m_110.v = zero.v;
            c->m_120.v = zero.v;
            c->m_130.v = zero.v;
        Func_123FD0(g_frameTime);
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
bool PointsClose(const CVec4 *a, const CVec4 *b)
{
    CVec4 d = Vec4Sub(*b, *a);
    if (Abs(d.y) < 0.5f && d.x * d.x + d.z * d.z < 0.2f)
        return true;
    return false;
}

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
    char           pad90[0xB0 - 0x90];
    CAabb          box;                 // +0xB0 (0x20 bytes)
    int            countFlat;           // +0xD0
    int            countWall;           // +0xD4
    char           padD8[4];
    unsigned short surface;             // +0xDC
};

// FUNCTION: 0x0011ac30 (NONMATCHING prologue and the replay check match; the game addresses locals from an EBP frame (push ebx; mov ebx,esp; push ecx; and esp,-16; push ebp; mov ebp,esp; sub esp,0x158) where ours uses ESP, the transform loop in the game walks esi/edi pointers (destination pointer spilled to [ebp-4]) with rows in xmm4-7 and ours schedules the three loads differently; the clip/sum/min-max tail was not compared; tried: x/y/z float locals, pointer walk with hoisted row registers)
// Adds one world-mesh triangle to the car's contact sums: skipped in the replay when the surface or any wheel is
// surface 0x26, when its corners are all close together, or when the clip against the box leaves less than a triangle.
void __stdcall AddContactTriangle(CVehicle *car, const CContactTri *tri, unsigned short surface, CContactAccum *acc)
{
    if (g_race.IsShowingReplay()) {
        if ((char)surface == 0x26)
            return;
        for (int i = 0; i < car->m_numWheels; i++) {
            if (((char *)car)[0x8D0 + i * 0xC0] == 0x26)
                return;
        }
    }
    CVec4 p[3];
    __m128 r0 = acc->m.row[0].v, r1 = acc->m.row[1].v, r2 = acc->m.row[2].v, r3 = acc->m.row[3].v;
    const CVec4 *src = tri->v;
    CVec4 *dst = p;
    for (int i = 0; i < 3; i++, src++, dst++) {
        dst->v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_load1_ps(&src->x), r0), r3),
                                       _mm_mul_ps(_mm_load1_ps(&src->y), r1)),
                            _mm_mul_ps(_mm_load1_ps(&src->z), r2));
    }
    if (Abs(tri->n.y) < 0.2f) {
        CVec4 d = Vec4Sub(p[0], p[1]);
        if (Abs(d.y) < 0.5f && d.x * d.x + d.z * d.z < 0.2f)
            return;
        if (PointsClose(&p[2], &p[0]))
            return;
        if (PointsClose(&p[2], &p[1]))
            return;
    }
    CVec4 clipped[16];
    int n = ClipTriangleToBox(p, clipped, &acc->box);
    if (n < 3)
        return;
    bool flat = tri->n.y > 0.7f;
    __m128 sum = clipped[0].v;
    for (int i = 1; i < n; i++)
        sum = _mm_add_ps(sum, clipped[i].v);
    CVec4 total;
    total.v = sum;
    CVec4 c = total * (1.0f / (float)n);
    if (flat) {
        if (c.y > 0.35f)
            return;
        acc->nWall.v = _mm_add_ps(acc->nWall.v, tri->n.v);
        acc->sumWall.v = _mm_add_ps(acc->sumWall.v, c.v);
        acc->countWall++;
    } else {
        acc->nLo = Vec4Min(acc->nLo, tri->n);
        acc->nHi = Vec4Max(acc->nHi, tri->n);
        acc->sumFlat.v = _mm_add_ps(acc->sumFlat.v, c.v);
        acc->countFlat++;
    }
    if ((acc->surface & 0xFF) == 0 || (surface & 0xFF) < (acc->surface & 0xFF))
        acc->surface = surface;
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
        if (-0.7f > it->normal.y)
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

// FUNCTION: 0x0011bc60 CVehicle::Func_11BC60 (NONMATCHING zero constant hoisted into EBX (xor ebx,ebx; cmp edx,ebx) and the aligned-frame sub esp,0x2c vs 0x28, so the rest shifts; tried: unrolled for, do-while loop)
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
    q.x = v->m_matrix->row[3].x;
    q.y = v->m_matrix->row[3].y;
    q.z = v->m_matrix->row[3].z;
    v->m_contacts->count = 0;
    CWorldStream *ws = &g_worldStreams[v->m_stream];
    q.w = v->m_vel.Length() + step;
    g_contactLock = 0;
    v->m_section = WorldSectionAt(ws, &v->m_matrix->row[3]);
    SStreamBlock *blk = ws->ReadyB(v->m_section);
    if (blk)
        WalkMesh(blk->m_A0, &q, (void *)PlayerContactCallback, this);
    if (v->m_1351) {
        if (v->m_contacts->count < 0x5A) {
            int i = 0;
            do {
                v->m_contacts->tris[v->m_contacts->count] = v->m_hull[i];
                v->m_contacts->ids[v->m_contacts->count] = 0;
                *(char *)&v->m_contacts->ids[v->m_contacts->count] = i < 2 ? 0x26 : 0x1A;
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

// FUNCTION: 0x0011f800 (NONMATCHING: the game reloads vel [+0xE0] for the final subps and keeps the d/k temporaries in separate slots (+8 for k, +0xC for d) with both splats loaded before the multiplies; ours keeps vel in a register and reuses slot +0xC; tried: operator-= vs Vec4Sub, n by reference vs copy, k before/after d, k inline)
void CVehicle::ClipVelocity()
{
    CVec4 &vel = *(CVec4 *)((char *)this + 0xE0);
    CVec4 n;
    n = m_matrix->row[2];
    float k = *(float *)((char *)this + 0x13D8);
    float d = n.Dot(vel);
    vel -= n * d * k;
}

// Raw field access for the parts of the player car that vehiclesim.h doesn't name yet.
template <class T> static inline T &CarAt(void *base, int offset) { return *(T *)((char *)base + offset); }
struct CDefTable { char pad00[0xC]; signed char m_count; };     // the table at CarDef+0x40: count at +0xC

// FUNCTION: 0x00119c00 (NONMATCHING one instruction: the loop's `lea eax,[ecx+edx+0x4b2]` is [edx+ecx+0x4b2] here (base/index swapped); tried: ptr+int, int+ptr, array index, (char*)(i+K)+ptr, store/local order for g_60EA24 (fixed by escaping it in the driver))
void CVehicle::Func_119C00()
{
    if (CarAt<char>(CarAt<void *>(this, 0x1580), 0x19BE)) {
        Func_11FE90();
        g_60EA24 = 1;
        void *ps = CarAt<void *>(this, 0xCC4);
        char *sub = &CarAt<char>(this, 0x3A80);
        g_audio3EBFD0 = 1.0f;
        Func_118E60(sub, ps);
        int i = 0;
        if (CarAt<CDefTable *>(CarAt<char *>(this, 0xCC0), 0x40)->m_count > 0) {
            do {
                char *state = &((char *)CarAt<void *>(this, 0xCC4))[i + 0x4B2];
                if (*state == 3)
                    *state = 4;
                i++;
            } while (i < CarAt<char *>(CarAt<char *>(this, 0xCC0), 0x40)[0xC]);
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

// FUNCTION: 0x0011a810 (NONMATCHING regalloc: game keeps i=ESI, car=EDI/EBX reloaded from the stack, bank=EBP; ours i=ESI,bank=EBX; Register(0x132D10) stand-in could not get car into EBX (callee EAX=record,EBX=car); tried: PIN_FUNC, volatile car, 3 stand-in shapes)
CVehicleTuning * __stdcall AcquireTuning(CVehicleTuning *bank, CVehicle *volatile car)
{
    CTuningBank *b = (CTuningBank *)bank;
    for (int i = 0; i < 6; i++) {
        CVehicleTuning *t = b->m_slots[i];
        if (!t) {
            t = &bank[i];
            b->m_slots[i] = t;
            RegisterTuning(t, car);
            CopyTuning(car, t);
            return b->m_slots[i];
        }
        SRacerId *id = (SRacerId *)car->m_racer;
        if (t->m_id == id->m_id) {
            CopyTuning(car, b->m_slots[i]);
            return b->m_slots[i];
        }
    }
    return 0;
}

// FUNCTION: 0x001177b0 (NONMATCHING one swap: the game stores [+0x3A78]=0.0 before [+0x4ACC]=(int)m_217, ours after; tried: local slot (movsx moves late), store before/after 3A78, 3A78 moved up)
bool CVehicle::InitRacerSlot(void *racer)
{
    extern char g_racers[];
    char *p = (char *)this;
    *(void **)(p + 0x1580) = racer;
    Func_1049A0(racer);
    EntityMgr_ClearBuffers(p + 0x1590);
    *(float *)(p + 0x3A70) = 1.0f;
    if (*(void **)(p + 0x1580))
        m_217 = *(void **)(p + 0x1580) != g_racers;
    *(int *)(p + 0x4ACC) = m_217;
    *(float *)(p + 0x3A70) = 1.0f;
    p[0x13FC] = 0;
    *(float *)(p + 0x3A74) = -1.0f;
    p[0x4AC0] = 0;
    p[0x4AC1] = 0;
    p[0x4AC4] = 0;
    p[0x4AC6] = 0;
    p[0x4AC7] = 0;
    p[0x4AC8] = 0;
    *(int *)(p + 0x3A7C) = 0;
    *(float *)(p + 0x3A78) = 0.0f;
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
    if (!g_race.IsShowingReplay() && t->m_130 > 0xCF) {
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

// CInput::JoltSmall / JoltLarge (0x17F00 / 0x17F60, src/game/game_004.cpp) as the game expands them here:
// they are header inlines in the original (their only out-of-line callers are 0x17EDE/0x17EEF).
static __forceinline void JoltSmallInline(CInput *in, char player, float time)
{
    if (in->rumbleOff || g_752D33 || g_557A70)
        return;
    if (in->CanRumble(player, 1) && time > in->smallTime[player])
        in->smallTime[player] = time;
}
static __forceinline void JoltLargeInline(CInput *in, char player, float amount, float time, float fade)
{
    if (in->rumbleOff || g_752D33 || g_557A70)
        return;
    if (in->CanRumble(player, 1) && amount > in->largeAmount[player]) {
        float *level = &in->largeAmount[player];
        *level = amount;
        in->largeTime[player] = time;
        in->largeFade[player] = fade;
        if (*level > 0.999999f)
            *level = 0.999999f;
    }
}

// FUNCTION: 0x0011fc60 ?Func_11FC60@CVehicle@@ (NONMATCHING only the inlined large-motor jolt block: the game loads the 0.6 time constant (xmm1) before the amount store and the 0.2 fade after it, ours loads each right before its store; everything else (this=EBX, lea ecx, racer slot, small block) matches; tried: char/int player, pointer local before/inside the if, store order, helper params)
void CVehicle::Func_11FC60(int a, int b)
{
    if (CarAt<char>(this, 0x210))
        return;
    CarAt<char>(this, 0x218) = (char)a;
    if (g_race.IsShowingReplay()) {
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
            JoltSmallInline(&g_race.input, player, 0.6f);
            break;
        case 1:
            JoltLargeInline(&g_race.input, player, 0.8f, 0.6f, 0.2f);
            break;
        }
    }
}

// FUNCTION: 0x0011fe90 (NONMATCHING the original computes `state != 3` as `cmp al,3; mov cl,1; jne; xor cl,cl` (cl kept for the test after the state==2 loads); ours emits setne cl, and otherwise identical; tried: if(state==3) flag=false forms (fold into je), ternary, ||-form with hoisted load, nested/duplicated call, go-flag)
void CVehicle::Func_11FE90()
{
    char *racer = (char *)m_racer;
    ((CEntityTable *)&g_carMgr)->ResetRacerSlot(CarAt<signed char>(racer, 0x19BC));
    if (!CarAt<char>(this, 0x210) || !CarAt<char>(m_racer, 0x19BE))
        return;
    ((C_vt_003B1188 *)this)->C_vt_003B1188::Reset();
    ((IRacerSlot4 *)m_racer)->Slot4();
    unsigned char state = CarAt<unsigned char>(this, 0x215);
    bool notThree = state != 3;
    char *other = 0;
    if (state == 2)
        other = CarAt<char *>(m_racer, 0x2440);
    if ((state != 2 || (other && other[0x1550])) && notThree)
        Func_11F890(1, 0);
    if (g_race.IsShowingReplay()) {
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
// FUNCTION: 0x0011ffa0 ?Func_11FFA0@CVehicle@@ (NONMATCHING block layout, branch conditions, Length/Abs sequences, Normalise/Dot out-of-line calls and VelocityAt result read through EAX all match; differs: the saved speed lives in xmm3 here (xmm0 in the game, reloaded from [esp+0x1c] at the 29.0 test, no reload at the loop bottom) so the slow test/constants shift registers, and the drag type argument is movzx here vs the game xor ecx/mov cl/and ecx,0xff; tried: speed local vs m_speed in the slow test, & 0xFF / unsigned char type, branch order, goto-shared A block, reading mode afresh)
// Classifies each wheel's surface state from its slip (|wheel speed ratio| against the ground speed), the player's
// gear/handbrake state and the speed, then adds the drag of the surface type.
// HAND-ASM: core/maths.h Abs and CVec4::Length expanded (inline_depth(0) keeps the out-of-line Normalise (0x11640)
// and Dot (0x13C60) but also stops the header inlines).
#pragma inline_depth(0)
void CVehicle::Func_11FFA0()
{
    float speed = m_speed;
    int i = 0;
    if (FAT(int, m_racer, 0x179C) != 0) {
        int slow = 0;
        if (speed < FAT(float, this, 0x13AC) * 0.44694445f || FAT(int, this, 0x14C8) == -1)
            slow = 1;
        for (i = 0; i < m_numWheels; i++) {
            SWheelView *w = (SWheelView *)&m_wheels[i];
            w->m_28 = 0;
            if (!w->m_63)
                continue;
            CVec4 vel;
            vel.v = ((CPlayerCar *)this)->VelocityAt((const CVec4 *)((char *)w - 0x40)).v;
            float len;
            {
                __m128 sq = _mm_mul_ps(vel.v, vel.v);
                __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
                __m128 l = _mm_add_ss(sq, yzwx);
                __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
                CVec4 t;
                t.v = _mm_add_ss(l, zwxy);
                t.v = _mm_sqrt_ss(t.v);
                _mm_store_ss(&len, t.v);
            }
            if (slow) {
                float slip = w->m_00 * w->m_0C;
#if defined(_M_IX86)
                __asm {
                    fld     slip
                    fabs
                    fstp    slip
                }
#else
                slip = fabsf(slip);
#endif
                if (slip - len > 2.0f)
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
                        float slip = w->m_00 * w->m_0C;
#if defined(_M_IX86)
                        __asm {
                            fld     slip
                            fabs
                            fstp    slip
                        }
#else
                        slip = fabsf(slip);
#endif
                        if (slip - len > 2.0f) {
                            w->m_28 = 3;
                            goto drag;
                        }
                    }
                    if (speed > 29.0f && i < 2) {
                        vel.Normalise();
                        if (FAT(CVec4, this, 0x1500).Dot(vel) < 0.99f)
                            w->m_28 = 4;
                    }
                }
            }
        drag:
            Func_1202A0(w->m_60 & 0xFF);
        }
    } else {
        FAT(char, this, 0x1529) = 0;
        for (i = 0; i < m_numWheels; i++) {
            float slip = m_wheels[i].m_0C * m_wheels[i].m_00;
#if defined(_M_IX86)
            __asm {
                fld     slip
                fabs
                fstp    slip
            }
#else
            slip = fabsf(slip);
#endif
            if (slip > 2.0f) {
                ((SWheelView *)&m_wheels[i])->m_28 = 1;
                FAT(char, this, 0x1529) = 1;
            }
        }
    }
}
#pragma inline_depth()

// FUNCTION: 0x001202a0
void CVehicle::Func_1202A0(int type)
{
    float f = m_speed;
    CVec4 &c0 = CarAt<CVec4>(this, 0xC0);
    CVec4 &imp = CarAt<CVec4>(this, 0xF0);
    switch (type) {
    case 17:
        f = f * 0.0223694f;
        f = f * CarAt<float>(this, 0x1F0);
        f = f * -0.7f;
        imp += c0 * f;
        break;
    case 12: case 13:
        f = f * 0.0223694f;
        f = f * CarAt<float>(this, 0x1F0);
        f = f * -0.9f;
        imp += c0 * f;
        break;
    case 14: case 15:
        f = f * 0.0223694f;
        f = f * CarAt<float>(this, 0x1F0);
        f = f * -1.2f;
        imp += c0 * f;
        break;
    case 16: case 18: case 19: case 20:
        f = f * 0.0223694f;
        f = f * CarAt<float>(this, 0x1F0);
        f = f * -1.5f;
        imp += c0 * f;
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

// FUNCTION: 0x00119f40 (NONMATCHING the original zeroes +0x560 through a lea ecx pointer with EAX (after the rep stosd) and computes lea ebp/xor eax/mov edi before lea edx,[esi+0x570]; ours stores through ESI with EBX and hoists lea edx first; all else identical; tried: member stores, int* local, memset(16), Clear() helper, direct member exprs)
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
    ((CZero4 *)s->m_560)->Clear();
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
    a->m_head = -1;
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

// FUNCTION: 0x0011a020 ?Init@CCrashObj@@QAE_NPBUCMatrix@@PBMPAI@Z (NONMATCHING body, conventions (this=EAX, model=EDI, vec=EBX) and the call set-up match; left: the SetCarMatrix args are set up edx before eax, the real MakeBox callee in the harness takes this on the stack, the game keeps the dead [a]=-1 store of the buffer head and loads lea ecx/edx for the buffer in the other order; tried: CMatrix copy-construct (rep movsd, wrong convention) vs row assignment (fixed it))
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
    SetCarMatrix(model, (CVtCar *)this);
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
    ((CHull *)b)->MakeBox(*(const CHullVec *)&v[1], *(const CHullVec *)&v[0]);
    o->m_1f0 = MaxF((o->m_1d0.x - o->m_1e0.x) * (o->m_1d0.z - o->m_1e0.z) * 200.0f, 100.0f);
    ((CVehicle *)this)->Func_109BB0();
    o->m_224 = g_worldTime + 10.0f;
    CRumbleBufA *a = &o->m_230;
    a->m_head = -1;
    o->m_200 = a;
    a->m_hi = (char *)a + 0x310;
    a->m_head = 0;
    a->m_lo = (char *)a + 0x10;
    CRandom &rng = *(CRandom *)g_64ACE8;
    CVec4 vel;
    vel.x = (float)(unsigned)rng.Int() * g_breakerRandScale - 0.5f;
    vel.y = (float)(unsigned)rng.Int() * g_breakerRandScale * 0.5f;
    vel.z = (float)(unsigned)rng.Int() * g_breakerRandScale - 0.5f;
    float t = ((float)(unsigned)rng.Int() * g_breakerRandScale + 1.0f) * 5.0f;
    vel *= t;
    ((CVehicle *)this)->SetVelocity(vel);
    o->m_1f4 = o->m_1d0.y - (o->m_1d0.y - o->m_1e0.y) * 0.5f;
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

#pragma inline_depth(0)
// FUNCTION: 0x001205e0 (NONMATCHING prologue, TorqueAt call and the checks match; block layout inverted: the game falls through the sign test into the plain m_impulse add and puts the ApplyImpulse call last, ours puts the add last (jnp instead of jp), and the abs/sign temporaries use slot +8 instead of +0xC with xmm1 preloaded; tried: bool plain, nested if/else, goto, != form, one reused union, Abs helper (out of line under inline_depth(0)))
void CCarEntity::ApplyImpulseCapped(const CVec4 &impulse, const CVec4 &point)
{
    CONV_STACK_ASM(point);
    const CCarSpinView *v = (const CCarSpinView *)this;
    CVec4 d = v->m_d0;
    CVec4 t;
    TorqueAt(t, point, impulse);
    if (v->m_1524 != 2 && v->m_1524 != 1) {
        float spin = d.y;
#if defined(_M_IX86)
        // HAND-ASM: core/maths.h Abs expanded (0x120635: movss [esp+0xC],xmm0; fld; fabs; fstp;
        // movss xmm1 from the slot); inline_depth(0) would call Abs out of line.
        __asm fld spin
        __asm fabs
        __asm fstp spin
#else
        spin = Abs(spin);
#endif
        if (!(spin > 2.0f))
            goto full;
        union { float f; unsigned int u; } s;
        s.f = d.y;
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        float sa = s.f;
        s.f = t.y;
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        if (!(sa == s.f))
            goto full;
    }
    m_impulse.v = _mm_add_ps(m_impulse.v, impulse.v);
    return;
full:
    ApplyImpulse(impulse, point);
}
#pragma inline_depth()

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
    c->m_gear = ((CGearbox *)((char *)this + 0x1448))->SelectGear(c->m_149C, 0.0f, m_speed, c->m_9F0);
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

// FUNCTION: 0x001206d0 (NONMATCHING prologue, convention and the cross product match; same unsolved layout as 0x1205E0/0x12F8E0: the game falls through the sign test into the plain m_force add and puts the ApplyForce call last, and all abs/sign temporaries share slot +0xC with t.y preloaded into xmm1; ours uses slot +8 for some and the add last; tried: goto form, single union incl. abs, local copies of d.y/t.y in a scoped union, pointer-pun unsigned locals, union reused for abs)
void ApplyForceCapped(CCarForceView *car, const CVec4 &force, const CVec4 &point)
{
    CVec4 d = car->m_d0;
    CVec4 pos = car->m_matrix->row[3];
    int state = car->m_1524;
    CVec4 t = Vec4Cross(Vec4Sub(point, pos), force);
    if (state != 2 && state != 1) {
        if (!(Abs(d.y) > 3.0f))
            goto full;
        union { float f; unsigned int u; } s;
        s.f = d.y;
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        float sa = s.f;
        s.f = t.y;
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        if (!(sa == s.f))
            goto full;
    }
    car->m_force = Vec4Add(car->m_force, force);
    return;
full:
    ((CCarEntity *)car)->ApplyForce(force, point);
}

// ---- p227_veh: 0x11A490 (slot 4), 0x11A8F0 (SetInput helper) and 0x11C490 (multi-step update) ----

// FUNCTION: 0x0011a490 CVehicle::Func_11A490 (NONMATCHING ESI/EDI roles swapped: the game keeps the saved list in ESI and the section-lookup position in EDI (lea edi,[eax+0x30]), ours the reverse, and it hoists the row-3 add into a callee-saved register instead of reloading m_204 per block; tried: int section, saved at top vs lazy, p declared early, p=0 init, inline &row[3] x2)
// Keeps the contact triangles around the car: while the car stays inside the anchor radius they are kept,
// otherwise the anchor moves to the car and the triangles are gathered again (into the scratch list at
// 0x5A3AA0, the saved list receives a copy when it fits).
void CVehicle::Func_11A490()
{
    int section = m_216;
    const CVec4 *p = 0;
    CContactList *saved = CarAt<CContactList *>(this, 0x200);
    int &head = CarAt<int>(this, 0x230);                // the rumble buffer's head (-1 = no anchor)
    CVec4 &anchor = CarAt<CVec4>(this, 0x560);          // anchor position, radius in w
    float &radius = CarAt<float>(this, 0x1CC);
    if (head != -1) {
        CVec4 pos = m_matrix->row[3];
        float dist = Vec4Sub(anchor, pos).Length();
        if (radius + dist > anchor.w)
            head = -1;
    }
    if (head != -1) {
        p = &m_matrix->row[3];
        m_216 = WorldSectionAt(&g_worldStreams[m_217], p);
        if ((void *)g_session == (void *)&g_crashSetup2P && m_216 == -1) {
            m_217 = 1 - m_217;
            m_216 = WorldSectionAt(&g_worldStreams[m_217], p);
        }
    } else {
        CVec4 pos = m_matrix->row[3];
        anchor.x = pos.x;
        anchor.y = pos.y;
        anchor.z = pos.z;
        float old = radius;
        radius = anchor.w = old + g_rumbleAnchorPad;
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
        ((CVtCar *)this)->Func_109EA0();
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

// FUNCTION: 0x0011a8f0 CPlayerCar::Func_11A8F0 (NONMATCHING prologue (and esp,-16 / push ecx / convention) and the call sequence match; the car-id test chain is jump-threaded here (the first id's high-word miss goes straight to the end) while the game falls into the next id's tests, and the game stores [+0x1440] after the byte stores via a mov ecx,eax copy while ours stores it next to [+0x1430]; tried: goto/else-if forms, IdIs inline helper, local gear vs two reads)
// Attaches the car to its input record: matrices, tuning record, gearbox, per-car steering limits, and
// clears every per-run state field.
bool CPlayerCar::Func_11A8F0(CPlayerInput *in)
{
    CVehicle *car = (CVehicle *)this;
    car->Func_122830((char *)in + 0x10, (char *)in + 0x90);
    CarAt<CPlayerInput *>(this, 0x13F4) = in;
    CarAt<CVehicleTuning *>(this, 0x13F8) = AcquireTuning(g_vehicleTuning, car);
    ((CGearbox *)((char *)this + 0x1448))->Init((CCarView *)this);
    CarAt<char>(this, 0x218) = -1;
    unsigned lo = CarAt<unsigned>(in, 0x1970);
    unsigned hi = CarAt<unsigned>(in, 0x1974);
    float limit;
    if (lo == 0xA1182C00 && hi == 0x790798FB) {
        CarAt<float>(this, 0x1E0) = -1.2f;
        limit = 1.2f;
        goto setLimit;
    }
    if ((lo == 0xA1192600 && hi == 0x790798FB) || (lo == 0xA11A2000 && hi == 0x790798FB)) {
        CarAt<float>(this, 0x1E0) = -1.015f;
        limit = 1.015f;
    setLimit:
        CarAt<float>(this, 0x1D0) = limit;
    }
    car->Func_1203A0();
    CarAt<int>(this, 0x1430) = CarAt<int>(this, 0x1390);
    CarAt<char>(this, 0x13FC) = 0;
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
    CarAt<int>(this, 0x1440) = CarAt<int>(this, 0x1390);
    char *basis = (char *)this + 0x14E0;
    memset(basis, 0, 0x40);
    SetIdentityRows(basis);
    CarAt<float>(this, 0x152C) = -1.0f;
    CarAt<float>(this, 0x1534) = 1.0f;
    CarAt<float>(this, 0x1F4) = (CarAt<float>(this, 0x1D4) - CarAt<float>(this, 0x1E4)) * 0.1f;
    CarAt<float>(this, 0x1520) = 0.0f;
    CarAt<int>(this, 0x1524) = 0;
    CarAt<char>(this, 0x217) = 0;
    CarAt<float>(this, 0x1538) = 0.0f;
    CarAt<char>(this, 0x153D) = 0;
    CarAt<char>(this, 0x153E) = 0;
    CarAt<char>(this, 0x153F) = 0;
    CarAt<char>(this, 0x1540) = 0;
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

// FUNCTION: 0x0011c490 CPlayerCar::Func_11C490 (NONMATCHING the game keeps the loop counter in a stack slot ([esp+0xc], stored at entry with steps still in EBX) and reloads it at the loop top, ours holds it in ESI and has no entry spill; ours also hoists the racer load [+0x13F4] above the state compare; everything else (two-step loop, per-arm dt*2 calls, zero block, part loop, tail calls) matches; tried: i declared at top vs before the loop, ternary vs per-arm calls)
// Advances the car by `steps` physics steps of dt (the first argument is a float passed as raw bits: the
// caller, vehicle_005.cpp, declares it int). Steps run two at a time while more than one remains.
void CPlayerCar::Func_11C490(int a, int steps)
{
    float dt = *(float *)&a;
    CVehicle *car = (CVehicle *)this;
    CCarObject *obj = (CCarObject *)this;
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
    bool two = steps > 1;
    int i = steps;
    while (i > 0) {
        for (;;) {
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
            int state = CarAt<int>(m_racer, 0x179C);
            if ((m_BC < 0.5f && m_1400 <= 0.1f) || state == 0 || state == 2) {
                m_B0 = 0.0f;
                m_B4 = 0.0f;
                m_B8 = 0.0f;
                m_BC = 0.0f;
                m_impulse.x = 0.0f;
                m_impulse.z = 0.0f;
            }
            if (two)
                car->Func_109560(dt * 2.0f);
            else
                car->Func_109560(dt);
            i--;
            if (!two)
                break;
            i--;
            if (i != 1)
                break;
            two = false;
        }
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

// FUNCTION: 0x00117f90 (NONMATCHING: esc40: the Button16 reload is fixed: the call goes to the plain CPad::ClampedButton16 0x211B0 (R6e), and 0.1f stays in xmm2 across it as in the game (no inline_depth(0)); left, also present with inline_depth(0) as of esc40: Receive 0x18FFB0 gets this in ESI (game EAX, stand-in convention), two `sub cl/dl,al` where the game adds, `(int)(m_1408 * 127.0f)` goes through _ftol (game mulss + cvttss2si), and the TimeSinceMarkC 0x198210 call pushes this (game EAX=this); tried earlier: reload of racer locals, CCarControls pointer vs member bytes, unsigned ftol casts)
void CVehicle::Func_117F90()
{
    CRumbleCarView *c = (CRumbleCarView *)this;
    CRacerInputView *r = c->m_racerIn;
    if (!r->m_19BD) {
        c->m_1404 = 0.0f;
        c->m_1400 = 0.0f;
        c->m_1414 = 0.0f;
        ((CPlayerCar *)this)->Func_11ECF0();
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
            Func_10DCA0(g_64ACE8, (CSlotCar *)this, ri->m_19BC, 0, 0);
            ((CSlotCar *)this)->Func_125100(9, 0.6f, (char *)m_matrix + 0x10);
        } else if (c->m_13FC & 0x10) {
            Func_10DCA0(g_64ACE8, (CSlotCar *)this, ri->m_19BC, 0, 0);
            ((CSlotCar *)this)->Func_125100(5, 0.6f, (char *)m_matrix + 0x10);
        } else if (c->m_13FC & 1) {
            Func_10DCA0(g_64ACE8, (CSlotCar *)this, ri->m_19BC, 0, 0);
            ((CSlotCar *)this)->Func_125100(10, 0.6f, (char *)m_matrix + 0x10);
        } else if (c->m_13FC & 2) {
            Func_10DCA0(g_64ACE8, (CSlotCar *)this, ri->m_19BC, 0, 0);
            ((CSlotCar *)this)->Func_125100(6, 0.6f, (char *)m_matrix + 0x10);
        }
    }
    if (c->m_13FC & 8)
        c->m_racerIn->m_18FD = true;
    else
        c->m_racerIn->m_18FD = false;
    unsigned char *pk = c->m_racerIn->m_pack;
    *pk = (*pk & 0xE0) + (unsigned)(c->m_1414 * 31.0f);
    pk = c->m_racerIn->m_pack;
    *pk = (*pk & 0x1F) + ((unsigned)(c->m_1404 * 7.0f) << 5);
    c->m_racerIn->m_pack[1] = (int)(c->m_1408 * 127.0f);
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
    if (gear < 0)
        gear = 7;
    pk[2] = (pk[2] & 0xF8) | (unsigned char)gear;
    CGameMode *mode = *(CGameMode **)((char *)g_session + 0x1B8);
    float boost;
    if (!mode->V35() ||
        0.0f > c->m_racer->m_followed->m_1598 ||
        c->m_racer->m_followed->m_time > c->m_racer->m_followed->m_1598 + 1.0f ||
        ((CRaceProgress *)c->m_racer->m_progress)->TimeSinceMarkC(1.0f)) {
        if (c->m_racer->m_11F1 && c->m_racer->m_11EE)
            boost = 0.25f;
        else
            boost = mode->V45() ? 0.5f : 1.0f;
    } else {
        boost = 0.3f;
    }
    c->m_boostScale = boost;
    ((CPlayerCar *)this)->Func_11ECF0();
}
