// Engine deceleration sound (provisional; config/tu_split.csv tu 396, 0x13E640-0x13E980,
// .CRT$XCU segment 377; header blocks H1 H2 H3 H5 H4).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/rdataconst.h"
#include "core/maths.h"
#include "audio/enginedecel.h"
#include "audio/soundmgr.h"

// Clamps through references (the game keeps the clamped value in a stack slot).
static inline void ClampRef(float &value, const float &lo, const float &hi)
{
    if (value < lo)
        value = lo;
    else if (value > hi)
        value = hi;
}

static inline float ClampVal(float value, float lo, float hi)
{
    if (value < lo)
        return lo;
    if (value > hi)
        return hi;
    return value;
}

static inline float ClampRise(float value, float lo, float hi)
{
    if (value < lo)
        return lo;
    if (value >= hi)
        return hi;
    return value;
}

// FUNCTION: 0x0013e640  (NONMATCHING XMM numbering: game keeps rpm/change in XMM0, trigger in XMM2, maxFall in XMM1; rise branch keeps minRise in a reg and the final add is change+[m_rpm]; tried: by-ref ClampRef, plain if/else, by-value ClampVal with a trigger local (the compiler threads away the >hi test), ClampRise helper and a minRise local for the rise branch, m_rpm = change + m_rpm, separate ifs in the trigger arm (61), rpm declared per arm (74), hoisted lo (62), ClampRef into a local (62), fade constant as two stores or a local (55), swapped trigger compare (55, kept), swapped trigger+minRise compares (62); suspect: the rise-branch clamp shape / the variable structure of change (game's change lives in a [esp+4] slot reloaded after the trigger clamp; rise arm compares in the other operand order); best score 55)
void CEngineDecel::Update(CRacer *racer, const CEngineDecelCfg *cfg)
{
    CCarEntity *car = g_playerSlots[racer->progress.slot].car;
    float rpm;
    if (car->m_throttle > 0.0f && car->m_engineOff == 0) {
        rpm = car->m_engineSpeed * 9.549296f;
        CVoice *voice = m_voice;
        if (voice && voice->m_id == m_voiceId) {
            voice->flags37 |= 4;
            voice->m_fadeA = 0.125f;
            voice->m_fadeB = 0.125f;
            m_voice = 0;
            m_voiceId = 0;
        }
    } else {
        rpm = 0.0f;
    }

    float change = rpm - m_rpm;
    if (cfg->m_trigger > change) {
        change = ClampVal(change, cfg->m_maxFall, cfg->m_trigger);
        Start(racer, cfg, change / cfg->m_maxFall * m_level);
    } else if (change < cfg->m_minRise) {
        change = cfg->m_minRise;
    } else if (change >= cfg->m_maxRise) {
        change = cfg->m_maxRise;
    }
    m_rpm += change;

    float start = cfg->m_fadeStart;
    float end = cfg->m_fadeEnd;
    float level;
    if (m_rpm < start) {
        level = 0.0f;
    } else if (m_rpm >= end) {
        level = 1.0f;
    } else {
        float t = (m_rpm - start) / (end - start);
        level = (3.0f - t * 2.0f) * t * t;
    }
    m_level = level;
    UpdateVoice(racer);
}

// FUNCTION: 0x0013e7b0
// racer arrives in ECX and cfg in EAX although racer is declared first.
// Starts the sound unless it is still playing; louder and earlier into the sample as level rises.
void CEngineDecel::Start(CRacer *racer, const CEngineDecelCfg *cfg, float level)
{
    if (m_sound) {
        if (m_voice && m_voice->m_id == m_voiceId && m_voice->IsPlaying())
            return;
        CSoundParams params;
        params.m_volume = (cfg->m_volMax - cfg->m_volMin) * level + cfg->m_volMin;
        if (Abs(params.m_volume) <= g_k384208)
            return;
        params.m_voice = (1.0f - level) * cfg->m_offsetRange;
        params.m_sound = m_sound;
        const CRacerSoundPos *pos = (const CRacerSoundPos *)racer;
        params.m_x = pos->x;
        params.m_y = pos->y;
        params.m_z = pos->z;
        m_voice = g_soundMgr.m_player.Play(&params);
        if (m_voice)
            m_voiceId = m_voice->m_id;
    }
}

// The game calls the audio engine's plain constructor out of line here (CgsSoundParams, 0x1CD180,
// this=EAX) and expands the inline CSoundParams() in Start: two types, not an inliner choice (esc39).
// FUNCTION: 0x0013e910
// Moves the voice with the car, or forgets it once it has finished.
void CEngineDecel::UpdateVoice(CRacer *racer)
{
    if (m_voice && m_voice->m_id == m_voiceId && m_voice->IsPlaying()) {
        CgsSoundParams params;
        const CRacerSoundPos *pos = (const CRacerSoundPos *)racer;
        params.m_x = pos->x;
        params.m_y = pos->y;
        params.m_z = pos->z;
        m_voice->SetParams(&params);
        return;
    }
    m_voice = 0;
    m_voiceId = 0;
}
