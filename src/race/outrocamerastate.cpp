// A player's camera state (vtable 0x3AA0DC, race/playerflow.h) that watches the player's own racer: the end of an event, when the
// player has finished (the game modes send CAMEVENT_OUTRO).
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
#include "cg1/statemachine.h"
#include "race/playerflow.h"
#include "core/conv.h"

static const CgsID kCameraStateInactive = CAMSTATE_INACTIVE;
static const CgsID kCameraStateIntro      = CAMSTATE_INTRO;
static const CgsID kCameraStateInGame      = CAMSTATE_IN_GAME;
static const CgsID kCameraStateReplay      = CAMSTATE_REPLAY;
static const CgsID kCameraStateEditor      = CAMSTATE_EDITOR;

#include "race/flowstates.h"     // CB3PlayerCameraStateOutro

// FUNCTION: 0x00168bf0
// Watches the player's own racer from a place ahead on the road (m_trackSideMode 1: the camera stands still and looks back along the
// road, it does not turn after the car), and goes to the state that an event asks for (the order of the inner cases must stay; jump
// table 0x168CC0).
void CB3PlayerCameraStateOutro::OnMessage(int msg, int context, int a, int b)
{
    unsigned code = msg;    // must be switched on as unsigned
    CB3PlayerCameraManager *flow = (CB3PlayerCameraManager *)context;
    switch (code) {
    case STATEMSG_ENTER: {
        flow->m_trackSideMode = 1;
        int racer = flow->m_racer;
        flow->m_trackSideRacer = flow->m_trackSideRacer = racer;     // ONLY-MATCHING: stored twice
        flow->SetActiveBehaviour(CAMVIEW_ROADSIDE);
        break;
    }
    case STATEMSG_NOTIFY:
        switch (a) {
        case CAMEVENT_INTRO:
            flow->SetState(kCameraStateIntro, 0);
            break;
        case CAMEVENT_INACTIVE:
            flow->SetState(kCameraStateInactive, 0);
            break;
        case CAMEVENT_REPLAY:
            flow->SetState(kCameraStateReplay, 0);
            break;
        case CAMEVENT_IN_GAME:
            flow->SetState(kCameraStateInGame, 0);
            break;
        case CAMEVENT_EDITOR:
            flow->SetState(kCameraStateEditor, b);
            break;
        }
        break;
    }
}
