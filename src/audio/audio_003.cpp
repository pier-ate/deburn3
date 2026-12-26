// Engine deceleration sound (provisional; config/tu_split.csv tu 396, 0x13E640-0x13E980,
// .CRT$XCU segment 377; header blocks H1 H2 H3 H5 H4).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/fifty.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/screen.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/oldnames.h"
#include "core/rdataconst.h"
#include "core/maths.h"
#include "audio/enginedecel.h"
#include "audio/soundmgr.h"
#include "core/inobject.h"
#include <string.h>
#include "core/conv.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/vehiclesoundpool.h"
#include "audio/sound3d.h"
#include "debug/entitymgr.h"
#include "audio/sfxplayer.h"
#include "audio/trackaudio.h"
#include "cg1/audioengine.h"
#include <stdio.h>
#include "core/valuedb.h"
#include "cg1/cgsid.h"
#include "game/input.h"
#include "score/boostbar.h"
#include "game/racers.h"

// The file's own constants, in the game's order (row 392 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krDecelStart = 0.0f;
const CgsID kEngineDecelId = 0x62072381C4000000ui64;  // looked up in the decel bank, 0x0039C0A0

// ---- from vehicleaudio.cpp (tools/filemerge.py --move) ----

// FUNCTION: 0x0013e5b0
// Loads the deceleration bank (name=EAX, this=EDI) and forgets the sound that was playing.
bool CEngineDecel::Init(const char *name)
{
    if (!m_bank && name) {
        m_bank = g_soundMgr.m_banks.Load(name, 0, 0x2000);
        if (!m_bank)
            return false;
        m_sound = FindBankSound(m_bank, &kEngineDecelId, 0);
    }
    m_rpm = 0.0f;
    m_level = krDecelStart;
    CVoice *voice = m_voice;
    if (voice && voice->m_id == m_voiceId) {
        CSfxVoice *v = (CSfxVoice *)voice;
        RwSoundStop(v->sound, 0);
        RwSoundSetCallback(v->sound, 0);
        v->active = false;
        v->level = 0.0f;
        v->flags &= 1;
        m_voice = 0;
    }
    return true;
}
extern bool g_surroundTuned;
extern bool g_boostVolumesRegistered;
extern bool g_skidTuned;
// ---- end of it ----

// Clamps through references (the game keeps the clamped value in a stack slot).
static inline void ClampRef(float &value, const float &lo, const float &hi)
{
    if (value < lo)
        value = lo;
    else if (value > hi)
        value = hi;
}

static inline void ClampInPlace(float &value, float lo, float hi)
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

// FUNCTION: 0x0013e640
// (formerly not matching:  XMM numbering: game keeps rpm/change in XMM0, trigger in XMM2, maxFall in XMM1; rise branch keeps minRise in a reg and the final add is change+[m_rpm]; tried: by-ref ClampRef, plain if/else, by-value ClampVal with a trigger local (the compiler threads away the >hi test), ClampRise helper and a minRise local for the rise branch, m_rpm = change + m_rpm, separate ifs in the trigger arm (61), rpm declared per arm (74), hoisted lo (62), ClampRef into a local (62), fade constant as two stores or a local (55), swapped trigger compare (55, kept), swapped trigger+minRise compares (62); suspect: the rise-branch clamp shape / the variable structure of change (game's change lives in a [esp+4] slot reloaded after the trigger clamp; rise arm compares in the other operand order); best score 55)
// Tracks the engine RPM drop when the throttle is released: a big fall starts the decel sound
// (scaled by the fall), the RPM then follows within the rise limits, and the decel level
// is a smoothstep of the RPM between the fade start and end.
void CEngineDecel::Update(CRacer *racer, const CEngineDecelCfg *cfg)
{
    CCarEntity *car = g_playerSlots[racer->progress.slot].car;
    float rpm;
    if (car->m_throttle > 0.0f && 0 == car->m_engineOff) {
        // Throttle on: fade out any decel voice still playing.
        rpm = 9.549296f * car->m_engineSpeed; // rad/s to RPM
        CVoice *voice = m_voice;
        if (voice) {
            if (voice->m_id == m_voiceId) {
                voice->flags37 |= 4;
                voice->m_fadeB = 0.125f;
                voice->m_fadeA = voice->m_fadeB;
                m_voice = 0;
                m_voiceId = 0;
            }
        }
    } else {
        rpm = 0.0f;
    }
    float change = rpm - m_rpm;
    if (change < cfg->m_trigger) {
        ClampInPlace(change, cfg->m_maxFall, cfg->m_trigger);
        float fallRatio = change / cfg->m_maxFall;
        Start(racer, cfg, m_level * fallRatio);
    } else if (change < cfg->m_minRise) {
        change = cfg->m_minRise;
    } else if (change >= cfg->m_maxRise) {
        change = cfg->m_maxRise;
    }
    m_rpm = change + m_rpm;
    float fadeStart = cfg->m_fadeStart;
    float level;
    float fadeEnd = cfg->m_fadeEnd;
    if (m_rpm < fadeStart) {
        level = 0.0f;
    } else if (fadeEnd <= m_rpm) {
        level = 1.0f;
    } else {
        level = (3.0f - ((m_rpm - fadeStart) / (fadeEnd - fadeStart)) * 2.0f) * ((m_rpm - fadeStart) / (fadeEnd - fadeStart)) * ((m_rpm - fadeStart) / (fadeEnd - fadeStart));
    }
    m_level = level;
    UpdateVoice(racer);
}

// FUNCTION: 0x0013e7b0
// racer arrives in ECX and cfg in EAX although racer is declared first.
// Starts the engine-decel sound unless it is still playing; louder and earlier into the sample as throttle-off level rises.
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
        const CRacerSoundPos *racerPos = (const CRacerSoundPos *)racer;
        params.m_x = racerPos->x;
        params.m_y = racerPos->y;
        params.m_z = racerPos->z;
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
