// A player's camera state (vtable 0x3A9D4C, race/playerflow.h): the one of rest, in which a player's cameras begin and end. While the
// world is loaded it remembers which state is to come next, and it goes there on CAMEVENT_WORLD_READY.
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
#include "cg1/statemachine.h"

#include "race/flowstates.h"     // CB3PlayerCameraStateInactive
#include "race/playerflow.h"     // ECameraEvent

// A mode's Prepare sends its CAMEVENT_INTRO (or a replay its CAMEVENT_REPLAY) while the track is still loading; PreparePlayerCamera
// (playerflow.cpp) sends CAMEVENT_WORLD_READY when it is there.
// FUNCTION: 0x001682a0
void CB3PlayerCameraStateInactive::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_ENTER: {
        // a = the state before, to which it returns unless an event names another one.
        CState *prev = (CState *)a;
        if (!prev)
            m_next = CAMSTATE_INACTIVE;
        else
            m_next = prev->m_id;
        break;
    }
    case STATEMSG_NOTIFY:
        switch (a) {
        case CAMEVENT_INTRO:
            m_next = CAMSTATE_INTRO;
            break;
        case CAMEVENT_IN_GAME:
            m_next = CAMSTATE_IN_GAME;
            break;
        case CAMEVENT_REPLAY:
            m_next = CAMSTATE_REPLAY;
            break;
        case CAMEVENT_WORLD_READY:
            ((CStateMachine *)context)->SetState(m_next, 0);
            break;
        }
        break;
    }
}
