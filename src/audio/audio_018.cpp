// Two-layer positional loops (provisional; config/tu_split.csv tu 413, 0x152290-0x1526A0,
// .CRT$XCU segment 394; header blocks H1 H2 H3 H5 H4).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/maths.h"
#include "audio/layeredloop.h"
#include "audio/soundmgr.h"

// Per-layer tuning (0x0040F798-0x0040F7E4, zero in the XBE; nothing in the game writes them).
static float s_fadeInEnd[2];            // 0x0040F798
static float s_fadeInStart[2];          // 0x0040F7A0 also the start threshold
static float s_bendEnd[2];              // 0x0040F7A8
static float s_bendStart[2];            // 0x0040F7B0 also the start threshold
static float s_pitchMax[2];             // 0x0040F7B8
static float s_pitchMin[2];             // 0x0040F7C0
static float s_gainMax[2];              // 0x0040F7C8
static float s_gainMin[2];              // 0x0040F7D0
static float s_fadeOutGain[2];          // 0x0040F7D8
static float s_fadeInGain[2];           // 0x0040F7E0

static inline float Saturate(float x)
{
    return MinF(MaxF(x, 0.0f), 1.0f);
}

// FUNCTION: 0x00152290  (NONMATCHING: callee conventions: the game's Start takes the sound in EDX and UpdateLayer this=ESI, layer=EDX; the body lines up)
void CLayeredLoop::Update(bool up)
{
    if (up) {
        if (m_fade < 1.0f)
            m_fade += 0.1f;
    } else if (m_fade > 0.0f) {
        m_fade -= 0.1f;
    }
    if (!m_voices[0])
        Start(0, m_sounds[0]);
    if (!m_voices[1])
        Start(1, m_sounds[1]);
    if (m_trigger)
        m_trigger = false;
    else if (m_life)
        m_life--;
    if (m_voices[0])
        UpdateLayer(0);
    if (m_voices[1])
        UpdateLayer(1);
}

#pragma inline_depth(0)
// FUNCTION: 0x00152330  (NONMATCHING: the game passes the sound in EDX and keeps it there across the out-of-line constructor (which leaves EDX alone); here it arrives in EAX and is copied to ESI)
void CLayeredLoop::Start(int layer, CSound *sound)
{
    if (s_fadeInStart[layer] > m_value || s_bendStart[layer] > m_value || !m_trigger)
        return;
    {
        CVec3f pos = { m_pos.x, m_pos.y, m_pos.z };
        CSoundParams params;
        params.m_pos = pos;
        params.m_looped = true;
        params.m_volume = 0.0f;
        params.m_sound = sound;
        params.m_frequency = (float)sound->m_data->m_sampleRate;
        m_voices[layer] = g_soundMgr.m_player.Play(&params);
        if (m_voices[layer])
            m_voiceIds[layer] = m_voices[layer]->m_id;
    }
}
#pragma inline_depth()

// FUNCTION: 0x00152400  (NONMATCHING: the game calls the CSoundParams constructor out of line but expands the MinF/MaxF asm; inline_depth(0) would also out-line the asm helpers. The sample rate comes from an explicit layer == 0 test in the game)
void CLayeredLoop::UpdateLayer(int layer)
{
    if (!(s_fadeInStart[layer] > m_value) && !(s_bendStart[layer] > m_value) && m_life > 0) {
        CSoundParams params;
        CVec3f pos = { m_pos.x, m_pos.y, m_pos.z };
        params.m_pos = pos;
        float in = Saturate((m_value - s_fadeInStart[layer]) / (s_fadeInEnd[layer] - s_fadeInStart[layer]));
        float bend = Saturate((m_value - s_bendStart[layer]) / (s_bendEnd[layer] - s_bendStart[layer]));
        float pitch = (s_pitchMax[layer] - s_pitchMin[layer]) * in + s_pitchMin[layer];
        float gain = (s_gainMax[layer] - s_gainMin[layer]) * bend + s_gainMin[layer];
        float life = (float)m_life * 0.04f;
        params.m_frequency = (float)m_sounds[layer]->m_data->m_sampleRate * pitch;
        params.m_volume = m_volume * gain * life;
        float a = Saturate(m_fade);
        float b = Saturate(1.0f - m_fade);
        params.m_volume *= s_fadeOutGain[layer] * b + s_fadeInGain[layer] * a;
        m_voices[layer]->SetParams(&params);
        return;
    }
    CVoice *voice = m_voices[layer];
    if (voice) {
        voice->m_fadeA = voice->m_fadeB = 0.1f;
        voice->flags37 |= 4;
        m_voices[layer] = 0;
        m_fade = 0.0f;
    }
}
