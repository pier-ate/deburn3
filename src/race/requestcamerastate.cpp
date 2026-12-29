// A player's camera state (vtable 0x3A9044, race/playerflow.h) that plays one given camera request.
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

#include "race/flowstates.h"     // CB3PlayerCameraStatePlayer

// FUNCTION: 0x00168cf0
// Plays the camera track passed in b (a CFlowCamera) until CAMEVENT_INACTIVE ends it. No caller that enters this state
// (CAMSTATE_PLAYER) is known. An update has a = 0, so falling through to the notify's test does nothing.
void CB3PlayerCameraStatePlayer::OnMessage(int msg, int context, int a, int b)
{
    CB3PlayerCameraManager *flow = (CB3PlayerCameraManager *)context;
    switch (msg) {
    case STATEMSG_ENTER:
        flow->m_camera = *(const CFlowCamera *)b;
        flow->m_camera.Start();
        break;
    case STATEMSG_UPDATE:
        flow->m_camera.Update();
        // fall through
    case STATEMSG_NOTIFY:
        if (a == CAMEVENT_INACTIVE)
            flow->SetState(kCameraStateInactive, b);
        break;
    }
}
