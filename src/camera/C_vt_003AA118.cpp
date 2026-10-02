// A player-flow blend object (config/tu_split.csv tu 443, 0x15B670-0x15BD10, vtable 0x3AA118).
// Not decompiled: Update (0x15B750). Placeholder names.
#include <math.h>
#include "camera/flowblend.h"
#include "core/maths.h"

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
    float value = Sin(wave->m_freq * t * 3.1415927f) * amplitude;
    if (wave->m_freq2 != 0.0f)
        value = Sin(wave->m_freq2 * t * 3.1415927f) * value;
    return value;
}
