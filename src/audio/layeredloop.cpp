// A looped sound at a place in the world made of two layers, whose volume and pitch follow a value (CLayeredLoop).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/objectaxes.h"
#include "core/consts/frametime.h"
#include "core/consts/unitscale.h"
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
#include "core/maths.h"
#include "core/rdataconst.h"
#include "audio/layeredloop.h"
#include "audio/soundmgr.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
const float krLayerFadeHigh = 0.75f;                                    // no reader found

const float krLayerLow = 1.0f - krLayerFadeHigh;                        // 0x005A8890 0.25

// Per-layer tuning (0x0040F798-0x0040F7E4): members of g_trackAudio (m_loopPitchEndSpeed .. m_loopCrashGain, +0x528 on), set by
// CTrackAudioPlace::Init (0x14B3D0). The pitch goes from Min to Max between two speeds, the volume between two others.
#define s_pitchEndSpeed   IN_OBJECT(g_soundMgr, 0x4488, float (*)[2])   // 0x0040F798
#define s_pitchStartSpeed IN_OBJECT(g_soundMgr, 0x4490, float (*)[2])   // 0x0040F7A0 also the start threshold
#define s_gainEndSpeed    IN_OBJECT(g_soundMgr, 0x4498, float (*)[2])   // 0x0040F7A8
#define s_gainStartSpeed  IN_OBJECT(g_soundMgr, 0x44A0, float (*)[2])   // 0x0040F7B0 also the start threshold
#define s_pitchMax        IN_OBJECT(g_soundMgr, 0x44A8, float (*)[2])   // 0x0040F7B8
#define s_pitchMin        IN_OBJECT(g_soundMgr, 0x44B0, float (*)[2])   // 0x0040F7C0
#define s_gainMax         IN_OBJECT(g_soundMgr, 0x44B8, float (*)[2])   // 0x0040F7C8
#define s_gainMin         IN_OBJECT(g_soundMgr, 0x44C0, float (*)[2])   // 0x0040F7D0
#define s_normalGain      IN_OBJECT(g_soundMgr, 0x44C8, float (*)[2])   // 0x0040F7D8 while no local player crashes
#define s_crashGain       IN_OBJECT(g_soundMgr, 0x44D0, float (*)[2])   // 0x0040F7E0 while one does

static inline float Saturate(float x)
{
    return MinF(MaxF(x, 0.0f), 1.0f);
}

// FUNCTION: 0x00152290
// Per frame: m_fade runs up while a local player is crashing (`crashing`, worked out in CTrackAudio::Update; not once his car is
// wrecked for good in a Road Rage), else down, in tenths; the layers start when they may, and the playing ones follow the
// value. Without a new trigger the loop dies when m_life has run out.
void CLayeredLoop::Update(bool crashing)
{
    if (crashing) {
        if (m_fade < 1.0f)
            m_fade += kTenth;
    } else if (m_fade > 0.0f) {
        m_fade -= kTenth;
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
// Starts one layer, still silent, when the loop was triggered and is fast enough for both of the layer's ranges.
void CLayeredLoop::Start(int layer, CSound *sound)
{
    if (s_pitchStartSpeed[layer] > m_value || s_gainStartSpeed[layer] > m_value || !m_trigger)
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

// FUNCTION: 0x00152400
// Sets the pitch and the volume of one playing layer from m_value (volume also from the fade and the life left), or
// lets the layer fade out when m_value is below its start or no life is left. `life` must stay a local between pitch and gain.
void CLayeredLoop::UpdateLayer(int layer)
{
    if (!(s_pitchStartSpeed[layer] > m_value) && !(s_gainStartSpeed[layer] > m_value) && m_life > 0) {
        CgsSoundParams params;
        CVec3f pos = { m_pos.x, m_pos.y, m_pos.z };
        params.m_pos = pos;
        float pitchRamp = ClampF((m_value - s_pitchStartSpeed[layer]) / (s_pitchEndSpeed[layer] - s_pitchStartSpeed[layer]), 0.0f, 1.0f);
        float gainRamp = ClampF((m_value - s_gainStartSpeed[layer]) / (s_gainEndSpeed[layer] - s_gainStartSpeed[layer]), 0.0f, 1.0f);
        float pitch = (s_pitchMax[layer] - s_pitchMin[layer]) * pitchRamp + s_pitchMin[layer];
        float life = LifeScale();
        float gain = (s_gainMax[layer] - s_gainMin[layer]) * gainRamp + s_gainMin[layer];
        params.m_frequency = layer == 0 ? (float)m_sounds[0]->m_data->m_sampleRate : (float)m_sounds[1]->m_data->m_sampleRate;
        params.m_frequency *= pitch;
        params.m_volume = (m_volume * gain) * life;
        float fade = m_fade;
        float notCrashing = 1.0f - m_fade;
        params.m_volume *= s_crashGain[layer] * ClampF(fade, 0.0f, 1.0f) + s_normalGain[layer] * ClampF(notCrashing, 0.0f, 1.0f);
        m_voices[layer]->SetParams(&params);
        return;
    }
    CVoice *voice = m_voices[layer];
    if (voice) {
        voice->flags37 |= VOICEF_RELEASE;
        voice->m_fadeA = voice->m_fadeB = 0.1f;
        m_voices[layer] = 0;
        // The same store in both arms must stay: the registers of `this` and `layer` depend on it.
        if (layer == 0)
            m_fade = 0.0f;
        else
            m_fade = 0.0f;
    }
}
