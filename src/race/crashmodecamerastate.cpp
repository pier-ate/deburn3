// CB3PlayerCameraStateCrashMode: the state of a player's camera while the crash camera (CB3CrashCameraDirector, crashcamera.cpp)
// shows a crash. Also StartAftermathCamera for split screen.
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
#include "game/eventrequest.h"          // g_special
#include "render/graphicsmgr.h"         // g_graphicsManager.SetView 0x2F380 (StartAftermathCamera)
#include "gamemodes/memorytable.h"

// CB3Game +0x2E210 (include/game/b3game.h).
#define g_raceFrameTime IN_OBJECT(g_game, 0x2e210, float *)  // 0x004D53B0

// How many cars each player's crash has set off: g_flowRecords[0 and 1].m_numCrashed (race/flowrecord.h).
#define g_numCrashed0 IN_OBJECT(g_world, 0x129d48, int *)  // 0x00738748
#define g_numCrashed1 IN_OBJECT(g_world, 0x12ad98, int *)  // 0x00739798

// FUNCTION: 0x00167ec0
// The end of a crash event: starts the camera's flight over the wrecks. In split screen only for the player whose crash has set off
// more cars (the second player if both have as many), whose view then is the one shown; the other player's cameras go to rest.
void StartAftermathCamera()
{
    if (g_session && g_session == &g_special) {
        int lead = g_numCrashed0 <= g_numCrashed1;
        ((CStateMachine *)&g_playerFlows[lead])->Notify(CAMEVENT_AFTERMATH, 0);
        ((CStateMachine *)&g_playerFlows[lead != 1])->Notify(CAMEVENT_INACTIVE, 0);
        g_graphicsManager.SetView(lead);    // 0x2F380
        return;
    }
    ((CStateMachine *)&g_playerFlows[0])->Notify(CAMEVENT_AFTERMATH, 0);
}
extern CB3World g_world;                  // 0x0060EA00
#include "game/locks.h"
#include "camera/cameratuning.h"
#include "audio/musicstream.h"  // g_memoryManager.mode
#include "core/vec4.h"
#include <string.h>
extern bool          g_afterClipLoaded; // 0x0047A130 the after clip loaded
#include "camera/flowblend.h"           // CB3BehaviourEffect::Start 0x15B690

// CB3PlayerCameraStateCrashMode (vtable 0x003A9510). CVehicle::StartCrashing (vehicle/playercarphysics.cpp) sends the event that
// leads here, for every crash of a player and not only in the crash mode. Entering it starts the crash camera and
// the list of cars worth showing (g_flowRecords), each update runs the camera, and a notification leads to one of the
// other camera states.
#include "race/flowstates.h"

// Re-arms the flow's crash camera director: clears its counters and clocks and marks it live.
static inline void FlowPartArm(CB3CrashCameraDirector *part)
{
    part->m_numShots = 0;
    part->m_shotState = 0;
    part->m_insideVehicle = false;
    part->m_replay = false;
    part->m_elapsed = 0.0f;
    part->m_timeLeft = 0.0f;
    part->m_active = true;
}

// FUNCTION: 0x00167f50
void CB3PlayerCameraStateCrashMode::OnMessage(int msg, int context, int a, int b)
{
    CB3PlayerCameraManager *flow = (CB3PlayerCameraManager *)context;
    CStateMachine *sm = (CStateMachine *)context;
    switch (msg) {
    case STATEMSG_ENTER:
        FlowPartArm((CB3CrashCameraDirector *)&flow->m_part);
        g_flowRecords[flow->m_index].Begin((CCarEntity *)b);
        return;
    case STATEMSG_UPDATE:
        if (flow->m_part.m_active)
            ((CB3CrashCameraDirector *)&flow->m_part)->Update(g_raceFrameTime);
        return;
    case STATEMSG_NOTIFY:
        switch (a) {
        case CAMEVENT_INACTIVE:
            sm->SetState(CAMSTATE_INACTIVE, 0);
            return;
        case CAMEVENT_IN_GAME:
            sm->SetState(CAMSTATE_IN_GAME, 0);
            return;
        case CAMEVENT_OUTRO:
            sm->SetState(CAMSTATE_OUTRO, 0);
            return;
        case CAMEVENT_REPLAY:
            sm->SetState(CAMSTATE_REPLAY, 0);
            return;
        case CAMEVENT_EDITOR:
            sm->SetState(CAMSTATE_EDITOR, b);
            return;
        case CAMEVENT_AFTERMATH:
            if (g_afterClipLoaded) {
                flow->SetActiveBehaviour(CAMVIEW_AFTERMATH);
                flow->m_part.Reset();
            }
            return;
        case CAMEVENT_INTRO:
            sm->SetState(CAMSTATE_INTRO, b);
            return;
        case 0x19:                      // the tally of a crash event begins (resulttally.cpp): a still view of the largest group of wrecks
            ((CB3CrashCameraDirector *)&flow->m_part)->Start(true);
            return;
        case CAMEVENT_CRASHBREAKER:
            ((CB3BehaviourEffect *)flow->m_shake)->Start(SHAKE_CRASHBREAKER, SHAKECLOCK_REAL);
            return;
        }
        return;
    case STATEMSG_LEAVE:
        flow->m_flags = 0;
        flow->m_part.Reset();
        g_flowRecords[flow->m_index].Clear();
        return;
    }
}
#include "game/b3game.h"        // g_gameRunning (0x4A4B90)
#include "game/input.h"         // g_timeStep (0x4AE1FC)
#include "camera/cameratuning.h"    // AcquireSlot 0x160690
#include "camera/players.h"         // CB3BehaviourFlyAround::Init 0x15BFF0
#include "cg1/viewcamera.h"         // CViewCamera::m_target
extern bool g_afterClipLoaded;
