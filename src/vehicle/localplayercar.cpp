// The local player's car (virtual function table 0x3B1160): reading the pad, the pad's rumble, aftertouch steering and the
// replay's recorded controls, the car's explosion in a crash, saving and restoring the damage state. Also the suspension
// step of every car, and packing a rotation into 32 bits.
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
#include "cg1/intersection.h"
#include "vehicle/collisionhull.h"
#include "vehicle/vtcar.h"
#include "core/maths.h"
#include "gamemodes/offlinemodes.h"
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
#include "traffic/carbody.h"
#include "vehicle/cartables.h"          // CAICarSlots, g_vtLocalCar

// The file's own constants, in the original's order. Keep their names: they decide where some of them are stored.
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

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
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

// Componentwise |a|, as AbsVec in net/networkplayer.cpp.
// HAND-ASM: inline assembly in the original too.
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
    signed char m_slot;                 // +0x19BC racer slot
    char    pad19BD[0x2470 - 0x19BD];
    CPad  **m_pads;                     // +0x2470
    char    pad2474[0x27D0 - 0x2474];
    int     m_playerIndex;                     // +0x27D0 player index
    char    pad27D4[0x27D8 - 0x27D4];
    char    m_aiControlled;                     // +0x27D8
};

// The vehicle-manager object g_session points at (+0x1B8), reached through two of its virtual slots.
class CCtlSessionMgr
{
public:
    virtual void Construct(); virtual void Prepare(); virtual void Update(); virtual void UpdateCameras(); virtual void Release();
    virtual void Destruct(); virtual void StartLoadingTrack(); virtual void V07(); virtual void HasStageFinished(); virtual void StartReplay();
    virtual void GetHUDType(); virtual void GetRacePositionType(); virtual void GetResultsPageType(); virtual void GetTitleType(); virtual void GetAIMode();
    virtual void GetCheckpointMarkerFlags(); virtual void GetScoreModeFlags(); virtual void GetResultsPageString(); virtual void OnCrashStart(); virtual void OnPreCrashReset();
    virtual void OnPostCrashReset(); virtual void OnNonFatalCollision(); virtual void OnPropHit(); virtual void OnTakedown(); virtual void OnBoostStart();
    virtual void OnRaceCarCollision(); virtual void OnRaceCarStartNewLap(); virtual void OnWorldPrepared(); virtual void UpdateLoading(); virtual void OnPlayerCarDeath();
    virtual void OnNetworkCarDeath(); virtual void OnRaceCarFinished(); virtual void OnGameOwnerChanged(); virtual void ClearUpCrash(); virtual void PlayerCarShouldResetAtFrontOfPack();
    virtual void CarsBecomeFragileAfterBeingSlammed(); virtual void GetOfflineGameModeType();
    virtual int  GetOnlineGameModeType();                 // +0x94
    virtual void IsTurnBased(); virtual void IsCooperative(); virtual void IsCrashBattle(); virtual void IsCrashIntroPlaying(); virtual void UseCrashBattleScoring();
    virtual void V43(); virtual void IsRoadRage(); virtual void IsCrashType(); virtual void V46(); virtual void DisplayDollarValuesAboveTraffic();
    virtual bool DoAfterTouchNotSlowMo();                 // +0xC0
};
struct CCtlSessionView { char pad[0x1B8]; CCtlSessionMgr *m_mgr; };

// A player car as the control update reads it (the full class is in vehicle/playercar.h).
class CCtlCarView
{
public:
    virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void V5(); virtual void V6(); virtual void V7();
    virtual void V8(int arg);           // +0x20
    char            pad04[0xB0 - 0x04];
    struct { float x, y, z, w; } m_B0;  // +0xB0 (w = speed; must not be a CVec4, which would shift the fields)
    struct { float x, y, z, w; } m_C0;  // +0xC0 velocity direction (CDragView::m_direction)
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
    float           aftertouchRoll;             // +0x3A78
    char            pad3A7C[0x4AC3 - 0x3A7C];
    char            m_4AC3;             // +0x4AC3
    char            pad4AC4;
    char            m_4AC5;             // +0x4AC5
    char            crashbreakerReady;             // +0x4AC6
    char            slowMotion;             // +0x4AC7
};

// Members of the game's big objects; must not be globals of their own.
#define g_onlineStage IN_OBJECT(g_netSession, 0x30dd9, bool *)    // 0x005A3759 (app/racetask.h)
#define g_hudShowIcon IN_OBJECT(g_game, 0x703c, bool *)         // 0x004AE1DC (hud/hudwidget.h)
#define g_racers IN_OBJECT(g_world, 0x12b7d0, char (*)[])       // 0x0073A1D0 (0x27E0 bytes each)

// CMemStream::Write and Read (0x1C9500, 0x1C9580) must be called through these wrappers.
static __forceinline int CtlStreamRead(CMemStream *s, void *data, int size) { return s->Read(data, size); }
static __forceinline int CtlStreamWrite(CMemStream *s, const void *data, int size) { return s->Write(data, size); }
// `s` must be a pointer (callers pass the address of a temporary).
static __forceinline void CopyXYZ(float *d, const CVec4 *s)
{
    d[0] = s->x;
    d[1] = s->y;
    d[2] = s->z;
}
// The bodies of CPad::Button17 0x21080 / Button18 0x210E0 (src/app/padbuttons.cpp), expanded in 0x118410; 0x117F90 calls
// the functions.
static __forceinline float PadButton17(CPad *pad) { float v = pad->Value(17); if (v > 1.0f) v = 1.0f; return v; }
static __forceinline float PadButton18(CPad *pad) { float v = pad->Value(18); if (v > 1.0f) v = 1.0f; return v; }

// d += v over x, y, z only (w keeps its value). 0x118410's push must call it once in each arm.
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

// CInput::JoltSmall (0x17F00, src/game/game_004.cpp), a header inline in the original and expanded here.
// (JoltLarge is 0x17F60; the only calls to the two are at 0x17EDE and 0x17EEF.)
static __forceinline void JoltSmallInline(CInput *in, char player, float time)
{
    if (in->rumbleOff || g_noFrontEndReturn || g_feFade.m_screen)
        return;
    if (in->CanRumble(player, 1) && time > in->smallTime[player])
        in->smallTime[player] = time;
}
#include "traffic/carview.h"

// ---- 0x117F90 ----
// The racer record (CRacer) as the player-car input update sees it.
struct CPadHolder
{
    CPad *pad;                          // +0x00
};
struct CRacerInputView
{
    char          pad0000[0x119C];
    char          m_boostBar[0x11EE - 0x119C];   // +0x119C CBoostBar (its tail holds the flags below)
    bool          m_boosting;               // +0x11EE
    bool          m_boostRelease;               // +0x11EF
    char          pad11F0;
    bool          m_11F1;               // +0x11F1
    char          pad11F2[0x18FD - 0x11F2];
    bool          m_hornFlash;               // +0x18FD
    char          pad18FE[0x19BC - 0x18FE];
    signed char   m_slot;               // +0x19BC racer slot
    bool          m_controlsOn;               // +0x19BD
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
    float m_lastHitTime;                       // +0x1598
};
// The racer the car points at (+0x13F4).
struct CRacerRefView
{
    char        pad0000[0x10D0];
    char        m_progress[1];          // +0x10D0 CRaceProgress (embedded, runs to the end of the racer)
    char        pad10D1[0x1198 - 0x10D1];
    CRacerMark *m_followed;             // +0x1198
    char        pad119C[0x11EE - 0x119C];
    bool        m_boosting;                 // +0x11EE
    char        pad11EF[2];
    bool        m_11F1;                 // +0x11F1
};
// The player car at 0x117F90 (the vehicle with vtable C_vt_003B1160).
struct CRumbleCarView
{
    char             pad0000[0x13BC];
    float            m_accelMultiplier;            // +0x13BC
    char             pad13C0[0x13F4 - 0x13C0];
    CRacerRefView   *m_racer;           // +0x13F4
    char             pad13F8[0x13FC - 0x13F8];
    unsigned char    m_buttons;            // +0x13FC CCarControls
    char             pad13FD[3];
    float            m_throttle;            // +0x1400
    float            m_brake;            // +0x1404
    float            m_steer;            // +0x1408
    char             pad140C[0x1414 - 0x140C];
    float            m_pedal;            // +0x1414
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

// This file must start a crash (0x10DCA0) through this wrapper, or 0x10DCA0 and 0x10DD20 change.
static __forceinline void CrashStartRacer(void *car, int slot, int zeroB, int zeroA)
{
    StartCrashOfRaceCar(g_crashActionDirector, (CSlotCar *)car, slot, zeroB, zeroA);
}

// The followed racer as the race progress block (racer +0x10D0) reaches it: +0xC8 of the block = racer +0x1198.
struct CRaceProgressMarkView { char pad[0x1198 - 0x10D0]; CRacerMark *m_followed; };

struct CImpulseBody;
float __stdcall ContactImpulse(CImpulseBody *car, const CVec4 *n, const CVec4 *point, const CVec4 *vel, float e, CVec4 *out);

// The player car's physics step. Many fields are reached by their offset (CarAt). The per-wheel record is 0xC0 bytes
// from +0x820 (+0x820 world position, +0x830 contact point, +0x840 contact normal, +0x850/+0x860 the previous two,
// +0x870 radius, +0x878 spin angle, +0x87C spin rate, +0x880/+0x884 suspension height last/now,
// +0x88C/+0x890 model scale, +0x894 rest height, +0x8D0 surface id, +0x8D2 bump flag, +0x8D3 contact,
// +0x8D4 impulse flag). Per-axle tuning: +0xCA4 damping, +0xCA8 stiffness, +0xCAC travel (front), +0xCB4..+0xCBC (rear).
struct CCtlCarView;
void __stdcall GetCrashingDrivingControls(CCtlCarView *car);         // 0x00118410 (above)

// The car's virtual functions. Must be called through this interface: called on CPlayerCar, GetDrivingControls would be bound to that
// class's own body (0x10F670) although this car's is 0x117F90 (the pad reader).
struct CMvpCarSlots
{
    virtual void S0(); virtual void S1(); virtual void S2(); virtual void S3(); virtual void S4();
    virtual void S5(); virtual void S6(); virtual void S7(); virtual void S8(); virtual void S9();
};

// The rumble at the end of 0x117870: the tuning variables of Input/rumble.cfg (input/rumbletuning.cpp). Two more sets of
// jolt values, at 0x41A4D4..0x41A4E8 and 0x7547C4/0x7547C8, are registered elsewhere.
extern int   g_rumbleKerbKerbJoltType0Samll1Large;                      // 0x004A1CA0
extern float g_rumbleKerbKerbJoltTimeS;                                 // 0x003C8440
extern int   g_rumbleBoostBoostJoltType0Samll1Large;                    // 0x003C8414
extern float g_rumbleBoostBoostJoltAmount00To10;                        // 0x003C8418
extern float g_rumbleBoostBoostJoltTimeS;                               // 0x003C841C
extern float g_rumbleBoostBoostFadeTimeS;                               // 0x003C8420
extern float g_rumbleBoostStartBoostStartAcceleratorRumble00To10;       // 0x003C8424
extern float g_rumbleBoostStartBoostStartBrakesReleasedRumble00To10;    // 0x003C8428
struct SDebugWallBuffer { void GatherWalls(int player); };              // 0x001AB820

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
// The spin and scale part of a wheel record (car + 0x878 + w * 0xC0). Must be read as members, not as a float array.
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
// The sine as the game computes it: P(x2) * (x2 * x) + x (0x124C3F, 0x124DF4). `x` must be a reference here.
static inline float SinSeries(float x2, const float &x)
{
    return (((((x2 * 1.589691e-10f - 2.505076e-08f) * x2 + 2.7557314e-06f) * x2 - 0.0001984127f) * x2
             + 0.008333334f) * x2 - 0.16666667f) * (x2 * x) + x;
}
static inline float WheelSinPoly(float x)
{
    return SinSeries(x * x, x);
}
// The angle must be read from a vector member for the square, not from a plain float (also in 0x1792F0 and 0x117520).
static inline float SteerSin(float angle)
{
    CVec4 v;
    v.z = angle;
    return SinSeries(v.GetZ() * v.GetZ(), angle);
}
#include "core/vec4init.h"
extern CVec4F g_debrisScaleA;           // 0x0040AF40 (also declared in src/physics/partdamage.cpp)
extern CVec4F g_debrisScaleB;           // 0x0040AF50
struct CWheelBlock { char b[0xC0]; };       // one wheel record (this + 0x820 + w * 0xC0)
// ImpactVehicleDeform 0x12FA40 (src/physics/partdamage.cpp, see there) as the game expands it in SuspensionStep: the same
// statements. Despite its name it applies one hit to the car's parts.
static __forceinline void SpawnDebrisPieceInl(SPartPoseDyn *damage, int c, CPartDyn *D, CVehicle *car, SPartOwner *def, unsigned __int64 id,
                                              int two, int one, const CVec4 *at, const CVec4 *dir, float dist, bool one2)
{
    D->m_pose = damage;
    if (!damage)
        return;
    D->m_owner = def;
    if (!def)
        return;
    D->m_model = (SPartModelDyn *)D->m_owner->m_model;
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
    float height = *(float *)((char *)def->m_model + 0xE88) - *(float *)((char *)def->m_model + 0xE98);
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
    D->m_hitStrength = dist;
    CarAt<CVehicle *>(D, 0x1C) = car;
    CarAt<unsigned __int64>(D, 0x8) = id;
    CarAt<int>(D, 0x188) = 0;
    // case 1 and default do the same, but both must stay
    switch (CarAt<int>(D, 0x38)) {
    case 1:
        D->m_hitStrength *= 0.00015625f;
        break;
    case 2:
        D->m_hitStrength *= 0.00020833334f;
        break;
    case 0:
        D->m_hitStrength *= 0.0003125f;
        break;
    default:
        D->m_hitStrength *= 0.00015625f;
        break;
    }
    if (CarAt<char>(D, 0x46))
        D->m_hitStrength *= 1.5f;
    const CMatrix *om = (const CMatrix *)D->m_owner;
    CMatrix inv;
    inv.row[0].v = om->row[0].v;
    inv.row[1].v = om->row[1].v;
    inv.row[2].v = om->row[2].v;
    inv.row[3].v = om->row[3].v;
    NormaliseLook(&inv);
    D->m_hitPos = TransformPoint(inv, *at);
    *(CVec4 *)D->m_hitDir = TransformDirection(inv, d);
    for (int i = 0; i < CarAt<signed char>(D->m_owner->m_model, 0xC); i++)
        D->m_wearBefore[i] = D->m_pose->m_f90[i];
    if (D->m_hitStrength > 5.0f)
        D->WearByHit(D->m_hitStrength);
    CVec4 *hd = (CVec4 *)D->m_hitDir;
    if (D->IsRoofHit()) {
        CarAt<float>(D, 0x17C) = CarAt<float>(D, 0x24) * D->m_hitStrength;
    } else {
        float mag17c = D->m_hitStrength;
        hd->v = _mm_mul_ps(hd->v, _mm_load1_ps(&mag17c));
        if (CarAt<char>(D, 0x46))       // must stay an if/else, not one *= with a choice
            *hd *= g_debrisScaleB;
        else
            *hd *= g_debrisScaleA;
        if (1.52587890625e-05f > D->m_hitStrength)      // 1/65536 (0x384208)
            return;
        if (IsNearZero(*hd))
            return;
        hd->Normalise();
        if (CarAt<int>(D->m_model, 0xAC0)) {
            ((CPartFx *)D)->NearestParts(&D->m_hitPos, (char *)&D->m_nearestPartA, (char *)&D->m_nearestPartB, &D->m_nearestDist);
            D->ClearOpposedHit(D->m_nearestPartA);
            D->ClearOpposedHit(D->m_nearestPartB);
        }
    }
    if (CarAt<float>(D, 0x24) <= 1.0f)
        CarAt<float>(D, 0x24) = 3.0f;
    D->m_hitStrength *= 0.0125f;
    D->m_hitStrength = ClampF(D->m_hitStrength, 0.0f, 1.0f);
    D->m_180 = D->m_hitStrength;
    if (!one2) {
        float lim = g_frameTime * 20.0f;
        if (D->m_hitStrength > lim) {
            AddHit(D->m_hitDir, D, &D->m_hitPos, D->m_hitStrength - lim);
            D->m_hitStrength = lim;
        }
    }
    D->WorkInHit();
}
// The suspension of all wheels for one step. A wheel on the ground pushes the car up with its spring and damper; one
// that has bottomed out gives an impulse, which can damage a crashed car's parts, and a wreck's tyres brake it. Then the
// wheel models are placed: steered, spun and scaled.
__forceinline void CVehicle::SuspensionStep(float dt)
{
    char *c = (char *)this;
// The wheel record (N = its contact normal at +0x840) must be indexed again at every use.
#define N ((char *)&((CWheelBlock *)((char *)this + 0x840))[w])
#define y0 (*(float *)(N + 0x40))
#define y1 (*(float *)(N + 0x44))
#define pos (*(CVec4 *)(N - 0x20))
    int w;                              // must be one counter for all three wheel loops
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
    CVec4 imp[6];                       // one per wheel, up to six (see CollideWheels)
    CVec4 lp;                           // the wheel mount, lifted to the spring's top (both loops)
    CMatrix t;                          // the wheel model's scale (last loop)
    if (m_numWheels <= 0)
        return;
    const CVec4 *up = (m_matrix ? m_matrix : 0)->row + 1;   // ONLY-MATCHING: the test decides nothing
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
                    lp = nrm * p;       // must use lp, not a local of its own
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
                // A wreck's spring gives way when deeply compressed: above half of the usable travel
                // (0.75 * travel) the force is scaled by (1 - t) * 2.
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
                // The impulse is along the car's up axis, not the wheel's contact normal.
                float j = ContactImpulse((CImpulseBody *)this, up, &pos, &v, 0.0f, &imp[w]);
                if (j > 0.0f) {
                    N[0x94] = 1;
                    hits++;
                    // A crashed car's hard landing on a front wheel damages the parts.
                    if (CarAt<char>(this, 0x210) && CarAt<char>(this, 0x215) == 1 && w < 2 && j > 2000.0f) {
                        unsigned __int64 id = *(unsigned __int64 *)(CarAt<char *>(this, 0x13F4) + 0x1970);
                        SpawnDebrisPieceInl(CarAt<SPartPoseDyn *>(this, 0xCC4), 0, (CPartDyn *)(CarAt<char *>(this, 0xCC4) + 0x300), this,
                                            CarAt<SPartOwner *>(this, 0xCC0), id, 2, 2, &pos, &nrm, j * 0.5f, false);
                    }
                }
            }
            // The wreck's tyre friction. A crashed car (+0x210) whose wheels are not all gone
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
                    // must be computed in double, with float literals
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
                y0 = rest - travel * krTravelShare;     // must be written out again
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
            CVec4 &force = imp[w];          // must come before W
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
        // Must be indexed from the car at every use; no local for the wheel.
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
        if (w & 1) {                    // the right wheels are mirrored; each arm must set the whole vector
            sc.x = pf->scaleX;
            sc.y = pf->scaleY;
            sc.z = 0.0f - pf->scaleY;
        } else {
            sc.x = pf->scaleX;
            sc.y = pf->scaleY;
            sc.z = pf->scaleY;
        }
        CVec4 *r0 = &wm->row[0];        // must go through row pointers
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
        // A wheel in state 2 (damaged) is tilted 20 degrees about z.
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
    // Must be `long double` (8 bytes with this compiler), not `double`: that would change the caller 0x118410.
    long double t = azimuth * 0.63661975f;
    int j = (int)((float)t * (k * 2));
    return (unsigned)(j + k * k) << 14 | mag;
}

// FUNCTION: 0x00117520 UnpackQuat
// Unit quaternion from a 32-bit packed rotation: the top 18 bits hold two angles (a square-root grid), the low 10 bits
// |w|, bits 10..13 the signs of x, y, z, w. The squares must read x, y and w through GetX(), GetY() and GetW().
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
    ConstructVehiclePhysics(this);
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
// Slot 6: ties the car to its racer and clears the player's own state (from +0x3A70 on).
bool CVehicle::InitRacerSlot(void *racer)
{
    char *p = (char *)this;
    *(void **)(p + 0x1580) = racer;
    InitRacerSlotBase(racer);
    ClearDebugTriBuffer(p + 0x1590);
    *(float *)(p + 0x3A70) = 1.0f;
    if (*(void **)(p + 0x1580))
        m_streamIndex = *(void **)(p + 0x1580) != g_racers;
    *(float *)(p + 0x3A70) = 1.0f;
    p[0x13FC] = 0;
    *(float *)(p + 0x3A74) = -1.0f;
    *(float *)(p + 0x3A78) = 0.0f;
    *(int *)(p + 0x4ACC) = m_streamIndex;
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

// FUNCTION: 0x00117870 PlayerCarUpdate
// Slot 0: the player car's per-frame update: the wall gather 0x1AB820, the AI's or the player's driving step, slot 7,
// then the pad rumble: the kerb jolt (a wheel on a rumble strip above 20 mph), the boost jolt / boost-start hold, and two
// more jolt sets while a flag of the damage block is set. `arg` holds the bits of the frame time.
// (The boost jolt passes the variable named "time" as the amount and the one named "amount" as the time, as the
// original does. The odd and even wheels' kerb jolts, and &g_game.input at each call, must be written out.)
void __fastcall PlayerCarUpdate(CPlayerCar *car, int, int arg)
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
        ((CCarSlot9Base *)car)->CCarSlot9Base::StepPhysics(arg);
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
    // Two more jolt sets. Must be statics of this function, in this order.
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

// FUNCTION: 0x00117f90
// Slot 9: reads the player's pad while the player drives: pedals, steering and buttons; starts the boost; lets the
// player crash the car on purpose where that is allowed (+0x4AC2); packs the controls into the racer's three bytes for
// the network; and sets how strong the boost is. An AI-driven car takes the AI's controls instead.
void CVehicle::GetDrivingControls()
{
    CRumbleCarView *c = (CRumbleCarView *)this;
    CRacerInputView *r = c->m_racerIn;
    if (!r->m_controlsOn) {
        c->m_brake = 0.0f;
        c->m_throttle = 0.0f;
        c->m_pedal = 0.0f;
        ((CCarSlot9Base *)this)->CCarSlot9Base::GetDrivingControls();
        return;
    }
    if (r->m_out) {
        ((CAICarSlots *)this)->Controls();
        return;
    }
    CPad *pad = r->m_pads->pad;
    c->m_pedal = pad->Accelerate();
    c->m_brake = pad->Brake();
    c->m_steer = pad->SteerX();
    c->m_buttons = 0;
    if (c->m_racer->m_boosting)
        c->m_pedal = 1.0f;
    if (pad->Button17() > 0.1f)
        c->m_buttons |= 1;
    if (pad->Button18() > 0.1f)
        c->m_buttons |= 2;
    if (pad->Button18() > 0.1f)
        c->m_buttons |= 0x10;
    if (*((char *)&g_graphicsManager + 0xC))
        c->m_steer = 0.0f - c->m_steer;
    bool boosting = c->m_4AC4;
    if (c->m_racer->m_11F1 && c->m_racer->m_boosting)
        boosting = true;
    if ((pad->ClampedButton16() > 0.1f && c->m_gear > 0) || boosting)
        c->m_buttons |= 4;
    if (pad->Button14() > 0.1f)
        c->m_buttons |= 8;
    ((CCarControls *)&c->m_buttons)->Receive(&g_snapshot, false);
    if (c->m_buttons & 4) {
        if (!c->m_racerIn->m_boosting)
            ((CBoostBar *)c->m_racerIn->m_boostBar)->TryStart((CCarEntity *)this);
    } else if (c->m_racerIn->m_boosting && !c->m_racerIn->m_11F1) {
        c->m_racerIn->m_boostRelease = true;
    }
    if (!(c->m_buttons & 8))
        c->m_4AC0 = 0;
    CRacerInputView *ri = c->m_racerIn;
    if (!ri->m_boosting)
        c->m_buttons &= 0xFB;
    c->m_throttle = c->m_accelMultiplier * c->m_pedal;
    if (c->m_throttle > 1.0f)
        c->m_throttle = 1.0f;
    if (c->m_4AC2) {
        if (c->m_buttons & 4) {
            CrashStartRacer(this, ri->m_slot, 0, 0);
            ((CSlotCar *)this)->FireAirRamWithDirection(9, 0.6f, (char *)m_matrix + 0x10);
        } else if (c->m_buttons & 0x10) {
            CrashStartRacer(this, ri->m_slot, 0, 0);
            ((CSlotCar *)this)->FireAirRamWithDirection(5, 0.6f, (char *)m_matrix + 0x10);
        } else if (c->m_buttons & 1) {
            CrashStartRacer(this, ri->m_slot, 0, 0);
            ((CSlotCar *)this)->FireAirRamWithDirection(10, 0.6f, (char *)m_matrix + 0x10);
        } else if (c->m_buttons & 2) {
            CrashStartRacer(this, ri->m_slot, 0, 0);
            ((CSlotCar *)this)->FireAirRamWithDirection(6, 0.6f, (char *)m_matrix + 0x10);
        }
    }
    if (c->m_buttons & 8)
        c->m_racerIn->m_hornFlash = true;
    else
        c->m_racerIn->m_hornFlash = false;
    // Throttle in the low 5 bits, brake in the top 3. ONLY-MATCHING: the tests of `thr` and `brk` are always true.
    unsigned char *pk = c->m_racerIn->m_pack;
    unsigned char thr = (unsigned char)(c->m_pedal * 31.0f);
    if (!(thr < 1) || !(thr >= 1))
        pk[0] = (unsigned char)((pk[0] & 0xE0) + thr);
    pk = c->m_racerIn->m_pack;
    unsigned char brk = (unsigned char)(c->m_brake * 7.0f);
    if (!(brk < 1) || !(brk >= 1))
        pk[0] = (unsigned char)((pk[0] & 0x1F) + (brk << 5));
    ((signed char *)c->m_racerIn->m_pack)[1] = (signed char)(c->m_steer * 127.0f);
    pk = c->m_racerIn->m_pack;
    if (c->m_buttons & 8)
        pk[2] |= 0x10;
    else
        pk[2] &= 0xEF;
    pk = c->m_racerIn->m_pack;
    if (c->m_buttons & 4)
        pk[2] |= 8;
    else
        pk[2] &= 0xF7;
    pk = c->m_racerIn->m_pack;
    int gear = c->m_gear;
    unsigned char bits = (unsigned char)gear;
    if (gear < 0)
        bits = 7;
    pk[2] = (pk[2] & 0xF8) | bits;
    CB3StageLogic *mode = *(CB3StageLogic **)((char *)g_session + 0x1B8);
    float boost;
    // The progress pointer must be set inside the condition and used for both the followed racer's times and
    // TimeSinceMarkC.
    CRaceProgress *prog;
    if (!mode->CarsBecomeFragileAfterBeingSlammed() ||
        (prog = (CRaceProgress *)c->m_racer->m_progress, 0.0f > ((CRaceProgressMarkView *)prog)->m_followed->m_lastHitTime) ||
        ((CRaceProgressMarkView *)prog)->m_followed->m_time > ((CRaceProgressMarkView *)prog)->m_followed->m_lastHitTime + 1.0f ||
        prog->TimeSinceMarkC(1.0f)) {
        if (c->m_racer->m_11F1 && c->m_racer->m_boosting)
            boost = 0.25f;
        else
            boost = mode->IsCrashType() ? 0.5f : 1.0f;
    } else {
        boost = 0.3f;
    }
    c->m_boostScale = boost;
    ((CCarSlot9Base *)this)->CCarSlot9Base::GetDrivingControls();
}

// FUNCTION: 0x00118410
// The per-frame control update of a crashed player car: pad -> CCarControls (or the recorded packet of a replay), slow
// motion with its music, the explosion when it is allowed, then aftertouch: the flying wreck's velocity is turned
// towards the direction the player holds (as seen by the camera), and the car rolls with it, up to 17 degrees.
void __stdcall GetCrashingDrivingControls(CCtlCarView *car)
{
    CVec4 up;
    CQuat q;                            // q and rot must be declared here
    CMatrix rot;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    bool replay = g_game.IsCrashMode();
    char hold = false;                // must be a char
    bool twoPlayerCrash = g_session && (void *)g_session == (void *)&g_game.crashSetup2P;
    bool showIcon;
    if (replay) {
        if (car->m_boost < krMinBoostToShow) {      // must stay nested ifs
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
    if (racer->m_aiControlled)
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
        int slot = car->m_racer->m_playerIndex;
#if defined(_M_IX86) && _MSC_VER < 1400
        const CMatrix *m = &((CQuatPos *)((char *)&g_playerFlows[slot] + 0x270))->ToMatrix();
#else
        const CMatrix &mRef = ((CQuatPos *)((char *)&g_playerFlows[slot] + 0x270))->ToMatrix();     // the reference keeps the temporary alive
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
    // Must read the buttons through the helpers, not with the clamp written here.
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
        if (!g_snapshot.replaying) {
            s->m_cur -= 8;
            if (s->m_cur > s->m_high)
                s->m_high = s->m_cur;
            car->m_controls.PackFull(&pkt, 0);
            CtlStreamWrite(s, pkt.Data(), 8);
            g_snapshot.packetsWritten++;
        }
        memset(&car->m_controls, 0, sizeof(car->m_controls));     // all 0x20 bytes
        car->m_controls.Unpack(&pkt);
        g_snapshot.packetsRead++;
    }
    bool music = false;
    if (!g_onlineStage) {
        music = true;
    } else if (((CCtlSessionView *)g_session)->m_mgr->GetOnlineGameModeType() == 3) {
        music = true;
    }
    if (music && g_raceState.numLocal == 1) {
        // Slow the music down while the player holds the slow motion (`hold`), and set it back afterwards.
        if (replay)
            hold = showIcon;
        else if (car->m_controls.buttons & 4)
            hold = true;
        else
            hold = false;
        if (hold) {
            if (replay) {
                if (car->m_lastBoost < 0.0f)
                    g_timeScaleMode = 3;
                else
                    g_timeScaleMode = 4;
            } else {
                g_timeScaleMode = 5;
            }
            g_soundPitchScale = 0.75f;
            car->slowMotion = 1;
        } else if (car->slowMotion) {
            g_timeScaleMode = 1;
            g_soundPitchScale = 1.0f;
            car->slowMotion = 0;
        }
    }
    if (car->crashbreakerReady && replay && (car->m_controls.buttons & 1)) {
        car->V8(0);
        car->m_lastBoost = g_worldTime;
        g_breakerState.AddAward(car->m_racer->m_slot, 1);
        car->crashbreakerReady = 0;
    }
    char boosting;
    if (!twoPlayerCrash && !(g_session && ((CCtlSessionView *)g_session)->m_mgr && ((CCtlSessionView *)g_session)->m_mgr->DoAfterTouchNotSlowMo())) {
        if (!car->m_4AC3)
            return;
        boosting = hold;
    } else {
        boosting = car->m_4AC3;
    }
    if (boosting && (car->m_boost < krLowBoost || showIcon) && 1.0f < car->m_B0.w &&
        0.5f < Abs(car->m_controls.steer) + Abs(car->m_controls.aux)) {
        q.v = UnpackQuat(car->m_controls.value).v;
        CMatrix m;                      // must be a copy of the whole matrix
        m = q.ToMatrix();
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
        float s = dir->Dot(side);       // the car's direction against the wanted one: sideways, ahead
        float c = dir->Dot(want);
        float ang = ACosDeg(c);
        if (0.0f < s)
            ang = ang * -1.0f;
        if (Abs(ang) > krSteerDeadAngle) {
            float div = car->m_boost + 1.0f;
            float cap = (twoPlayerCrash ? 0.75f : krMaxAftertouch) / div;
            ang = ClampF(ang, 0.0f - cap, cap);
            rot = CMatrix::Rotation(up, ang);
            CVec4 vel;
            vel.v = ((const CVec4 *)&car->m_B0)->v;
            CopyXYZ(&car->m_B0.x, &TransformDirection(rot, vel));
            car->m_4AC5 = 1;
        }
        if (car->m_1540) {
            // The matrix turns by this frame's step; the sum (aftertouchRoll) only serves the 17 degree limit.
            float step = ClampF(ang * -0.5f, -1.2f, krSteerMaxStep);
            float d = car->aftertouchRoll + step;
            if (Abs(d) <= krSteerMaxAngle) {
                rot = CMatrix::Rotation(car->m_matrix->row[2], step);
                CVec4 pos;
                pos = car->m_matrix->row[3];
                *car->m_matrix *= rot;
                car->m_matrix->row[3] = pos;
                car->aftertouchRoll = d;
            }
        }
    }
}

// FUNCTION: 0x00118e10
void CVehicle::MarkRacerFlag()
{
    if (m_racer->m_retired)
        m_flags1353 |= 2;
}

// FUNCTION: 0x00118e30
// Slot 2: a crash starts.
void CVehicle::StartCrashingPlayer(int a, int b)
{
    *(CCarSimState *)m_savedSimState = *(CCarSimState *)m_partState;     // 0x118E60: save the simulation state
    StartCrashing(a, b);
}

// FUNCTION: 0x00118e60 ??4CCarSimState@@QAEAAU0@ABU0@@Z
// The member-wise copy of the 0x1040-byte simulation state (0x118E30 saves it, 0x119C00 restores it). Must be written
// out field by field, not as memcpy.
CCarSimState &CCarSimState::operator=(const CCarSimState &o)
{
    m000[0] = o.m000[0]; m000[1] = o.m000[1]; m000[2] = o.m000[2]; m000[3] = o.m000[3]; m000[4] = o.m000[4]; m000[5] = o.m000[5];
    m000[6] = o.m000[6]; m000[7] = o.m000[7]; m000[8] = o.m000[8]; m000[9] = o.m000[9]; m000[10] = o.m000[10]; m000[11] = o.m000[11];
    m300 = o.m300;
    groundNormal = o.groundNormal;
    i4A0 = o.i4A0; i4A4 = o.i4A4; i4A8 = o.i4A8;
    wheelState[0] = o.wheelState[0]; wheelState[1] = o.wheelState[1]; wheelState[2] = o.wheelState[2]; wheelState[3] = o.wheelState[3]; wheelState[4] = o.wheelState[4]; wheelState[5] = o.wheelState[5];
    wheelState[6] = o.wheelState[6]; wheelState[7] = o.wheelState[7]; wheelState[8] = o.wheelState[8]; wheelState[9] = o.wheelState[9]; wheelState[10] = o.wheelState[10]; wheelState[11] = o.wheelState[11];
    i4B8[0] = o.i4B8[0]; i4B8[1] = o.i4B8[1]; i4B8[2] = o.i4B8[2]; i4B8[3] = o.i4B8[3]; i4B8[4] = o.i4B8[4]; i4B8[5] = o.i4B8[5];
    i4B8[6] = o.i4B8[6]; i4B8[7] = o.i4B8[7]; i4B8[8] = o.i4B8[8]; i4B8[9] = o.i4B8[9]; i4B8[10] = o.i4B8[10]; i4B8[11] = o.i4B8[11];
    i4B8[12] = o.i4B8[12]; i4B8[13] = o.i4B8[13]; i4B8[14] = o.i4B8[14]; i4B8[15] = o.i4B8[15]; i4B8[16] = o.i4B8[16]; i4B8[17] = o.i4B8[17];
    m500[0] = o.m500[0]; m500[1] = o.m500[1]; m500[2] = o.m500[2]; m500[3] = o.m500[3]; m500[4] = o.m500[4]; m500[5] = o.m500[5];
    m500[6] = o.m500[6]; m500[7] = o.m500[7]; m500[8] = o.m500[8]; m500[9] = o.m500[9]; m500[10] = o.m500[10]; m500[11] = o.m500[11];
    m500[12] = o.m500[12]; m500[13] = o.m500[13]; m500[14] = o.m500[14]; m500[15] = o.m500[15];
    for (int i = 0; i < 12; i++) m900[i] = o.m900[i];
    for (int i = 0; i < 12; i++) mC00[i] = o.mC00[i];
    // These two must stay do-while loops.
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
    partTarget = o.partTarget;
    i1010 = o.i1010;
    c1014[0] = o.c1014[0]; c1014[1] = o.c1014[1]; c1014[2] = o.c1014[2]; c1014[3] = o.c1014[3];
    c1014[4] = o.c1014[4]; c1014[5] = o.c1014[5]; c1014[6] = o.c1014[6]; c1014[7] = o.c1014[7];
    c1014[8] = o.c1014[8]; c1014[9] = o.c1014[9]; c1014[10] = o.c1014[10]; c1014[11] = o.c1014[11];
    c1014[12] = o.c1014[12]; c1014[13] = o.c1014[13]; c1014[14] = o.c1014[14]; c1014[15] = o.c1014[15];
    i1024 = o.i1024; gear = o.gear; engineRpm = o.engineRpm;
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
    hitPos = o.hitPos;
    hitDir = o.hitDir;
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
// Slot 3: the car drives on after a crash: undoes the crash state (0x11FE90), puts the game's speed and the music back
// to normal and restores the damage saved by 0x118E30. Wheels that were gone (state 3) become state 4.
void CVehicle::StopCrashingPlayer()
{
    if (CarAt<char>(CarAt<void *>(this, 0x1580), 0x19BE)) {
        StopCrashing();
        g_timeScaleMode = 1;
        void *ps = CarAt<void *>(this, 0xCC4);
        char *sub = &CarAt<char>(this, 0x3A80);
        g_soundPitchScale = 1.0f;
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
void CVehicle::ActivateCrashBreaker()
{
    CReplayTimers *t = (CReplayTimers *)((char *)m_racer + 0x11F4);
    *((char *)this + 0x4AC6) = 1;
    if (!g_game.IsCrashMode() && t->m_130 > 0xCF) {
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

// The local player's car: its virtual functions, written out (vehicle/cartables.h).
extern const SLocalCarTable g_vtLocalCar = {                                        // 0x003B1160
    CAR_FREE(PlayerCarUpdate), CAR_SLOT(CVehicle::ReleaseTuning), CAR_SLOT(CVehicle::StartCrashingPlayer), CAR_SLOT(CVehicle::StopCrashingPlayer),
    CAR_FREE(PlayerCar_GatherCrashContacts), CAR_SLOT(SVehicleFlags::Func_1A98D0), CAR_SLOT(CVehicle::InitRacerSlot),
    CAR_SLOT(CVehicle::MarkRacerFlag), CAR_SLOT(CVehicle::DoCrashBreaker), CAR_SLOT(CVehicle::GetDrivingControls) };

// FUNCTION: 0x00119d60 ?DoCrashBreaker@CVehicle@@QAEXH@Z
// Slot 8: the wreck blows up (probably the Crashbreaker). Hits the car with a 'bump' impulse (0x10),
// then a random one of four (1/2 | 4/8) along the up (or X) axis, tells the player's flow (state 6), resets the peer states,
// runs the CCarView part (0x120800) and clamps the racer's jolt counter.
void CVehicle::DoCrashBreaker(int arg)
{
    CRumbleCarView *c = (CRumbleCarView *)this;
    float amount = g_session && (void *)g_session == (void *)& g_game.crashSetup2P ? 1.0f : krSoftAmount;
    CRacerInputView *ri = c->m_racerIn;
    __m128 dv;
    int player = CarAt < int > (ri, 0x27D0);
    int slot = ri->m_slot;
    {
        CVec4 up;
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        ((CSlotCar *)this)->FireAirRamWithDirection(0x10, amount * 2.0f, &up);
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
        ((CSlotCar *)this)->FireAirRamWithDirection(flags, amount, &CVec4(dv));
    }
    {
        ((CStateMachine *)((char *)g_playerFlows + player * sizeof (CB3PlayerCameraManager)))->Notify(6, 0);
    }
    ResetPeerStates(&g_netSession);
    ((CCarView *)this)->DoCrashBreaker(arg);
    {
        CRacerRumbleBlock *blk = (CRacerRumbleBlock *)((char *)c->m_racer + 0x11F4);
        if (!g_game.IsCrashMode()) {
            if (blk->m_130 > 0) {
                if ((*(CB3StageLogic * *)(0x1B8 + (char *)g_session))->GetScoreModeFlags()) {
                    blk->m_134 = Max(0, blk->m_134);
                }
            } else {
                blk->m_11 = true;
                (*(CB3StageLogic * *)((char *)g_session + 0x1B8))->GetScoreModeFlags();
                blk->m_130 = 0;
                blk->m_134 = Max(0, blk->m_134);
                blk->m_138 = CarAt < int > (blk->m_148, 0x10DC);
                blk->m_10 = true;
            }
        }
    }
    if ((char) arg == 0)
        g_breakerState.m_numCashBonuses[slot + 4] = 1;
}
