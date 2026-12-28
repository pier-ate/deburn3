// The 3D audio's listener: placed behind the player's car, or where the camera of a scene is.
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
#include "audio/sfxplayer.h"
#include "audio/sound3d.h"
#include "core/rdataconst.h"
#include "audio/ambientaudio.h"
#include "core/conv.h"
#include "core/maths.h"
#include "core/assign.h"
#include "core/valuedb.h"
#include "audio/soundmgr.h"
#include "debug/entitymgr.h"            // g_worldTime
#include "vehicle/carentity.h"
#include "game/raceobj.h"
#include "audio/audiogame.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/listener.h"
#include "audio/trackaudio.h"
#include "audio/proximityaudio.h"
#include "camera/camerarig.h"             // CCamOut
#include "camera/enginedsp.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "cg1/cgsid.h"
#include "game/racers.h"
#include "race/playerflow.h"
#include "gamemodes/gamemode.h"
#include "audio/musicplayerdata.h"
#include "camera/emitterspec.h"
#include "cg1/audioengine.h"
#include "vehicle/netsnapshot.h"          // g_session
#include "game/eventrequest.h"           // g_tracker
#include "app/feloader.h"                // g_frontEnd
#include "gamemodes/modec.h"             // g_localSlotA, g_raceClockHeld
#include "frontend/carview.h"            // g_feShowCars
#include "net/netsession_min.h"         // g_menuFlow.m_current, g_netSession

// The file's own constants, in the game's order.
const float krListenerLevel     = 1.0f;
const float krListenerMaxHeight = 500.0f;

// Sets the current listener's level and marks it changed. The dirty word must be read and written
// through volatile in both arms.
static __forceinline void SetListenerLevel(float level)
{
    CurrentListener()->m_gain = level;
    *(MATCH_VOLATILE unsigned int *)&CurrentListener()->m_flags70 |= 0x20;
}

// FUNCTION: 0x0013fa60 ?Reset@CB3SoundListener@@UAE_NH@Z
// Stops the listener and binds the control to a player (the flow and slot only in network races).
bool CB3SoundListener::Reset(int player)
{
    CVec3f zero;
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    m_listener->m_velocity = zero;
    m_listener->m_dirty |= LISTENER_NEW_VELOCITY;
    m_lastTime = 0.0f;
    if (*(const unsigned __int64 *)&g_raceState.trackIdLo) {
        m_flow = &g_playerFlows[player];
        m_slot = g_raceState.racerPool[player].progress.slot;
    }
    m_followsCamera = false;
    if (!g_game.IsCrashMode())
        SetListenerLevel(krListenerLevel);
    else
        SetListenerLevel(0.0f);
    m_outroRise = 0.0f;
    return true;
}

// The rules of the game mode (CStageBase::mode), for slot 44 (+0xB0).
class CSessionSlots
{
public:
    virtual void Construct(); virtual void Prepare(); virtual void Update(); virtual void UpdateCameras();
    virtual void Release(); virtual void Destruct(); virtual void StartLoadingTrack(); virtual void OnQuit();
    virtual void HasStageFinished(); virtual void StartReplay(); virtual void GetHUDType(); virtual void GetRacePositionType();
    virtual void GetResultsPageType(); virtual void GetTitleType(); virtual void GetAIMode(); virtual void GetCheckpointMarkerFlags();
    virtual void GetScoreModeFlags(); virtual void GetResultsPageString(); virtual void OnCrashStart(); virtual void OnPreCrashReset();
    virtual void OnPostCrashReset(); virtual void OnNonFatalCollision(); virtual void OnPropHit(); virtual void OnTakedown();
    virtual void OnBoostStart(); virtual void OnRaceCarCollision(); virtual void OnRaceCarStartNewLap(); virtual void OnWorldPrepared();
    virtual void UpdateLoading(); virtual void OnPlayerCarDeath(); virtual void OnNetworkCarDeath(); virtual void OnRaceCarFinished();
    virtual void OnGameOwnerChanged(); virtual void ClearUpCrash(); virtual void PlayerCarShouldResetAtFrontOfPack(); virtual void CarsBecomeFragileAfterBeingSlammed();
    virtual void GetOfflineGameModeType(); virtual void GetOnlineGameModeType(); virtual void IsTurnBased(); virtual void IsCooperative();
    virtual void IsCrashBattle(); virtual void IsCrashIntroPlaying(); virtual void UseCrashBattleScoring(); virtual void GetBoostEarnScale();
    virtual bool IsSet();               // slot 44 (+0xB0)
};

// Camera-flow state ids that drive the listener from the flow's pose.
static const CgsID kFlowIdA = 0xBA38E6DCF8C737FFui64;           // "S_PCINTRO___"
static const CgsID kFlowIdB = 0xBA38E82B9CC11F7Fui64;           // "S_PCREPLAY__"
static const CgsID kCameraStateOutro = 0xBA38E7C8878337FFui64;           // "S_PCOUTRO___"
static const CgsID kCameraStateCrashMode = 0xBA38E5FB73BF9888ui64;           // "S_PCCRASHMOD"
static const CgsID kCameraStateCrash = 0xBA38E5FB73BFF1FFui64;           // "S_PCCRASH___"
static const CgsID kNoStateId = 0x6D6123044330FCCFui64;        // "FSM_NOSTATE_"

// The orientation and the position of the flow's camera.
#define FLOW_QUAT(f) (*(CQuat *)&((CCamOut *)(f)->m_context)->quat)
#define FLOW_POS(f)  (((CCamOut *)(f)->m_context)->pos)

// FUNCTION: 0x0013fb30
// Places the 3D-audio listener: from the camera flow's pose while it plays a fixed camera, else
// behind the player's car. The step along row[1] must be added in each arm.
void CB3SoundListener::Update()
{
    CB3PlayerCameraManager *flow = m_flow;
    if (!flow || !g_worldReady || !*(const unsigned __int64 *)&g_raceState.trackIdLo)
        return;
    CState *state = flow->m_current;
    CgsID id;
    bool pose = false;
    if (!state) {
        id = kNoStateId;
    } else {
        id = state->m_id;
        if (id == kFlowIdA || id == kFlowIdB || id == kCameraStateOutro)
            pose = true;
        else if (id == kCameraStateCrashMode) {
            if (g_game.IsCrashMode())
                pose = true;
        } else if (id == kCameraStateCrash)
            pose = true;
    }
    CVec4 pos;
    CMatrix local;
    CMatrix *m;
    float time;
    if (pose || g_crashSceneActive) {
        local = FLOW_QUAT(flow).ToMatrix();
        m = &local;
        pos.v = _mm_sub_ps(FLOW_POS(flow).v, local.row[2].v);
        m_followsCamera = true;
        time = m_flow->m_time;
        if (id == kCameraStateOutro && ((CSessionSlots *)((CStageBase *)g_session)->mode)->IsSet()) {
            pos.y = m_outroRise + pos.y;
            if (krListenerMaxHeight > pos.y)
                m_outroRise = m_outroRise + 1.0f;
        }
    } else {
        CCarEntity *car = (CCarEntity *)g_slotCars[m_slot].car;   // TODO(header): CSlotCar vs CCarEntity
        pos = car->GetPosition();
        if (((CSlotCar *)car)->crashed) {
            local = FLOW_QUAT(flow).ToMatrix();
            m = &local;
            pos -= local.row[2];
            pos += local.row[1] * 2.0f;   // 0x3B1688
        } else {
            m = car->m_matrix;
            pos -= m->row[2];
            pos += m->row[1] * 2.0f;
        }
        m_followsCamera = false;
        time = g_audioTime;
    }
    CListenerRef *ref = (CListenerRef *)this;
    ref->SetAt((const CVec3f *)&m->row[2]);
    ref->SetUpVector((const CVec3f *)&m->row[1]);
    ref->Update((const CVec3f *)&pos, time);
}
#include "core/startvalue.h"
