// A player's camera state (vtable 0x3A9C3C, race/playerflow.h): before the start of an event ("intro"). Crash events begin with a camera
// move over the junction, from the clip Data\Intro.kfs that PrepareCameraBuffer (playerflow.cpp) has loaded; their modes set
// g_crashSceneActive for it. The online Crash Party does not, so there, as in all other events, the camera just stands behind the car.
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
#include "core/consts/distances.h"
#include "core/inobject.h"
#include "cg1/statemachine.h"
#include "race/playerflow.h"
#include "core/conv.h"

// The file's own constant. Do not rename it: the name decides where the derived one lies in memory.
const float krReplayTimeScale = 0.5f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants458(float r) { return r * krReplayTimeScale; }

#define g_crashSceneActive IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80
extern bool g_introClipLoaded;             // 0x0047A132
extern int  g_cameraBuffer;         // 0x0047A134

static const CgsID kCameraStateInactive = CAMSTATE_INACTIVE;
static const CgsID kCameraStateRollingStart      = CAMSTATE_ROLLING_START;
static const CgsID kCameraStateInGame      = CAMSTATE_IN_GAME;
static const CgsID kCameraStateReplay      = CAMSTATE_REPLAY;
static const CgsID kCameraStateEditor      = CAMSTATE_EDITOR;

#include "race/flowstates.h"     // CB3PlayerCameraStateIntro

// FUNCTION: 0x00168a40
// Begins the move on entry, turns the notify codes into other states, and keeps the intro's camera moving.
void CB3PlayerCameraStateIntro::OnMessage(int msg, int context, int a, int b)
{
    CONV_STACK_THIS();
    CB3PlayerCameraManager *flow = (CB3PlayerCameraManager *)context;
    switch (msg) {
    case STATEMSG_ENTER:
        Begin(flow);
        break;
    case STATEMSG_NOTIFY:
        switch (a) {
        case CAMEVENT_IN_GAME:
            flow->SetState(kCameraStateInGame, 0);
            break;
        case CAMEVENT_INTRO:
            Begin(flow);
            break;
        case CAMEVENT_ROLLING_START:
            flow->SetState(kCameraStateRollingStart, 0);
            break;
        case CAMEVENT_REPLAY:
            flow->SetState(kCameraStateReplay, 0);
            break;
        case CAMEVENT_EDITOR:
            flow->SetState(kCameraStateEditor, b);
            break;
        case CAMEVENT_INACTIVE:
            flow->SetState(kCameraStateInactive, b);
            break;
        }
        break;
    case STATEMSG_UPDATE:
        if (g_crashSceneActive && g_introClipLoaded)
            flow->m_camera.Update();
        break;
    case STATEMSG_LEAVE:
        flow->m_introRunning = false;
        break;
    }
}

// FUNCTION: 0x00168b80
// Starts the camera move of a crash event (up to 50 keys, by time) if its clip is loaded, otherwise the view behind the car. Without
// the move there is no key to end the intro: m_introRunning stays set until another state is entered.
void CB3PlayerCameraStateIntro::Begin(CB3PlayerCameraManager *flow)
{
    if (g_crashSceneActive && g_introClipLoaded) {
        CFlowCamera camera;
        camera.keyTable = g_cameraBuffer + 0x340;
        camera.numKeys = 50;
        camera.mode = CAMTRACK_BY_TIME;
        camera.active = true;
        flow->m_camera = camera;
        flow->m_camera.Start();
    } else {
        flow->SetActiveBehaviour(CAMVIEW_BEHIND);
    }
    flow->m_introRunning = true;
}
