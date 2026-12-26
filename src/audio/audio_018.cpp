// Two-layer positional loops (provisional; config/tu_split.csv tu 413, 0x152290-0x1526A0,
// .CRT$XCU segment 394; header blocks H1 H2 H3 H5 H4).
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

// The file's own constants, in the game's order (row 407 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krLayerFadeHigh = 0.75f;                                    // no reader found

const float krLayerLow = 1.0f - krLayerFadeHigh;                        // 0x005A8890 0.25

// Per-layer tuning (0x0040F798-0x0040F7E4, zero in the XBE; nothing in the game writes them).
// (q35x) They lie inside g_soundMgr (0x40B310-0x411E78), behind its random generator; they were ten arrays of their own.
#define s_fadeInEnd    IN_OBJECT(g_soundMgr, 0x4488, float (*)[2])      // 0x0040F798
#define s_fadeInStart  IN_OBJECT(g_soundMgr, 0x4490, float (*)[2])      // 0x0040F7A0 also the start threshold
#define s_bendEnd      IN_OBJECT(g_soundMgr, 0x4498, float (*)[2])      // 0x0040F7A8
#define s_bendStart    IN_OBJECT(g_soundMgr, 0x44A0, float (*)[2])      // 0x0040F7B0 also the start threshold
#define s_pitchMax     IN_OBJECT(g_soundMgr, 0x44A8, float (*)[2])      // 0x0040F7B8
#define s_pitchMin     IN_OBJECT(g_soundMgr, 0x44B0, float (*)[2])      // 0x0040F7C0
#define s_gainMax      IN_OBJECT(g_soundMgr, 0x44B8, float (*)[2])      // 0x0040F7C8
#define s_gainMin      IN_OBJECT(g_soundMgr, 0x44C0, float (*)[2])      // 0x0040F7D0
#define s_fadeOutGain  IN_OBJECT(g_soundMgr, 0x44C8, float (*)[2])      // 0x0040F7D8
#define s_fadeInGain   IN_OBJECT(g_soundMgr, 0x44D0, float (*)[2])      // 0x0040F7E0

static inline float Saturate(float x)
{
    return MinF(MaxF(x, 0.0f), 1.0f);
}

// FUNCTION: 0x00152290  (matches only while UpdateLayer takes this=ESI, layer=EDX)
void CLayeredLoop::Update(bool up)
{
    if (up) {
        if (m_fade < 1.0f)
            m_fade += g_k3A69C4;
    } else if (m_fade > 0.0f) {
        m_fade -= g_k3A69C4;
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

// FUNCTION: 0x00152400 (j1a 23 -> MATCH: `life` in a local between pitch and gain (every float row the game's, f38m), and the fade
// reset written once per arm of a layer test, which breaks the this / layer tie. Older notes below.)
// (h16a, 23 holds: as a free function taking (loop, layer) the convention is the member's, (layer, loop) swaps ESI/EDX;
// with the `life` local of f38m every order gives this=EDX, layer=ESI, so the tie is not the parameter order.)
// (f9c 28 -> 23: this=ESI / layer=EDX now agree. `(m_volume * gain) * LifeScale()` gives the game's
// m_volume * gain first (unparenthesised VC built life * m_volume). Left: the game computes life * 0.04 into XMM4
// before the sample-rate branch (between the pitch and gain products) and multiplies by it last; ours converts
// m_life after the branch and multiplies by the 0.04 literal from memory. Worse: a named `float life =
// LifeScale()` after gain / before pitch (45) or between pitch and gain (35), the volume statement before the
// frequency (92), `gain *= LifeScale()` (62), the scale written out `((float)m_life * 0.04f)` (29).)
// (f38m, 23 holds: with `float life = LifeScale();` between pitch and gain and `(m_volume * gain) * life` EVERY
// float row is the game's (life in XMM4 before the branch, the rate in XMM5); the 35 rows left are only
// this/layer exchanged again (ours this=EDX, layer=ESI). So the body is that form and the open point is the
// ESI/EDX tie of the two parameters. Same 35: life spelled out, const, two statements, three volume statements, a
// volume local, an if/else for the rate, a slot pointer in the fail arm, a voice local before SetParams. Worse:
// life before in (74) / bend (50) / pitch (45), after gain (45), a rate local (45), `<=` guards (55), `1 - fade`
// (62), member-wise or cast pos copies (64-85).)
// (h4h, 23 holds after 1231 generated forms: the rate, volume, fades and SetParams repeated in both layer arms, the
// fail arm once per test, ramp / lerp helpers, a named life, clamp results in locals, every order of the five values.)
// (older: this/layer swapped: the game has this=ESI, layer=EDX (kept across the out-of-line CgsSoundParams ctor), ours this=EDX, layer=ESI; the rest lines up but for one mulss xmm1 schedule. tried: <= guard, member pos copy (esc39), pos before params, if/else fail arm (worse 67), early-return fail path, sound ternary, voice slot pointer, m_voices[layer] in fail arm, life computed before gain (31 diff lines vs 33, same swap), free function UpdateLoopLayer(layer, loop) (sv83_02: identical, param order is not the lever); flags37 |= 4 before the fade stores fixed the fail-path schedule (53 -> 45); fail arm split first (45, same); slot pointer &m_voices[layer] (45); life read once (77, worse); suspect: allocation tie between this and layer across the ctor; best score 45)
void CLayeredLoop::UpdateLayer(int layer)
{
    if (!(s_fadeInStart[layer] > m_value) && !(s_bendStart[layer] > m_value) && m_life > 0) {
        CgsSoundParams params;
        CVec3f pos = { m_pos.x, m_pos.y, m_pos.z };
        params.m_pos = pos;
        float in = ClampF((m_value - s_fadeInStart[layer]) / (s_fadeInEnd[layer] - s_fadeInStart[layer]), 0.0f, 1.0f);
        float bend = ClampF((m_value - s_bendStart[layer]) / (s_bendEnd[layer] - s_bendStart[layer]), 0.0f, 1.0f);
        float pitch = (s_pitchMax[layer] - s_pitchMin[layer]) * in + s_pitchMin[layer];
        float life = LifeScale();
        float gain = (s_gainMax[layer] - s_gainMin[layer]) * bend + s_gainMin[layer];
        params.m_frequency = layer == 0 ? (float)m_sounds[0]->m_data->m_sampleRate : (float)m_sounds[1]->m_data->m_sampleRate;
        params.m_frequency *= pitch;
        params.m_volume = (m_volume * gain) * life;
        float fade = m_fade;
        float inv = 1.0f - m_fade;
        params.m_volume *= s_fadeInGain[layer] * ClampF(fade, 0.0f, 1.0f) + s_fadeOutGain[layer] * ClampF(inv, 0.0f, 1.0f);
        m_voices[layer]->SetParams(&params);
        return;
    }
    CVoice *voice = m_voices[layer];
    if (voice) {
        voice->flags37 |= 4;
        voice->m_fadeA = voice->m_fadeB = 0.1f;
        m_voices[layer] = 0;
        // j1a: the same store in both arms: VC merges them after counting uses, which gives `this` ESI and layer EDX
        if (layer == 0)
            m_fade = 0.0f;
        else
            m_fade = 0.0f;
    }
}
