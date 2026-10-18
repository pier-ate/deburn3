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

// FUNCTION: 0x00152290  (NONMATCHING: ours keeps this in EBX for the whole body, game in ESI with `mov ebx,esi` before each Start; tried: nothing in this body, the cause is UpdateLayer's entry; suspect: UpdateLayer 0x152400 takes this=EDX/layer=ESI in our build (game this=ESI, layer=EDX), so ESI is busy and this moves to EBX: fix 0x152400 first; best score 60)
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

// FUNCTION: 0x00152330
void CLayeredLoop::Start(int layer, CSound *sound)
{
    if (s_fadeInStart[layer] > m_value || s_bendStart[layer] > m_value || !m_trigger)
        return;
    {
        CVec3f pos = { m_pos.x, m_pos.y, m_pos.z };
        CgsSoundParams params;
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

// FUNCTION: 0x00152400 (NONMATCHING this/layer swapped: the game has this=ESI, layer=EDX (kept across the out-of-line CgsSoundParams ctor), ours this=EDX, layer=ESI; the rest lines up but for one mulss xmm1 schedule. tried: <= guard, member pos copy (esc39), pos before params, if/else fail arm (worse 67), early-return fail path, sound ternary, voice slot pointer, m_voices[layer] in fail arm, life computed before gain (31 diff lines vs 33, same swap), free function UpdateLoopLayer(layer, loop) (sv83_02: identical, param order is not the lever); flags37 |= 4 before the fade stores fixed the fail-path schedule (53 -> 45); fail arm split first (45, same); slot pointer &m_voices[layer] (45); life read once (77, worse); suspect: allocation tie between this and layer across the ctor; best score 45)
void CLayeredLoop::UpdateLayer(int layer)
{
    if (s_fadeInStart[layer] > m_value || s_bendStart[layer] > m_value || m_life <= 0) {
        CVoice *voice = m_voices[layer];
        if (voice) {
            voice->flags37 |= 4;
            voice->m_fadeA = voice->m_fadeB = 0.1f;
            m_voices[layer] = 0;
            m_fade = 0.0f;
        }
        return;
    }
    CgsSoundParams params;
    CVec3f pos = { m_pos.x, m_pos.y, m_pos.z };
    params.m_pos = pos;
    float in = ClampF((m_value - s_fadeInStart[layer]) / (s_fadeInEnd[layer] - s_fadeInStart[layer]), 0.0f, 1.0f);
    float bend = ClampF((m_value - s_bendStart[layer]) / (s_bendEnd[layer] - s_bendStart[layer]), 0.0f, 1.0f);
    float pitch = (s_pitchMax[layer] - s_pitchMin[layer]) * in + s_pitchMin[layer];
    float gain = (s_gainMax[layer] - s_gainMin[layer]) * bend + s_gainMin[layer];
    float life = (float)m_life * 0.04f;
    if (layer == 0)
        params.m_frequency = (float)m_sounds[0]->m_data->m_sampleRate;
    else
        params.m_frequency = (float)m_sounds[1]->m_data->m_sampleRate;
    params.m_frequency *= pitch;
    params.m_volume = m_volume * gain; params.m_volume *= life;
    float fadeIn = m_fade;
    float fadeOut = 1.0f - m_fade;
    float a = ClampF(fadeIn, 0.0f, 1.0f);
    float b = ClampF(fadeOut, 0.0f, 1.0f);
    params.m_volume *= s_fadeOutGain[layer] * b + s_fadeInGain[layer] * a;
    m_voices[layer]->SetParams(&params);
}
