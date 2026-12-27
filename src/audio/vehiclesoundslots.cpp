// The engine sounds of the cars near the player: five slots (CVehicleSoundSlot), each with a car's bank and its voices.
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
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "audio/trafficaudio.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/soundmgr.h"
#include "audio/sound3d.h"
#include "camera/enginedsp.h"
#include "audio/ambientaudio.h"
#include "audio/trackaudio.h"             // ClampedDot
#include "audio/listener.h"
// enginesoundcfg.h's curve record shares its name with trafficaudio.h's CSoundCurve: rename it here.
#define CSoundCurve CSoundCurveCfg
#include "audio/engineaudio.h"
#undef CSoundCurve
#include "physics/corona.h"
#include "cg1/audioengine.h"
#include "core/conv.h"
#include "core/assign.h"
#include "gamemodes/modec.h"
#include "core/maths.h"
#include "cg1/raceclock.h"
#include "debug/entitymgr.h"
#include "audio/musicplayerdata.h"
#include "game/raceobj.h"
#include <stdio.h>
#include <stdlib.h>
#include "camera/emitterspec.h"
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
    struct Raw { char pad[0x14]; void *h; char pad18[8]; void *h2; char pad24[10]; unsigned char type; char pad2f[2]; unsigned char flags; };
    Raw *r = (Raw *)voice;
    RwSoundStopHandle(r->h, 0);
    RwSoundDetachHandle(r->h, 0);
    if (r->h2) {
        RwSoundStopHandle(r->h2, 0);
        RwSoundDetachHandle(r->h2, 0);
    }
    r->type = 0;
    r->flags &= 1;
}
#include "game/gameobj.h"
extern bool g_esmRegistered;            // 0x004A1DCD
extern bool g_ambTuningRegistered;      // 0x004A1DCC

// FUNCTION: 0x00149fe0
// Loads the bank of the car `id` and takes the voices: one per layer, and a second set of voices when `kind` is set.
bool CVehicleSoundSlot::LoadSet(char kind, CgsID id, int c)
{
    struct Set { char pad00[0x40]; unsigned char count; };
    struct Raw { char pad00[8]; float f08, f0c, f10, f14, f18, f1c, f20; char pad24[0x34 - 0x24]; Set *set; int state; char pad3c[0x68 - 0x3C]; CSfxVoice *voiceA[4]; char pad78[0x98 - 0x78]; CSfxVoice *voiceB[4]; char pad_a8[0xC8 - 0xA8]; char voiceBOn; };
    Raw *r = (Raw *)this;
    if (!Load(kind, id, c))
        return false;
    if (r->state != 5) {
        for (unsigned i = 0; i < r->set->count; i++) {
            r->voiceA[i] = AllocVoiceRec();
            r->voiceBOn = kind;
            if (kind)
                r->voiceB[i] = (CSfxVoice *)((CVoiceSlotPool *)&g_soundMgr.m_player)->Alloc();
        }
        r->state = 5;
    }
    Stop();
    r->f08 = 0.0f;
    r->f0c = 0.0f;
    r->f10 = 0.0f;
    r->f14 = 0.0f;
    r->f18 = 0.0f;
    r->f1c = 0.0f;
    r->f20 = 0.0f;
    return true;
}

// FUNCTION: 0x0014a0d0
// Per-frame engine sound of the slot: while the source car is audible, gathers its engine
// parameters, limits their change, evaluates the layer curves and drives every layer's voices.
// src = the engine audio source (the racer); `layer` is unused here.
void CVehicleSoundSlot::Update(CEngineAudioSource *src, float volume, float load, float layer)
{
    struct Raw
    {
        char                pad00[0x08];
        CEngineAudioParams  prev;               // +0x08
        char                pad24[0x34 - 0x24];
        CEngineSoundCfg    *cfg;                // +0x34
        char                pad38[0x5F - 0x38];
        bool                started;            // +0x5F
        bool                m_60;               // +0x60
        char                pad61[0x68 - 0x61];
        CSound3D           *voiceA[4];          // +0x68
        char                pad78[0x98 - 0x78];
        CSound3D           *voiceB[4];          // +0x98 (the second set, when m_hasSecondVoices)
        char                padA8[0xC8 - 0xA8];
        bool                voiceBOn;           // +0xC8
    };
    Raw *r = (Raw *)this;
    if (!*((char *)src + 0x19A8)) {
        if (r->started)
            Stop();
        return;
    }
    if (!r->started)
        Start();
    if (r->m_60)
        return;
    CEngineAudioParams params;
    GetEngineParamsOf(&params, *src, load);
    LimitParamChange(&r->prev, &params, r->cfg->limits);
    AccumulateVoiceJitter((CVoiceJitter *)this, &params.rpm, (CRacer *)src);
    VehicleSlotEngineStep(&params, (CVoiceJitter *)this, src);
    float out[12][CURVE_OUTPUTS];
    ((CEngineSoundEval *)0)->EvaluateCurves(r->cfg, &params.rpm, out);
    for (unsigned i = 0; i < r->cfg->numGroups; i++) {
        ((CEngineVoice *)src)->Update3D(out[i], r->voiceA[i], volume);
        if (r->voiceBOn)
            ((CEngineVoice *)src)->Update3D(out[i], r->voiceB[i], volume);
    }
    r->prev = params;
}

// FUNCTION: 0x0014a200
// Gives the slot back: stops and frees all its voices and unloads the bank.
void CVehicleSoundSlot::Unload()
{
    struct Set { char pad00[0x40]; unsigned char count; };
    struct Raw { char pad00[0x30]; void *bank; Set *set; void *m_38; char pad3c[0x68 - 0x3C]; CSfxVoice *voiceA[4]; char pad78[0x98 - 0x78]; CSfxVoice *voiceB[4]; char pad_a8[0xC8 - 0xA8]; bool voiceBOn; };
    Raw *r = (Raw *)this;
    Stop();
    for (unsigned i = 0; i < r->set->count; i++) {
        CSfxVoice *v = r->voiceA[i];
        RwSoundStop(v->sound, 0);
        RwSoundSetCallback(v->sound, 0);
        v->active = false;
        v->level = 0.0f;
        v->flags = 0;
        r->voiceA[i] = 0;
        if (r->voiceBOn) {
            v = r->voiceB[i];
            RwSoundStop(v->sound, 0);
            RwSoundSetCallback(v->sound, 0);
            v->active = false;
            v->level = 0.0f;
            v->flags = 0;
            r->voiceB[i] = 0;
        }
    }
    r->voiceBOn = false;
    if (r->bank) {
        g_soundMgr.m_banks.Unload(r->bank);
        r->bank = 0;
    }
    r->set = 0;
    r->m_38 = 0;
}

// FUNCTION: 0x0014a2d0
// Restarts every voice of the slot's set (the sounds named by the set's id table) at a long range
// and priority 6, looped, then marks the slot started (+0x5F).
void CVehicleSoundSlot::Start()
{
    struct Entry { CgsID id; char pad08[8]; };
    struct Set { char pad00[0x3C]; Entry *ids; unsigned char count; };
    struct Raw { char pad00[0x30]; void *bank; Set *set; char pad38[0x68 - 0x38]; CVoice *voiceA[4]; char pad78[0x98 - 0x78]; CVoice *voiceB[4]; char pad_a8[0xC8 - 0xA8]; bool voiceBOn; };
    struct Flag5F { char pad[0x5F]; bool v; };
    Raw *r = (Raw *)this;
    CSoundParams params;
    params.m_looped = true;
    params.m_priority = 6;
    params.m_maxDistance = 150.0f;
    for (unsigned i = 0; i < r->set->count; i++) {
        const CgsID *id = &r->set->ids[i].id;
        params.m_sound = FindBankSound(r->bank, id, 0);
        StartVoice(r->voiceA[i], &params);
        if (r->voiceBOn)
            StartVoice(r->voiceB[i], &params);
    }
    ((Flag5F *)this)->v = true;
}

// FUNCTION: 0x0014a3e0
// Stops all voices of the slot but keeps them, and marks the slot as not started.
void CVehicleSoundSlot::Stop()
{
    struct Set { char pad00[0x40]; unsigned char count; };
    struct Raw { char pad00[0x34]; Set *set; char pad38[0x68 - 0x38]; CSfxVoice *voiceA[4]; char pad78[0x98 - 0x78]; CSfxVoice *voiceB[4]; char pad_a8[0xC8 - 0xA8]; bool voiceBOn; };
    struct Flag5F { char pad[0x5F]; bool v; };
    Raw *r = (Raw *)this;
    for (unsigned i = 0; i < r->set->count; i++) {
        CSfxVoice *v = r->voiceA[i];
        RwSoundStop(v->sound, 0);
        RwSoundSetCallback(v->sound, 0);
        v->active = false;
        v->level = 0.0f;
        v->flags &= 1;
        if (r->voiceBOn) {
            v = r->voiceB[i];
            RwSoundStop(v->sound, 0);
            RwSoundSetCallback(v->sound, 0);
            v->active = false;
            v->level = 0.0f;
            v->flags &= 1;
        }
    }
    ((Flag5F *)this)->v = false;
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
