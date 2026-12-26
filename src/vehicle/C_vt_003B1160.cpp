// C_vt_003B1160. Part of playercarrumble.cpp until q2x (tools/filesplit.py; the evidence is in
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

const float krMinBoostToShow  = 2.0f;
const float krLargeMotorShare = 0.9f;

#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/rdataconst.h"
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
#include "vehicle/cartables.h"          // CAICarSlots, g_vtLocalCar

// The file's own constants, in the game's order (row 373 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krFullShare      = 1.0f;
const float krLowBoost       = 5.0f;
const float krMinSpeed       = 1.0f;
const float krMaxAftertouch  = 0.4f;
const float krTravelShare    = 0.75f;
const float krSteerDeadAngle = 8.0f;
const float krSteerMaxAngle  = 17.0f;
const float krSteerMaxStep   = 1.2f;
const float krSteerGain      = -0.5f;
const float krPushShareLow   = 0.15f;
const float krPushShareHigh  = 0.25f;
const float krFullAmount     = 1.0f;
const float krSoftAmount     = 0.75f;
const float krFullLevel      = 1.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants373(float r) { return r * krFullShare + r * krMinSpeed + r * krSteerGain + r * krFullAmount + r * krFullLevel; }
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
#include "app/appstate.h"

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

// Raw field access for the parts of the player car that vehiclesim.h doesn't name yet.
template <class T> static inline T &CarAt(void *base, int offset) { return *(T *)((char *)base + offset); }
struct CDefTable { char pad00[0xC]; signed char m_count; };     // the table at CarDef+0x40: count at +0xC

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

// CInput::JoltSmall / JoltLarge (0x17F00 / 0x17F60, src/game/game_004.cpp) as the game expands them here:
// they are header inlines in the original (their only out-of-line callers are 0x17EDE/0x17EEF).
static __forceinline void JoltSmallInline(CInput *in, char player, float time)
{
    if (in->rumbleOff || g_noFrontEndReturn || g_feFade.m_screen)
        return;
    if (in->CanRumble(player, 1) && time > in->smallTime[player])
        in->smallTime[player] = time;
}
#include "traffic/carview.h"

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

// Small helpers of the drafts below and of Func_123FD0 (harness-visible since mvploop88).
struct CImpulseBody;
float __stdcall Func_106720(CImpulseBody *car, const CVec4 *n, const CVec4 *point, const CVec4 *vel, float e, CVec4 *out);

// ---- (p564: declarations and Func_11BE50 harness-visible; the slot-0 draft below stays MVP-only)
// MVP drafts (round 19, physics): the player car's per-frame update and physics step. Only built for the MVP
// link (the harness driver has no stand-ins for these callees). Offsets are raw (CarAt); the per-wheel record is
// 0xC0 bytes from +0x820 (+0x820 world position, +0x830 contact point, +0x840 contact normal, +0x850/+0x860 the
// previous two, +0x870 radius, +0x878 spin angle, +0x87C spin rate, +0x880/+0x884 suspension height last/now,
// +0x88C/+0x890 model scale, +0x894 rest height, +0x8D0 surface id, +0x8D2 bump flag, +0x8D3 contact,
// +0x8D4 impulse flag). Per-axle tuning: +0xCA4 damping, +0xCA8 stiffness, +0xCAC travel (front), +0xCB4..+0xCBC (rear).
struct CCtlCarView;
void __stdcall UpdatePlayerControls(CCtlCarView *car);         // 0x00118410 (above)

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
struct SDebugWallBuffer { void GatherWalls(int player); };              // 0x001AB820 (this=ECX, player pushed, ret 4)

// CInput::JoltLarge with the fade as an argument and SetLargeHold (0x17F60 / 0x17FF0, src/game/game_004.cpp, game_005.cpp)
// as the game expands them (header inlines).
static __forceinline void RumbleJoltSmall(CInput *in, char player, float time, unsigned mask)
{
    if (in->rumbleOff || g_noFrontEndReturn || g_feFade.m_screen)
        return;
    if (in->CanRumble(player, mask) && time > in->smallTime[player])
        in->smallTime[player] = time;
}
static __forceinline void RumbleJoltLarge(CInput *in, char player, float amount, float time, float fade,
                                          unsigned mask = 1)
{
    if (in->rumbleOff || g_noFrontEndReturn || g_feFade.m_screen)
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
    if (in->rumbleOff || g_noFrontEndReturn || g_feFade.m_screen)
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
    if (in->rumbleOff || g_noFrontEndReturn || g_feFade.m_screen)
        return;
    if (in->CanRumble(player, 1) && level != in->largeHold[player])
        in->largeHold[player] = level * krLargeMotorShare;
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
CRandom g_random478A40;                                  // 0x00478A40
#include "core/vec4init.h"
extern const CVec4F kPartAxisX;  // 0x0040ADE0 (1,0,0,0)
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
#include "core/vec4init.h"
extern CVec4F g_debrisScaleA;           // 0x0040AF40 (also declared in src/physics/physics_002.cpp)
extern CVec4F g_debrisScaleB;           // 0x0040AF50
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
            } else if (CarAt<char>(this, 0x210) && comp > travel * krTravelShare) {
                comp = travel * krTravelShare;
            }
            float x = comp - travel;
            float dy = y1 - y0;
            float vel;
            if (g_graphicsManager.m_pal50)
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
                float t = comp / (travel * krTravelShare);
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
            float maxd = travel * krTravelShare;
            y0 = rest - maxd;
            float fr = ClampF(1.0f - travel / (rest - y0), 0.0f, 1.0f);
            float lo = travel * 0.25f;
            y0 = y0 - fr * k * dt * dt * dt;
            float d = rest - y0;
            if (lo > d)
                y0 = rest - lo;
            else if (d > travel * krTravelShare)
                y0 = rest - travel * krTravelShare;     // (written out: the game computes the difference again, 0x124A8B)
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

struct CRaceProgress;
#include "gamemodes/carparts.h"
#include "vehicle/crashprops.h"
#include "audio/trackaudio.h"
#include "vehicle/crashprops.h"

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

// FUNCTION: 0x00117870 Mvp_PlayerCarUpdate_117870
// MATCH h10v (395 -> 0): &g_game.input passed at each call instead of a local, amount / time / fade by value and
// largeAmount[player] indexed at every use (426 -> 320, the game's lea); the last two jolt sets compare the amount itself
// (RumbleJoltLargeAmount, 295); g_feFade.m_screen escaped in the driver again (161: the game reloads it after the +0x4AC1 byte
// stores); the boost-start arms in the game's order (0). Notes from before the match (superseded): (w48g 437 -> 395 (insns 379 of 392):RumbleJoltLarge takes amount/time/fade as `const float &` (the game loads each tuning global where it is used: amount after the three gates and the pad check, time after the compare, fade after the amount store; by-value parameters hoist the amount load above the first gate) and copies the amount into a local right after `CanRumble` (`float a = amount;`: with the bare reference the clamp re-reads the global after the stores, 414; the local gives the game's single amount load, 398), stores time, then level = a, then fade, then clamps `level > 0.999999f` (the game's re-read of [ecx] for the clamp at the kerb and boost sites; at the 0x41A4E0 site it compares xmm0 directly). Still open: the game keeps `&largeAmount[player]` in ECX (`lea ecx,[eax*4+0x4aed78]` after the compare; stores of amount and the clamp go through it, time/fade through [eax*4+..]) at all five large-jolt sites: ours addresses the array directly in every form tried this wave (`float *level`, `float &level`, pointer arithmetic, level declared inside the if, compare through the array and stores through a pointer; a mini case without /GL builds an LEA only when the pointer escapes); the boost site's time store comes after the clamp compare in the game (xmm1 holds time from the early load); layout: the game places the `else` (boost-start hold) block after the 0x1015 & 8 block and reloads EDI = g_feFade.m_screen after every `+0x4AC1` byte store (a char store through `this` kills the cached global: harness escape of g_feFade.m_screen gives 671, reverted); older (f31a 444 -> 437): RumbleJoltLarge stores time, amount, fade; the out-of-line CInput::JoltLarge 0x17F60 stores time, fade, amount. Earlier notes: ours loads amount (and fade) above the gates and addresses the array directly. `const float &` parameters give the lazy loads (397) but reload the amount after the largeTime store (fixed by the `a` local above). A CInput::Jolt-style wrapper (type switch inside) scored 453 / 641. w43b 1525 -> 444: was a reduced draft; now the wall gather (SDebugWallBuffer::GatherWalls 0x1AB820, pinned this=ECX), the kerb jolt in a BARE `for` over the wheels (bound re-read: 590), the kerb jolt twice by wheel parity (`if (i & 1) RumbleKerb(..,1) else RumbleKerb(..,3)`: the game has the large-jolt block twice, the arms differ only in a mask the compiler folds: 575 -> 444; a `mask = (i & 1) ? ..` ternary gives arithmetic, not arms), boost jolt (the game passes +0x3C841C as the amount and +0x3C8418 as the time) / boost-start hold, and the two jolt sets of the +0x1015 & 8 block; harness: the driver pins the function (this=ECX, arg pushed) and g_feFade.m_screen is no longer escaped in playercarrumble.fc60.cpp (the game keeps it in EDI from before the wheel loop: 652 -> 601, 0x11FC60 and the other MATCHes unchanged); left: the game loads the jolt time AFTER the three gates (ours hoists the load above them), xmm2/xmm3 swapped (game zero = xmm3, 0.999999 = xmm2), ours `mov ecx,1` CSE of the constant 1 shared by the `!= 1` compare and the +0x4AC1 store, the edi reload after +0x4AC1 = 1; the 0x41A4D4..E8 / 0x7547C4/C8 jolt variables are unnamed (not in config/subsystems/vdb_entries.csv); was: reduced draft, harness-visible since p565; left out: the contact gather and rumble tail)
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
        ((CAICarSlots *)car)->Update(arg);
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
    // Two more jolt sets, statics of this function (q34x); LTCG lays out those with a value last one first, the zero ones in .bss.
    static int   g_rumble41A4E8 = 1;            // 0x0041A4E8 jolt type
    static float g_rumble41A4E4 = 1.0f;         // 0x0041A4E4 time
    static float g_rumble41A4E0 = 1.0f;         // 0x0041A4E0 amount
    static float g_rumble41A4DC = 0.3f;         // 0x0041A4DC fade
    static int   g_rumble7547C8 = 0;            // 0x007547C8 jolt type
    static float g_rumble41A4D8 = 0.3f;         // 0x0041A4D8 time
    static float g_rumble41A4D4 = 3.0f;         // 0x0041A4D4 amount
    static float g_rumble7547C4 = 0.0f;         // 0x007547C4 fade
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
        ((CAICarSlots *)this)->Controls();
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
        if (car->m_boost < krMinBoostToShow) {      // m43x: nested, so `showIcon = false` stands twice here (its byte goes first in the frame)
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
            g_audio3EBFD0 = 0.75f;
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
    if (boosting && (car->m_boost < krLowBoost || showIcon) && 1.0f < car->m_B0.w &&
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
                AddXYZ(*(CVec4 *)&car->m_B0, want * krPushShareHigh);
            else
                AddXYZ(*(CVec4 *)&car->m_B0, want * krPushShareLow);
        }
        CVec4 side;
        side.v = Vec4Cross(up, want).v;
        const CVec4 *dir = (const CVec4 *)&car->m_C0;
        float s = dir->Dot(side);       // the direction in the wanted frame: sideways, ahead (0x118B92, 0x118B9D)
        float c = dir->Dot(want);
        float ang = ACosDeg(c);
        if (0.0f < s)
            ang = ang * -1.0f;
        if (Abs(ang) > krSteerDeadAngle) {
            float div = car->m_boost + 1.0f;
            float cap = (twoPlayerCrash ? 0.75f : krMaxAftertouch) / div;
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
            float step = ClampF(ang * -0.5f, -1.2f, krSteerMaxStep);
            float d = car->m_3A78 + step;
            if (Abs(d) <= krSteerMaxAngle) {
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

// q30x: the local player's car: its virtual functions, written out (vehicle/cartables.h).
extern const SLocalCarTable g_vtLocalCar = {                                        // 0x003B1160
    CAR_FREE(Mvp_PlayerCarUpdate_117870), CAR_SLOT(CVehicle::ReleaseTuning), CAR_SLOT(CVehicle::Func_118E30), CAR_SLOT(CVehicle::Func_119C00),
    CAR_FREE(PlayerCar_GatherCrashContacts), CAR_SLOT(SVehicleFlags::Func_1A98D0), CAR_SLOT(CVehicle::InitRacerSlot),
    CAR_SLOT(CVehicle::MarkRacerFlag), CAR_SLOT(CVehicle::Func_119D60), CAR_SLOT(CVehicle::Func_117F90) };

// FUNCTION: 0x00119d60 ?Func_119D60@CVehicle@@QAEXH@Z
// Slot 8 of C_vt_003B1160 (this=ECX, one stack argument, ret 4): the car's crash jolt. Hits the car with a 'bump'
// impulse (0x10), then a random one of four (1/2 | 4/8) along the up (or X) axis, tells the player's flow (state 6),
// resets the peer states, runs the CCarView part (0x120800) and clamps the racer's jolt counter.
void CVehicle::Func_119D60(int arg)
{
    CRumbleCarView *c = (CRumbleCarView *)this;
    float amount = g_session && (void *)g_session == (void *)& g_game.crashSetup2P ? 1.0f : krSoftAmount;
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
        dv = kPartAxisY.v;
        if (flags & 0x60) {
            dv = kPartAxisX.v;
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
