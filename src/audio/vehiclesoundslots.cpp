// The engine sounds of the racers' cars but for the first player's, which has a richer one (CVehicleSoundBank): five slots
// (CVehicleSoundSlot), each with a car's bank and its voices. A car keeps its slot from Init to Stop, near or far.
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
#include "core/inobject.h"
#include "core/rdataconst.h"
#include "audio/trafficaudio.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/soundmgr.h"
#include "audio/sound3d.h"
#include "camera/enginedsp.h"
#include "audio/carscrape.h"
#include "audio/trackaudio.h"             // ClampedDot
#include "audio/listener.h"
// enginesoundcfg.h's curve record shares its name with trafficaudio.h's CSoundCurve: rename it here.
#define CSoundCurve CSoundCurveCfg
#include "audio/engineaudio.h"
#undef CSoundCurve
#include "fx/effectsmanager.h"
#include "cg1/audioengine.h"
#include "core/conv.h"
#include "core/assign.h"
#include "gamemodes/onlinemodeglobals.h"
#include "core/maths.h"
#include "cg1/raceclock.h"
#include "world/entitymgr.h"
#include "audio/musicplayerdata.h"
#include "game/b3game.h"
#include <stdio.h>
#include <stdlib.h>
#include "audio/engineemitter.h"
#include "cg1/cgsid.h"
#include "core/valuedb.h"
#include "game/racers.h"
#include "traffic/trafficcar.h"

// Takes a voice record from the free list (inlined at 0x149FE0).
static inline CSfxVoice *AllocVoiceRec()
{
    CVoiceSlotPool *pool = (CVoiceSlotPool *)&g_soundMgr.m_player;
    if (pool->m_freeCount > 0) {
        pool->m_freeCount--;
        CPoolVoice *v = &pool->m_voices[pool->m_free[pool->m_freeCount]];
        v->m_flags |= 1;
        return (CSfxVoice *)&pool->m_voices[pool->m_free[pool->m_freeCount]];
    }
    return 0;
}

// Stops a stream-type voice (the body of 0x1CB1C0, inlined).
static inline void StopStreamVoice(void *voice)
{
    CPlayerChannel *r = (CPlayerChannel *)voice;
    RwVoicePlay(r->handleA, 0);
    RwVoiceSetWave(r->handleA, 0);
    if (r->handleB) {
        RwVoicePlay(r->handleB, 0);
        RwVoiceSetWave(r->handleB, 0);
    }
    r->state = 0;
    r->flags &= 1;
}
#include "game/gameobj.h"
extern bool g_esmRegistered;            // 0x004A1DCD
extern bool g_ambTuningRegistered;      // 0x004A1DCC

// FUNCTION: 0x00149fe0
// Loads the bank of the car `id` and takes the voices: one per layer, and a second set of voices when `kind` is set.
bool CVehicleSoundSlot::LoadSet(char kind, CgsID id, int racerSlot)
{
    if (!Load(kind, id, racerSlot))
        return false;
    if (m_loadState != SOUND_SET_READY) {
        for (unsigned i = 0; i < m_cfg->numGroups; i++) {
            m_voices[i] = AllocVoiceRec();
            *(char *)&m_hasSecondVoices = kind;
            if (kind)
                m_secondVoices[i] = (CSfxVoice *)((CVoiceSlotPool *)&g_soundMgr.m_player)->Alloc();
        }
        m_loadState = SOUND_SET_READY;
    }
    Stop();
    m_prevParams[0] = 0.0f;
    m_prevParams[1] = 0.0f;
    m_prevParams[2] = 0.0f;
    m_prevParams[3] = 0.0f;
    m_prevParams[4] = 0.0f;
    m_prevParams[5] = 0.0f;
    m_prevParams[6] = 0.0f;
    return true;
}

// FUNCTION: 0x0014a0d0
// Per-frame engine sound of the slot: while the racer takes part, gathers his engine
// parameters, limits their change, evaluates the layer curves and drives every layer's voices.
// src = the engine audio source (the racer); `layer` is unused here.
void CVehicleSoundSlot::Update(CEngineAudioSource *src, float volume, float turboLevel, float layer)
{
    if (!src->m_active) {
        if (m_started)
            Stop();
        return;
    }
    if (!m_started)
        Start();
    if (m_updateStopped)
        return;
    CEngineAudioParams params;
    GetEngineParamsOf(&params, *src, turboLevel);
    LimitParamChange((CEngineAudioParams *)m_prevParams, &params, m_cfg->limits);
    ShakeEngineAfterShift((CVoiceJitter *)this, &params.rpm, (CRacer *)src);
    ShakeEngineOffRoad(&params, (CVoiceJitter *)this, src);
    float out[12][CURVE_OUTPUTS];
    ((CEngineSoundEval *)0)->EvaluateCurves(m_cfg, &params.rpm, out);
    for (unsigned i = 0; i < m_cfg->numGroups; i++) {
        ((CEngineVoice *)src)->Update3D(out[i], (CSound3D *)m_voices[i], volume);
        if (m_hasSecondVoices)
            ((CEngineVoice *)src)->Update3D(out[i], (CSound3D *)m_secondVoices[i], volume);
    }
    *(CEngineAudioParams *)m_prevParams = params;
}

// FUNCTION: 0x0014a200
// Gives the slot back: stops and frees all its voices and unloads the bank.
void CVehicleSoundSlot::Unload()
{
    Stop();
    for (unsigned i = 0; i < m_cfg->numGroups; i++) {
        CSfxVoice *v = m_voices[i];
        RwSoundPlay(v->sound, 0);
        RwSoundSetWave(v->sound, 0);
        v->active = false;
        v->startDelay = 0.0f;
        v->flags = 0;
        m_voices[i] = 0;
        if (m_hasSecondVoices) {
            v = m_secondVoices[i];
            RwSoundPlay(v->sound, 0);
            RwSoundSetWave(v->sound, 0);
            v->active = false;
            v->startDelay = 0.0f;
            v->flags = 0;
            m_secondVoices[i] = 0;
        }
    }
    m_hasSecondVoices = false;
    if (m_bank) {
        g_soundMgr.m_banks.Unload(m_bank);
        m_bank = 0;
    }
    m_cfg = 0;
    m_loadState = SOUND_SET_FREE;
}

// FUNCTION: 0x0014a2d0
// Starts every voice of the slot's set (the sounds named by the set's id table), looped, heard up to 150 m, in the
// group 6 of g_streamGroupLevels (not a priority), then marks the slot started.
void CVehicleSoundSlot::Start()
{
    CSoundParams params;
    params.m_looped = true;
    params.m_group = 6;
    params.m_maxDistance = 150.0f;
    for (unsigned i = 0; i < m_cfg->numGroups; i++) {
        const CgsID *id = &m_cfg->groups[i].id;
        params.m_sound = FindBankSound(m_bank, id, 0);
        StartVoice((CVoice *)m_voices[i], &params);
        if (m_hasSecondVoices)
            StartVoice((CVoice *)m_secondVoices[i], &params);
    }
    m_started = true;
}

// FUNCTION: 0x0014a3e0
// Stops all voices of the slot but keeps them, and marks the slot as not started.
void CVehicleSoundSlot::Stop()
{
    for (unsigned i = 0; i < m_cfg->numGroups; i++) {
        CSfxVoice *v = m_voices[i];
        RwSoundPlay(v->sound, 0);
        RwSoundSetWave(v->sound, 0);
        v->active = false;
        v->startDelay = 0.0f;
        v->flags &= 1;
        if (m_hasSecondVoices) {
            v = m_secondVoices[i];
            RwSoundPlay(v->sound, 0);
            RwSoundSetWave(v->sound, 0);
            v->active = false;
            v->startDelay = 0.0f;
            v->flags &= 1;
        }
    }
    m_started = false;
}

// FUNCTION: 0x0014a490
void CVehicleSoundBanks::Init()
{
    CWaveBank *bank = (CWaveBank *)(m_pad + 8);
    bank->Init();
    bank->m_isHighDetail = true;
    bank->m_voice = 0;
    CVehicleSoundSlot *slots = (CVehicleSoundSlot *)(m_pad + 0xD0);
    for (int i = 0; i < 5; i++) {
        CWaveBank *slotBank = (CWaveBank *)&slots[i];
        slotBank->Init();
        slotBank->m_isHighDetail = false;
        slots[i].m_hasSecondVoices = false;
    }
}
