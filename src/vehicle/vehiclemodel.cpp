// The racers: their base class CB3RaceCar and the local player's CB3PlayerCar (0x18C2C0-0x18E820). Loading and drawing the
// car's model, following the car along the road, putting it back there, the end of its race, the gaps between racers.
// "Model" in the names here is the racer (CRacer, game/racers.h) with its car model; the car that moves is CPlayerCar.
// The many structs are views of that one object, each with only the fields that one function needs.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/inobject.h"
#include <new>
#include "core/defs.h"
#include "core/conv.h"
#include "core/basis.h"                 // LookBasisCall (0xBFB50)
#include "ai/aidriver.h"
#include "camera/cartables.h"
#include "game/racers.h"
#include "gamemodes/modec.h"
#include "hud/hudplayer_min.h"
#include "race/playerflow.h"
#include "cg1/statemachine.h"
#include "ai/airoad.h"
#include "game/input.h"
#include "vehicle/vehiclemodel.h"
#include "audio/sound3d.h"
#include "audio/vehicleaudiomgr.h"
#include "vehicle/netsnapshot.h"
#include "vehicle/playercar.h"
#include "world/worldstream.h"
#include "game/eventrequest.h"
#include "app/feloader.h"
#include "camera/cameratuning.h"
#include "vehicle/crashprops.h"
#include "vehicle/vtcar.h"
#include "render/water.h"
#include "core/matrix.h"
#include "gamemodes/offlinemodes.h"
#include "game/raceobj.h"
#include "world/worldenv.h"
#include <stddef.h>
#include <string.h>
#include "game/locks.h"
#include "app/feloadtask.h"
#include "app/racetask.h"
#include "cg1/audioengine.h"
#include "gamemodes/memorytable.h"

// Placement new without the null check (the original constructs straight into the caller's result slot).
inline void *operator new(size_t, void *p, int) throw() { return p; }
inline void operator delete(void *, void *, int) throw() {}

// Views of the CB3AICar members that aidriver.h leaves as padding.
struct CAIDriverView
{
    char    pad00[0x40];
    int     m_pos[4];                    // +0x40
    char    pad50[0x54 - 0x50];
    float   m_rollSin, m_rollCos, m_pitchSin, m_pitchCos;     // +0x54
};
struct CAIDriverView2
{
    char    pad00[0x19AB];
    bool    m_atReplayPlace;                     // +0x19AB
};
// What IsRoadPlaceFree reads of another racer: where it is on the road.
struct CRacerIdView
{
    char    pad00[0x18C4];
    int     m_seg;                     // +0x18C4
    short   m_node;                     // +0x18C8
};

// What SetAIControlled writes in the racer's car (+0x2440).
struct CModelCar
{
    char  pad0000[0x1524];
    int   m_powerslide;                       // +0x1524
    char  pad1528[0x1534 - 0x1528];
    float m_crashResistance;                       // +0x1534
};
struct CModelCarView
{
    char       pad0000[0x2440];
    CModelCar *m_car;                   // +0x2440
};

// The fields that ResetModelState (0x18D020) sets. +0x390 begins the damage solver (SCarPartFx): its random numbers, then its
// four waiting hits (m_hitTime is a strength); "lights" are the markers over the road, see vehicle/vehiclemodelset.h.
struct CModelFlat
{
    char    pad0000[0x50];
    int     m_model;
    char    pad54[0x390 - 0x54];
    int     m_partEffects, m_fxRngStep;
    int     m_pad398;
    char    pad39C[0x3A4 - 0x39C];
    int     m_fxDamage, m_fxModel;
    char    pad3AC[0x3D4 - 0x3AC];
    char    m_fxWreckOnWall;
    char    pad3D5[0x42C - 0x3D5];
    float   m_hitTime0;
    char    pad430[0x45C - 0x430];
    float   m_hitTime1;
    char    pad460[0x48C - 0x460];
    float   m_hitTime2;
    char    pad490[0x4BC - 0x490];
    float   m_hitTime3;
    char    pad4C0[0x133C - 0x4C0];
    struct { int m_00; char pad04[8]; } m_133c[2];  // 0x133C, 0x1348: 12-byte entries, cleared by a loop in 0x18D020
    char    pad1354[0x1360 - 0x1354];
    int     m_brakeLights, m_rearLights;
    char    pad1368[0x13B0 - 0x1368];
    int     m_numIndicators, m_indicators;
    char    pad13B8[0x18A0 - 0x13B8];
    int     m_lightSet;
    char    pad18A4[0x1924 - 0x18A4];
    int     m_voice;
    char    pad1928[0x1970 - 0x1928];
    int     m_carIdLo, m_carIdHi, m_loadStep, m_197c, m_carCategory;
    char    pad1984[0x19A4 - 0x1984];
    int     m_loadId;
    char    pad19A8[0x19AA - 0x19A8];
    bool    m_loaded;
};

// 0x1AD4A0 (entitymgr.cpp); vehiclesim.h declares it as returning char.
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos);

// The racer's fields that 0x18CAF0 and 0x18E050 read beyond racers.h.
struct CRacerView
{
    char          pad0000[0x18D0];
    int           m_slice;               // +0x18D0
    char          pad18D4[0x18F0 - 0x18D4];
    int           m_retiredSlice;               // +0x18F0
    int           m_retiredSection;               // +0x18F4
    char          pad18F8[0x19BC - 0x18F8];
    signed char   m_slot;               // +0x19BC index into g_slotCars
    char          pad19BD[0x27D0 - 0x19BD];
    int           m_playerIndex;               // +0x27D0 local player index
    char          pad27D4[0x27D9 - 0x27D4];
    bool          m_watching;               // +0x27D9
};
// What RacerSection reads of a local player's car: the track section it is in; the cars are 0x4AD0 apart.
struct CLocalSlotView
{
    char        pad000[0x216];
    signed char m_streamSection;
    char        pad217[0x4AD0 - 0x217];
};

// The rules of the game mode (CB3StageLogic, g_session's +0x1B8), seen through the two slots used here. OnRetire is
// OnRaceCarFinished, PlayerWaiting is IsUsingTakedownCamera: the player is being shown a takedown.
class CRetireListener
{
public:
    virtual void S00(); virtual void S01(); virtual void S02(); virtual void S03();
    virtual void S04(); virtual void S05(); virtual void S06(); virtual void S07();
    virtual void S08(); virtual void S09(); virtual void S10(); virtual void S11();
    virtual void S12(); virtual void S13(); virtual void S14(); virtual void S15();
    virtual void S16(); virtual void S17(); virtual void S18(); virtual void S19();
    virtual void S20(); virtual void S21(); virtual void S22(); virtual void S23();
    virtual void S24(); virtual void S25(); virtual void S26(); virtual void S27();
    virtual void S28(); virtual void S29(); virtual void S30();
    virtual void OnRetire(CRacer *racer, int reason);   // slot 31
    virtual void S32(); virtual void S33(); virtual void S34(); virtual void S35();
    virtual void S36(); virtual void S37(); virtual void S38(); virtual void S39();
    virtual void S40(); virtual void S41(); virtual void S42(); virtual void S43();
    virtual void S44(); virtual void S45(); virtual void S46(); virtual void S47();
    virtual void S48(); virtual void S49(); virtual void S50(); virtual void S51();
    virtual void S52(); virtual void S53(); virtual void S54(); virtual void S55();
    virtual bool PlayerWaiting(int player);             // slot 56 (+0xE0), used by 0x18C510
};
// The stage that runs (g_session, a CStageBase); m_mode: the rules of the game mode (CB3StageLogic).
struct CSessionView
{
    char             pad000[0x1B8];
    CRetireListener *m_mode;            // +0x1B8
};
// What Retire reads of the racer's car: the track section it is in.
struct CSlotCarView
{
    char        pad000[0x216];
    signed char m_streamSection;
};
#define g_snapshotReplaying IN_OBJECT(g_world, 0x3c90c, bool *)  // 0x0064B30C
struct CProgressCopy { int d[0x32]; };  // a CB3FinishedScore: the running score at +0x10D0, its copy at +0x16D0

// The in-use flag at +0xC5 of an AI engine voice (vehicleaudiomgr.h pads it).
struct CAIVoiceView
{
    char pad00[0xC5];
    bool m_inUse;
    char pad_c6[0x168 - 0xC6];
};

#include "debug/entitymgr.h"

#include "core/loadqueue.h"
#include "frontend/screenload.h"
#include "app/racetask.h"
#include "gamemodes/carparts.h"
#include "ai/airoad.h"
#include "physics/corona.h"
#include "cg1/viewcamera.h"
#include "render/graphicsmgr.h"
#include "core/matrix.h"

#include "assets/idlist.h"
#include "vehicle/vehiclemodelset.h"
#include "game/locks.h"

#ifdef B3_MVP   // the part-effects and damage types (SCarPartFx, CPartEffects) this file casts to
#include "physics/cardamage.h"
#endif

// ---- views of the racer (CB3PlayerCar / CB3AICar / CB3NetworkCar share one layout) ----

// The racer's place on the start grid (+0x1798): a matrix, and the track section it lies in.
struct CPosHolder
{
    char pad00[0x40];
    int  m_streamSection;                          // +0x40
};
// The recorder of the player's crash at +0x2480 (SFxObj, src/fx/crashrecorder.cpp).
struct CModelFx
{
    char  pad000[0x118];
    char  m_hasNewRecord;                  // +0x118
    char  pad119;
    char  m_active;                        // +0x11A
    char  pad11B[0x224 - 0x11B];
    void *m_racer;                        // +0x224 back pointer to the racer
    int   m_car;                        // +0x228
    char  pad22C[0x334 - 0x22C];
    int   m_itemsLeft;                     // +0x334
    char  pad338[0x34C - 0x338];
};
struct CModelView
{
    char          pad0000[0x1798];
    CPosHolder  **m_carSlot;               // +0x1798
    char          pad179C[0x2474 - 0x179C];
    unsigned char m_2474;               // +0x2474 the controls packed for the network (CRaceProgress::packedControls)
    unsigned char m_2475;               // +0x2475
    unsigned char m_2476;               // +0x2476
    char          pad2477[0x2480 - 0x2477];
    CModelFx      m_fx;                 // +0x2480
    char          pad_fx[0x27D0 - 0x2480 - sizeof(CModelFx)];
    int           m_playerIndex;               // +0x27D0
    float         m_stuckTime;               // +0x27D4
    bool          m_aiControlled;               // +0x27D8
    bool          m_watching;               // +0x27D9
};
extern void ResetCrashCombo(CModelFx *fx);  // 0x17A8B0 (crashrecorder.cpp)

// FUNCTION: 0x0018c470
// A step of loading the player's car, like the AI car's (0x1706A0); the result is true when it is done. Then sets the track
// section to load for the player to that of its place on the grid, and clears the player's own state and crash recorder.
bool CB3PlayerCar::Prepare()
{
    CModelView *v = (CModelView *)this;
    v->m_2474 = 0;
    v->m_2475 = 0;
    v->m_2476 &= 0xE0;
    bool ok = ((CB3AICar *)this)->CB3AICar::Prepare();
    if (ok && v->m_carSlot && *v->m_carSlot)
        (&g_streamPool.m_section)[v->m_playerIndex] = (*v->m_carSlot)->m_streamSection;
    v->m_stuckTime = -1.0f;
    v->m_aiControlled = false;
    v->m_watching = false;
    CModelFx *fx = &v->m_fx;
    fx->m_racer = this;
    fx->m_car = 0;
    ResetCrashCombo(fx);
    fx->m_active = 0;
    return ok;
}

// 0x10A960 (src/vehicle/rigidbody.cpp): stops the car where it is.
extern void StopImmediately(CPlayerCar *car);
// hud/racestate.h's CCarMgr (that header cannot be included here: it has a CPlayerCar of its own), with GetPlayerCar
// (0x1A8F0). The two cars are 0x4AD0 apart; the CPlayerCar known here is shorter, so the distance is written out. Both
// definitions of GetPlayerCar must do the same: the linker keeps only one of them.
struct CCarMgr
{
    enum { kPlayerCarStride = 0x4AD0 };
    char        pad00000[0x1CB80];
    char        cars[2 * kPlayerCarStride];     // +0x1CB80: CPlayerCar[2]
    char        pad26120[0xE6C80 - 0x1CB80 - 2 * kPlayerCarStride];
    int         numPlayers;             // +0xE6C80
    __declspec(noinline) CPlayerCar *GetPlayerCar(int player)
    {
        if (player < numPlayers)
            return (CPlayerCar *)&cars[player * kPlayerCarStride];
        return 0;
    }
};
#define g_carMgr IN_OBJECT(g_world, 0x3c910, CCarMgr *)  // 0x0064B310
struct CModelSlot1View
{
    char          pad0000[0x18FA];
    bool          m_crashing;               // +0x18FA
    char          pad18FB[0x190C - 0x18FB];
    float         m_speedSpread;               // +0x190C
    char          pad1910[0x19D0 - 0x1910];
    CVec4         m_lastDriveDir;               // +0x19D0
    char          pad19E0[0x1A00 - 0x19E0];
    CAIPlanner    m_planner;            // +0x1A00
};
struct CModelStateView
{
    char          pad0000[0x134C];
    int           m_raceState;               // +0x134C
    char          pad1350[0x2440 - 0x1350];
    struct { char pad00[0xBC]; float m_speed; } *m_car;     // +0x2440
    char          pad2444[0x2480 - 0x2444];
    CModelFx      m_fx;                 // +0x2480
    char          pad27cc[0x27D0 - 0x2480 - 0x34C];
    int           m_playerIndex;               // +0x27D0
    float         m_stuckTime;               // +0x27D4
    bool          m_aiControlled;               // +0x27D8
};
// The racer as CB3RaceCar::Update 0x18D790 sees it: where it is on the road (m_key, m_node, m_keyFlag, m_keyOut: segment,
// node, lane and how far through the node). 0x18D790 is the base class's own slot 1; the overrides 0x18C3B0, 0x18C510 and
// 0x170820 call it. It must stay virtual and must always be called qualified.
struct CModelSlot1
{
    void           *vtable;
    char            pad04[0x30 - 4];
    CVec4           m_forward;               // +0x30
    CVec4           m_pos;               // +0x40 the car's position
    char            pad50[0x10D8 - 0x50];
    int             m_finishState;             // +0x10D8
    char            pad10DC[0x1798 - 0x10DC];
    int            *m_carSlot;             // +0x1798
    char            pad179C[0x18C4 - 0x179C];
    CKeyHandle     *m_key;              // +0x18C4
    unsigned short  m_node;             // +0x18C8
    unsigned char   m_keyFlag;          // +0x18CA
    char            pad18CB;
    float           m_keyOut;           // +0x18CC
    int             m_slice;             // +0x18D0
    char            pad18D4[0x18E0 - 0x18D4];
    CVec4           m_roadDir;             // +0x18E0
    char            pad18F0[0x18F8 - 0x18F0];
    bool            m_visible;             // +0x18F8
    char            pad18F9;
    bool            m_crashing;             // +0x18FA
    bool            m_stoppedCrashing;             // +0x18FB
    bool            m_inOncoming;             // +0x18FC
    char            pad18FD[2];
    bool            m_lightFlags;             // +0x18FF
    char            pad1900[4];
    int             m_framesOffRoad;             // +0x1904
    char            pad1908[0x1920 - 0x1908];
    int             m_kind;             // +0x1920
    char            pad1924[0x19A8 - 0x1924];
    bool            m_active;             // +0x19A8
    char            pad19A9[2];
    bool            m_atReplayPlace;             // +0x19AB
    char            pad19AC[0x19BC - 0x19AC];
    signed char     m_slot;             // +0x19BC
    bool            m_controlsOn;             // +0x19BD
    char            pad19BE[0x27D0 - 0x19BE];
    int             m_playerIndex;             // +0x27D0
};
extern void UpdateCrashCombo(char *fx);                          // 0x17AF50 (crashrecorder.cpp)
extern void __stdcall ResetCarInAILanes(CB3PlayerCar *self, bool pointToPoint);   // 0x18C940

// Must be a helper, not written in Update: it would change functions Update calls (0x172BC0, 0x172D20).
static __forceinline void ZeroModelDir(CModelSlot1View *v)
{
    v->m_lastDriveDir = CVec4(_mm_setzero_ps());
}

// FUNCTION: 0x0018c510
// The per-frame update of a player's racer. While the AI drives the car (+0x27D8) it runs the AI car's update, and a car
// that is stuck (slower than 5 mph for 0.25 s) while the player is being shown a takedown is put back on the road. Otherwise
// it runs the base update, and when the race is over for the player (+0x134C = 3) it hands the car to the AI.
void CB3PlayerCar::Update()
{
    CModelStateView *s = (CModelStateView *)this;
    CModelFx *fx = &s->m_fx;
    if (fx->m_active) {
        fx->m_hasNewRecord = 0;
        UpdateCrashCombo((char *)fx);
        fx->m_itemsLeft = 0;
    }
    if (s->m_aiControlled) {
        ((CB3AICar *)this)->CB3AICar::Update();
        if (!m_crashing && ((CModelSlot1View *)this)->m_speedSpread < 0.5f
            && 5.0f > s->m_car->m_speed * 2.2369363f
            && g_session && ((CSessionView *)g_session)->m_mode
            && ((CSessionView *)g_session)->m_mode->PlayerWaiting(m_playerIndex)) {
            if (s->m_stuckTime == -1.0f) {
                s->m_stuckTime = 0.25f;
                return;
            }
            s->m_stuckTime -= g_frameTime;
            if (s->m_stuckTime <= 0.0f) {
                s->m_stuckTime = -1.0f;
                CPlayerCar *car = g_carMgr.GetPlayerCar(m_playerIndex);
                StopImmediately(car);
                // The byte at 0x73A19A is g_raceState.roadDirection, as in StopCrashing; not pointToPoint.
                // ONLY-MATCHING: the choice between two equal values.
                ResetCarInAILanes(this, s ? *((bool *)&g_raceState + 0x16) : *((bool *)&g_raceState + 0x16));
                ((CVehicle *)car)->ResetOnTrack(1, 0);
            }
        } else {
            s->m_stuckTime = -1.0f;
        }
    } else {
        CB3RaceCar::Update();
        ((CB3AICar *)this)->UpdateAICheckpoint();
        if (s->m_raceState == 3) {
            if (s->m_aiControlled != true) {
                s->m_aiControlled = true;
                ZeroModelDir((CModelSlot1View *)this);
                ((CModelSlot1View *)this)->m_planner.Reset();
            }
            g_hudManager.players[m_playerIndex].SetState(4);
        }
    }
}

// FUNCTION: 0x0018c6c0
void CB3PlayerCar::Release()
{
    m_lastCheckpoint = 0xFF;
    ((CB3AICar *)this)->ReleaseBase();
    m_loadState = 0x18;
    m_watching = false;
}

// What PrepareSound uses of the racer: the claimed engine voice, the car's id and the racer's slot.
struct CVoiceHolderView
{
    char          pad00[0x1924];
    CVehicleSound *m_voice;             // +0x1924
    char          pad1928[0x1970 - 0x1928];
    CgsID         m_id;                 // +0x1970
    char          pad1978[0x19BC - 0x1978];
    signed char   m_slot;               // +0x19BC
};
// The in-use flag at +0xC5 of a player engine voice (stride 0x1A0).
struct CPlayerVoiceView
{
    char pad00[0xC5];
    bool m_inUse;
    char pad_c6[0x1A0 - 0xC6];
};

// FUNCTION: 0x0018c6f0
// Claims a free engine voice for the car (one of the 2 player voices, else one of the 5 AI voices; none in the front
// end) and starts it with the car's id.
bool CB3PlayerCar::PrepareSound()
{
    CVoiceHolderView *self = (CVoiceHolderView *)this;
    if (self->m_voice == 0) {
        CVehicleSound *found;
        if (g_session != (CSnapSession *)&g_tracker && g_session != (CSnapSession *)&g_frontEnd) {
            CVehicleAudioSet *set = &g_vehicleAudioMgr.m_set;
            for (unsigned i = 0; i < 2; i++) {
                if (!((CPlayerVoiceView *)&set->m_player[i])->m_inUse) {
                    ((CPlayerVoiceView *)&set->m_player[i])->m_inUse = true;
                    found = &set->m_player[i];
                    goto have;
                }
            }
            for (unsigned i = 0; i < 5; i++) {
                if (!((CAIVoiceView *)&set->m_ai[i])->m_inUse) {
                    ((CAIVoiceView *)&set->m_ai[i])->m_inUse = true;
                    found = &set->m_ai[i];
                    goto have;
                }
            }
        }
        found = 0;
    have:
        self->m_voice = found;
    }
    CVehicleSound *v = self->m_voice;
    if (v) {
        CgsID id = *(CgsID *)&self->m_id;
        return v->Init(id, self->m_slot);
    }
    return true;
}

// FUNCTION: 0x0018c7d0
void CB3PlayerCar::StartCrashing(int a)
{
    m_atReplayPlace = false;
    m_rollSin = 0.0f;
    m_rollCos = 1.0f;
    m_pitchSin = 0.0f;
    m_pitchCos = 1.0f;
    m_crashing = true;
    g_hudManager.players[m_playerIndex].SetState(2);
}

#undef P

// What 0x18C820 reads of the racer beyond the declared members.
struct CSlot4View
{
    char    pad0000[0x10D8];
    int     m_finishState;                     // +0x10D8
    char    pad10DC[0x27D8 - 0x10DC];
    bool    m_aiControlled;                     // +0x27D8
};

// FUNCTION: 0x0018c820
// The crash is over: puts the car back on the road (0x18C940), resets the AI driver if it has the car, and tells the
// player's camera and HUD.
void CB3PlayerCar::StopCrashing()
{
    CLocalSlotView *MATCH_VOLATILE slot;   // MATCH_VOLATILE: not used afterwards, but must stay
    if (m_playerIndex < g_localCountA)
        slot = (CLocalSlotView *)&g_localSlotA + m_playerIndex;
    else
        slot = 0;
    // The byte at 0x73A19A is g_raceState.roadDirection, not pointToPoint.
    ResetCarInAILanes(this, *((bool *)&g_raceState + 0x16));
    if (((CSlot4View *)this)->m_aiControlled) {
        CB3AICar *ai = (CB3AICar *)this;
        CB3AICar::PutBackOnRoad(ai, *((bool *)&g_raceState + 0x16));
        m_crashing = false;
        ai->m_stoppedCrashing = true;
        ai->m_driveDir.v = _mm_setzero_ps();
        ai->m_lastDriveDir.v = _mm_setzero_ps();
        ai->m_planner.Reset();
    } else {
        m_crashing = false;
        ((CB3AICar *)this)->m_stoppedCrashing = true;
    }
    CB3PlayerCameraManager *flow = &g_playerFlows[m_playerIndex];
    if (CurrentStateId(&g_playerFlows[m_playerIndex]) != 0xBA38E7C8878337FFui64) {
        if (!g_noFrontEndReturn && ((CSlot4View *)this)->m_finishState != 1 && ((CSlot4View *)this)->m_finishState != 5)
            flow->Notify(0x11, 0);
        else
            flow->Notify(0x14, 0);
    }
    g_hudManager.players[m_playerIndex].SetState(1);
}
typedef char CheckSize_CModelSlot1[offsetof(CModelSlot1, m_playerIndex) == 0x27D0 && offsetof(CModelSlot1, m_kind) == 0x1920 && offsetof(CModelSlot1, m_slot) == 0x19BC ? 1 : -1];
// Where a racer stands on the road graph (0x18C940): its segment and node.
struct CRoadPos
{
    char            pad0000[0x18C4];
    CRoadSeg       *m_seg;              // +0x18C4
    unsigned short  m_node;             // +0x18C8
};
extern void __stdcall RepositionCarInLane(CB3PlayerCar *self);     // 0x18E3E0
// 0x18C940 must call it through this wrapper, or CB3PlayerCar::Update changes.
static __forceinline void PlaceAtFreeNode(CB3PlayerCar *self) { RepositionCarInLane(self); }

// FUNCTION: 0x0018c940
// Puts the car back on the road after a crash. The road has several lanes side by side, each a segment whose nodes link to
// the next lane on either side: goes over to the last lane on one side, then looks for the first lane back from there where
// a car may stand and no other racer is (FindFreeRoadNode); if there is none, the same one node further on, and so on.
// `pointToPoint` is really g_raceState.roadDirection and picks the side.
// The same code as CB3AICar::PutBackOnRoad (0x1709F0, ai/b3aicar.cpp); keep the two alike.
void __stdcall ResetCarInAILanes(CB3PlayerCar *self, bool pointToPoint)
{
#define P ((CRoadPos *)self)
    CRoadSeg *seg = P->m_seg;
    if (!seg)
        return;
    int side = pointToPoint != 0;
    CRoadNode *nodes = seg->m_track->m_nodes;
    unsigned short *pnode = &P->m_node;
    int node = *pnode;
    unsigned char next = nodes[node].m_seg[side];
    unsigned short nextNode = nodes[node].m_next[side];
    MATCH_VOLATILE bool found = false;   // MATCH_VOLATILE: always false
    while (next != 0xFF) {
        seg = &g_roadSegs[next];
        node = nextNode;
        nodes = seg->m_track->m_nodes;
        next = nodes[node].m_seg[side];
        nextNode = nodes[node].m_next[side];
    }
    CRoadSeg **pseg = &P->m_seg;
    bool done = seg->FindFreeRoadNode(node, (CRacer *)self, pointToPoint, pseg, pnode) ? true : found;
    int start = node;
    while (!done) {
        CRoadTrack *t = seg->m_track;
        node++;
        if (node >= t->m_count) {
            if (t->m_loops)
                node -= t->m_count;
            else
                node = start;
        }
        if (seg->FindFreeRoadNode(node, (CRacer *)self, pointToPoint, pseg, pnode) || node == start)
            break;
    }
    if ((*pseg)->m_track->m_nodes[*pnode].m_flags & 0xC0)
        PlaceAtFreeNode(self);
    else
        PlaceAtFreeNode(self);
}

// FUNCTION: 0x0018ca70
CVec4 CB3PlayerCar::GetPosition()
{
    if (m_watching)
        return *(CVec4 *)((SFlowPose *)g_playerFlows[m_playerIndex].m_context)->m_position;
    return m_pos;
}

// FUNCTION: 0x0018cac0
int CB3PlayerCar::GetSlice()
{
    if (m_watching && !g_crashSceneActive)
        return m_retiredSlice;
    return m_slice;
}

// FUNCTION: 0x0018caf0
// The track section that a local player sees: its car's, or while it watches others (m_watching) the one where its race ended
// or, in a crash scene, where its camera is.
int RacerSection(CRacer *racer)
{
    CRacerView *r = (CRacerView *)racer;
    if (r->m_watching) {
        if (g_crashSceneActive)
            return WorldSectionAt(&g_worldStreams[r->m_playerIndex], (const CVec4 *)(g_playerFlows[r->m_playerIndex].m_context + 0x30));
        return r->m_retiredSection;
    }
    CLocalSlotView *slot = (r->m_playerIndex < g_localCountA) ? (CLocalSlotView *)&g_localSlotA + r->m_playerIndex : 0;
    return slot->m_streamSection;
}

// FUNCTION: 0x0018cb60
// Hands a local player's car to the AI, or back to the player.
void SetAIControlled(CB3AICar *self, bool on)
{
    CModelView *v = (CModelView *)self;
    if (on == v->m_aiControlled)
        return;
    v->m_aiControlled = on;
    if (on) {
        self->m_lastDriveDir = CVec4(_mm_setzero_ps());
        self->m_planner.Reset();
        return;
    }
    CModelCar *car = ((CModelCarView *)self)->m_car;
    car->m_crashResistance = 1.0f;
    car = ((CModelCarView *)self)->m_car;
    if (car->m_powerslide == 4)
        car->m_powerslide = 0;
}

// ---- the table of the track's props (0x18CBC0) ----
// The game's own copy of the track's props (lamp posts, signs ...), which it changes as they are knocked over: the table
// SCrashPropTable (debug/entitymgr.h), called SStreamCopy here. Its arrays are carved out of one block of memory by the
// allocator SStreamArena, a CFeStreamBuffer.
extern CFeStreamBuffer *g_memHookOwner;    // 0x004A1ED8
struct SStreamArena
{
    char     used;                      // +0x00 set by the first request (CFeStreamBuffer's flag byte)
    char     pad01[3];
    void    *buf;                       // +0x04
    unsigned base;                      // +0x08
    unsigned end;                       // +0x0C
    unsigned cur;                       // +0x10 the cursor moves even when the request fails
    unsigned align;                     // +0x14 alignment of the last request
    unsigned result;                    // +0x18 the last result (0 = no room)

    void Init(unsigned b, unsigned size)
    {
        base = b;
        end = b + size;
        cur = b;
        used = 1;
    }
    void *Alloc(unsigned size, unsigned al)
    {
        align = al;
        unsigned p = (cur + align - 1) & ~(align - 1);     // must use the member, not `al`
        cur = p + size;
        if (cur > end) {
            result = 0;
            return 0;
        }
        result = p;
        return (void *)p;
    }
    // Alloc for byte arrays; the size must be a byte. ONLY-MATCHING: the choice between two equal sums.
    void *AllocBytes(unsigned char size)
    {
        align = 1;
        unsigned n = size;
        unsigned p = (cur + align - 1) & ~(align - 1);
        cur = align ? p + n : p + n;
        if (cur > end) {
            result = 0;
            return 0;
        }
        result = p;
        return (void *)p;
    }
    void Release() { ((CFeStreamBuffer *)this)->Release(); }
    // What an expanded Release() still does once buf is known to be 0: gives the memory hooks back.
    void ReleaseHooks()
    {
        if ((CFeStreamBuffer *)this == g_memHookOwner) {
            *GetOnlineMemHooks() = g_defaultMemHooks;
            g_memHookOwner = 0;
        }
    }
};
struct SStreamRun { unsigned short value; unsigned char index; unsigned char zero; };     // SCrashProp: matrix, type, state
struct SStreamCopy
{
    unsigned     base;                  // +0x00 the locked block's address (TryAcquire's value)
    CMatrix     *matrices;              // +0x04
    unsigned char *bytes;               // +0x08
    int          m_0c;                  // +0x0C
    unsigned short m_numMatrices;                // +0x10
    unsigned char  m_numKinds;                // +0x12
    char         pad13;
    unsigned char **counts;             // +0x14 [section][type] number of props
    SStreamRun ***lists;                // +0x18 [section][type] -> props
    int          m_1c[0x20];            // +0x1C the props that are loose, none yet
};
// The same tables in the track's file.
struct SStreamIndexView
{
    char            pad00[0x36];
    unsigned char   m_numKinds;               // +0x36
    char            pad37[0x40 - 0x37];
    unsigned short  m_numMatrices;               // +0x40
    char            pad42[2];
    unsigned char  *m_bytes;               // +0x44
    CMatrix        *m_matrices;               // +0x48
    unsigned char **m_counts;               // +0x4C
    SStreamRun ***m_lists;               // +0x50
    short           m_numSections;               // +0x54
};
// FUNCTION: 0x0018cbc0
// Fills the table of props from the track's (g_streamIndex), all standing. False only if there is no memory block yet; if
// the block is too small it gives up and still returns true. In the original `a` is a CFeStreamBuffer (app/feloadtask.h)
// whose destructor releases it again; here those second calls are written out by hand.
bool CopyWorldStreamIndex(SStreamCopy *self)
{
    SStreamArena a;
    a.buf = 0;
    a.used = 0;
    a.align = 4;
    if (self->base == 0) {
        unsigned held;
        if (g_memoryManager.mode == 2)
            held = g_memoryManager.m_crashSharedCarData.TryAcquire(g_memoryManager.mode);
        else
            held = g_memoryManager.m_raceSharedCarData.TryAcquire(g_memoryManager.mode);
        self->base = held;
        if (self->base == 0) {
            a.Release();
            return false;
        }
    }
    unsigned lockSize = g_memoryManager.mode == 2 ? g_memoryManager.m_crashSharedCarData.size : g_memoryManager.m_raceSharedCarData.size;
    a.Init(self->base, lockSize);
    SStreamIndexView *idx = (SStreamIndexView *)g_streamIndex;
    unsigned short count = idx->m_numMatrices;
    unsigned char nbytes = idx->m_numKinds;
    self->matrices = (CMatrix *)a.Alloc(count * 0x40, 0x10);
    if (!self->matrices) { a.Release(); a.Release(); return true; }
    for (int i = 0; i < count; i++) {
        const CMatrix *s = &idx->m_matrices[i];
        CMatrix *d = &self->matrices[i];
        d->row[0] = s->row[0];
        d->row[1] = s->row[1];
        d->row[2] = s->row[2];
        d->row[3] = s->row[3];
    }
    self->bytes = (unsigned char *)a.AllocBytes(nbytes);
    if (!self->bytes) { a.Release(); a.Release(); return true; }
    for (int i = 0; i < nbytes; i++)
        self->bytes[i] = idx->m_bytes[i];
    self->counts = (unsigned char **)a.Alloc(idx->m_numSections * 4, 4);
    if (!self->counts) { a.Release(); a.Release(); return true; }
    for (int j = 0; j < idx->m_numSections; j++) {
        self->counts[j] = (unsigned char *)a.AllocBytes(nbytes);
        if (!self->counts[j]) {
            a.ReleaseHooks();
            return true;
        }
    }
    for (int j = 0; j < idx->m_numSections; j++)
        for (int i = 0; i < nbytes; i++)
            self->counts[j][i] = idx->m_counts[j][i];
    self->lists = (SStreamRun ***)a.Alloc(idx->m_numSections * 4, 4);
    if (!self->lists)
        goto out;
    for (int j = 0; j < idx->m_numSections; j++) {
        self->lists[j] = (SStreamRun **)a.Alloc(nbytes * 4, 0x10);
        if (!self->lists[j]) {
            a.ReleaseHooks();
            return true;
        }
        for (int i = 0; i < nbytes; i++) {
            self->lists[j][i] = (SStreamRun *)a.Alloc(self->counts[j][i] * 4, 2);
            if (!self->lists[j][i])
                goto out;
        }
    }
    for (int j = 0; j < idx->m_numSections; j++)
        for (int i = 0; i < nbytes; i++)
            for (int k = 0; k < self->counts[j][i]; k++) {
                self->lists[j][i][k].value = idx->m_lists[j][i][k].value;
                self->lists[j][i][k].index = (unsigned char)i;
                self->lists[j][i][k].zero = 0;
            }
    self->m_numMatrices = count;
    self->m_numKinds = nbytes;
    self->m_0c = 0;
    memset(self->m_1c, 0, sizeof(self->m_1c));
out:
    a.ReleaseHooks();
    return true;
}

// FUNCTION: 0x0018d020
// The racer's state before its first car is loaded: no car, no engine voice, no hits, no gates.
// The loop over the two entries at +0x133C must stay a loop.
void ResetModelState(CB3AICar *self)
{
    CModelFlat *m = (CModelFlat *)self;
    m->m_carIdLo = 0;
    m->m_carIdHi = 0;
    m->m_carCategory = 8;
    m->m_model = 0;
    m->m_fxWreckOnWall = 0;
    m->m_fxDamage = 0;
    m->m_fxModel = 0;
    m->m_hitTime0 = 0.0f;
    m->m_hitTime1 = 0.0f;
    m->m_hitTime2 = 0.0f;
    m->m_hitTime3 = 0.0f;
    m->m_fxRngStep = 0x02B9D6F8;
    m->m_partEffects = 0xFD462907;
    m->m_voice = 0;
    m->m_brakeLights = 0;
    m->m_rearLights = 0;
    m->m_numIndicators = 0;
    m->m_indicators = 0;
    for (int i = 0; i < 2; i++)
        m->m_133c[i].m_00 = 0;
    m->m_loaded = true;
    m->m_loadId = 0;
    m->m_lightSet = 0;
    m->m_197c = 0;
    m->m_loadStep = 1;
}
// The rules of the game mode (g_session+0x1B8): only slot 60 (+0xF0) is called here, which gives a racer's place on the grid.
class CSessionSlotMap
{
public:
    virtual void Construct(); virtual void Prepare(); virtual void Update(); virtual void UpdateCameras(); virtual void Release(); virtual void Destruct(); virtual void StartLoadingTrack(); virtual void OnQuit(); virtual void HasStageFinished(); virtual void StartReplay(); virtual void GetHUDType(); virtual void GetRacePositionType(); virtual void GetResultsPageType(); virtual void GetTitleType(); virtual void GetAIMode(); virtual void GetCheckpointMarkerFlags(); virtual void GetScoreModeFlags(); virtual void GetResultsPageString(); virtual void OnCrashStart(); virtual void OnPreCrashReset(); virtual void OnPostCrashReset(); virtual void OnNonFatalCollision(); virtual void OnPropHit(); virtual void OnTakedown(); virtual void OnBoostStart(); virtual void OnRaceCarCollision(); virtual void OnRaceCarStartNewLap(); virtual void OnWorldPrepared(); virtual void UpdateLoading(); virtual void OnPlayerCarDeath(); virtual void OnNetworkCarDeath(); virtual void OnRaceCarFinished(); virtual void OnGameOwnerChanged(); virtual void ClearUpCrash(); virtual void PlayerCarShouldResetAtFrontOfPack(); virtual void CarsBecomeFragileAfterBeingSlammed(); virtual void GetOfflineGameModeType(); virtual void GetOnlineGameModeType(); virtual void IsTurnBased(); virtual void IsCooperative(); virtual void IsCrashBattle(); virtual void IsCrashIntroPlaying(); virtual void UseCrashBattleScoring(); virtual void GetBoostEarnScale(); virtual void IsRoadRage(); virtual void IsCrashType(); virtual void CanRestart(); virtual void DisplayDollarValuesAboveTraffic(); virtual void DoAfterTouchNotSlowMo(); virtual void SetGameModeStatusMessageDelivered(); virtual void SetGameModeStatusMessageArrived(); virtual void LeaveLobby(); virtual void AllowRestartButton(); virtual void CanEndEarly(); virtual void SetFirstResultsPageContinuePressed(); virtual void SetSecondResultsPageContinuePressed(); virtual void IsUsingTakedownCamera(); virtual void GetGameModeScore(); virtual void GetTotalScore(); virtual void IncrementTotalScore();
    virtual int MapSlot(int slot);          // slot 60 (+0xF0)
};
// g_session itself, for its slot 6 (+0x18).
class CSessionHandle
{
public:
    virtual void Reset(); virtual void Start(); virtual void Update(); virtual void Render(); virtual void Stop(); virtual void IsFinished();
    virtual int  GetLapCount();
};
// The loaded .bgv file at +0x50 (SCarPartModel, physics/cardamage.h). The value CLock::TryAcquire returns.
struct CBgvData
{
    char          pad00[0x0C];
    signed char   m_numParts;                     // +0x0C
    signed char   m_numWheels;                     // +0x0D
    char          pad0e[0x18 - 0x0E];
    float         m_wheelScale;                     // +0x18 factor on the wheels' radius
    float         m_wheelRadius[1];                  // +0x1C one per wheel
    char          pad20[0x60 - 0x20];
    CBgvData     *m_colourTexture;                     // +0x60
    char          pad64[0x69 - 0x64];
    signed char   m_numColours;                     // +0x69
    char          pad6a[0xB80 - 0x6A];
    CMatrix       m_wheelRest[6];                 // +0xB80
    CMatrix       m_partBase[6];                 // +0xD00
};
// The racer as Prepare (0x18D0E0) sets it. The offsets are the game's. From +0x10 a SCarDefinition, from +0x90 a SCarDamage
// (physics/cardamage.h). The "lights" are its gates: m_brakeLights = CRaceProgress::startGate, m_rearLights = lapGate,
// m_numIndicators and m_indicators = numGates and gates; m_lightSet says which of the two start and lap gates are its own.
struct CBgvModelView
{
    void             *vptr;                 // +0x00
    char              pad04[0x0C];
    CMatrix           m_matrix;                 // +0x10 the model matrix
    CBgvData         *m_model;                 // +0x50
    float             m_rollSin, m_rollCos, m_pitchSin, m_pitchCos, m_speed;
    bool              m_lights;                 // +0x68
    signed char       m_paint;                 // +0x69
    unsigned char     m_streamSection;                 // +0x6A
    bool              m_inView;                 // +0x6B
    char              pad6c[0x90 - 0x6C];
    CMatrix           m_wheelMatrices[6];              // +0x90
    CMatrix           m_partMatrices[6];             // +0x210
    char              m_partEffects[0x520 - 0x390]; // +0x390 the part-effects object (0x1318F0)
    float             m_groundNormalX, m_groundNormalY, m_groundNormalZ;  // +0x520
    int               m_groundDist;                // +0x52C
    char              pad530[0x560 - 0x530];
    float             m_wheelRadius[6];             // +0x560
    float             m_wheelSpinRate[6];             // +0x578
    char              pad590[0xFF0 - 0x590];
    float             m_hingeAngle0, m_hingeAngle1, m_hingeAngle2, m_hingeAngle3, m_hingeAngle4, m_hingeAngle5;     // +0xFF0
    char              pad1008[0x1360 - 0x1008];
    void             *m_brakeLights, *m_rearLights;      // +0x1360
    char              pad1368[0x1394 - 0x1368];
    int               m_numLaps;               // +0x1394
    char              pad1398[0x13B0 - 0x1398];
    int               m_numIndicators;               // +0x13B0
    void             *m_indicators;               // +0x13B4
    char              pad13b8[0x1798 - 0x13B8];
    CMatrix         **m_carSlot;               // +0x1798 where the car starts
    int               m_driveStage;               // +0x179C
    char              pad17a0[0x18A0 - 0x17A0];
    int               m_lightSet;               // +0x18A0
    float             m_gap0, m_gap1, m_gap2, m_gap3, m_gap4, m_gap5, m_18bc, m_18c0;   // +0x18A4
    CKeyHandle       *m_seg;               // +0x18C4
    unsigned short    m_node;               // +0x18C8
    unsigned char     m_lane;               // +0x18CA
    char              pad18cb;
    float             m_nodeProgress;               // +0x18CC
    int               m_slice;               // +0x18D0
    char              pad18d4[0x18F0 - 0x18D4];
    int               m_retiredSlice, m_retiredSection;       // +0x18F0
    bool              m_visible, m_18f9, m_crashing, m_stoppedCrashing, m_inOncoming, m_hornFlash, m_keepBlur, m_lightFlags, m_sidedIndicators, m_strongFlame;   // +0x18F8
    char              pad1902[2];
    int               m_framesOffRoad, m_speedSample;       // +0x1904
    float             m_speedSpread, m_speedSample0, m_speedSample1, m_speedSample2, m_speedSample3;   // +0x190C
    char              pad1920[0x1930 - 0x1920];
    CVec4             m_replayMatrix[4];            // +0x1930
    int               m_carIdLo, m_carIdHi, m_loadStep;   // +0x1970
    char              pad197c[0x19A4 - 0x197C];
    int               m_loadId;               // +0x19A4 the load request id
    bool              m_active;               // +0x19A8
    bool              m_19a9;               // +0x19A9
    bool              m_loaded;               // +0x19AA set when the load completes
    bool              m_atReplayPlace;               // +0x19AB
    float             m_19ac;               // +0x19AC
    float             m_19b0, m_19b4, m_19b8;   // +0x19B0
    signed char       m_slot;               // +0x19BC
    bool              m_controlsOn, m_canStopCrashing;       // +0x19BD
};
typedef char CheckSize_CBgvModelView[offsetof(CBgvModelView, m_slot) == 0x19BC ? 1 : -1];
typedef char CheckSize_CBgvModelView2[offsetof(CBgvModelView, m_loadStep) == 0x1978 ? 1 : -1];

bool FixupLoadedModel(void *buffer);    // 0x000310F0
// CB3RaceCar::Prepare (0x18D0E0) must make its calls to FixupLoadedModel, Prepare and GetVehiclePath through the
// helpers below, with these parameters: called directly, functions further down change.
static __forceinline void FixupModelData(CBgvModelView *v) { FixupLoadedModel(v->m_model); }
// The body is compiled with inline_depth(0), so each statement that uses a helper is wrapped in inline_depth(1).
static __forceinline void PartFxSetup(SCarPartFx *fx, SCarDefinition *def, SCarDamage *damage)
{
    fx->Prepare(def, damage);
}
// Must be a helper, not a dead CVec4 in the body.
static __forceinline void ModelAlign16()
{
    CVec4 frame16_;                     // ONLY-MATCHING: unused, aligns the stack frame to 16
    (void)frame16_;
}
// The file name of a car (0x157210). Must take the id by address and look the index up itself.
static __forceinline void ModelVehiclePath(const CgsID *id, char *path)
{
    g_vehicleList.GetVehiclePath(path, g_vehicleList.ids[g_vehicleList.IndexOf(*id)]);
}
#pragma inline_depth(0)                 // the game calls GetAltValue (0x18C260) out of line
// FUNCTION: 0x0018d0e0
// Loads the car's model, one step per call. Returns false until it is done (then PrepareSound's result):
// - 1, 24: finds the racer's place on the grid, its gates and the number of laps;
// - 2: gets the memory and starts loading the .bgv file;
// - 3: waits for it and turns its offsets into pointers;
// - 23: sets the car to undamaged and every field of the racer to its start value, finds its place on the road, and makes
//   the racer's score ready.
// The base class's own slot 0; the overrides 0x18C2C0 and 0x1706A0 call it. The matrix rows are copied one by one
// because CMatrix::operator= would become a call here.
bool CB3RaceCar::Prepare()
{
    CBgvModelView *v = (CBgvModelView *)this;
#pragma inline_depth(1)                 // for this statement only
    ModelAlign16();
#pragma inline_depth(0)
    switch (v->m_loadStep) {
    case 1:
    case 24: {
        v->m_19a9 = false;
        int idx;
        if (g_session && g_session->m_mode)
            idx = ((CSessionSlotMap *)g_session->m_mode)->MapSlot(v->m_slot);
        else
            idx = v->m_slot;
        v->m_carSlot = (CMatrix **)&g_vehicleModelSet.m_startPlaces[idx];
        if (g_vehicleModelSet.m_loaded && g_vehicleModelSet.m_altData->m_numBrakeLights > 0 && v->m_lightSet >= 0) {
            int off = v->m_lightSet << 4;
            v->m_brakeLights = (char *)&g_vehicleModelSet.m_brakeLights + off;
            v->m_rearLights = (char *)&g_vehicleModelSet.m_rearLights + off;
            v->m_numIndicators = g_vehicleModelSet.GetAltValue();
            v->m_indicators = &g_vehicleModelSet.m_indicators;
        }
        v->m_numLaps = ((CSessionHandle *)g_session)->GetLapCount();
        v->m_loadStep = 2;
    }
    // fall through
    case 2: {
        int owner = g_memoryManager.mode;
        CLock *lock;
        if (owner == 0)
            lock = &g_memoryManager.m_menuCarModels[v->m_slot];
        else if (owner == 2)
            lock = &g_memoryManager.m_crashCarModels[v->m_slot];
        else
            lock = &g_memoryManager.m_raceCarModels[v->m_slot];
        v->m_model = (CBgvData *)lock->TryAcquire(owner);
        if (!v->m_model)
            return false;
        char path[0x28];
#pragma inline_depth(1)                 // for this statement only
        ModelVehiclePath((CgsID *)&v->m_carIdLo, path);
#pragma inline_depth(0)
        strcat(path, ".bgv");
        int size;
        if (g_memoryManager.mode == 0)
            size = g_memoryManager.m_menuCarModels[0].size;
        else if (g_memoryManager.mode == 2)
            size = g_memoryManager.m_crashCarModels[0].size;
        else
            size = g_memoryManager.m_raceCarModels[0].size;
        v->m_loadId = g_loadQueue.Load(path, &v->m_loaded, v->m_model, size);
        v->m_loadStep = 3;
    }
    // fall through
    case 3:
        if (!v->m_loaded)
            return false;
        if (v->m_loadId)
#pragma inline_depth(1)                 // for this statement only
            FixupModelData(v);
#pragma inline_depth(0)
        v->m_loadId = 0;
        v->m_loadStep = 23;
    // fall through
    case 23: {
        v->m_matrix.row[0].v = g_vecX.v;
        CMatrix *def = &v->m_matrix;
        def->row[1].v = g_vecY.v;
        def->row[2].v = g_vecZ.v;
        def->row[3].v = g_vecOrigin.v;
        for (int i = 0; i < v->m_model->m_numWheels; i++) {
            CMatrix *d = &v->m_wheelMatrices[i];
            const CMatrix *s = &v->m_model->m_wheelRest[i];
            d->row[0].v = s->row[0].v;
            d->row[1].v = s->row[1].v;
            d->row[2].v = s->row[2].v;
            d->row[3].v = s->row[3].v;
        }
        for (int i = 0; i < v->m_model->m_numParts; i++) {
            CMatrix *d = &v->m_partMatrices[i];
            const CMatrix *s = &v->m_model->m_partBase[i];
            d->row[0].v = s->row[0].v;
            d->row[1].v = s->row[1].v;
            d->row[2].v = s->row[2].v;
            d->row[3].v = s->row[3].v;
        }
        float *ff = &v->m_hingeAngle0;
        for (int i = 0; i < 6; i++)
            ff[i] = 0.0f;
        if (v->m_paint >= v->m_model->m_colourTexture->m_numColours)
            v->m_paint = v->m_paint % v->m_model->m_colourTexture->m_numColours;
        // Sets up the damage solver (v+0x390) from the car's definition (v+0x10; its +0x40 is m_model) and damage (v+0x90).
#pragma inline_depth(1)                 // for this statement only
        PartFxSetup((SCarPartFx *)v->m_partEffects, (SCarDefinition *)def, (SCarDamage *)v->m_wheelMatrices);
#pragma inline_depth(0)
        for (int i = 0; i < v->m_model->m_numWheels; i++) {
            v->m_wheelRadius[i] = v->m_model->m_wheelRadius[i] * v->m_model->m_wheelScale;
            v->m_wheelSpinRate[i] = 0.0f;
        }
        v->m_crashing = false;
        float *gaps = &v->m_gap0;
        for (int i = 0; i < 6; i++)
            gaps[i] = 0.0f;
        int idLo = v->m_carIdLo;
        int idHi = v->m_carIdHi;
        v->m_speed = 0.0f;
        v->m_lights = false;
        v->m_streamSection = 0xFF;
        v->m_inView = false;
        v->m_sidedIndicators = false;
        if (idLo == (int)0x81EB4000 && idHi == (int)0x961647D1)
            v->m_sidedIndicators = true;
        if (idLo == (int)0x82AE9000 && idHi == (int)0x961647D1)
            v->m_sidedIndicators = true;
        v->m_strongFlame = false;
        if (idLo == (int)0x95EE2E00 && idHi == 0x5B55839B)
            v->m_strongFlame = true;
        if (idLo == (int)0x81EE2E00 && idHi == (int)0x961647D1)
            v->m_strongFlame = true;
        if (idLo == (int)0xE2EE2E00 && idHi == 0x5C3791C1)
            v->m_strongFlame = true;
        if (idLo == 0x21EE2E00 && idHi == (int)0xB8A15FE9)
            v->m_strongFlame = true;
        if (idLo == 0x4FEE2E00 && idHi == (int)0xB959BADE)
            v->m_strongFlame = true;
        v->m_18bc = 0.0f;
        v->m_hornFlash = false;
        v->m_18c0 = 0.0f;
        v->m_driveStage = 0;
        v->m_inOncoming = false;
        v->m_active = true;
        v->m_seg = 0;
        v->m_node = 0xFF;
        v->m_lane = 0xFF;
        v->m_nodeProgress = 0.0f;
        v->m_slice = -1;
        v->m_atReplayPlace = false;
        CVec4 *m = v->m_replayMatrix;
        m[0].v = g_vecX.v;
        m[1].v = g_vecY.v;
        m[2].v = g_vecZ.v;
        m[3].v = g_vecOrigin.v;
        v->m_rollCos = 1.0f;
        v->m_pitchCos = 1.0f;
        float *sc = &v->m_rollSin;
        sc[0] = 0.0f;
        sc[2] = 0.0f;
        float *fx = &v->m_groundNormalX;
        fx[1] = 1.0f;
        fx[0] = 0.0f;
        fx[2] = 0.0f;
        ((int *)fx)[3] = *(int *)&v->m_model->m_wheelScale;
        v->m_19ac = -1.0f;
        v->m_19b4 = 0.0f;
        v->m_19b0 = 0.0f;
        v->m_18f9 = true;
        v->m_visible = true;
        v->m_19b8 = 1.2f;
        v->m_lightFlags = false;
        CMatrix *start = *v->m_carSlot;
        if (start && g_pickupState[5] > 0) {
            KeyAcquire(&v->m_seg, &v->m_lane, &v->m_nodeProgress, false, &v->m_node, (CKeyCtx *)&start->row[3]);
            v->m_slice = ((CRoadSeg *)v->m_seg)->m_track->m_nodes[v->m_node].m_slice;
        }
        v->m_framesOffRoad = 0;
        v->m_speedSample = 0;
        v->m_speedSpread = 0.0f; v->m_speedSample0 = 0.0f; v->m_speedSample1 = 0.0f; v->m_speedSample2 = 0.0f; v->m_speedSample3 = 0.0f;
        if (g_raceState.trackIdHi | g_raceState.trackIdLo) {    // a track is loaded; trackIdHi must stay first
            ((CB3Score *)&((CRacer *)v)->progress)->Prepare(v->m_slot);
            if (!g_raceOver)
                ((CB3FinishedScore *)&((CRacer *)v)->progress.finalScore)->Prepare((short)(unsigned)v->m_slot);
        }
        v->m_stoppedCrashing = true;
        v->m_keepBlur = false;
        v->m_controlsOn = true;
        v->m_canStopCrashing = true;
        v->m_retiredSlice = -1;
        v->m_retiredSection = -1;
        break;
    }
    }
    return ((CB3NetworkCar *)this)->PrepareSound();    // virtual (the view base only declares slots 0-2)
}
#pragma inline_depth()

// What UpdateSpeedSpread (0x18E710) uses of the racer.
struct CModelSpeedView
{
    char  pad0000[0x40];
    CVec4 m_velocity;                   // +0x40 no velocity: the car's position (CRacer::Position)
    char  pad0050[0x1908 - 0x50];
    int   m_head;                       // +0x1908 index of the next sample
    float m_spread;                     // +0x190C max - min of the samples
    float m_samples[4];                 // +0x1910
};

extern void __stdcall UpdateRacerGaps(CRacer *me);          // 0x18E0E0
struct CModelSpeedView;
void UpdateSpeedSpread(CModelSpeedView *m);                 // 0x18E710

#pragma inline_depth(0)
static __forceinline void VmNormaliseOutOfLine(CVec4 &v) { v.Normalise(); }
#pragma inline_depth()
void UpdateSpeedSpread(CModelSpeedView *m);
void __stdcall UpdateRacerGaps(CRacer *me);
// FUNCTION: 0x0018d790
// The per-frame update every racer shares:
// - finds the car's place on the road (segment, node, lane, direction, oncoming lane or not);
// - when there is no road at all, puts the car back, except a network player's, and ends its crash if it had one;
// - in a point-to-point race, takes a racer that has finished out of play at the end of the road;
// - refreshes the gaps to the other racers and the speed spread.
void CB3RaceCar::Update()
{
    CModelSlot1 *m = (CModelSlot1 *)this;
    if (*m->m_carSlot == 0)
        return;
    if (!m->m_active) {
        CPlayerCar *car = (CPlayerCar *)g_slotCars[m->m_slot].car;
        car->m_collisionOff |= 0x18;
        ClearContactState(0, car);
    }
    if (g_pickupState[5] > 0) {
        CKeyHandle *key = m->m_key;
        int mode = m->m_kind;
        unsigned char flag = m->m_keyFlag;
        float out = m->m_keyOut;
        unsigned short idx = m->m_node;
        // ONLY-MATCHING: the choice between two equal addresses.
        if (!KeyAcquire(&key, &flag, &out, mode != 0, &idx, (CKeyCtx *)(idx && flag && key ? &m->m_pos : &m->m_pos)))
            m->m_framesOffRoad++;
        if (key) {
            m->m_key = key;
            m->m_node = idx;
            m->m_keyFlag = flag;
            m->m_keyOut = out;
            CRoadSeg *seg = (CRoadSeg *)key;
            m->m_inOncoming = (seg->m_track->m_nodes[idx].m_flags & 7) == 1 || (seg->m_track->m_nodes[idx].m_flags & 7) == 3;
            m->m_slice = *(const short *)&seg->m_track->m_nodes[idx];
            seg->Point(idx, &m->m_roadDir);
            VmNormaliseOutOfLine(m->m_roadDir);
        } else {
            CPlayerCar *car = (CPlayerCar *)g_slotCars[m->m_slot].car;
            if (m->m_kind != 2) {
                if (m->m_crashing) {
                    StopRaceCarCrashing(car->m_racerIndex, (CCrashRecords *)g_crashActionDirector);
                } else {
                    bool b = true;          // must stay an `if`, not `!= 0`
                    if (!m->m_controlsOn)
                        b = false;
                    StopCrashing();
                    ((CVehicle *)car)->ResetOnTrack(b, 0);
                }
                CVec4 keep;
                keep.v = m->m_forward.v;
                m->m_roadDir.v = keep.v;
                m->m_stoppedCrashing = true;
            }
        }
        if (m->m_finishState != 0 && g_raceState.pointToPoint && m->m_slice >= g_raceState.numSplits - 16 && m->m_active) {
            m->m_active = false;
            OnSetActive(false);
        }
        UpdateRacerGaps((CRacer *)this);
        m->m_lightFlags = false;
        if (m->m_crashing && m->m_kind == 0)
            g_game.input.SetLargeHold((char)m->m_playerIndex, 0.0f, 0xFFFF);
        if (!m->m_active)
            m->m_visible = false;
        UpdateSpeedSpread((CModelSpeedView *)this);
        m->m_stoppedCrashing = false;
        m->m_atReplayPlace = false;
    } else {
        m->m_inOncoming = false;
        m->m_slice = -1;
    }
}

// What Release (0x18DD20) clears in the racer; the "lights" are its gates, see CBgvModelView.
struct CModelResetView
{
    char              pad0000[0x50];
    int               m_model;                         // +0x50 the car's model file, 0 = none
    char              pad54[0x1360 - 0x54];
    int               m_brakeLights, m_rearLights;               // +0x1360
    char              pad1368[0x13B0 - 0x1368];
    int               m_numIndicators, m_indicators;               // +0x13B0
    char              pad13B8[0x1924 - 0x13B8];
    CVehicleAudioAI  *m_voice;                      // +0x1924
    char              pad1928[0x1978 - 0x1928];
    int               m_loadStep;                       // +0x1978
    char              pad197C[0x19A4 - 0x197C];
    int               m_loadId;                       // +0x19A4 queued load id
    char              pad19A8[0x19AA - 0x19A8];
    bool              m_loaded;                       // +0x19AA
    char              pad19AB[0x19BC - 0x19AB];
    signed char       m_slot;                       // +0x19BC
};

// What UpdateWobble (0x18DA00) uses of the racer. "Replay" in these names is wrong: it is where the car is drawn while a slam
// shakes it, a little off its real place.
struct CModelShakeSrc { char pad00[0x50]; float pad50; };
struct CModelShakeView
{
    char    pad00[0x10];
    CMatrix m_matrix;                       // +0x10 where the car is
    CModelShakeSrc *m_model;               // +0x50 (its +0xE88 is the z of the car's front)
    float   m_rollSin, m_rollCos, m_pitchSin, m_pitchCos;     // +0x54 tilt of the body, two sin/cos pairs
    char    pad64[0x10DC - 0x64];
    float   m_time;                     // +0x10DC race time
    char    pad10E0[0x1198 - 0x10E0];
    CModelShakeView *m_self;            // +0x1198 the racer itself
    char    pad119C[0x158C - 0x119C];
    float   m_lastKickTime;                     // +0x158C CRaceProgress::slamTime, the last slam given
    char    pad1590[0x1598 - 0x1590];
    float   m_lastHitTime;                     // +0x1598 slammedTime, the last one taken
    char    m_wobbleKind;                     // +0x159C the last slam, given or taken, was 0 = from the side, 1 = a shunt
    char    pad159D[0x1920 - 0x159D];
    int     m_kind;                     // +0x1920 ERacerKind
    char    pad1924[0x1930 - 0x1924];
    CMatrix m_replayMatrix;                     // +0x1930 where the car is drawn (row 3 = +0x1960)
    char    pad1970[0x19AB - 0x1970];
    bool    m_atReplayPlace;                     // +0x19AB
};
// How long (Dur, seconds), how far (Amp, degrees) and how fast (Spin, degrees a second) UpdateWobble shakes the car: the first
// five after a slam taken, the rest after a shunt given (.data 0x3F7368-0x3F7384). Must not be const.
static float kShakeDur = 1.25f;         // 0x3F7368
static float kShakeAmpA = 7.5f;         // 0x3F736C
static float kShakeAmpB = 15.0f;        // 0x3F7370
static float kShakeAmpC = 7.5f;         // 0x3F7374
static float kShakeSpinA = 720.0f;      // 0x3F7378
static float kShakeDurB = 0.75f;        // 0x3F737C
static float kShakeAmpD = 10.0f;        // 0x3F7380
static float kShakeSpinB = 720.0f;      // 0x3F7384

// CRaceProgress::TimeSinceMarkA (0x198190) and its siblings, written out: true while no more than `margin` seconds have passed
// since `mark` (negative = never). Like those members it must go through the
// `racer` pointer at every use.
static __forceinline bool ShakeMarkWithin(CRaceProgress *q, float CRaceProgress::*mark, float margin)
{
    if (0.0f > q->racer->progress.*mark)
        return false;
    if (q->racer->progress.time > q->racer->progress.*mark + margin)
        return false;
    return true;
}

// Shakes the drawn car after a slam, dying away; the car itself does not move. A car slammed from the side swings about the
// vertical at its front end (m_replayMatrix, by less for the player's own car) and rolls; one that has shunted another
// nods. For the roll and the nod the angle w, up to 7.5 and 10, goes into Sin and Cos as radians, and DrawModel sets
// both back to none before it draws, so only the swing is seen.
// FUNCTION: 0x0018da00
void UpdateWobble(void *racer)
{
    CModelShakeView *m = (CModelShakeView *)racer;
    CMatrix rot;
    CVec4 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    CVec4 pivot;
    pivot.x = 0.0f;
    pivot.y = 0.0f;
    pivot.z = 0.0f;
    float t, w;
    if (!m->m_wobbleKind) {
        if (ShakeMarkWithin(&((CRacer *)m)->progress, &CRaceProgress::slammedTime, kShakeDur)) {
            pivot.z = ((float *)m->m_model)[0xE88 / 4];
            m->m_replayMatrix.row[0] = m->m_matrix.row[0];
            CMatrix *place = &m->m_replayMatrix;
            place->row[1] = m->m_matrix.row[1];
            place->row[2] = m->m_matrix.row[2];
            place->row[3] = m->m_matrix.row[3];
            t = m->m_time - m->m_lastHitTime;
            float fade = 1.0f - t / kShakeDur;
            if (m->m_kind == 0)
                rot = CMatrix::Rotation(up, Sin(kShakeSpinA * t * DEG_TO_RAD) * kShakeAmpA * fade);
            else
                rot = CMatrix::Rotation(up, Sin(kShakeSpinA * t * DEG_TO_RAD) * kShakeAmpB * fade);
            m->m_replayMatrix.row[3] -= pivot;
            const CMatrix &r = rot * *place;
            *place = r;
            m->m_replayMatrix.row[3] += pivot;
            w = Sin(kShakeSpinA * t * DEG_TO_RAD) * kShakeAmpC * fade;
            m->m_rollSin = Sin(w);
            m->m_rollCos = Cos(w);
            m->m_atReplayPlace = true;
        }
    }
    if (m->m_wobbleKind != 1)
        return;
    if (!ShakeMarkWithin(&((CRacer *)m)->progress, &CRaceProgress::slamTime, kShakeDurB))
        return;
    t = m->m_time - m->m_lastKickTime;
    w = (1.0f - t / kShakeDurB) * Sin(kShakeSpinB * t * DEG_TO_RAD) * kShakeAmpD;
    m->m_pitchSin = Sin(w);
    m->m_pitchCos = Cos(w);
}

// FUNCTION: 0x0018dd20
// Unloads the model: cancels a load that still runs, stops the engine voice, frees the model's memory and resets the
// damage. The base class's own slot 2 (vehicle/modelbase.h).
void CB3RaceCar::Release()
{
    {
        CModelResetView *v = (CModelResetView *)this;
        if (!v->m_loaded) {
            g_loadQueue.Cancel(v->m_loadId);
            v->m_loadId = 0;
        }
        if (v->m_voice) {
            v->m_voice->Stop();
            if (v->m_voice)
                ((CAIVoiceView *)v->m_voice)->m_inUse = false;
            v->m_voice = 0;
        }
        {
            int slot = v->m_slot;
            if (g_memoryManager.mode == 0)
                g_memoryManager.m_menuCarModels[slot].busy = 2;
            else if (g_memoryManager.mode == 2)
                g_memoryManager.m_crashCarModels[slot].busy = 2;
            else
                g_memoryManager.m_raceCarModels[slot].busy = 2;
        }
        if (v->m_model) {
            {
#define OWN_DAMAGE ((SCarDamage *)((CRacer *)this)->damage)
                ((CPartEffects *)&OWN_DAMAGE->fx)->Reset((CCarDef *)((CRacer *)this)->matrix, (CCarDamage *)OWN_DAMAGE);
#undef OWN_DAMAGE
            }
            v->m_model = 0;
        }
        if (g_raceState.trackIdHi | g_raceState.trackIdLo) {     // a track is loaded; trackIdHi must stay first
            v->m_brakeLights = 0;
            v->m_rearLights = 0;
            {
                CModelResetView *tmp5 = v;
                CModelResetView *tmp2 = tmp5;
                tmp2->m_numIndicators = 0;
            }
            v->m_indicators = 0;
        }
        v->m_loadStep = 0x18;
    }
}

// What DrawModel (0x18DE00) uses of the racer.
struct CModelDrawView
{
    char    pad00[0x10];
    CMatrix m_matrix;                       // +0x10 where the car is (row 3 = position at +0x40)
    char    pad50[0x54 - 0x50];
    float   m_rollSin, m_rollCos, m_pitchSin, m_pitchCos;     // +0x54 (reset to 0, 1, 0, 1)
    char    pad64[0x90 - 0x64];
    char    m_wheelMatrices[1];                    // +0x90 the car's damage, SCarDamage
    char    pad91[0x18F8 - 0x91];
    bool    m_visible;                     // +0x18F8 drawn at all
    char    pad18F9[1];
    bool    m_crashing;                     // +0x18FA then its effects are not updated here
    char    pad18FB[0x18FE - 0x18FB];
    bool    m_keepBlur;                     // +0x18FE keep the blur flag set across the draw
    char    pad18FF[0x1930 - 0x18FF];
    CMatrix m_replayMatrix;                     // +0x1930 where to draw it while a slam shakes it (UpdateWobble)
    char    pad1970[0x19AB - 0x1970];
    bool    m_atReplayPlace;                     // +0x19AB draw it there
};
// The draw block at 0x4D6C90; its byte at +0x18 (0x4D6CA8) is the blur flag.
struct CModelBlurState
{
    char pad00[0x18];
    bool m_blur;                        // +0x18
};
extern char g_blurSlotTable[];  // 0x004D6C90
#define g_modelBlurState IN_OBJECT(g_blurSlotTable, 0, CModelBlurState *)  // 0x004D6C90
extern CB3EffectsManager g_effectsManager;                          // 0x005A9A00
// 0x303D0 (radialblur.cpp)
void __stdcall DrawModelAtLod(CModelBlurState *state, CMatrix *placement, void *block, int lod);
// DrawModel must call the effects manager through this wrapper, or 0x187C70 further down changes.
static __forceinline void DrawModelCarEffects(CRacer *racer)
{
    g_effectsManager.UpdateRaceCarEffects(racer);
}

// FUNCTION: 0x0018de00
// Draws the model at the level of detail its distance to the view allows (3 = the finest, for the nearest cars), then
// the car's effects.
void DrawModel(CModelDrawView *m)
{
    if (!m->m_visible)
        return;
    if (!g_graphicsManager.m_carsDrawOn)
        return;
    CViewCamera *view = g_graphicsManager.m_currentView;
    CVec4 d;
    d.v = _mm_sub_ps(m->m_matrix.row[3].v, view->m_target->m_placement.pos.v);
    float distSq = LengthSq(d);
    float t0 = g_graphicsManager.m_carLodDistances[2] * ((SRenderView *)view)->lodScale;
    int lod;
    if (distSq > t0 * t0) {
        lod = 0;
    } else {
        float t1 = g_graphicsManager.m_carLodDistances[1] * ((SRenderView *)view)->lodScale;
        if (distSq > t1 * t1) {
            lod = 1;
        } else {
            float t2 = g_graphicsManager.m_carLodDistances[0] * ((SRenderView *)view)->lodScale;
            lod = distSq > t2 * t2 ? 2 : 3;
        }
    }
    m->m_pitchSin = 0.0f;
    m->m_pitchCos = 1.0f;
    m->m_rollSin = 0.0f;
    m->m_rollCos = 1.0f;
    CMatrix saved;
    if (m->m_atReplayPlace) {
        saved = m->m_matrix;
        m->m_matrix = m->m_replayMatrix;
    }
    bool prevBlur;
    if (m->m_keepBlur) {
        prevBlur = g_modelBlurState.m_blur;
        g_modelBlurState.m_blur = true;
    }
    DrawModelAtLod(&g_modelBlurState, &m->m_matrix, m->m_wheelMatrices, lod);
    if (m->m_keepBlur)
        g_modelBlurState.m_blur = prevBlur;
    if (!m->m_crashing)
        DrawModelCarEffects((CRacer *)m);
    if (m->m_atReplayPlace)
        m->m_matrix = saved;
}

// FUNCTION: 0x0018dfd0 ?GetPosition@CB3RaceCar@@
// The position (+0x40), returned through the hidden result pointer.
CVec4 CB3RaceCar::GetPosition()
{
    return ((const CRacer *)this)->Position();
}

// FUNCTION: 0x0018e000 ?GetSlice@CB3RaceCar@@
// Returns the int at +0x18D0.
int CB3RaceCar::GetSlice()
{
    return ((CRacer *)this)->progress.slice;
}

// FUNCTION: 0x0018e010
void CB3RaceCar::StartCrashing(int a)
{
    ((CAIDriverView2 *)this)->m_atReplayPlace = false;
    CAIDriverView *v = (CAIDriverView *)this;
    v->m_rollSin = 0.0f;
    v->m_rollCos = 1.0f;
    v->m_pitchSin = 0.0f;
    v->m_pitchCos = 1.0f;
    ((CB3AICar *)this)->m_crashing = true;
}

// FUNCTION: 0x0018e040 ?StopCrashing@CB3NetworkCar@@
void CB3NetworkCar::StopCrashing()
{
    CB3AICar *d = (CB3AICar *)this;
    d->m_crashing = false;
    d->m_stoppedCrashing = true;
}

// FUNCTION: 0x0018e050
// The race is over for this racer, for `reason` (EFinishReason): tells the game mode, remembers where it was on the track, and
// keeps a copy of its score; one that crossed the line gets the next rank.
void CRacer::Retire(int reason)
{
    CONV_STACK(reason);     // ONLY-MATCHING: keeps the parameter on the stack
    CRacerView *r = (CRacerView *)this;
    ((CSessionView *)g_session)->m_mode->OnRetire(this, reason);
    r->m_retiredSlice = r->m_slice;
    r->m_retiredSection = ((CSlotCarView *)g_slotCars[r->m_slot].car)->m_streamSection;
    progress.SetFinished(reason);    // 0x1986A0, score.cpp
    if (!g_snapshotReplaying) {
        *(CProgressCopy *)&progress.finalScore = *(CProgressCopy *)&progress;
        if (reason == 1) {
            int *counter = &g_raceState.numFinished;
            ++*counter;
            progress.finalScore.rank = (short)*counter;
        }
    }
}

// How far the race position of `racer` is along the track: the split position, plus whole laps for a circuit
// (the inlined CRaceProgress::LapDistance, 0x194380).
static __forceinline float RacerDistance(CRacer *racer)
{
    CRaceProgress *p = &racer->progress;
    if (g_raceState.numSplits == 0)
        return 0.0f;
    CSplit *sp = g_raceState.splits;
    float start = 0.0f;
    if (p->split)
        start = sp[p->split - 1].distance;
    float seg = sp[p->split].distance - start;
    if (g_raceState.pointToPoint)
        return p->splitFrac * seg + start;
    return RaceLength(p->lapIndex + 1) + (p->splitFrac * seg + start);
}

// FUNCTION: 0x0018e0e0
// Stores how far along the track every other racer is ahead of `me`. A racer that is behind also earns more boost: the bonus
// of its boost bar is 0.005 for each metre behind the leading network player, or behind an AI racer that is itself in last
// place; at most 8.
void __stdcall UpdateRacerGaps(CRacer *me)
{
    float best = 0.0f;
    int last = g_raceState.numRacers - 1;
    for (long i = 0; i < g_raceState.numRacers; i++) {
        if (i == me->progress.slot)
            continue;
        CRacer *other = g_raceState.racers[i];
        // Our own distance must be written out here; it is the same sum as RacerDistance.
        float mine;
        if (g_raceState.numSplits == 0) {
            mine = 0.0f;
        } else {
            CRaceProgress *p = &me->progress;
            CSplit *sp = g_raceState.splits;
            float start = 0.0f;
            if (p->split)
                start = sp[p->split - 1].distance;
            float seg = sp[p->split].distance - start;
            float d;
            if (g_raceState.pointToPoint)
                d = p->splitFrac * seg + start;
            else
                d = RaceLength(p->lapIndex + 1) + (p->splitFrac * seg + start);
            mine = d;
        }
        float gap = RacerDistance(other) - mine;
        me->progress.gaps[i] = gap;
        if (other->progress.kind == 2) {
            if (gap > 0.0f) {
                float v = gap * 0.005f;
                if (v > best)
                    best = v;
            }
        }
        if (other->progress.rank == last) {
            if (other->progress.kind == 1) {
                float v = 0.005f * gap;
                if (v > best)
                    best = v;
            }
        }
    }
    if (best > 8.0f)
        me->progress.boostBar.m_bonus = 8.0f;
    else
        me->progress.boostBar.m_bonus = best;
}

// FUNCTION: 0x0018e2a0
// Whether no other racer is at this place of the road (segment `id`, node `stamp`).
bool __stdcall IsRoadPlaceFree(CRacer *self, int id, short stamp)
{
    bool free = true;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        if (i == self->progress.slot)
            continue;
        CRacerIdView *r = (CRacerIdView *)g_raceState.racers[i];
        if (r->m_seg == id && r->m_node == stamp) {
            free = false;
            break;
        }
    }
    return free;
}

// FUNCTION: 0x0018e2f0 ?FindFreeRoadNode@CRoadSeg@@QAE_NHPAUCRacer@@_NPAPAU1@PAG@Z
// Goes from lane to lane across the road, starting beside `node`, to the first where a car may be put back (by the node's
// flags) and no other racer is. False if there is none.
// In the loop every node is read through Node(n); no local for the node array. Must stay `inline`;
// probably it was written in the class in a header.
inline bool CRoadSeg::FindFreeRoadNode(int node, CRacer *self, bool flag, CRoadSeg **outSeg,
                                unsigned short *outNode)
{
    CONV_STACK(flag);
    int dir = !flag;
    CRoadNode *nodes = m_track->m_nodes;
    unsigned char next = nodes[node].m_seg[dir];
    unsigned short nextNode = nodes[node].m_next[dir];
    bool found = false;
    CRoadSeg *s;
    while (next != 0xFF) {
        int k = next;
        s = &g_roadSegs[k];
        unsigned short n = nextNode;
        unsigned char f = s->Node(n)->m_flags;
        int kind = f & 7;
        if (kind != 7 && kind != 5 && (f & 0xC0) && IsRoadPlaceFree(self, (int)s, n)) {
            found = true;
            break;
        }
        next = s->Node(n)->m_seg[dir];
        nextNode = s->Node(n)->m_next[dir];
    }
    if (found) {
        *outSeg = s;
        *outNode = nextNode;
    }
    return found;
}

// What RepositionCarInLane (0x18E3E0) uses of the racer. Callers 0x170B0B, 0x170B1D (AI driver) and 0x18CA47, 0x18CA59 (0x18C940).
struct CModelTrackView
{
    char            pad0000[0x18C4];
    CRoadSeg       *m_seg;              // +0x18C4
    unsigned short  m_node;             // +0x18C8
    char            pad18CA[0x18CC - 0x18CA];
    float           m_progress;         // +0x18CC
    char            pad18D0[0x18E0 - 0x18D0];
    CVec4           m_roadDir;             // +0x18E0 (road direction)
    char            pad18F0[0x19BC - 0x18F0];
    signed char     m_slot;             // +0x19BC
};
struct SRoadPtPair2 { unsigned short m_a, m_b; };

// The look-at basis of a direction with the world's up vector. Must be a helper.
static __forceinline CMatrix UprightBasis(const CVec4 &dir)
{
    CVec4 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    return LookBasis(dir, up);
}

// FUNCTION: 0x0018e3e0
// Puts the car at the racer's place on the road (segment, node, progress), facing along it. The node's flags say where across the
// lane: at a fifth, four fifths or the middle.
void __stdcall RepositionCarInLane(CB3PlayerCar *self)
{
    CModelTrackView *m = (CModelTrackView *)self;
    float t;
    switch (m->m_seg->m_track->m_nodes[m->m_node].m_flags >> 6) {
    case 1:
        t = 0.2f;
        break;
    case 2:
        t = 0.8f;
        break;
    default:
        t = 0.5f;
        break;
    }
    // The road edge points of the node and the next one. The two tables must be macros, not locals.
#define PAIRS ((const SRoadPtPair2 *)m->m_seg->m_track->m_points)
#define ROADPT(i) (((const CVec4 *)g_pickupState[4])[i])
    unsigned short a0 = PAIRS[m->m_node].m_a, b0 = PAIRS[m->m_node].m_b;
    unsigned short a1 = PAIRS[m->m_node + 1].m_a, b1 = PAIRS[m->m_node + 1].m_b;
    float progress = m->m_progress;
    // Keep these four names: they set the order on the stack.
    CVec4 fromA, fromB, toA, toB;
    fromA.v = ROADPT(a0).v;
    fromB.v = ROADPT(b0).v;
    toA.v = ROADPT(a1).v;
    toB.v = ROADPT(b1).v;
#undef ROADPT
#undef PAIRS
    CVec4 a = Lerp(toA, toB, t);
    CVec4 b = Lerp(fromA, fromB, t);
    // Only the forward row of `road` is used, but it must be a whole CMatrix.
    CMatrix road;
    m->m_seg->Point(m->m_node, &road.row[2]);
    road.row[2].Normalise();
    m->m_roadDir = road.row[2];
    CMatrix mat = UprightBasis(road.row[2]);
    mat.row[3] = Lerp(a, b, progress);
    CB3CollidingBody *car = (CB3CollidingBody *)g_slotCars[m->m_slot].car;
    *((CPlayerCar *)car)->m_matrix = mat;
    // Must be copied row by row through a pointer, as in CEntityTable::InitRacerSlot.
    CMatrix *look = &car->m_invMatrix;
    look->row[0] = mat.row[0];
    look->row[1] = mat.row[1];
    look->row[2] = mat.row[2];
    look->row[3] = mat.row[3];
    NormaliseLook(look);
}

// FUNCTION: 0x0018e6b0
void CB3NetworkCar::OnSetActive(bool restart)
{
    CPlayerCar *car = (CPlayerCar *)g_slotCars[m_slot].car;
    if (restart) {
        m_driveStage = 1;
        StopImmediately(car);
        return;
    }
    car->m_collisionOff |= 0x18;
    ClearContactState(0, car);
    m_driveStage = 3;
    StopImmediately(car);
}

// FUNCTION: 0x0018e710
// Was meant to keep the last four speeds and the difference between the highest and the lowest. But it takes the length of
// the car's position, not of its velocity, so the spread is only roughly how far the car moved in four frames.
void UpdateSpeedSpread(CModelSpeedView *m)
{
    m->m_samples[m->m_head] = m->m_velocity.Length();
    m->m_head = (m->m_head + 1) % 4;
    float hi = m->m_samples[0];
    float lo = hi;
    for (int i = 1; i < 4; i++) {
        if (lo > m->m_samples[i])
            lo = m->m_samples[i];
        else if (m->m_samples[i] > hi)
            hi = m->m_samples[i];
    }
    m->m_spread = hi - lo;
}
