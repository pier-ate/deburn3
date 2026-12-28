// Shakes and sways the camera (vtable 0x3AA118): each mode adds up some decaying sine waves and turns and shifts the pose of
// the current camera by them.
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
    m_04 = false;
    m_owner = 0;
    m_mode = 2;
    m_clockKind = 0;
}

// FUNCTION: 0x0015b690 ?Start@CB3BehaviourEffect@@
void CB3BehaviourEffect::Start(int mode, int a)
{
    CB3PlayerCameraManager *owner = m_owner;
    m_mode = mode;
    m_clockKind = a;
    if (owner->m_live)
        owner->m_states[15]->Enter(owner->m_context);   // the shake's own sub-state
    owner->m_flags |= 0x8000;
}

// FUNCTION: 0x0015b6d0 ?Begin@CB3BehaviourEffect@@
bool CB3BehaviourEffect::Begin(float t)
{
    m_time = 0.0f;
    switch (m_mode) {
    case 0:
        m_duration = g_blendFrom0;
        m_strength = 1.0f;
        break;
    case 1:
        m_duration = g_blendWaves[2].m_duration;            // the shake ends with its longest wave
        m_strength = 1.0f;
        break;
    case 2:
        m_duration = -1.0f;
        m_strength = 0.0f;
        return true;
    case 3:
        m_duration = g_blendWaves[6].m_duration;
        m_strength = 1.0f;
        break;
    }
    return true;
}

// FUNCTION: 0x0015b750 ?Update@CB3BehaviourEffect@@
// Advances the shake's clock (frame time, or real time without the slow motion with m_clockKind 1), leaves the flow's
// sub-state 15 once the shake is over, otherwise sums the wave values of the current mode into three
// turn angles and a shift, scales them by m_strength, builds the turn matrix about its own axes and applies it
// to the object's pose. A sixth value is added to m_fov, the camera's field of view.
// Must stay: the order of the locals and of the products with m_strength, shiftZ as a new local, and every matrix product through r.
void CB3BehaviourEffect::Update(CFlowPoseObj *obj, float dt)
{
    float a14 = 0.0f;
    float a28 = 0.0f;
    float a20 = 0.0f;
    float a24 = 0.0f;
    float a18 = 0.0f;
    float a1c = 0.0f;
    if (m_clockKind == 0) {
        m_time = dt + m_time;
    } else if (m_clockKind == 1) {
        dt = (float)g_lastStepFrames * g_timeStep;
        m_time = dt + m_time;
    }
    if (m_mode != 2 && m_time >= m_duration) {
        ((CB3PlayerCameraManager *)m_owner)->LeaveSubState(0xF);
        return;
    }
    switch (m_mode) {
    case 0:
        a14 = BlendWaveValue(&g_blendWaves[0], m_time);
        a28 = BlendWaveValue(&g_blendWaves[1], m_time);
        a20 = BlendWaveValue(&g_blendWavesB[0], m_time);
        a24 = BlendWaveValue(&g_blendWavesB[1], m_time);
        a1c = BlendWaveValue(&g_blendWavesB[2], m_time);
        break;
    case 1:
        a1c = BlendWaveValue(&g_blendWaves[2], m_time);
        break;
    case 2:
        a14 = BlendWaveValue(&g_blendWaves[3], m_time);
        a20 = BlendWaveValue(&g_blendWaves[4], m_time);
        a18 = BlendWaveValue(&g_blendWaves[5], m_time);
        break;
    case 3:
        a28 = BlendWaveValue(&g_blendWaves[7], m_time);
        a18 = BlendWaveValue(&g_blendWaves[6], m_time);
        break;
    }
    float rx = m_strength * a14;
    float ry = m_strength * 0.0f;
    float rz = m_strength * a28;
    a20 *= m_strength;
    a24 *= m_strength;
    float shiftZ = m_strength * a18;
    a1c *= m_strength;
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
    m.row[3].x = a20;
    m.row[3].y = a24;
    m.row[3].z = shiftZ;
    CMatrix q;
    q = obj->m_pose.ToMatrix();
    CMatrix r = m * q;
    q = r;
    obj->m_fov += a1c;
    obj->m_pose.FromMatrix(q);
}

// FUNCTION: 0x0015bc50
// sin(pi f t), scaled by an amplitude that decays to 0 over m_duration and optionally modulated
// by a second sine; 0 before m_start.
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
CBlendWave g_blendWaves[8] = {                           // 0x003F7140
    { 0.0f, 0.5f, 7.0f, 6.0f, 17.0f, 1.0f }, { 0.1f, 0.4f, 12.0f, 3.0f, 17.0f, 1.0f }, { 0.0f, 0.25f, 60.0f, 8.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.25f, 57.0f, 23.0f, 0.0f }, { 0.0f, 0.0f, 0.01f, 23.0f, 27.0f, 0.0f },
    { 0.0f, 0.0f, 0.01f, 7.0f, 23.0f, 0.0f }, { 0.0f, 1.0f, -1.0f, 1.0f, 0.0f, 3.0f }, { 0.0f, 1.0f, 1.0f, 53.0f, 27.0f, 1.0f },
};
float g_blendFrom0 = 0.5f;                               // 0x003F7200
CBlendWave g_blendWavesB[3] = { 0 };                     // 0x004A1DDC
// ==== end of data ====
