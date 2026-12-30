// Shakes the camera (vtable 0x3AA118): each kind of shake adds up some sine waves (those of the crashbreaker and the
// boost die away) and turns and shifts the pose of the current camera by them. The states of the player's camera start it: on a crashbreaker
// (race/crashmodecamerastate.cpp), and for a picture of a signature takedown and when the boost comes on (race/incamerastate.cpp).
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
#include <math.h>
#include "camera/flowblend.h"
#include "core/maths.h"
#include "core/rdataconst.h"
#include "audio/soundmgr.h"
#include "race/playerflow.h"

// FUNCTION: 0x0015b670 ?Reset@CB3BehaviourEffect@@
void CB3BehaviourEffect::Reset()
{
    m_posed = false;
    m_owner = 0;
    m_mode = SHAKE_TREMBLE;
    m_clockKind = SHAKECLOCK_GAME;
}

// FUNCTION: 0x0015b690 ?Start@CB3BehaviourEffect@@
// Starts a shake (SHAKE_, SHAKECLOCK_) on top of the current camera; a running one begins again.
void CB3BehaviourEffect::Start(int mode, int clock)
{
    CB3PlayerCameraManager *owner = m_owner;
    m_mode = mode;
    m_clockKind = clock;
    if (owner->m_live)
        owner->m_states[CAMVIEW_SHAKE]->Enter(owner->m_context);
    owner->m_flags |= 1 << CAMVIEW_SHAKE;
}

// FUNCTION: 0x0015b6d0 ?Begin@CB3BehaviourEffect@@
// Sets how long the shake lasts. For a boost the caller then sets m_strength again, by the boost's own strength.
bool CB3BehaviourEffect::Begin(float t)
{
    m_time = 0.0f;
    switch (m_mode) {
    case SHAKE_CRASHBREAKER:
        m_duration = g_crashbreakerShakeTime;
        m_strength = 1.0f;
        break;
    case SHAKE_PICTURE:
        m_duration = g_blendWaves[2].m_duration;            // the shake ends with its only wave
        m_strength = 1.0f;
        break;
    case SHAKE_TREMBLE:
        m_duration = -1.0f;
        m_strength = 0.0f;
        return true;
    case SHAKE_BOOST:
        m_duration = g_blendWaves[6].m_duration;
        m_strength = 1.0f;
        break;
    }
    return true;
}

// FUNCTION: 0x0015b750 ?Update@CB3BehaviourEffect@@
// Moves the shake on by a frame and adds it to the pose of the current camera, until its time is over.
// Must stay: the order of the locals and of the products with m_strength, shiftZ as a new local, and every matrix product through r.
void CB3BehaviourEffect::Update(CFlowPoseObj *obj, float dt)
{
    float tilt = 0.0f;                  // degrees, up and down
    float roll = 0.0f;
    float shiftX = 0.0f;
    float shiftY = 0.0f;
    float forward = 0.0f;
    float fovChange = 0.0f;
    // The clock; at the end the shake switches itself off.
    if (m_clockKind == SHAKECLOCK_GAME) {
        m_time = dt + m_time;
    } else if (m_clockKind == SHAKECLOCK_REAL) {
        dt = (float)g_lastStepFrames * g_timeStep;
        m_time = dt + m_time;
    }
    if (m_mode != SHAKE_TREMBLE && m_time >= m_duration) {
        ((CB3PlayerCameraManager *)m_owner)->LeaveSubState(CAMVIEW_SHAKE);
        return;
    }
    // What each kind of shake moves.
    switch (m_mode) {
    case SHAKE_CRASHBREAKER:
        tilt = BlendWaveValue(&g_blendWaves[0], m_time);
        roll = BlendWaveValue(&g_blendWaves[1], m_time);
        shiftX = BlendWaveValue(&g_crashbreakerShiftXWave, m_time);
        shiftY = BlendWaveValue(&g_crashbreakerShiftYWave, m_time);
        fovChange = BlendWaveValue(&g_crashbreakerFovWave, m_time);
        break;
    case SHAKE_PICTURE:
        fovChange = BlendWaveValue(&g_blendWaves[2], m_time);
        break;
    case SHAKE_TREMBLE:
        tilt = BlendWaveValue(&g_blendWaves[3], m_time);
        shiftX = BlendWaveValue(&g_blendWaves[4], m_time);
        forward = BlendWaveValue(&g_blendWaves[5], m_time);
        break;
    case SHAKE_BOOST:
        roll = BlendWaveValue(&g_blendWaves[7], m_time);
        forward = BlendWaveValue(&g_blendWaves[6], m_time);
        break;
    }
    float rx = m_strength * tilt;
    float ry = m_strength * 0.0f;
    float rz = m_strength * roll;
    shiftX *= m_strength;
    shiftY *= m_strength;
    float shiftZ = m_strength * forward;
    fovChange *= m_strength;
    // The turns and the shift as a matrix, put in front of the camera's own.
    CMatrix m;
    m.row[0] = g_vecX;
    m.row[1] = g_vecY;
    m.row[2] = g_vecZ;
    m.row[3] = g_vecOrigin;
    CMatrix rot;
    if (rz != 0.0f) {
        rot = CMatrix::Rotation(m.row[2], rz);
        CMatrix r = m * rot;
        m = r;
    }
    if (ry != 0.0f) {
        rot = CMatrix::Rotation(m.row[1], ry);
        CMatrix r = m * rot;
        m = r;
    }
    if (rx != 0.0f) {
        rot = CMatrix::Rotation(m.row[0], rx);
        CMatrix r = m * rot;
        m = r;
    }
    m.row[3].x = shiftX;
    m.row[3].y = shiftY;
    m.row[3].z = shiftZ;
    CMatrix pose;
    pose = obj->m_pose.ToMatrix();
    CMatrix r = m * pose;
    pose = r;
    obj->m_fov += fovChange;
    obj->m_pose.FromMatrix(pose);
}

// FUNCTION: 0x0015bc50
// sin(pi f t) times an amplitude and, if m_freq2 is set, times a second sine; 0 before m_start. The amplitude falls to 0 over
// m_duration, by the power m_decayPower of the time left; it stays the same if either of the two is 0.
float BlendWaveValue(const CBlendWave *wave, float t)
{
    if (wave->m_start > t)
        return 0.0f;
    float amplitude;
    if (wave->m_duration > 0.0f)
        amplitude = pow(1.0f - (t - wave->m_start) / wave->m_duration, wave->m_decayPower) * wave->m_amplitude;
    else
        amplitude = wave->m_amplitude;
    float value = Sin(wave->m_freq * t * kPiRadians) * amplitude;
    if (wave->m_freq2 != 0.0f)
        value = Sin(wave->m_freq2 * t * kPiRadians) * value;
    return value;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// The waves by their use in Update: 0 and 1 the crashbreaker's tilt and roll, 2 a picture's field of view, 3 to 5 the tremble's tilt,
// sideways and forward shift, 6 and 7 the boost's forward shift and roll. The crashbreaker's shifts and field of view are three
// objects of their own (an array of 0x48 bytes would stand on a multiple of 8): all zero, so they do nothing.
CBlendWave g_blendWaves[8] = {                           // 0x003F7140
    { 0.0f, 0.5f, 7.0f, 6.0f, 17.0f, 1.0f }, { 0.1f, 0.4f, 12.0f, 3.0f, 17.0f, 1.0f }, { 0.0f, 0.25f, 60.0f, 8.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.25f, 57.0f, 23.0f, 0.0f }, { 0.0f, 0.0f, 0.01f, 23.0f, 27.0f, 0.0f },
    { 0.0f, 0.0f, 0.01f, 7.0f, 23.0f, 0.0f }, { 0.0f, 1.0f, -1.0f, 1.0f, 0.0f, 3.0f }, { 0.0f, 1.0f, 1.0f, 53.0f, 27.0f, 1.0f },
};
float g_crashbreakerShakeTime = 0.5f;                               // 0x003F7200
int g_unknown4A1DD4[2] = { 0 };                          // 0x004A1DD4 nothing touches it
CBlendWave g_crashbreakerShiftXWave = { 0 };             // 0x004A1DDC
CBlendWave g_crashbreakerShiftYWave = { 0 };             // 0x004A1DF4
CBlendWave g_crashbreakerFovWave = { 0 };                // 0x004A1E0C
// ==== end of data ====
