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
#include "audio/carscrape.h"
#include "core/conv.h"
#include "core/maths.h"
#include "core/assign.h"
#include "core/valuedb.h"
#include "audio/soundmgr.h"
#include "world/entitymgr.h"            // g_worldTime
#include "vehicle/carentity.h"
#include "game/b3game.h"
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
#include "audio/engineemitter.h"
#include "cg1/audioengine.h"
#include "vehicle/snapshotbuffer.h"       // g_session
#include "game/eventrequest.h"           // g_carViewer
#include "app/feloader.h"                // g_frontEnd
#include "gamemodes/onlinemodeglobals.h" // g_firstPlayerCar, g_raceClockHeld
#include "frontend/carview.h"            // g_feShowCars
#include "net/netsession.h"             // g_menuFlow.m_current, g_netSession

// The file's own constants, in the game's order.
const float krDopplerFactor     = 1.0f;     // the Doppler factor outside crash events
const float krListenerMaxHeight = 500.0f;

// Sets the Doppler factor of the sound hardware's listener and marks it changed. The word of flags must be read and written
// through volatile.
static __forceinline void SetListenerDoppler(float factor)
{
    CurrentListener()->m_dopplerFactor = factor;
    *(MATCH_VOLATILE unsigned int *)&CurrentListener()->m_flags70 |= 0x20;
}

// FUNCTION: 0x0013fa60 ?Reset@CB3SoundListener@@UAE_NH@Z
// Sets the listener's velocity to zero and binds it to a local player (his cameras and car only when a track is chosen).
// Switches the Doppler effect of the 3D sounds off for a crash event and on for everything else.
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
        SetListenerDoppler(krDopplerFactor);
    else
        SetListenerDoppler(0.0f);
    m_outroRise = 0.0f;
    return true;
}

// Camera-flow state ids that drive the listener from the flow's pose.
static const CgsID kCameraStateIntro = 0xBA38E6DCF8C737FFui64;           // "S_PCINTRO___"
static const CgsID kCameraStateReplay = 0xBA38E82B9CC11F7Fui64;           // "S_PCREPLAY__"
static const CgsID kCameraStateOutro = 0xBA38E7C8878337FFui64;           // "S_PCOUTRO___"
static const CgsID kCameraStateCrashMode = 0xBA38E5FB73BF9888ui64;           // "S_PCCRASHMOD"
static const CgsID kCameraStateCrash = 0xBA38E5FB73BFF1FFui64;           // "S_PCCRASH___"
static const CgsID kNoStateId = 0x6D6123044330FCCFui64;        // "FSM_NOSTATE_"

// The orientation and the position of the flow's camera.
#define FLOW_QUAT(f) (*(CQuat *)&((CCamOut *)(f)->m_context)->quat)
#define FLOW_POS(f)  (((CCamOut *)(f)->m_context)->pos)

// FUNCTION: 0x0013fb30
// Places the 3D-audio listener: 1 m behind the camera in an intro, crash, replay or outro, else 1 m behind the middle of the
// player's car and 2 m above it, facing as the car does (as the camera does, once the car has crashed). In the outro of Road Rage
// it rises by 1 m a frame until it is 500 m high, so that the race fades away. The step along row[1] must be added in each arm.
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
        if (id == kCameraStateIntro || id == kCameraStateReplay || id == kCameraStateOutro)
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
        if (id == kCameraStateOutro && g_session->mode->IsRoadRage()) {
            pos.y = m_outroRise + pos.y;
            if (krListenerMaxHeight > pos.y)
                m_outroRise = m_outroRise + 1.0f;
        }
    } else {
        CCarEntity *car = g_slotCars[m_slot].car;
        pos = car->GetPosition();
        if (car->m_crashed) {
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
