// The dump valve of the turbo, heard when the driver lets go of the accelerator or changes gear (CEngineDecel).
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
#include "world/entitymgr.h"
#include "audio/sfxplayer.h"
#include "audio/trackaudio.h"
#include "cg1/audioengine.h"
#include <stdio.h>
#include "core/valuedb.h"
#include "cg1/cgsid.h"
#include "game/input.h"
#include "score/boostbar.h"
#include "game/racers.h"

// The file's own constants, in the game's order.
const float krDecelStart = 0.0f;
const CgsID kEngineDumpSound = 0x62072381C4000000ui64;  // looked up in the decel bank, 0x0039C0A0

const char *g_soundTurboCfg = "../export/ValueDB/Sound/Turbo.cfg"; // 0x003EC224 (nothing reads these two)
const char *g_soundTurboGroup = "Sound/Turbo";           // 0x003EC228

// FUNCTION: 0x0013e5b0
// Loads the bank with the dump valve and stops the one that was playing.
bool CEngineDecel::Init(const char *name)
{
    if (!m_bank && name) {
        m_bank = g_soundMgr.m_banks.Load(name, 0, 0x2000);
        if (!m_bank)
            return false;
        m_sound = FindBankSound(m_bank, &kEngineDumpSound, 0);
    }
    m_rpm = 0.0f;
    m_level = krDecelStart;
    CVoice *voice = m_voice;
    if (voice && voice->m_id == m_voiceId) {
        CSfxVoice *v = (CSfxVoice *)voice;
        RwSoundPlay(v->sound, 0);
        RwSoundSetWave(v->sound, 0);
        v->active = false;
        v->startDelay = 0.0f;
        v->flags &= 1;
        m_voice = 0;
    }
    return true;
}
extern bool g_surroundTuned;
extern bool g_boostVolumesRegistered;
extern bool g_skidTuned;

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
// The turbo's speed follows the engine's while the throttle is down, and goes to 0 without it or in a gear change, at most
// m_maxFallStep down and m_maxRise up a frame. A bigger fall starts the dump valve (scaled by the fall) and is let through down to
// m_maxFall. The level is a smoothstep of that speed between m_fadeStart and m_fadeEnd.
void CEngineDecel::Update(CRacer *racer, const CEngineDecelCfg *cfg)
{
    CCarEntity *car = g_playerSlots[racer->progress.slot].car;
    float rpm;
    if (car->m_throttle > 0.0f && 0 == car->m_gearbox.m_shifting) {
        // Throttle on: fade out any decel voice still playing.
        rpm = 9.549296f * car->m_gearbox.m_engineSpeed; // rad/s to RPM
        CVoice *voice = m_voice;
        if (voice) {
            if (voice->m_id == m_voiceId) {
                voice->flags37 |= VOICEF_RELEASE;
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
    } else if (change < cfg->m_maxFallStep) {
        change = cfg->m_maxFallStep;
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
// Starts the dump valve unless it is still playing: the higher the level, the louder and the nearer to the recording's start.
void CEngineDecel::Start(CRacer *racer, const CEngineDecelCfg *cfg, float level)
{
    if (m_sound) {
        if (m_voice && m_voice->m_id == m_voiceId && m_voice->IsPlaying())
            return;
        CSoundParams params;
        params.m_volume = (cfg->m_volMax - cfg->m_volMin) * level + cfg->m_volMin;
        if (Abs(params.m_volume) <= kNearZero)
            return;
        params.m_startSample = (1.0f - level) * cfg->m_offsetRange;
        params.m_sound = m_sound;
        const CVec4 *racerPos = &racer->Position();
        params.m_x = racerPos->x;
        params.m_y = racerPos->y;
        params.m_z = racerPos->z;
        m_voice = g_soundMgr.m_player.Play(&params);
        if (m_voice)
            m_voiceId = m_voice->m_id;
    }
}

// The parameters must be the engine's CgsSoundParams here (constructor 0x1CD180) but CSoundParams in Start.
// FUNCTION: 0x0013e910
// Moves the voice with the car, or forgets it once it has finished.
void CEngineDecel::UpdateVoice(CRacer *racer)
{
    if (m_voice && m_voice->m_id == m_voiceId && m_voice->IsPlaying()) {
        CgsSoundParams params;
        const CVec4 *pos = &racer->Position();
        params.m_x = pos->x;
        params.m_y = pos->y;
        params.m_z = pos->z;
        m_voice->SetParams(&params);
        return;
    }
    m_voice = 0;
    m_voiceId = 0;
}
