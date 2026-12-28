// A player's camera state (vtable 0x3A9D4C), one of the states of the per-player owners at g_game+0x28980 (race/playerflow.h),
// installed by 0x15900 at owner+0x100. It remembers which state to go to next and switches
// there when notified with 0x17.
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

static const CgsID kNextDefault = 0xBA38E6DC828A38A1ui64;
static const CgsID kNext0F      = 0xBA38E6DCF8C737FFui64;
static const CgsID kNext11      = 0xBA38E6DCA6D42A7Fui64;
static const CgsID kNext14      = 0xBA38E82B9CC11F7Fui64;

// FUNCTION: 0x001682a0
void CB3PlayerCameraStateInactive::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_ENTER: {
        // a = the previous state: return to it later, or to the default.
        CState *prev = (CState *)a;
        if (!prev)
            m_next = kNextDefault;
        else
            m_next = prev->m_id;
        break;
    }
    case STATEMSG_NOTIFY:
        switch (a) {
        case CAMEVENT_INTRO:
            m_next = kNext0F;
            break;
        case CAMEVENT_IN_GAME:
            m_next = kNext11;
            break;
        case CAMEVENT_REPLAY:
            m_next = kNext14;
            break;
        case CAMEVENT_WORLD_READY:
            ((CStateMachine *)context)->SetState(m_next, 0);
            break;
        }
        break;
    }
}
