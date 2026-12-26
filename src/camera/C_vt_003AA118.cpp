// A player-flow blend object (config/tu_split.csv tu 443, 0x15B670-0x15BD10, vtable 0x3AA118).
// Placeholder names.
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
#include "core/rdataconst.h"            // g_k39BF24
#include "audio/soundmgr.h"
#include "race/playerflow.h"

// FUNCTION: 0x0015b670 ?Reset@C_vt_003AA118@@
void C_vt_003AA118::Reset()
{
    m_04 = false;
    m_owner = 0;
    m_mode = 2;
    m_1C = 0;
}

// FUNCTION: 0x0015b690 ?Start@C_vt_003AA118@@
void C_vt_003AA118::Start(int mode, int a)
{
    SFlowView *owner = m_owner;
    m_mode = mode;
    m_1C = a;
    if (owner->m_C44)
        owner->m_2DC->Notify(owner->m_250);
    owner->m_flags |= 0x8000;
}

// FUNCTION: 0x0015b6d0 ?Begin@C_vt_003AA118@@
bool C_vt_003AA118::Begin(float t)
{
    m_0C = 0.0f;
    switch (m_mode) {
    case 0:
        m_from = g_blendFrom0;
        m_to = 1.0f;
        break;
    case 1:
        m_from = g_blendFrom1;
        m_to = 1.0f;
        break;
    case 2:
        m_from = -1.0f;
        m_to = 0.0f;
        return true;
    case 3:
        m_from = g_blendFrom3;
        m_to = 1.0f;
        break;
    }
    return true;
}

// FUNCTION: 0x0015b750 ?Update@C_vt_003AA118@@
// History (f9b 57 -> MATCH; stuck at 57 through esc530). Four levers, each needed:
// (1) the pose product through a named `CMatrix r = m * q; q = r;` like the three turns: the result is read
//     from its stack temporary, not through EAX (57 -> 45);
// (2) the angle products rx, ry, rz written BEFORE the in-place scales, and the wave locals declared in the
//     game's zero-store order (a14, a28, a20, a24, a18, a1c): the pitch product's m_to load then comes early
//     and the scales use XMM4 (45 -> 11);
// (3) the z shift as its own local (`shiftZ = m_to * a18`) while x, y and the m_10 push are scaled in place:
//     a18 then has one reference fewer than a1c / a20, which orders the equal-count slots as the game has
//     them (a18 0x18, a1c 0x1c; 11 -> 2 with (4));
// (4) the scales in the order a20, a24, a18, a1c.
// The local names are the game's stack slots. Not needed: an `a14 = rx` write-back. Tried on the way (105
// variants): a20 scaled first (31-63), all seven `*= m_to` in place (72-84), every order of the four scales,
// the m_10 add before the pose is read (45) / after FromMatrix (34), a `static __forceinline TurnMatrix`
// helper for the identity + three turns (133), named locals for both a18 and a1c (9), for a1c only (5).
// Advances the blend clock (frame time, or the audio clock in mode 1 of m_1C), leaves the flow's
// sub-state 15 once the blend is over, otherwise sums the wave values of the current mode into three
// turn angles and a shift, scales them by m_to, builds the turn matrix about its own axes and applies it
// to the object's pose.
void C_vt_003AA118::Update(CFlowPoseObj *obj, float dt)
{
    float a14 = 0.0f;
    float a28 = 0.0f;
    float a20 = 0.0f;
    float a24 = 0.0f;
    float a18 = 0.0f;
    float a1c = 0.0f;
    if (m_1C == 0) {
        m_0C = dt + m_0C;
    } else if (m_1C == 1) {
        dt = (float)g_audio4D53AC * g_timeStep;
        m_0C = dt + m_0C;
    }
    if (m_mode != 2 && m_0C >= m_from) {
        ((CPlayerFlow *)m_owner)->LeaveSubState(0xF);
        return;
    }
    switch (m_mode) {
    case 0:
        a14 = BlendWaveValue(&g_blendWaves[0], m_0C);
        a28 = BlendWaveValue(&g_blendWaves[1], m_0C);
        a20 = BlendWaveValue(&g_blendWavesB[0], m_0C);
        a24 = BlendWaveValue(&g_blendWavesB[1], m_0C);
        a1c = BlendWaveValue(&g_blendWavesB[2], m_0C);
        break;
    case 1:
        a1c = BlendWaveValue(&g_blendWaves[2], m_0C);
        break;
    case 2:
        a14 = BlendWaveValue(&g_blendWaves[3], m_0C);
        a20 = BlendWaveValue(&g_blendWaves[4], m_0C);
        a18 = BlendWaveValue(&g_blendWaves[5], m_0C);
        break;
    case 3:
        a28 = BlendWaveValue(&g_blendWaves[7], m_0C);
        a18 = BlendWaveValue(&g_blendWaves[6], m_0C);
        break;
    }
    float rx = m_to * a14;
    float ry = m_to * 0.0f;
    float rz = m_to * a28;
    a20 *= m_to;
    a24 *= m_to;
    float shiftZ = m_to * a18;
    a1c *= m_to;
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
    obj->m_10 += a1c;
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
    float value = Sin(wave->m_freq * t * g_k39BF24) * amplitude;
    if (wave->m_freq2 != 0.0f)
        value = Sin(wave->m_freq2 * t * g_k39BF24) * value;
    return value;
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
float g_blendFrom1 = 0.25f;                              // 0x003f7174
float g_blendFrom3 = 1.0f;                               // 0x003f71d4
// ==== end datadefs ====

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
CBlendWave g_blendWaves[8] = {                           // 0x003F7140
    { 0.0f, 0.5f, 7.0f, 6.0f, 17.0f, 1.0f }, { 0.1f, 0.4f, 12.0f, 3.0f, 17.0f, 1.0f }, { 0.0f, 0.25f, 60.0f, 8.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.25f, 57.0f, 23.0f, 0.0f }, { 0.0f, 0.0f, 0.01f, 23.0f, 27.0f, 0.0f },
    { 0.0f, 0.0f, 0.01f, 7.0f, 23.0f, 0.0f }, { 0.0f, 1.0f, -1.0f, 1.0f, 0.0f, 3.0f }, { 0.0f, 1.0f, 1.0f, 53.0f, 27.0f, 1.0f },
};
float g_blendFrom0 = 0.5f;                               // 0x003F7200
CBlendWave g_blendWavesB[3] = { 0 };                     // 0x004A1DDC
// ==== end of data ====
