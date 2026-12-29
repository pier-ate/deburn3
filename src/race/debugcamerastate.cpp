// CB3PlayerCameraStateDebug, a state of a player's camera (vtable 0x003AA0D8): the developers' free camera, which remembers the state to go back to.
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
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/inobject.h"
#include "race/playerflow.h"
#include "game/racers.h"
#include "core/rdataconst.h"
#include "vehicle/entitytable.h"
#include "race/flowrecord.h"
#include "core/conv.h"
#include "app/racetask.h"
#include "render/graphicsmgr.h"         // g_graphicsManager.SetView 0x2F380 (StartAftermathCamera)
#include "gamemodes/memorymanagerxbox.h"
#include "game/memoryblock.h"
#include "camera/cameratuning.h"
#include "audio/musicstream.h"  // g_memoryManager.mode
#include "core/vec4.h"
#include <string.h>

#include "race/flowstates.h"

// Shows the free camera. The view button goes back to the state before, a new state of the race changes which one that is, and 24
// (nothing sends it) lets the free camera circle round its car. Nothing found enters this state: the game's code has no
// SetState with CAMSTATE_DEBUG.
// FUNCTION: 0x00168170
void CB3PlayerCameraStateDebug::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_ENTER:
        m_prevId = ((CState *)a)->m_id;
        ((CB3PlayerCameraManager *)context)->SetActiveBehaviour(CAMVIEW_FREE);
        return;
    case STATEMSG_NOTIFY:
        switch (a) {
        case CAMEVENT_CHANGE_VIEW:
            ((CStateMachine *)context)->Notify(CAMEVENT_LEAVE_DEBUG, 0);
            return;
        case CAMEVENT_LEAVE_DEBUG:
            ((CStateMachine *)context)->SetState(m_prevId, 0);
            return;
        case CAMEVENT_INTRO:
            m_prevId = CAMSTATE_INTRO;
            return;
        case CAMEVENT_IN_GAME:
            m_prevId = CAMSTATE_IN_GAME;
            return;
        case CAMEVENT_ORBIT:
            ((CB3PlayerCameraManager *)context)->m_flyAutoOrbit = true;
            ((CB3PlayerCameraManager *)context)->m_flyOrbitAngle = 0.0f;
            return;
        }
        return;
    }
}
#include "camera/flowblend.h"           // CB3BehaviourEffect::Start 0x15B690
#include "game/b3game.h"        // g_gameRunning (0x4A4B90)
#include "game/input.h"         // g_timeStep (0x4AE1FC)
#include "camera/cameratuning.h"    // AcquireSlot 0x160690
#include "camera/flyaroundcamera.h" // CB3BehaviourFlyAround::Init 0x15BFF0
#include "cg1/viewcamera.h"         // CViewCamera::m_target
