// CB3PlayerCameraManager: the camera director of one local player (0x166F80-0x1682A0). It owns twenty camera states (behind the car,
// crash shots, replay shots, moves between two cameras, ...) and switches between them. Also loads the camera clips
// flown before and after a race.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/inobject.h"
#include "race/playerflow.h"
#include "game/racers.h"
#include "core/rdataconst.h"
#include "vehicle/entitytable.h"
#include "race/flowrecord.h"
#include "core/conv.h"
#include "app/racetask.h"
#include "render/graphicsmgr.h"         // g_graphicsManager.SetView 0x2F380 (StartAftermathCamera)
#include "gamemodes/memorytable.h"

#include "game/locks.h"
#include "camera/cameratuning.h"
#include "audio/musicstream.h"  // g_memoryManager.mode
#include "core/vec4.h"
#include <string.h>

#include "camera/flowblend.h"           // CB3BehaviourEffect::Start 0x15B690

#include "game/b3game.h"        // g_gameRunning (0x4A4B90)
#include "game/input.h"         // g_timeStep (0x4AE1FC)

#include "camera/cameratuning.h"    // AcquireSlot 0x160690
#include "camera/players.h"         // CB3BehaviourFlyAround::Init 0x15BFF0
#include "cg1/viewcamera.h"         // CViewCamera::m_target

// The file's own constants, in the original's order: the states of the flow and where they lie in it, by id.
extern const CStateEntry g_flowStateTable[12] = {        // 0x003A1C68
    { CAMSTATE_INACTIVE, 256 }, { CAMSTATE_INTRO, 288 }, { CAMSTATE_ROLLING_START, 312 },
    { CAMSTATE_IN_GAME, 344 }, { CAMSTATE_OUTRO, 400 }, { CAMSTATE_DEBUG, 424 },
    { CAMSTATE_CRASH, 456 }, { CAMSTATE_REPLAY, 480 }, { CAMSTATE_CRASH_MODE, 512 },
    { CAMSTATE_EDITOR, 536 }, { CAMSTATE_PLAYER, 568 }, { 0x0000000000000000ui64, 0 },
};
const float krFlowSlotRange = 100.0f;

// The original file has this constant too, but where it reads it is not known. This function only keeps it.
inline float UnplacedConstants452(float r) { return r * krFlowSlotRange; }

// FUNCTION: 0x00167150
// Starts the move into the next key when the current one asks for it. False if there is no next key. Keys()[index] must be
// written out at each use.
bool CFlowCameraTrack::Advance()
{
    CCamKey *cur = &Keys()[index];
    if (Keys()[index].flags & 0xF0) {
        if ((cur[1].flags & 0x80000000) != 0x80000000)
            return false;
        float len = Keys()[index + 1].time - Keys()[index].time;
        if (len < 0.0f)
            return false;
        flow->m_curKey = cur;
        flow->m_nextKey = &Keys()[index + 1];
        flow->SetActiveBehaviour(CAMVIEW_KEY);
        flow->m_cutThisFrame = false;
        // MATCH_VOLATILE: the three members must be read once each, in this order. `curve ? curve : curve` must stay too.
        int mode = *(MATCH_VOLATILE bool *)&active ? 0 : 2;
        const CCamKey *keys = *(CCamKey *MATCH_VOLATILE *)&target;
        int i = *(MATCH_VOLATILE int *)&index;
        int curve = ((unsigned char)keys[i].flags & 0xF0) != 0x10;
        flow->m_timer.Start(CAMVIEW_NEXT_KEY, curve ? curve : curve, CAMVIEW_KEY, len, mode);
    }
    return true;
}
extern int g_cameraBuffer;  // 0x0047A134
enum ECameraLoadStep { CAMLOAD_INTRO_CLIP = 0, CAMLOAD_AFTER_CLIP = 1, CAMLOAD_DONE = 2, CAMLOAD_IDLE = 3 };
extern int g_cameraLoadStep;               // 0x0047A12C ECameraLoadStep

// The race camera data block (0x47A134 points at it; a CLock-managed buffer): the camera points of the after
// clip, then the two .kfs clip buffers and the camera tuning block.
struct CRaceCamData
{
    int           m_count;            // +0x0 number of the after clip's points, copied to m_points when it is loaded
    char          pad04[0xC];
    CVec4         m_points[0x32];     // +0x10
    int           m_introClip[400];   // +0x330 Data\Intro.kfs clip
    char          pad970[0x10];
    int           m_afterClip[2000];  // +0x980 Data\After.kfs clip (+4 count, +0x14 points stride 0x20)
    char          pad28C0[0x10];
    CReplaySlot   m_slots[2];         // +0x28D0, +0x2A80
    char          m_tuning[4];        // +0x2C30 camera tuning (InitCamTuning)
};
#define g_raceCamData IN_OBJECT(g_cameraBuffer, 0, CRaceCamData **)  // 0x0047A134
extern bool          g_afterClipLoaded; // 0x0047A130 the after clip loaded
extern bool          g_replayClipLoaded; // 0x0047A131
extern bool          g_introClipLoaded;  // 0x0047A132 the intro clip loaded

// InitCamTuning (0x160B90) must be called through this wrapper, or CValueRegistry::Register (0x1AEDB0) changes.
static __forceinline void LoadRaceFlow_InitCamTuning(char *tuning) { InitCamTuning(tuning); }

// FUNCTION: 0x00167220
// The race camera load step (polled by PrepareWorld): takes the camera data block, then loads the
// intro clip (Data\Intro.kfs) and the after clip (Data\After.kfs). Returns true when there is nothing to do.
bool PrepareCameraBuffer()
{
    if (!g_raceCamData) {
        CRaceCamData *d = (CRaceCamData *)g_memoryManager.m_raceCameraData.TryAcquire(g_memoryManager.mode);
        g_raceCamData = d;
        if (!d)
            return false;
        memset(d->m_afterClip, 0, sizeof(d->m_afterClip));
        memset(d->m_introClip, 0, sizeof(d->m_introClip));
        d->m_slots[0].m_id = 0;
        d->m_slots[1].m_id = 0;
        LoadRaceFlow_InitCamTuning(d->m_tuning);
    }
    switch (g_cameraLoadStep) {
    case CAMLOAD_INTRO_CLIP: {
        int r = KfsLoadStep(&g_cameraEditor, g_raceCamData->m_introClip, KFS_INTRO);
        if (r == KFS_NONE) {
            g_introClipLoaded = false;
            g_cameraLoadStep = CAMLOAD_AFTER_CLIP;
        } else if (r == KFS_LOADED) {
            g_introClipLoaded = true;
            g_cameraLoadStep = CAMLOAD_AFTER_CLIP;
        }
        return false;
    }
    case CAMLOAD_AFTER_CLIP: {
        int r = KfsLoadStep(&g_cameraEditor, g_raceCamData->m_afterClip, KFS_AFTER);
        if (r == KFS_NONE) {
            g_afterClipLoaded = false;
            g_cameraLoadStep = CAMLOAD_DONE;
            return false;
        }
        if (r != KFS_LOADED)
            return false;
        CRaceCamData *d = g_raceCamData;
        d->m_count = d->m_afterClip[1];
        int i = 0;
        if (d->m_count > 0) {
            CVec4 *dst = d->m_points;
            const float *src = (const float *)&d->m_afterClip[6];   // the clip's points (y): +0x18, stride 0x20
            do {
                CVec4 p;
                p.x = src[-1];
                p.y = src[0];
                p.z = src[1];
                *dst = p;
                i++;
                src += 8;
                dst++;
            } while (i < d->m_count);
        }
        memset(d->m_afterClip, 0, sizeof(d->m_afterClip));
        g_afterClipLoaded = true;
        g_cameraLoadStep = CAMLOAD_DONE;
        return false;
    }
    case CAMLOAD_DONE:
        g_cameraLoadStep = CAMLOAD_IDLE;
        g_replayClipLoaded = false;
        return true;
    }
    return true;
}

extern const CStateEntry g_flowStateTable[];    // 0x003A1C68
extern CB3World g_world;                  // 0x0060EA00

// FUNCTION: 0x001673e0
// Sets up the flow of local player `index` and enters its default state.
void CB3PlayerCameraManager::Setup(int index)
{
    m_index = index;
    m_time = 0.0f;
    CStateMachine::Init((int)this, g_flowStateTable, (CStateClock *)&g_world);
    ((CB3CrashCameraDirector *)&m_part)->Init(this);
    m_live = false;
    m_fixedFov = false;
    m_introRunning = false;
    m_flags = 0;
    if (m_index == 0) {
        g_cameraBuffer = 0;
        g_cameraEditor.m_file = 0;
        g_cameraEditor.m_state = 0;
        g_cameraEditor.m_04 = 1;
        g_cameraLoadStep = CAMLOAD_INTRO_CLIP;
    }
    ((CFlowCameraTrack *)&m_camera)->flow = this;
    ChangeState(this, CAMSTATE_INACTIVE, 0);
}

// A second name for g_cameraBuffer, which PreparePlayerCamera (0x1674B0) must use. The linker line below gives
// it that object's address; without it the camera keys would be read from the wrong place.
extern char *g_cameraBufferBytes;      // 0x0047A134 (record table: per key +0x990 time, +0x9A4 flags, stride 0x20)
#pragma comment(linker, "/alternatename:?g_cameraBufferBytes@@3PADA=?g_cameraBuffer@@3HA")

// Slot views for the virtual calls below. The functions must have no bodies, or the calls stop being virtual.
struct CMvpFlowContext                  // +0x250: slots 0, 2, 4
{
    virtual void Start();
    virtual void v1();
    virtual void Begin();
    virtual void v3();
    virtual void Tick(float dt);        // +0x10
    char         m_pad04[0x10 - 4];
    float        m_fov;                 // +0x10 (flow +0x260) 90 at the start and while m_fixedFov is set (Tick)
    char         m_pad14[0x40 - 0x14];
    CViewCamera *m_camera;              // +0x40 the view camera that follows this context

    void Attach(CViewCamera *camera)
    {
        camera->m_target = (CViewTarget *)this;
        m_camera = camera;
    }
};

#define g_flowRecordBytes IN_OBJECT(g_world, 0x128d10, char (*)[])  // 0x00737710 per player records (stride 0x1050)

static inline unsigned __int64 MvpRacerId(int racer)
{
    return *(unsigned __int64 *)&g_raceState.racers[racer]->progress.carIdLow;    // +0x1970 (a CgsID)
}

// Sub-states of the flow that follow one racer (the full classes are in the camera files).
// The chase shots at CB3PlayerCameraManager+0x370 and +0x398 (0x28 bytes each).
struct CFlowChaseShot : CFlowState
{
    char            *m_placement;       // +0x08 the third placement (0x30 bytes each) in the racer's replay slot
    unsigned __int64 m_id;              // +0x10
    char             m_pad18[8];
    int              m_racer;           // +0x20
    bool             m_pad24;
    bool             m_25;              // +0x25 no reader found
    bool             m_second;              // +0x26 the second shot of the pair

    void Setup(int racer, bool second)
    {
        m_posed = false;
        m_racer = racer;
        m_id = MvpRacerId(racer);
        CReplaySlot *slot = AcquireSlot(m_id);
        m_25 = false;
        m_second = second;
        m_placement = (char *)slot->m_follow;
    }
};

// The cameras with a fixed place on the car (CB3BehaviourOffset), at +0x3C0, +0x4C0, +0x400, +0x440 and +0x480: kind 0 on the
// bumper, kind 1 looking back, both placed by the car's tuning (CReplaySlot); 5 to 7 the shots of the rolling start.
struct CFlowReplayShot : CFlowState
{
    char             m_pad08[4];
    char            *m_placement;              // +0x0C
    char             m_pad10[0x10];
    unsigned __int64 m_id;              // +0x20
    int              m_racer;           // +0x28
    int              m_kind;            // +0x2C

    void Setup(int racer, int kind)
    {
        m_racer = racer;
        m_id = MvpRacerId(racer);
        m_kind = kind;
        switch (kind) {
        case CARVIEW_BUMPER:
            m_placement = (char *)AcquireSlot(m_id)->m_bumper;
            break;
        case CARVIEW_REAR:
            m_placement = (char *)AcquireSlot(m_id)->m_lookBack;
            break;
        default:
            m_placement = 0;
            break;
        }
    }
};

// The timer state at +0x920 (CFlowTimer's layout: owner at +0x160, a velocity at +0x150).
struct CFlowTimerState : CFlowState
{
    char         m_pad08[0x150 - 8];
    float        m_vel[3];              // +0x150
    char         m_pad15c[4];
    CB3PlayerCameraManager *m_owner;               // +0x160

    void Attach(CB3PlayerCameraManager *owner)
    {
        m_posed = false;
        m_owner = owner;
        m_vel[0] = 0.0f;
        m_vel[1] = 0.0f;
        m_vel[2] = 0.0f;
    }
};

// The state at +0x500: the shaking of the camera (CB3BehaviourEffect, camera/flowblend.h), which needs its manager.
struct CFlowOwnedState : CFlowState
{
    CB3PlayerCameraManager *m_owner;               // +0x08

    void Attach(CB3PlayerCameraManager *owner)
    {
        m_posed = false;
        m_owner = owner;
    }
};

// The state at +0xB60: the player's index.
struct CFlowIndexState : CFlowState
{
    char  m_pad08[0x14 - 8];
    int   m_index;                      // +0x14 (flow +0xB74)
};

// The state at +0xBD0: the player's race record (0x737710, stride 0x1050) and the camera data block's table at
// +0x2F70. CB3PlayerCameraManager::m_aftermathReached / m_aftermathFixed are its +0x48 / +0x49.
struct CFlowKeyState : CFlowState
{
    char *m_table;                      // +0x08 (flow +0xBD8)
    char  m_pad0c[0x30 - 0x0C];
    char *m_record;                     // +0x30 (flow +0xC00)
    char  m_pad34[0x48 - 0x34];
    bool  m_reached;                         // +0x48 (flow +0xC18)
    bool  m_fixed;                         // +0x49 (flow +0xC19)

    void Attach(int index, char *table)
    {
        m_record = g_flowRecordBytes + index * 0x1050;
        m_posed = false;
        m_fixed = false;
        m_table = table;
    }
};

// CB3PlayerCameraManager (race/playerflow.h) with its sub-states as members. PreparePlayerCamera must reach them as members.
struct CPlayerFlowMembers : CStateMachine
{
    char             m_pad18[0x50 - 0x18];
    CFlowCamera      m_camera;          // +0x50
    char             m_pad60[0x70 - 0x60];
    CB3BehaviourFlyAround    m_playerCam;       // +0x70  state 0
    char             m_pad70[0x250 - 0x70 - sizeof(CB3BehaviourFlyAround)];
    CMvpFlowContext  m_context;         // +0x250
    char             m_pad294[0x2A0 - 0x294];
    CFlowState      *m_states[kPlayerFlowNumStates];   // +0x2A0
    CFlowState       m_rotate;             // +0x2F0 state 1
    char             m_pad2F8[0x370 - 0x2F8];
    CFlowChaseShot   m_chaseA;          // +0x370 state 2
    CFlowChaseShot   m_chaseB;          // +0x398 state 3
    CFlowReplayShot  m_replay0;         // +0x3C0 state 5
    char             m_pad3F0[0x10];
    CFlowReplayShot  m_replay5;         // +0x400 state 17
    char             m_pad430[0x10];
    CFlowReplayShot  m_replay6;         // +0x440 state 18
    char             m_pad470[0x10];
    CFlowReplayShot  m_replay7;         // +0x480 state 19
    char             m_pad4B0[0x10];
    CFlowReplayShot  m_replay1;         // +0x4C0 state 4
    char             m_pad4F0[0x10];
    CFlowOwnedState  m_shake;             // +0x500 state 15
    char             m_pad50C[0x520 - 0x50C];
    CFlowState       m_secondShake;             // +0x520 state 16
    char             m_pad528[0x540 - 0x528];
    CFlowState       m_crashCamera;             // +0x540 state 6
    char             m_pad548[0x730 - 0x548];
    CFlowState       m_lastCrashCamera;             // +0x730 state 7
    char             m_pad738[0x920 - 0x738];
    CFlowTimerState  m_timer;           // +0x920 state 10
    char             m_padA84[0xAB0 - 0xA84];
    CFlowState       m_keyCamera;             // +0xAB0 state 11
    char             m_padAB8[0xABC - 0xAB8];
    CFlowState       m_nextKeyCamera;             // +0xABC state 12
    char             m_padAC4[0xAD0 - 0xAC4];
    CB3BehaviourFlyAround    m_playerCam2;      // +0xAD0 state 14
    char             m_padAD0[0xB60 - 0xAD0 - sizeof(CB3BehaviourFlyAround)];
    CFlowIndexState  m_trackSide;             // +0xB60 state 8
    char             m_padB78[0xB90 - 0xB78];
    CFlowState       m_emptyState;             // +0xB90 state 9
    char             m_padB98[0xBD0 - 0xB98];
    CFlowKeyState    m_aftermath;             // +0xBD0 state 13
    char             m_padC1C[0xC20 - 0xC1C];
    unsigned __int64 m_flags;           // +0xC20
    float            m_time;             // +0xC28
    float            m_timeNoSlowMo;             // +0xC2C
    int              m_index;           // +0xC30
    int              m_racer;           // +0xC34
    int              m_keyCursor;             // +0xC38 cursor into the record table's keys
    char             m_padC3C[4];
    int              m_curState;             // +0xC40
    bool             m_live;             // +0xC44
    char             m_padC45;
    bool             m_cutThisFrame;             // +0xC46
    bool             m_introRunning;             // +0xC47
    char             m_padC48[0xC50 - 0xC48];
};
typedef char CheckSize_CPlayerFlowMembers[sizeof(CPlayerFlowMembers) == 0xC50 ? 1 : -1];
typedef char CheckOfs_CPlayerFlowMembers[offsetof(CPlayerFlowMembers, m_aftermath) == 0xBD0
                                         && offsetof(CPlayerFlowMembers, m_timer) == 0x920
                                         && offsetof(CPlayerFlowMembers, m_states) == 0x2A0 ? 1 : -1];

// Not read by anything, but g_cameraEditor.m_34 must have its address taken, or its store in 0x1674B0 moves.
__declspec(selectany) void *volatile g_linkEscapeFlowReset[] = { &g_cameraEditor.m_34 };

// FUNCTION: 0x001674b0
// Per-player race start (called by PrepareWorld 0x1AA640 for each player): clears the clocks, resets the sub-states, points the
// camera-shot requests at the player's racer, wires the sub-state table m_states[0..19], starts the camera context
// at +0x250 and makes it the view camera's target, then marks the sub-states live (+0xC44).
bool PreparePlayerCamera(void *flowp)
{
    CPlayerFlowMembers *flow = (CPlayerFlowMembers *)flowp;
    flow->m_timeNoSlowMo = 0.0f;
    flow->m_time = 0.0f;
    flow->m_keyCursor = 0;
    g_cameraEditor.m_34 = false;
    g_cameraPausedByKey = false;
    flow->m_racer = g_raceState.racerPool[flow->m_index].progress.slot;
    // Slot 0 (reset) of each plain sub-state. Must be called through the member's address, without a pointer variable, here
    // and for m_context below: `m_keyCamera.v0()` would not be a virtual call.
    (&flow->m_keyCamera)->v0();
    (&flow->m_nextKeyCamera)->v0();
    (&flow->m_rotate)->v0();
    (&flow->m_crashCamera)->v0();
    (&flow->m_lastCrashCamera)->v0();
    (&flow->m_emptyState)->v0();
    (&flow->m_secondShake)->v0();
    flow->m_timer.Attach((CB3PlayerCameraManager *)flow);
    flow->m_shake.Attach((CB3PlayerCameraManager *)flow);
    flow->m_trackSide.m_index = flow->m_index;
    flow->m_aftermath.Attach(flow->m_index, g_cameraBufferBytes + 0x2F70);

    CFlowChaseShot *chaseA = &flow->m_chaseA;
    chaseA->Setup(flow->m_racer, false);
    CFlowChaseShot *chaseB = &flow->m_chaseB;
    chaseB->Setup(flow->m_racer, true);
    CFlowReplayShot *replay0 = &flow->m_replay0;
    replay0->Setup(flow->m_racer, CARVIEW_BUMPER);
    flow->m_replay1.Setup(flow->m_racer, CARVIEW_REAR);

    flow->m_playerCam.Init(flow->m_index, 0);
    flow->m_playerCam2.Init(flow->m_index, 1);

    flow->m_replay5.Setup(flow->m_racer, CARVIEW_START_1);
    flow->m_replay6.Setup(flow->m_racer, CARVIEW_START_2);
    CFlowReplayShot *replay7 = &flow->m_replay7;
    replay7->Setup(flow->m_racer, CARVIEW_START_3);

    // The sub-state table. Must be filled in this order.
    flow->m_states[CAMVIEW_TAKEDOWN] = &flow->m_rotate;
    flow->m_states[CAMVIEW_SHAKE] = &flow->m_shake;
    flow->m_states[16] = &flow->m_secondShake;
    flow->m_states[CAMVIEW_BUMPER] = replay0;
    flow->m_states[CAMVIEW_LOOK_BACK] = &flow->m_replay1;
    flow->m_states[3] = chaseB;
    flow->m_states[CAMVIEW_BEHIND] = chaseA;
    flow->m_states[CAMVIEW_FREE] = (CFlowState *)&flow->m_playerCam;
    flow->m_states[14] = (CFlowState *)&flow->m_playerCam2;
    flow->m_states[CAMVIEW_CRASH] = &flow->m_crashCamera;
    flow->m_states[CAMVIEW_LAST_CRASH] = &flow->m_lastCrashCamera;
    flow->m_states[CAMVIEW_BLEND] = &flow->m_timer;
    flow->m_states[CAMVIEW_KEY] = &flow->m_keyCamera;
    flow->m_states[CAMVIEW_NEXT_KEY] = &flow->m_nextKeyCamera;
    flow->m_states[9] = &flow->m_emptyState;
    flow->m_states[CAMVIEW_AFTERMATH] = &flow->m_aftermath;
    flow->m_states[CAMVIEW_ROADSIDE] = &flow->m_trackSide;
    flow->m_states[CAMVIEW_START_1] = &flow->m_replay5;
    flow->m_states[CAMVIEW_START_2] = &flow->m_replay6;
    flow->m_states[CAMVIEW_START_3] = replay7;

    CMvpFlowContext *ctx = &flow->m_context;
    (&flow->m_context)->Start();
    if (flow->m_index == 0)             // the context becomes the view camera's target (0x4D6268 / 0x4D6308)
        ctx->Attach(&g_viewCamera);
    else
        ctx->Attach(&g_viewCamera2);
    flow->m_context.m_fov = 90.0f;      // 0x3B1850
    (&flow->m_context)->Begin();
    flow->m_cutThisFrame = true;
    flow->m_live = true;
    if (CurrentStateId(flow) == CAMSTATE_INACTIVE)
        flow->Notify(CAMEVENT_WORLD_READY, 0);
    if (CurrentStateId(flow) == CAMSTATE_EDITOR && g_cameraEditorMode == 2)
        flow->m_camera.Start();
    return true;
}

#define g_lastStepFrames IN_OBJECT(g_game, 0x2e20c, int *)  // 0x004D53AC (frame count of the last step)

// Not read by anything, but these two must have their addresses taken for CB3PlayerCameraManager::Tick (0x167940).
__declspec(selectany) void *volatile g_linkEscapeFlowTick[] = { &g_cameraPausedByKey, &g_lastStepFrames };

// The record table g_cameraBufferBytes points at (the race camera data block): the keys at +0x990.
struct CFlowKeyTable { char pad[0x990]; CCamKey m_keys[1]; };

// FUNCTION: 0x00167940
// Per-frame update while the sub-states are live: ticks every sub-state whose bit is set in m_flags (states 0 and
// 0xE get the global frame time), sends message 4 to the current state, ticks the context object, steps the
// cursor into the keys of the replay clip and, while g_gameRunning (0x4A4B90) is set, advances the two clocks.
void CB3PlayerCameraManager::Tick(float dt)
{
    if (!m_live)
        return;
    for (int i = 0; i < kPlayerFlowNumStates; i++) {
        if (m_flags & ((unsigned __int64)1 << i)) {
            if (i == 0xE || i == 0)
                m_states[i]->Update(m_context, g_timeStep);
            else
                m_states[i]->Update(m_context, dt);
        }
    }
    if (m_current)
        m_current->OnMessage(STATEMSG_UPDATE, CStateMachine::m_context, 0, 0);
    if (m_fixedFov)
        m_pose.m_fov = 90.0f;
    ((CMvpFlowContext *)m_context)->Tick(dt);
    if (m_index == 0) {
        unsigned flags = ((CFlowKeyTable *)g_cameraBufferBytes)->m_keys[m_keyCursor].flags;
        if ((flags & 0x80000000) == 0x80000000
            && m_time >= ((CFlowKeyTable *)g_cameraBufferBytes)->m_keys[m_keyCursor].time) {
            unsigned mode = flags >> 10 & 3;
            if (mode == 1)
                g_cameraPausedByKey = true;
            else if (mode == 2)
                g_cameraPausedByKey = false;
            m_keyCursor++;
        }
    }
    if (g_gameRunning) {
        m_timeNoSlowMo += (float)g_lastStepFrames * g_timeStep;
        m_time += dt;
    }
}

// The flow's context object at +0x250 (only slots 1 and 3 are called here).
class CFlowContext
{
public:
    virtual void v0();
    virtual void Release();             // +0x04
    virtual void v2();
    virtual void Stop();                // +0x0C
};

// CStateMachine::FindState (0x1B4260) written out: CPlayerFlow_Stop has the table walk expanded.
static inline CState *FlowFindState(CStateMachine *sm, CgsID id)
{
    for (const CStateEntry *e = sm->m_table; e->m_id != 0; e++) {
        if (e->m_id == id)
            return reinterpret_cast<CState *>(reinterpret_cast<char *>(sm) + e->m_offset);
    }
    return 0;
}

// FUNCTION: 0x00167aa0
// Stops the flow (CB3World::Release, per player): leaves every live sub-state, releases the sub-states and
// the context, clears the flags and goes back to the default state.
void CPlayerFlow_Stop(CB3PlayerCameraManager *f)
{
    for (int i = 0; i < kPlayerFlowNumStates; i++) {
        unsigned __int64 bit = (unsigned __int64)1 << i;
        if (f->m_flags & bit) {
            if (f->m_live)
                f->m_states[i]->Leave(0);
            f->m_flags &= ~bit;
        }
    }
    CFlowContext *ctx = (CFlowContext *)f->m_context;
    ctx->Stop();
    for (int i = 0; i < kPlayerFlowNumStates; i++)
        f->m_states[i]->v1();
    ctx->Release();
    f->m_live = false;
    f->m_flags = 0;
    // The state lookup must be expanded here (0x167B54), not a call to FindState (0x1B4260).
    CState *next = FlowFindState(f, CAMSTATE_INACTIVE);
    if (f->m_current != next) {
        f->OnLeave(next, 0);
        CState *prev = f->m_current;
        f->m_current = next;
        if (f->m_clock) {
            f->m_enterTime = f->m_clock->m_time;
            if (next)
                next->m_enterTime = f->m_clock->m_time;
        }
        f->OnEnter(prev, 0);
    }
}

// FUNCTION: 0x00167be0 ?Shutdown@CB3PlayerCameraManager@@
// The flow's Shutdown override only calls the base.
void CB3PlayerCameraManager::Shutdown()
{
    CStateMachine::Shutdown();
}

// FUNCTION: 0x00167bf0 ?IsPlayerVisible@CB3PlayerCameraManager@@QAE_NXZ
// Whether the player's own car is to be drawn: not while the camera sits in it (states 5, on the bumper, and 4, looking back
// from there), and, while the camera moves between two places (flag 0x400), not within 0.2 seconds of the start if it comes
// from one of those or of the end if it goes to one.
// There must be one result variable and one return.
bool CB3PlayerCameraManager::IsPlayerVisible()
{
    unsigned __int64 flags = m_flags;
    bool ok;
    if (!(flags & 0x10) && !(flags & 0x20)) {
        ok = true;
        if (flags & PLAYERFLOW_BLENDING) {
            float margin = 0.2f;
            if (m_timer.fromState == CAMVIEW_BUMPER || m_timer.fromState == CAMVIEW_LOOK_BACK) {
                if (m_timer.Elapsed() < margin)
                    ok = false;
            }
            if (m_timer.toState == CAMVIEW_BUMPER || m_timer.toState == CAMVIEW_LOOK_BACK) {
                if (m_timer.duration - m_timer.Elapsed() < margin)
                    ok = false;
            }
        }
    } else {
        ok = false;
    }
    return ok;
}

// FUNCTION: 0x00167c90
// Leaves sub-state `index` and clears its flag.
void CB3PlayerCameraManager::LeaveSubState(int index)
{
    if (m_live)
        m_states[index]->Leave(0);
    m_flags &= ~(1ULL << index);
}

// FUNCTION: 0x00167ce0
// Switches to sub-state `what`: leaves every active one, enters the new one and sets its flag.
void CB3PlayerCameraManager::SetActiveBehaviour(int what)
{
    for (int i = 0; i < kPlayerFlowNumStates; i++) {
        unsigned __int64 bit = 1ULL << i;
        if (m_flags & bit) {
            if (m_live)
                m_states[i]->Leave(0);
            m_flags &= ~bit;
        }
    }
    if (m_live)
        m_states[what]->Enter(m_context);
    m_flags |= 1ULL << what;
    m_curState = what;
    m_cutThisFrame = true;
}

// Whether the flight over the wrecks is over: false while an aftermath camera (CAMVIEW_AFTERMATH) is on and has not reached its
// place yet, true at all other times.
// FUNCTION: 0x00167dc0
bool FlowsPaused()
{
    if (g_playerFlows[0].m_flags & PLAYERFLOW_AFTERMATH)
        return g_playerFlows[0].m_aftermathReached;
    return (g_playerFlows[1].m_flags & PLAYERFLOW_AFTERMATH) ? g_playerFlows[1].m_aftermathReached : true;
}

// 1 while no intro runs: neither player's m_introRunning is set.
// FUNCTION: 0x00167df0
int NoFlowActive()
{
    if (!g_playerFlows[0].m_introRunning && !g_playerFlows[1].m_introRunning)
        return 1;
    return 0;
}

// Distance the racer has covered, in game units: through the current split, plus the laps done.
static inline float RaceDistance(CRaceProgress *p)
{
    if (g_raceState.numSplits == 0)
        return 0.0f;
    CSplit *splits = g_raceState.splits;
    float start = 0.0f;
    if (p->split)
        start = splits[p->split - 1].distance;
    float len = splits[p->split].distance - start;
    if (g_raceState.pointToPoint)
        return p->splitFrac * len + start;
    return (float)(p->lapIndex + 1) * splits[g_raceState.numSplits - 1].distance + (p->splitFrac * len + start);
}

// FUNCTION: 0x00167e10
// How far the flow's racer has come in the race: a hundredth of the distance covered, on a circuit
// with the laps already completed. (Not a share of the whole race, in spite of the name.)
float CB3PlayerCameraManager::ProgressPercent()
{
    CRaceProgress *p = &g_entitySlots[m_racer].obj->racer->progress;
    return RaceDistance(p) * 0.01f;   // 0x3A7ED8; must be a number here, not a named constant
}

// ==== data this file owns ====
CB3CameraEditor g_cameraEditor;                                  // 0x0047A0D0
int g_cameraLoadStep;                                       // 0x0047A12C
bool g_afterClipLoaded;                                    // 0x0047A130
bool g_replayClipLoaded;                                    // 0x0047A131
bool g_introClipLoaded;                                     // 0x0047A132
int g_cameraBuffer;                                  // 0x0047A134
// ==== end of data ====
