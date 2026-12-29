// The local player's car (virtual function table g_vtLocalCar): reading the pad, the pad's rumble, slow motion and aftertouch
// steering in a crash, the Crashbreaker, saving and restoring the damage state. Also packing a rotation into 32 bits, for the
// camera that the recording of a crash needs.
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

const float krCrashSlowMoTime  = 2.0f;                  // seconds after a crash in which A slows the game down in the crash modes
const float krLargeMotorShare = 0.9f;

#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/rdataconst.h"
#include "net/netsession.h"
#include "vehicle/vehiclesim.h"
#include "cg1/intersection.h"
#include "vehicle/collisionhull.h"
#include "vehicle/collidingbody.h"
#include "core/maths.h"
#include "gamemodes/offlinemodes.h"
#include "audio/soundmgr.h"
#include "render/carshadow.h"
#include "world/entitymgr.h"
#include <string.h>
#include <stddef.h>
#include "game/b3game.h"
#include "audio/sfxplayer.h"
#include "vehicle/snapshotbuffer.h"
#include "cg1/cgsid.h"
#include "core/conv.h"
#include "cg1/memstream.h"
#include "core/random.h"
#include "vehicle/entitycontacts.h"
#include "vehicle/entitytable.h"
#include "traffic/carbody.h"
#include "vehicle/cartables.h"          // CAICarSlots, g_vtLocalCar

// The file's own constants, in the original's order. Keep their names: they decide where some of them are stored.
const float krFullShare      = 1.0f;
const float krAftertouchTime       = 5.0f;              // seconds after a crash in which aftertouch works
const float krMinSpeed       = 1.0f;
const float krMaxAftertouch  = 0.4f;                    // degrees by which it turns the velocity in each step, at first
const float krTravelShare    = 0.75f;
const float krSteerDeadAngle = 8.0f;                    // degrees off the wanted direction from which it works
const float krAftertouchMaxRoll  = 17.0f;               // degrees
const float krAftertouchRollStep   = 1.2f;              // degrees in each step
const float krSteerGain      = -0.5f;
const float krPushShareLow   = 0.15f;                   // m/s in each step towards the wanted direction, after a Crashbreaker
const float krPushShareHigh  = 0.25f;                   // the same in a two-player crash event
const float krFullAmount     = 1.0f;
const float krSoftAmount     = 0.75f;                   // strength of the Crashbreaker's kicks; 1 in a two-player crash event
const float krFullLevel      = 1.0f;

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants373(float r)
{
    return r * krFullShare + r * krMinSpeed + r * krTravelShare + r * krSteerGain + r * krFullAmount + r * krFullLevel;
}
#include "hud/playercars.h"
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

// The tail of the network player record (CNetPlayer is 0x4DB0 bytes; netsession.h stops at +0x4D8C).
struct SPlayerTail
{
    char pad000[0x4D99];
    bool m_eventUsedCrashBreaker;       // +0x4D99 the event to send: our player set off his crashbreaker (as in netsession.h)
    char pad4D9A[0x4DA0 - 0x4D9A];
    int  m_eventSendsLeft;              // +0x4DA0 messages that still carry the event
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

// Members of the game's big objects; must not be globals of their own.
#define g_onlineStage IN_OBJECT(g_netSession, 0x30dd9, bool *)    // 0x005A3759 (app/racetask.h)
#define g_autoImpactTime IN_OBJECT(g_game, 0x703c, bool *)         // 0x004AE1DC (hud/hudwidget.h)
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
// The bodies of CPad::ButtonB 0x21080 / ButtonX 0x210E0 (src/app/padbuttons.cpp), expanded in 0x118410; 0x117F90 calls
// the functions.
static __forceinline float PadButton17(CPad *pad) { float v = pad->Value(kPadB); if (v > 1.0f) v = 1.0f; return v; }
static __forceinline float PadButton18(CPad *pad) { float v = pad->Value(kPadX); if (v > 1.0f) v = 1.0f; return v; }

// d += v over x, y, z only (w keeps its value). 0x118410's push must call it once in each arm.
static __forceinline void AddXYZ(CVec4 &d, const CVec4 &v)
{
    CVec4 t = Vec4Add(d, v);
    d.x = t.x;
    d.y = t.y;
    d.z = t.z;
}

#include "score/combo.h"                // CScoreCombo, at racer+0x11F4

// CInput::JoltSmall (0x17F00, src/input/menuinput.cpp), a header inline in the original and expanded here.
// (JoltLarge is 0x17F60; the only calls to the two are at 0x17EDE and 0x17EEF.)
static __forceinline void JoltSmallInline(CInput *in, char player, float time)
{
    if (in->rumbleOff || g_replayPlaying || g_frontEndShared.m_screen)
        return;
    if (in->CanRumble(player, 1) && time > in->smallTime[player])
        in->smallTime[player] = time;
}
#include "traffic/carview.h"

// This file must start a crash (0x10DCA0) through this wrapper, or 0x10DCA0 and 0x10DD20 change.
static __forceinline void CrashStartRacer(void *car, int slot, const CSlotContact *contactPair, const CRaceResult *crashInfo)
{
    StartCrashOfRaceCar(&g_crashActionDirector, (CSlotCar *)car, slot, contactPair, crashInfo);
}

void __stdcall GetCrashingDrivingControls(CVehicle *car);            // 0x00118410 (below)

// The car's virtual functions. Must be called through this interface: called on CPlayerCar, GetDrivingControls would be bound to that
// class's own body (0x10F670) although this car's is 0x117F90 (the pad reader).
struct CMvpCarSlots
{
    virtual void Update(); virtual void Release(); virtual void StartCrashing(); virtual void StopCrashing(); virtual void GatherContacts();
    virtual void OutsideStream(); virtual void SetInput(); virtual void SetUpCollisionBools();
    virtual void DoCrashBreaker(int arg); virtual void GetDrivingControls();
};

// The rumble at the end of PlayerCarUpdate: the tuning variables of Input/rumble.cfg (input/rumbletuning.cpp). The jolts of an
// explosion have values of their own, in that function.
extern int   g_rumbleKerbKerbJoltType0Samll1Large;                      // 0x004A1CA0
extern float g_rumbleKerbKerbJoltTimeS;                                 // 0x003C8440
extern int   g_rumbleBoostBoostJoltType0Samll1Large;                    // 0x003C8414
extern float g_rumbleBoostBoostJoltAmount00To10;                        // 0x003C8418
extern float g_rumbleBoostBoostJoltTimeS;                               // 0x003C841C
extern float g_rumbleBoostBoostFadeTimeS;                               // 0x003C8420
extern float g_rumbleBoostStartBoostStartAcceleratorRumble00To10;       // 0x003C8424
extern float g_rumbleBoostStartBoostStartBrakesReleasedRumble00To10;    // 0x003C8428
// The wall behind a player's car that stops him from going back round the track; the whole class is in world/entitymgr.cpp.
struct CB3WrongWayWall { void GatherWalls(int player); };              // 0x001AB820

// CInput::JoltLarge with the fade as an argument and SetLargeHold (0x17F60 / 0x17FF0, src/input/menuinput.cpp)
// as the game expands them (header inlines).
static __forceinline void RumbleJoltSmall(CInput *in, char player, float time, unsigned mask)
{
    if (in->rumbleOff || g_replayPlaying || g_frontEndShared.m_screen)
        return;
    if (in->CanRumble(player, mask) && time > in->smallTime[player])
        in->smallTime[player] = time;
}
static __forceinline void RumbleJoltLarge(CInput *in, char player, float amount, float time, float fade,
                                          unsigned mask = 1)
{
    if (in->rumbleOff || g_replayPlaying || g_frontEndShared.m_screen)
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
    if (in->rumbleOff || g_replayPlaying || g_frontEndShared.m_screen)
        return;
    if (in->CanRumble(player, mask) && amount > in->largeAmount[player]) {
        in->largeTime[player] = time;
        in->largeAmount[player] = amount;
        in->largeFade[player] = fade;
        if (amount > 0.999999f)
            in->largeAmount[player] = 0.999999f;
    }
}
// As a large jolt this would have its time as its amount too, a mistake of the original that makes no difference: the type is 0,
// and a small jolt has only a time.
static __forceinline void RumbleKerb(CInput *in, char player, unsigned mask)
{
    switch (g_rumbleKerbKerbJoltType0Samll1Large) {
    case JOLTTYPE_SMALL:
        RumbleJoltSmall(in, player, g_rumbleKerbKerbJoltTimeS, mask);
        break;
    case JOLTTYPE_LARGE:
        RumbleJoltLarge(in, player, g_rumbleKerbKerbJoltTimeS, g_rumbleKerbKerbJoltTimeS, 0.2f, mask);
        break;
    }
}
static __forceinline void RumbleHold(CInput *in, char player, float level)
{
    if (in->rumbleOff || g_replayPlaying || g_frontEndShared.m_screen)
        return;
    if (in->CanRumble(player, 1) && level != in->largeHold[player])
        in->largeHold[player] = level * krLargeMotorShare;
}

CRandom g_playerCarRandom;                                  // 0x00478A40
#include "core/vec4init.h"
extern const CVec4F kPartAxisX;  // 0x0040ADE0 (1,0,0,0)
#include "physics/partfx.h"
#include "render/viewrender.h"
#include "gamemodes/carparts.h"
#include "vehicle/crashdirector.h"
#include "audio/trackaudio.h"

// FUNCTION: 0x00117240 PackQuat
// Packs a unit quaternion into 32 bits (UnpackQuat is the inverse): bits 0..9 |w| * 1023, bits 10..13 the signs of
// x, y, z, w, and from bit 14 on the direction (x, y, z)/|xyz|, made positive, as two angles on a square-root grid:
// k = the angle from the y axis in 0..511, and in its ring, which begins at k * k, the arc sine of x in 2k steps.
unsigned PackQuat(const CQuat *q)
{
    CVec4 positive = AbsOfQ(*q);
    unsigned lowBits = (unsigned)(positive.w * 1023.0f);
    if (lowBits > 0x3FF)
        lowBits = 0x3FF;
    if (q->x < 0.0f)
        lowBits |= 0x400;
    if (q->y < 0.0f)
        lowBits |= 0x800;
    if (q->z < 0.0f)
        lowBits |= 0x1000;
    if (q->w < 0.0f)
        lowBits |= 0x2000;
    CVec4 dir;
    dir.x = positive.x;
    dir.y = positive.y;
    dir.z = positive.z;
    float len = dir.Length();
    float polar, azimuth;
    if (len < kThousandth) {
        polar = kHalfPi;
        azimuth = 0.0f;
    } else {
        const float one = kUnity;
        float inv = one / len;
        dir = dir * inv;
        dir.x = ClampF(dir.x, kMinusOne, one);
        dir.y = ClampF(dir.y, kMinusOne, one);
        dir.z = ClampF(dir.z, kMinusOne, one);
        float height = dir.y;
        polar = kHalfPi - ATan2(height, Sqrt(one - height * height));
        azimuth = ATan2(dir.x, Sqrt(one - dir.x * dir.x));
    }
    // Both angles as shares of a right angle (2 / pi).
    float polarShare = polar * 0.63661975f;
    int k = (int)(polarShare * 511.0f);
    // Must be `long double` (8 bytes with this compiler), not `double`: that would change the caller 0x118410.
    long double azimuthShare = azimuth * 0.63661975f;
    int inRing = (int)((float)azimuthShare * (k * 2));
    return (unsigned)(inRing + k * k) << 14 | lowBits;
}

// FUNCTION: 0x00117520 UnpackQuat
// Unit quaternion from a 32-bit packed rotation: the top 18 bits hold two angles (a square-root grid), the low 10 bits
// |w|, bits 10..13 the signs of x, y, z, w. The squares must read x, y and w through GetX(), GetY() and GetW().
CQuat UnpackQuat(unsigned packed)
{
    unsigned gridIndex = packed >> 14;
    int k = (int)Sqrt((float)(int)gridIndex);
    float xAngle;
    int k2 = k * 2;
    float polarShare = (float)k * 0.0019569471f;    // 1 / 511
    float polar = polarShare * 1.5707964f;
    if (k2 > 0)
        xAngle = (float)(int)(gridIndex - k * k) / (float)k2 * 1.5707964f;
    else
        xAngle = 0.0f;
    float dirY = Cos(polar);
    float dirX = Sin(xAngle);
    CQuat q;
    float w = (float)(int)(packed & 0x3FF) * 0.0009775171f;
    q.w = w;
    float ww = q.GetW() * q.GetW();
    float r = Sqrt(1.0f - ww);
    if (r > 0.001f) {
        q.x = r * dirX;
        q.y = r * dirY;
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
// The next five messages to every other console say that this console's player set off his crashbreaker.
void RegisterLocalPlayerUsedCrashBreaker(CNetSession *session)
{
    for (int i = 0; i < session->m_numPlayers; i++) {
        SPlayerTail *p = (SPlayerTail *)session->m_players[i];
        if (p) {
            p->m_eventSendsLeft = 5;
            p->m_eventUsedCrashBreaker = true;
        }
    }
}

// FUNCTION: 0x00117730
// Sets a local player's car up, once at boot. The first half is what every racer's car gets (entitytable.cpp has the same lines for
// the AI's), so it is an AI car for a moment.
void CVehicle::SetUpLocalCar()
{
    ConstructVehiclePhysics(this);
    int lead = g_aiPhysicsMonitorId;
    m_numWheels = 4;
    m_numWheelsCopy = 4;
    m_tuning = 0;
    m_driverKind = DRIVERKIND_AI;
    if (lead == -1)
        g_aiPhysicsMonitorId = 0;
    if (!g_aiPhysicsRegistered)
        g_aiPhysicsRegistered = true;
    m_driverKind = DRIVERKIND_LOCAL;
    m_numWallQuads = 0;
    m_numWallVerts = 0;
    m_numWallTris = 0;
    m_nearWalls = 0;
    m_aftertouchAllowed = 1;
    m_mayCrash = 0;
    m_autoBoost = 0;
}

// FUNCTION: 0x001177b0
// Slot 6: ties the car to its racer and clears the player's own state (from +0x3A70 on).
bool CVehicle::InitRacerSlot(void *racer)
{
    m_playerRacer = (CRacer *)racer;
    InitRacerSlotBase(racer);
    PrepareWrongWayWall(m_wallQuads);
    m_3A70 = 1.0f;
    if (m_playerRacer)
        m_streamIndex = (void *)m_playerRacer != g_racers;      // the first racer has streamer 0, the second player 1
    m_3A70 = 1.0f;
    m_buttons = 0;
    m_lastExplosionTime = -1.0f;
    m_aftertouchRoll = 0.0f;
    m_startStream = m_streamIndex;
    m_4AC0 = 0;
    m_boostStartJolt = 0;
    m_autoBoost = 0;
    m_crashbreakerReady = 0;
    m_slowMotion = 0;
    m_4AC8 = 0;
    m_3A7C = 0;
    memset(m_savedSimState, 0, sizeof(m_savedSimState));
    return true;
}

// FUNCTION: 0x00117870 PlayerCarUpdate
// Slot 0: the player car's per-frame update: the wall behind the player, the AI's or the player's driving step and slot 7
// (NoHitsWhenRetired). Then the pad's rumble: the kerb jolt (a wheel's height jumped, m_bump, above 20 mph), before the start of a
// race the hum of the spinning wheels and the jolt of a boost start, and two jolts when the car explodes (DAMAGEFX_EXPLOSION).
// `arg` holds the bits of the frame time.
// The jolt of a boost start has the variables named "time" and "amount" the wrong way round, as the original does: 0.6 of the
// motor for 0.8 seconds. The odd and even wheels' kerb jolts, and &g_game.input at each call, must be written out.
void __fastcall PlayerCarUpdate(CPlayerCar *car, int, int arg)
{
    CVehicle *c = (CVehicle *)car;
    CRacer *racer = c->m_playerRacer;
    int slot = racer->progress.playerIndex;
    if (racer->progress.state != RACESTATE_FINISHED)
        ((CB3WrongWayWall *)c->m_wallQuads)->GatherWalls(slot);
    else
        c->m_numWallQuads = 0;
    if (c->m_playerRacer->progress.aiControlled)
        ((CAICarSlots *)car)->Update(arg);
    else
        ((CCarSlot9Base *)car)->CCarSlot9Base::StepPhysics(arg);
    ((CMvpCarSlots *)car)->SetUpCollisionBools();
    for (int i = 0; i < c->m_numWheels; i++) {
        const CWheelRec *wheel = &c->m_wheels[i];
        if (wheel->m_onGround && wheel->m_bump && 20.0f < c->m_speed * 2.2369363f) {
            if (i & 1)
                RumbleKerb(&g_game.input, (char)slot, 1);
            else
                RumbleKerb(&g_game.input, (char)slot, 3);
            break;
        }
    }
    RumbleHold(&g_game.input, (char)slot, 0.0f);
    if (c->m_racer->progress.driveStage != DRIVESTAGE_RACING) {
        if (c->m_boostStart) {
            if (!c->m_boostStartJolt) {
                switch (g_rumbleBoostBoostJoltType0Samll1Large) {
                case JOLTTYPE_SMALL:
                    JoltSmallInline(&g_game.input, (char)slot, g_rumbleBoostBoostJoltAmount00To10);
                    break;
                case JOLTTYPE_LARGE:
                    RumbleJoltLarge(&g_game.input, (char)slot, g_rumbleBoostBoostJoltTimeS,
                                    g_rumbleBoostBoostJoltAmount00To10, g_rumbleBoostBoostFadeTimeS);
                    break;
                }
                c->m_boostStartJolt = 1;
            }
        } else {
            c->m_boostStartJolt = 0;
            if (c->m_wheelspin) {
                if (!c->m_startStageA)
                    RumbleHold(&g_game.input, (char)slot, g_rumbleBoostStartBoostStartAcceleratorRumble00To10);
                else if (!c->m_startStageB)
                    RumbleHold(&g_game.input, (char)slot, g_rumbleBoostStartBoostStartBrakesReleasedRumble00To10);
                else
                    RumbleHold(&g_game.input, (char)slot, 0.0f);
            } else {
                RumbleHold(&g_game.input, (char)slot, 0.0f);
            }
        }
    }
    // The two jolts of an explosion, a large one and a small one (type 0: only the time counts). Must be statics of this function,
    // in this order.
    static int   g_rumbleExplosionJoltType = 1;             // 0x0041A4E8
    static float g_rumbleExplosionJoltTime = 1.0f;          // 0x0041A4E4
    static float g_rumbleExplosionJoltAmount = 1.0f;        // 0x0041A4E0
    static float g_rumbleExplosionJoltFade = 0.3f;          // 0x0041A4DC
    static int   g_rumbleExplosionJolt2Type = 0;            // 0x007547C8
    static float g_rumbleExplosionJolt2Time = 0.3f;         // 0x0041A4D8
    static float g_rumbleExplosionJolt2Amount = 3.0f;       // 0x0041A4D4
    static float g_rumbleExplosionJolt2Fade = 0.0f;         // 0x007547C4
    if (c->m_damage->pending & DAMAGEFX_EXPLOSION) {
        switch (g_rumbleExplosionJoltType) {
        case JOLTTYPE_SMALL:
            JoltSmallInline(&g_game.input, (char)slot, g_rumbleExplosionJoltTime);
            break;
        case JOLTTYPE_LARGE:
            RumbleJoltLargeAmount(&g_game.input, (char)slot, g_rumbleExplosionJoltAmount, g_rumbleExplosionJoltTime, g_rumbleExplosionJoltFade);
            break;
        }
        switch (g_rumbleExplosionJolt2Type) {
        case JOLTTYPE_SMALL:
            JoltSmallInline(&g_game.input, (char)slot, g_rumbleExplosionJolt2Time);
            break;
        case JOLTTYPE_LARGE:
            RumbleJoltLargeAmount(&g_game.input, (char)slot, g_rumbleExplosionJolt2Amount, g_rumbleExplosionJolt2Time, g_rumbleExplosionJolt2Fade);
            break;
        }
    }
}

// FUNCTION: 0x00117f90
// Slot 9: reads the player's pad while the player drives: pedals, steering and buttons; starts the boost; packs the controls into
// the racer's three bytes for the network; and sets how hard a hit the car takes before it counts as a crash (less right after a
// slam and in a locked boost). An AI-driven car takes the AI's controls instead.
// It would also let the player crash the car on purpose, with a button for each corner of the car, but nothing sets m_mayCrash:
// probably left over from development. The last of the four could not work: CARBUTTON_SHIFT_DOWN and _DOWN_2 are both the X button.
void CVehicle::GetDrivingControls()
{
    CRacer *r = m_playerRacer;
    if (!r->progress.controlsOn) {
        m_brake = 0.0f;
        m_throttle = 0.0f;
        m_pedal = 0.0f;
        ((CCarSlot9Base *)this)->CCarSlot9Base::GetDrivingControls();
        return;
    }
    if (r->progress.aiControlled) {
        ((CAICarSlots *)this)->Controls();
        return;
    }
    CPad *pad = *r->progress.pads;
    m_pedal = pad->Accelerate();
    m_brake = pad->Brake();
    m_steer = pad->SteerX();
    m_buttons = 0;
    if (m_racer->progress.boostBar.m_boosting)
        m_pedal = 1.0f;
    if (pad->ButtonB() > 0.1f)
        m_buttons |= CARBUTTON_SHIFT_UP;
    if (pad->ButtonX() > 0.1f)
        m_buttons |= CARBUTTON_SHIFT_DOWN;
    if (pad->ButtonX() > 0.1f)
        m_buttons |= CARBUTTON_SHIFT_DOWN_2;
    if (g_graphicsManager.m_mirrored)
        m_steer = 0.0f - m_steer;
    // The boost: with A in a forward gear, always in a locked boost.
    bool boosting = *(bool *)&m_autoBoost;      // read as a bool: no test
    if (m_racer->progress.boostBar.m_locked && m_racer->progress.boostBar.m_boosting)
        boosting = true;
    if ((pad->ClampedButtonA() > 0.1f && m_gearbox.m_gear > 0) || boosting)
        m_buttons |= CARBUTTON_BOOST;
    if (pad->LeftThumbButton() > 0.1f)
        m_buttons |= CARBUTTON_HORN;
    Controls().Receive(&g_snapshot, false);     // a replay gives the recorded controls instead
    if (m_buttons & CARBUTTON_BOOST) {
        if (!m_playerRacer->progress.boostBar.m_boosting)
            m_playerRacer->progress.boostBar.TryStart((CCarEntity *)this);
    } else if (m_playerRacer->progress.boostBar.m_boosting && !m_playerRacer->progress.boostBar.m_locked) {
        m_playerRacer->progress.boostBar.m_boostRelease = true;
    }
    if (!(m_buttons & CARBUTTON_HORN))
        m_4AC0 = 0;
    CRacer *ri = m_playerRacer;
    if (!ri->progress.boostBar.m_boosting)
        m_buttons &= ~CARBUTTON_BOOST;
    m_throttle = m_accelMultiplier * m_pedal;
    if (m_throttle > 1.0f)
        m_throttle = 1.0f;
    // Crash on purpose: a kick from below at one corner turns the car over.
    if (m_mayCrash) {
        if (m_buttons & CARBUTTON_BOOST) {
            CrashStartRacer(this, ri->progress.slot, 0, 0);
            ((CSlotCar *)this)->FireAirRamWithDirection(RAM_FRONT | RAM_RIGHT, 0.6f, &m_matrix->row[1]);
        } else if (m_buttons & CARBUTTON_SHIFT_DOWN_2) {
            CrashStartRacer(this, ri->progress.slot, 0, 0);
            ((CSlotCar *)this)->FireAirRamWithDirection(RAM_FRONT | RAM_LEFT, 0.6f, &m_matrix->row[1]);
        } else if (m_buttons & CARBUTTON_SHIFT_UP) {
            CrashStartRacer(this, ri->progress.slot, 0, 0);
            ((CSlotCar *)this)->FireAirRamWithDirection(RAM_REAR | RAM_RIGHT, 0.6f, &m_matrix->row[1]);
        } else if (m_buttons & CARBUTTON_SHIFT_DOWN) {
            CrashStartRacer(this, ri->progress.slot, 0, 0);
            ((CSlotCar *)this)->FireAirRamWithDirection(RAM_REAR | RAM_LEFT, 0.6f, &m_matrix->row[1]);
        }
    }
    if (m_buttons & CARBUTTON_HORN)
        m_playerRacer->progress.hornOn = true;
    else
        m_playerRacer->progress.hornOn = false;
    // The controls for the network. Byte 0: the pedal in the low 5 bits, the brake in the top 3; byte 1: the steering; byte 2:
    // 0x10 the horn, 8 the boost, the low 3 bits the gear (7 = reverse).
    // ONLY-MATCHING: the tests of `pedalBits` and `brakeBits` are always true.
    unsigned char *packed = m_playerRacer->progress.packedControls;
    unsigned char pedalBits = (unsigned char)(m_pedal * 31.0f);
    if (!(pedalBits < 1) || !(pedalBits >= 1))
        packed[0] = (unsigned char)((packed[0] & 0xE0) + pedalBits);
    packed = m_playerRacer->progress.packedControls;
    unsigned char brakeBits = (unsigned char)(m_brake * 7.0f);
    if (!(brakeBits < 1) || !(brakeBits >= 1))
        packed[0] = (unsigned char)((packed[0] & 0x1F) + (brakeBits << 5));
    ((signed char *)m_playerRacer->progress.packedControls)[1] = (signed char)(m_steer * 127.0f);
    packed = m_playerRacer->progress.packedControls;
    if (m_buttons & CARBUTTON_HORN)
        packed[2] |= 0x10;
    else
        packed[2] &= 0xEF;
    packed = m_playerRacer->progress.packedControls;
    if (m_buttons & CARBUTTON_BOOST)
        packed[2] |= 8;
    else
        packed[2] &= 0xF7;
    packed = m_playerRacer->progress.packedControls;
    int gear = m_gearbox.m_gear;
    unsigned char gearBits = (unsigned char)gear;
    if (gear < 0)
        gearBits = 7;
    packed[2] = (packed[2] & 0xF8) | gearBits;
    // How hard a hit the car takes: 0.3 for a second after a slam where the mode has that rule, 0.25 in a locked boost,
    // 0.5 in the modes that are about crashing, else 1.
    CB3StageLogic *mode = g_session->mode;
    float resistance;
    // The progress pointer must be set inside the condition and used for both the times and ResetWithin.
    CRaceProgress *prog;
    if (!mode->CarsBecomeFragileAfterBeingSlammed() ||
        (prog = &m_racer->progress, 0.0f > prog->racer->progress.slammedTime) ||
        prog->racer->progress.time > prog->racer->progress.slammedTime + 1.0f ||
        prog->ResetWithin(1.0f)) {
        if (m_racer->progress.boostBar.m_locked && m_racer->progress.boostBar.m_boosting)
            resistance = 0.25f;
        else
            resistance = mode->IsCrashType() ? 0.5f : 1.0f;
    } else {
        resistance = 0.3f;
    }
    m_crashResistance = resistance;
    ((CCarSlot9Base *)this)->CCarSlot9Base::GetDrivingControls();
}

// FUNCTION: 0x00118410
// The per-frame control update of a crashed player car: pad -> CCarControls (or the recorded packet of a replay), slow motion
// ("impact time") with the sounds at a lower pitch, the Crashbreaker (the B button, once it is ready), then aftertouch: the wreck's
// velocity is turned towards the direction the player holds (as seen by the camera), less with every second since the crash
// (m_crashTime) and only when it is more than 8 degrees off; and after a crash ramp (m_usedRamp) the car rolls
// with it, up to 17 degrees.
void __stdcall GetCrashingDrivingControls(CVehicle *car)
{
    CVec4 up;
    CQuat camera;                       // the camera's rotation; camera and rot must be declared here
    CMatrix rot;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    bool crashMode = g_game.IsCrashMode();
    char slowMotion = false;            // must be a char
    bool twoPlayerCrash = g_session && g_session == &g_splitScreenStage;
    // In the crash modes the game runs slowly while A is held in the first two seconds (or without it, by a setting), and for
    // 0.9 s after an explosion. m_buttons still has the buttons of the frame before.
    bool crashSlowMo;
    if (crashMode) {
        if (car->m_crashTime < krCrashSlowMoTime) {      // must stay nested ifs
            if ((car->m_buttons & CARBUTTON_BOOST) || g_autoImpactTime)
                crashSlowMo = true;
            else
                crashSlowMo = false;
        } else {
            crashSlowMo = false;
        }
        if (car->m_lastExplosionTime >= 0.0f) {
            if (g_worldTime - car->m_lastExplosionTime < kPoint9) {
                crashSlowMo = true;
            } else {
                car->m_lastExplosionTime = -1.0f;
                crashSlowMo = false;
            }
        }
    } else {
        crashSlowMo = false;
    }
    CRacer *racer = car->m_playerRacer;
    CPad *pad = *racer->progress.pads;
    if (racer->progress.aiControlled)
        return;
    // The controls from the pad, and the camera's rotation packed with them, as the replay needs it for the aftertouch.
    float accel = pad->Value(kPadRightTrigger);
    if (accel > 1.0f)
        accel = 1.0f;
    car->m_pedal = accel;
    float brake = pad->Value(kPadLeftTrigger);
    if (brake > 1.0f)
        brake = 1.0f;
    car->m_brake = brake;
    car->m_steer = pad->SteerX();
    car->m_stickY = pad->SteerY();
    car->m_buttons = 0;
    if (!g_replayPlaying) {
        int slot = car->m_playerRacer->progress.playerIndex;
#if defined(_M_IX86) && _MSC_VER < 1400
        const CMatrix *pose = &((CQuatPos *)g_playerFlows[slot].m_pose.m_orientation)->ToMatrix();
#else
        const CMatrix &poseRef = ((CQuatPos *)g_playerFlows[slot].m_pose.m_orientation)->ToMatrix();     // the reference keeps the temporary alive
        const CMatrix *pose = &poseRef;
#endif
        CMatrix poseCopy;
        poseCopy.row[0].v = pose->row[0].v;
        poseCopy.row[1].v = pose->row[1].v;
        poseCopy.row[2].v = pose->row[2].v;
        poseCopy.row[3].v = pose->row[3].v;
        GetQuatOf(camera, poseCopy);
        car->Controls().packedCamera = PackQuat(&camera);
    }
    // Must read the buttons through the helpers, not with the clamp written here.
    if (PadButton17(pad) > kTenth)
        car->m_buttons |= CARBUTTON_SHIFT_UP;
    if (PadButton18(pad) > kTenth)
        car->m_buttons |= CARBUTTON_SHIFT_DOWN;
    if (pad->ButtonA() != 0.0f)
        car->m_buttons |= CARBUTTON_BOOST;
    // Record the controls, or take them from the recording. In both cases the car gets the packed and unpacked ones, so that the
    // replay does exactly the same.
    CMemStream *stream = (CMemStream *)&g_snapshot.m_error;
    if ((unsigned)(stream->m_size + (stream->m_base - stream->m_cur)) >= 8) {
        CControlPacket pkt;
        CtlStreamRead(stream, &pkt, 8);
        if (!g_snapshot.replaying) {
            stream->m_cur -= 8;
            if (stream->m_cur > stream->m_high)
                stream->m_high = stream->m_cur;
            car->Controls().PackFull(&pkt, 0);
            CtlStreamWrite(stream, pkt.Data(), 8);
            g_snapshot.packetsWritten++;
        }
        memset(&car->Controls(), 0, sizeof(CCarControls));     // all 0x20 bytes
        car->Controls().Unpack(&pkt);
        g_snapshot.packetsRead++;
    }
    // Slow motion needs the clock for this player alone: not on a split screen, and online only where crashes are played in turns.
    bool ownClock = false;
    if (!g_onlineStage) {
        ownClock = true;
    } else if (g_session->mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_TURNS) {
        ownClock = true;
    }
    if (ownClock && g_raceState.numLocal == 1) {
        if (crashMode)
            slowMotion = crashSlowMo;
        else if (car->m_buttons & CARBUTTON_BOOST)
            slowMotion = true;
        else
            slowMotion = false;
        // A third of the normal speed in a crash event, a quarter after the explosion, a fifth in a race.
        if (slowMotion) {
            if (crashMode) {
                if (car->m_lastExplosionTime < 0.0f)
                    g_raceClockNewRate = 3;
                else
                    g_raceClockNewRate = 4;
            } else {
                g_raceClockNewRate = 5;
            }
            g_soundPitchScale = 0.75f;
            car->m_slowMotion = 1;
        } else if (car->m_slowMotion) {
            g_raceClockNewRate = 1;
            g_soundPitchScale = 1.0f;
            car->m_slowMotion = 0;
        }
    }
    if (car->m_crashbreakerReady && crashMode && (car->m_buttons & CARBUTTON_SHIFT_UP)) {
        ((CMvpCarSlots *)car)->DoCrashBreaker(0);
        car->m_lastExplosionTime = g_worldTime;
        g_crashScore.AddAward(car->m_playerRacer->progress.slot, 1);      // the smallest cash bonus (PICKUP_CASH_1)
        car->m_crashbreakerReady = 0;
    }
    // Aftertouch works in slow motion, and without it where the mode says so.
    char aftertouchOn;
    if (!twoPlayerCrash && !(g_session && g_session->mode && g_session->mode->DoAfterTouchNotSlowMo())) {
        if (!car->m_aftertouchAllowed)
            return;
        aftertouchOn = slowMotion;
    } else {
        aftertouchOn = car->m_aftertouchAllowed;
    }
    if (aftertouchOn && (car->m_crashTime < krAftertouchTime || crashSlowMo) && 1.0f < car->m_speed &&
        0.5f < Abs(car->m_steer) + Abs(car->m_stickY)) {
        // The direction that the player holds, level on the ground, as the camera sees it.
        camera.v = UnpackQuat(car->Controls().packedCamera).v;
        CMatrix cameraAxes;             // must be a copy of the whole matrix
        cameraAxes = camera.ToMatrix();
        CVec4 camLeft;
        CVec4 want;                     // the wanted direction; first the camera's forward
        camLeft.v = cameraAxes.row[0].v;
        want.v = cameraAxes.row[2].v;
        camLeft.y = 0.0f;
        camLeft.Normalise();
        want.y = 0.0f;
        want.Normalise();
        float stickLeft = 0.0f - car->m_steer;
        float stickUp = car->m_stickY;
        want.v = _mm_add_ps(_mm_mul_ps(camLeft.v, _mm_load1_ps(&stickLeft)), _mm_mul_ps(want.v, _mm_load1_ps(&stickUp)));
        want.Normalise();
        // Shortly after the explosion the wreck is pushed that way too.
        if (car->m_lastExplosionTime > 0.0f && crashSlowMo) {
            if (twoPlayerCrash)
                AddXYZ(car->Velocity(), want * krPushShareHigh);
            else
                AddXYZ(car->Velocity(), want * krPushShareLow);
        }
        // The angle from the car's way to the wanted one, in degrees with its sign; the velocity is turned by at most `cap` of it.
        CVec4 side;
        side.v = Vec4Cross(up, want).v;
        const CVec4 *dir = &car->m_direction;
        float sideways = dir->Dot(side);        // the car's direction against the wanted one
        float ahead = dir->Dot(want);
        float ang = ACosDeg(ahead);
        if (0.0f < sideways)
            ang = ang * -1.0f;
        if (Abs(ang) > krSteerDeadAngle) {
            float div = car->m_crashTime + 1.0f;
            float cap = (twoPlayerCrash ? 0.75f : krMaxAftertouch) / div;
            ang = ClampF(ang, 0.0f - cap, cap);
            rot = CMatrix::Rotation(up, ang);
            CVec4 vel;
            vel.v = car->Velocity().v;
            CopyXYZ(&car->m_velocityX, &TransformDirection(rot, vel));
            car->m_aftertouched = 1;
        }
        if (car->m_usedRamp) {
            // The matrix turns by this frame's step; the sum (m_aftertouchRoll) only serves the 17 degree limit.
            float step = ClampF(ang * -0.5f, -1.2f, krAftertouchRollStep);
            float roll = car->m_aftertouchRoll + step;
            if (Abs(roll) <= krAftertouchMaxRoll) {
                rot = CMatrix::Rotation(car->m_matrix->row[2], step);
                CVec4 pos;
                pos = car->m_matrix->row[3];
                *car->m_matrix *= rot;
                car->m_matrix->row[3] = pos;
                car->m_aftertouchRoll = roll;
            }
        }
    }
}

// Slot 7: the car of a racer who has retired no longer hits other cars.
// FUNCTION: 0x00118e10
void CVehicle::NoHitsWhenRetired()
{
    if (m_racer->progress.retired)
        m_collisionOff |= 2;
}

// FUNCTION: 0x00118e30
// Slot 2: a crash starts. The damage state before it is kept, for the end of the crash.
void CVehicle::StartCrashingPlayer(int crasher, int crashInfo)
{
    *(CCarSimState *)m_savedSimState = *(CCarSimState *)m_damage;     // 0x118E60
    StartCrashing(crasher, crashInfo);
}

// FUNCTION: 0x00118e60 ??4CCarSimState@@QAEAAU0@ABU0@@Z
// The member-wise copy of a car's damage state (StartCrashingPlayer saves it, StopCrashingPlayer restores it). What the members are
// is told in physics/cardamage.h: SCarDamage is the same block. Must be written out field by field, not as memcpy.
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
    explosion = o.explosion;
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
// The same for the damage solver inside it (SCarPartFx).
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
// Slot 3: the car drives on after a crash, once the racer allows it (mayStopCrashing): undoes the crash state (StopCrashing), puts the game's
// speed and the pitch of the sounds back to normal and restores the damage that the car had before the crash. A part that was still
// flying then (PART_FLYING) is gone by now (PART_GONE).
void CVehicle::StopCrashingPlayer()
{
    if (m_playerRacer->progress.mayStopCrashing) {
        StopCrashing();
        g_raceClockNewRate = 1;
        SCarDamage *damage = m_damage;
        char *saved = m_savedSimState;
        g_soundPitchScale = 1.0f;
        *(CCarSimState *)damage = *(CCarSimState *)saved;     // 0x118E60
        for (int i = 0; i < m_def->model->numParts; i++) {
            unsigned char *state = &m_damage->partState[i];
            if (*state == PART_FLYING)
                *state = PART_GONE;
        }
        m_aftertouched = 0;
    }
}

// Max is called out of line here.
#pragma inline_depth(0)
// The player may use the Crashbreaker from now on: shows the message for it (AWARD_CRASHBREAKER) and plays a sound.
// FUNCTION: 0x00119c90
void CVehicle::ActivateCrashBreaker()
{
    CScoreCombo *combo = &m_racer->progress.combo;
    m_crashbreakerReady = 1;
    if (!g_game.IsCrashMode() && combo->m_award > AWARD_CRASHBREAKER) {
        if (g_session->mode->GetScoreModeFlags())
            combo->m_awardValue = Max(0, combo->m_awardValue);
    } else {
        combo->m_forced = true;
        g_session->mode->GetScoreModeFlags();
        combo->m_award = AWARD_CRASHBREAKER;
        combo->m_awardValue = Max(0, combo->m_awardValue);
        *(int *)&combo->m_awardTime = *(int *)&combo->m_racer->progress.time;       // copied as an integer
        combo->m_showAward = true;
    }
    g_sfx.Play(g_sfx.m_gameBank, SOUND_CBREAK, 1.0f, 1.0f, false, 0.0f);
}
#pragma inline_depth()

// The local player's car: its virtual functions, written out (vehicle/cartables.h).
extern const SLocalCarTable g_vtLocalCar = {                                        // 0x003B1160
    CAR_FREE(PlayerCarUpdate), CAR_SLOT(CVehicle::ReleaseTuning), CAR_SLOT(CVehicle::StartCrashingPlayer), CAR_SLOT(CVehicle::StopCrashingPlayer),
    CAR_FREE(PlayerCar_GatherCrashContacts), CAR_SLOT(SStreamedBody::IsCarOutsideStream), CAR_SLOT(CVehicle::InitRacerSlot),
    CAR_SLOT(CVehicle::NoHitsWhenRetired), CAR_SLOT(CVehicle::DoCrashBreaker), CAR_SLOT(CVehicle::GetDrivingControls) };

// FUNCTION: 0x00119d60 ?DoCrashBreaker@CVehicle@@QAEXH@Z
// Slot 8: the Crashbreaker: the player blows the wreck up. Kicks the car straight up and then from below at its front or rear and
// at one of its sides, by chance, so that it turns over; tells the player's camera manager and the other consoles
// (RegisterLocalPlayerUsedCrashBreaker), and blows the car up as any car (CCarView::DoCrashBreaker, where `arg` is explained; with
// `arg` set it is a pickup's doing and does not count as the player's own). Outside the crash modes it posts AWARD_NONE to the
// racer's score combo, when no message is up.
void CVehicle::DoCrashBreaker(int arg)
{
    float amount = g_session && g_session == &g_splitScreenStage ? 1.0f : krSoftAmount;
    CRacer *racer = m_playerRacer;
    __m128 dv;
    int player = racer->progress.playerIndex;
    int slot = racer->progress.slot;
    {
        CVec4 up;
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        ((CSlotCar *)this)->FireAirRamWithDirection(RAM_LIFT, amount * 2.0f, &up);
    }
    unsigned t = (unsigned)(g_worldTime * 300.0f);
    g_playerCarRandom.a = ~t;
    g_playerCarRandom.b = t;
    unsigned k = g_playerCarRandom.Int() & 3;
    int flags = (unsigned char) k & 1 ? RAM_FRONT : RAM_REAR;
    if (k & 2)
        flags |= RAM_LEFT;
    else
        flags |= RAM_RIGHT;
    {
        dv = kPartAxisY.v;
        if (flags & (RAM_FRONT_QUIET | RAM_REAR_QUIET)) {   // never
            dv = kPartAxisX.v;
        }
        ((CSlotCar *)this)->FireAirRamWithDirection(flags, amount, &CVec4(dv));
    }
    {
        ((CStateMachine *)((char *)g_playerFlows + player * sizeof (CB3PlayerCameraManager)))->Notify(CAMEVENT_CRASHBREAKER, 0);
    }
    RegisterLocalPlayerUsedCrashBreaker(&g_netSession);
    ((CCarView *)this)->DoCrashBreaker(arg);
    {
        CScoreCombo *combo = &m_racer->progress.combo;
        if (!g_game.IsCrashMode()) {
            if (combo->m_award > 0) {
                if (g_session->mode->GetScoreModeFlags()) {
                    combo->m_awardValue = Max(0, combo->m_awardValue);
                }
            } else {
                combo->m_forced = true;
                g_session->mode->GetScoreModeFlags();
                combo->m_award = AWARD_NONE;
                combo->m_awardValue = Max(0, combo->m_awardValue);
                *(int *)&combo->m_awardTime = *(int *)&combo->m_racer->progress.time;   // copied as an integer
                combo->m_showAward = true;
            }
        }
    }
    if ((char) arg == 0)
        g_crashScore.m_breakerUsed[slot] = 1;
}
