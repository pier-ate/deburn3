// Player-car engine sound and the shared engine-layer code (provisional; config/tu_split.csv
// tu 395, 0x135F40-0x13E640, .CRT$XCU segment 376; header blocks H1 H2 H3 H5 H4).
#include <string.h>
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/conv.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/soundmgr.h"
#include "audio/sound3d.h"
#include "core/maths.h"
#include "debug/entitymgr.h"
#include "audio/sfxplayer.h"
#include <stdio.h>
#include "core/valuedb.h"
#include "cg1/cgsid.h"
#include "game/input.h"
#include "score/boostbar.h"
#include "game/racers.h"

// FUNCTION: 0x0013e4f0
// Stops every layer voice (this on the stack) and drops the bank.
void CEngineLayers::Stop()
{
    CONV_STACK_THIS();
    if (m_voices[0]) {
        for (int i = 0; i < 6; i++) {
            if (((CVoice *)m_voices[i])->IsPlaying()) {
                CSfxVoice *v = m_voices[i];
                RwSoundStop(v->sound, 0);
                RwSoundSetCallback(v->sound, 0);
                v->active = false;
                v->level = 0.0f;
                v->flags &= 1;
            }
            CSfxVoice *v = m_voices[i];
            RwSoundStop(v->sound, 0);
            RwSoundSetCallback(v->sound, 0);
            v->active = false;
            v->level = 0.0f;
            v->flags = 0;
            m_voices[i] = 0;
        }
    }
    memset(m_sounds, 0, sizeof(m_sounds));
    if (m_bank) {
        g_soundMgr.m_banks.Unload(m_bank);
        m_bank = 0;
    }
}

static const CgsID kEngineDecelId = 0x62072381C4000000ui64;    // sound looked up in the decel bank (0x0039C0A0)

// FUNCTION: 0x0013e5b0
// Loads the deceleration bank (name=EAX, this=EDI) and forgets the sound that was playing.
bool CEngineDecel::Init(const char *name)
{
    if (!m_bank && name) {
        m_bank = g_soundMgr.m_banks.Load(name, 0, 0x2000);
        if (!m_bank)
            return false;
        m_sound = FindBankSound(&kEngineDecelId, m_bank, 0);
    }
    m_rpm = 0.0f;
    m_level = 0.0f;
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

// Takes a voice record from the free list (inlined at 0x13DBC0).
static inline CSfxVoice *AllocVoice()
{
    if (g_numFreeVoices > 0) {
        g_numFreeVoices--;
        g_voiceRecords[g_freeVoiceList[g_numFreeVoices]].flags |= 1;
        return (CSfxVoice *)&g_voiceRecords[g_freeVoiceList[g_numFreeVoices]];
    }
    return 0;
}

// FUNCTION: 0x0013dbc0  (NONMATCHING: the voice record's flags are or-ed through [eax+0x37] after `add eax, base`; ours folds the base into the displacement; tried: pointer local, CSfxVoice cast, memset vs stores)
// Loads the generic bank, takes six voices and looks up the three layer sounds (this on the stack).
bool CEngineLayers::Load()
{
    CONV_STACK_THIS();
    if (!m_bank) {
        m_bank = g_soundMgr.m_banks.Load(g_genericBankPath, 0, 0x2000);
        if (!m_bank)
            return false;
    }
    if (!m_voices[0]) {
        CSfxVoice **voice = m_voices;
        for (int n = 6; n != 0; n--)
            *voice++ = AllocVoice();
    }
    if (!m_sounds[0]) {
        CSound **sound = m_sounds;
        const CEngineLayerCfg *cfg = g_engineLayerCfg;
        for (int n = 3; n != 0; n--)
            *sound++ = FindBankSound(&(cfg++)->id, m_bank, 0);
    }
    memset(&m_state[0], 0, 4 * sizeof(int));
    memset(&m_state[4], 0, 6 * sizeof(int));
    return true;
}

// The racer fields read here (TODO(merge): game/racers.h's CRacer).
struct CRacerVA
{
    char   pad0000[0x40];
    CVec3f m_soundPos;                  // +0x40
    char   pad004C[0x10B8 - 0x4C];
    int    m_gearCount;                 // +0x10B8 counts gear changes
    char   pad10BC[0x18FD - 0x10BC];
    bool   m_drifting;                  // +0x18FD
};

// The racer and car fields read by CEngineLayers::Update (TODO(merge): game/racers.h's CRacer).
struct CRacerLayers
{
    char   pad00[0x10];
    CVec4  m_right;                     // +0x10
    char   pad20[0x10];
    CVec4  m_forward;                   // +0x30
    CVec4  m_pos;                       // +0x40
    char   pad50[0x18FA - 0x50];
    bool   m_18FA;                      // +0x18FA
    char   pad18FB[0x1920 - 0x18FB];
    int    m_kind;                      // +0x1920
    char   pad1924[0x19BC - 0x1924];
    signed char m_slot;                 // +0x19BC index into g_slotCars
};
struct CCarLayers
{
    char pad00[0xBC];
    int  m_bc;                          // +0xBC
    char padC0[0x6A0 - 0xC0];
    char m_wheels[6][0xC0];             // +0x6A0 per-wheel records
    char padB20[0x1169 - 0xB20];
    signed char m_swap;                 // +0x1169
    char pad116A[0x14C8 - 0x116A];
    int  m_14C8;                        // +0x14C8
};

// FUNCTION: 0x0013dca0 (NONMATCHING the call sequence and callee-pop shape match, but the game keeps the 3.0/1.0 layer scales in XMM0/XMM4 stored into the four operator*(float) temps early and builds both CVec4 results from XMM1/XMM2 loaded at the top (frame 0x4c); ours holds the scales in XMM6/XMM7 and shares two temps (frame 0x3c); tried: raw wheel indexing, wheel base pointer, hoisted forward product, scale locals, in-place b via _mm_add_ps)
// Positions the two wheel-pair groups of the car at +-3 across and updates the layer voices of each
// (this=EBX, racer=EDI).
void CEngineLayers::Update(const CRacer *racer)
{
    const CRacerLayers *r = (const CRacerLayers *)racer;
    bool noKind = r->m_kind == 0;
    CCarLayers *car = (CCarLayers *)g_slotCars[r->m_slot].car;
    char (*w)[0xC0] = &car->m_wheels[car->m_swap];
    const void *wheels[4];
    wheels[3] = w[0];
    wheels[1] = w[1];
    wheels[0] = car->m_wheels[3];
    wheels[2] = car->m_wheels[2];
    CVec4 a = Vec4Add(Vec4Add(r->m_pos, r->m_right * g_layerScaleB), r->m_forward * g_layerScaleA);
    CVec4 b = Vec4Add(Vec4Sub(r->m_pos, r->m_right * g_layerScaleB), r->m_forward * g_layerScaleA);
    UpdateLayerGroup(&wheels[0], car->m_14C8 == -1, this, car->m_bc, &m_voices[0], &a, 1, &m_state[0], r->m_18FA, noKind);
    UpdateLayerGroup(&wheels[2], car->m_14C8 == -1, this, car->m_bc, &m_voices[3], &b, 0, &m_state[2], r->m_18FA, noKind);
}


// The game calls the CSoundParams constructor out of line here (0x1CD180, this=EAX) and expands
// it inline in UpdateVoiceD below, as in audio_003.cpp.
#pragma inline_depth(0)
// FUNCTION: 0x00137d90  (NONMATCHING: the game loads the voice separately in each arm (ESI / EDX) so the racer is copied EAX->ESI and the sound object arrives in ECX; ours hoists one voice load and takes the racer in EBX; tried: two arm orders)
// Moves the voice of the loop with the car, or stops it once it has finished (this=ECX, racer=EAX).
void CVehicleAudio::UpdateVoiceC(CRacer *racer, CVehicleAudio *va)
{
    if (va->m_voiceC) {
        if (!((CVoice *)va->m_voiceC)->IsPlaying()) {
            if (va->m_idC == ((CVoice *)va->m_voiceC)->m_id)
                ((CVoice *)va->m_voiceC)->Stop();
        } else if (va->m_idC == ((CVoice *)va->m_voiceC)->m_id) {
            CSoundParams params;
            const CRacerVA *r = (const CRacerVA *)racer;
            params.m_x = r->m_soundPos.x;
            params.m_y = r->m_soundPos.y;
            params.m_z = r->m_soundPos.z;
            ((CVoice *)va->m_voiceC)->SetParams(&params);
            return;
        }
        va->m_voiceC = 0;
    }
}
#pragma inline_depth()

// FUNCTION: 0x00137e20
// The drift loop: started while the racer drifts, moved with the car, faded out afterwards
// (this=EBX, racer=EAX).
void CVehicleAudio::UpdateVoiceD(CRacer *racer, CVehicleAudio *va)
{
    const CRacerVA *r = (const CRacerVA *)racer;
    if (r->m_drifting) {
        CSoundParams params;
        params.m_x = r->m_soundPos.x;
        params.m_y = r->m_soundPos.y;
        params.m_z = r->m_soundPos.z;
        if (!va->m_voiceD) {
            params.m_priority = 1;
            params.m_looped = true;
            params.m_volume = 0.0f;
            params.m_sound = va->m_soundD;
            if (va->m_soundD)
                va->m_voiceD = (CSfxVoice *)g_soundMgr.m_player.Play(&params);
        } else {
            ((CVoice *)va->m_voiceD)->SetParams(&params);
        }
    } else if (va->m_voiceD) {
        CVoice *voice = (CVoice *)va->m_voiceD;
        voice->flags37 |= 4;
        voice->m_fadeA = voice->m_fadeB = 0.1f;
        va->m_voiceD = 0;
    }
}

// The racer fields read by CVehicleAudio::UpdateCommon (TODO(merge): game/racers.h's CRacer).
struct CRacerUC
{
    char  pad00[0x10C3];
    bool  m_10C3;                       // +0x10C3
    char  pad10C4[0x11EE - 0x10C4];
    bool  m_11EE;                       // +0x11EE
    char  pad11EF[0x1350 - 0x11EF];
    float m_1350;                       // +0x1350 time of the next event
    char  pad1354[0x1920 - 0x1354];
    int   m_kind;                       // +0x1920
};

// The racer fields read by 0x137AF0 (TODO(merge): game/racers.h's CRacer).
struct CRacerBoostVol
{
    char  pad00[0x40];
    CVec3f m_pos;                       // +0x40
    char  pad4C[0x11D4 - 0x4C];
    float m_boost;                      // +0x11D4
    char  pad11D8[0x19BC - 0x11D8];
    char  m_slot;                       // +0x19BC
};

// FUNCTION: 0x00137af0
// Moves the timed voice pair with the car and sets their volumes from the boost level
// (racer=ECX, va=ESI; the stack frame is realigned for the 16-byte velocity copy).
void VehicleAudioFunc137AF0(CRacer *racer, CVehicleAudio *va)
{
    const CRacerBoostVol *r = (const CRacerBoostVol *)racer;
    if (!va->m_voiceA)
        return;
    if (va->m_fade < 1.0f)
        va->m_fade += 0.05f;
    CSound3DParams params;
    CVec4 vel;
    vel = g_slotCars[r->m_slot].car->velocity;
    params.vel.x = vel.x;
    params.vel.y = vel.y;
    params.vel.z = vel.z;
    params.pos.x = r->m_pos.x;
    params.pos.y = r->m_pos.y;
    params.pos.z = r->m_pos.z;
    float boost = r->m_boost / g_boostBarSizes[3];
    params.range = ((1.0f - boost) * 0.4f + 0.7f) * (float)va->m_soundA4->m_data->m_sampleRate;
    float v = 0.0f;
    if (!(boost < 0.125f)) {
        if (boost < 0.5f) {
            float t = (boost - 0.125f) * 2.666f;
            v = t * 0.75f;
        } else if (boost < 0.75f) {
            float t = (boost - 0.25f) * 2.0f;
            v = t * 0.75f;
        } else {
            float t = (boost - 0.75f) * 4.0f;
            v = t * 0.25f + 0.75f;
        }
    }
    params.volume = v * va->m_fade;
    ((CSound3D *)va->m_voiceA)->SetParams(&params);
    if (boost < 0.375f) {
        float t = boost * 2.666f;
        v = t * 0.85f;
        if (v < 0.3f)
            v = 0.3f;
    } else if (boost < 0.75f) {
        float t = (boost - 0.375f) * 2.666f;
        t = t * 0.85f;
        v = 0.85f - t;
    } else {
        float t = (boost - 0.75f) * 4.0f;
        v = t * 0.85f;
    }
    params.volume = v * va->m_fade;
    ((CSound3D *)va->m_voiceB)->SetParams(&params);
}

// FUNCTION: 0x001372f0 (NONMATCHING the body, order and convention (this=ECX, racer on the stack, ret 4 via PIN_METHOD) match; only the 0x137D90 call differs: the game passes racer=EAX, va=ECX, ours (that function's convention is itself NONMATCHING) passes va=EAX, racer=EBX; tried: none beyond 0x137D90 variants)
// Per-frame update shared by the player and AI engine sounds (this=ECX, racer on the stack): fades the
// gain in, runs the timed voice pair at +0x74/+0x78 and the layer and loop voices.
void CVehicleAudio::UpdateCommon(CRacer *racer)
{
    const CRacerUC *r = (const CRacerUC *)racer;
    m_layers.Update(racer);
    if (1.0f > m_gain)
        m_gain += g_audio4AE1FC * 0.2f;
    if (r->m_11EE) {
        VehicleAudioFunc137460(this, racer);
        VehicleAudioFunc137AF0(racer, this);
    } else {
        if (m_timer == 0.0f)
            ((CRacerSound *)racer)->Func137950(this);
        if (m_timer > g_worldTime) {
            if (m_voiceA)
                VehicleAudioFunc137AF0(racer, this);
        } else {
            if (m_voiceA) {
                CVoice *voice = (CVoice *)m_voiceA;
                voice->flags37 |= 4;
                voice->m_fadeA = voice->m_fadeB = 0.3f;
                m_voiceA = 0;
            }
            if (m_voiceB) {
                CVoice *voice = (CVoice *)m_voiceB;
                voice->flags37 |= 4;
                voice->m_fadeA = voice->m_fadeB = 0.3f;
                m_voiceB = 0;
            }
            m_timer = 0.0f;
        }
    }
    if (r->m_kind == 0 && r->m_10C3) {
        if (Abs(r->m_1350 - g_worldTime) < 0.01f) {
            m_timer = g_worldTime + 1.2f;
            VehicleAudioFunc137460(this, racer);
        }
    }
    if (!r->m_11EE)
        m_c4 = true;
    UpdateVoiceC(racer, this);
    UpdateVoiceD(racer, this);
}

// The racer fields read by 0x137460 and 0x137950 (TODO(merge): game/racers.h's CRacer).
struct CRacerStart
{
    char   pad00[0x40];
    CVec3f m_pos;                       // +0x40
    char   pad4C[0x11D4 - 0x4C];
    float  m_boost;                     // +0x11D4
    char   pad11D8[0x1920 - 0x11D8];
    int    m_kind;                      // +0x1920
};

// FUNCTION: 0x00137460
// Starts the pair of looped voices of the timed sound (va and racer on the stack, ret 8).
void __stdcall VehicleAudioFunc137460(CVehicleAudio *va, CRacer *racer)
{
    const CRacerStart *r = (const CRacerStart *)racer;
    if (va->m_voiceA)
        return;
    CSoundParams params;
    params.m_x = r->m_pos.x;
    params.m_y = r->m_pos.y;
    params.m_z = r->m_pos.z;
    if (r->m_kind == 0) {
        if (g_752D33 == 1)
            return;
        va->m_fade = 0.0f;
        params.m_priority = 1;
        params.m_volume = 0.0f;
        params.m_looped = true;
        params.m_sound = va->m_soundA4;
        va->m_voiceA = (CSfxVoice *)g_soundMgr.m_player.Play(&params);
        if (!va->m_voiceA)
            return;
        ((CVoice *)va->m_voiceA)->SetMixLevels(1.0f, 1.0f, 1.0f, 0.39f, 1.0f, 1.0f, 1);
        va->m_idA = ((CVoice *)va->m_voiceA)->m_id;
        params.m_sound = va->m_soundA8;
        va->m_voiceB = (CSfxVoice *)g_soundMgr.m_player.Play(&params);
        if (!va->m_voiceB)
            return;
        ((CVoice *)va->m_voiceB)->SetMixLevels(1.0f, 1.0f, 1.0f, 0.39f, 1.0f, 1.0f, 1);
    }
    VehicleAudioFunc137600(racer, va);
}

// Engine-sound ducking: the vehicle sounds stay quiet until this world time (0x0040E12C).
extern float g_engineDuckTime;

// FUNCTION: 0x00137600
// The tail of 0x137460 (racer=EAX, va on the stack, ret 4): turns the racer's boost fill into the
// volumes of the "BoostSml" / sound AC / "BoostBig" one-shot layers and plays each twice
// (kind 0), or plays the AI boost-in sound once (kind 2).
void __stdcall VehicleAudioFunc137600(CRacer *racer, CVehicleAudio *va)
{
    const CRacerStart *r = (const CRacerStart *)racer;
    CSoundParams params;
    params.m_x = r->m_pos.x;
    params.m_y = r->m_pos.y;
    params.m_z = r->m_pos.z;
    float level;
    if (g_worldTime > va->m_timer)
        level = r->m_boost / g_boostBarSizes[3];
    else
        level = 0.6f;
    params.m_looped = false;
    params.m_sound = va->m_soundAC;
    if (r->m_kind == 0) {
        if (level > va->m_gain)
            level = va->m_gain;
        g_engineDuckTime = g_worldTime + 0.1f;
        params.m_priority = 1;
        float sml, mid, big;
        if (level < 0.25f) {
            float t = level * 3.3333333333333335;
            sml = t * 0.18f + 0.24f;
            mid = 0.0f;
            big = 0.0f;
        } else if (level < 0.5f) {
            float t = (level - 0.25f) * 4.0;
            sml = t * 0.28f + 0.42f;
            mid = t * 0.5f;
            big = 0.0f;
        } else if (level < 0.75f) {
            float t = (level - 0.5f) * 4.0;
            sml = 0.7f - t * 0.7f;
            mid = 0.5f;
            big = 0.0f;
        } else {
            float t = (level - 0.75f) * 4.0;
            sml = 0.0f;
            mid = t * -0.25f;
            mid += 0.5f;
            big = t * 0.6f;
        }
        if (sml != 0.0f) {
            CgsID id = CgsIDFromString("BoostSml");
            params.m_sound = g_soundMgr.m_banks.FindSound(&id, 0);
            if (params.m_sound) {
                params.m_volume = sml;
                g_soundMgr.m_player.PlayLooped(&params);
                g_soundMgr.m_player.PlayLooped(&params);
            }
        }
        if (mid != 0.0f) {
            params.m_sound = va->m_soundAC;
            if (params.m_sound) {
                params.m_volume = mid;
                g_soundMgr.m_player.PlayLooped(&params);
                g_soundMgr.m_player.PlayLooped(&params);
            }
        }
        if (big != 0.0f) {
            CgsID id = CgsIDFromString("BoostBig");
            params.m_sound = g_soundMgr.m_banks.FindSound(&id, 0);
            if (params.m_sound) {
                params.m_volume = big;
                g_soundMgr.m_player.PlayLooped(&params);
                g_soundMgr.m_player.PlayLooped(&params);
            }
        }
        va->m_gain = 0.0f;
    } else if (r->m_kind == 2) {
        if (va->m_c4) {
            params.m_priority = 1;
            params.m_volume = g_aiBoostInVolume;
            g_soundMgr.m_player.Play(&params);
            va->m_c4 = false;
        }
    }
}

// FUNCTION: 0x00137950
// Releases the timed voice pair and restarts the single drift-like voice at the racer's boost level
// (this=ECX is the racer, va on the stack, ret 4).
void CRacerSound::Func137950(CVehicleAudio *va)
{
    const CRacerStart *r = (const CRacerStart *)this;
    if (!va->m_voiceA && !va->m_voiceB)
        return;
    if (va->m_voiceA) {
        CVoice *voice = (CVoice *)va->m_voiceA;
        voice->flags37 |= 4;
        voice->m_fadeA = voice->m_fadeB = 0.3f;
        va->m_voiceA = 0;
    }
    if (va->m_voiceB) {
        CVoice *voice = (CVoice *)va->m_voiceB;
        voice->flags37 |= 4;
        voice->m_fadeA = voice->m_fadeB = 0.3f;
        va->m_voiceB = 0;
    }
    va->m_bc = 0;
    CSoundParams params;
    params.m_x = r->m_pos.x;
    params.m_y = r->m_pos.y;
    params.m_z = r->m_pos.z;
    params.m_sound = va->m_soundB0;
    float boost = r->m_boost / g_boostBarSizes[3];
    if (r->m_kind == 0) {
        float scaled = boost * 0.25f;
        params.m_volume = scaled + 0.25f;
        params.m_frequency = ((1.0f - boost) * 0.2f + 0.9f) * (float)va->m_soundB0->m_data->m_sampleRate;
    } else {
        params.m_volume = g_audio47A020;
    }
    params.m_priority = 1;
    params.m_looped = false;
    va->m_voiceC = (CSfxVoice *)g_soundMgr.m_player.Play(&params);
    if (va->m_voiceC)
        va->m_idC = ((CVoice *)va->m_voiceC)->m_id;
}

// FUNCTION: 0x00136120
// Per-frame update of the player car's engine sound.
void CVehicleAudio::Update(int a)
{
    CRacer *racer = (CRacer *)a;
    UpdateCommon(racer);
    UpdateEngine(racer);
    UpdateGearSound(racer);
    m_decel.Update(racer, (const CEngineDecelCfg *)m_cfg);
}

// FUNCTION: 0x00136160  (NONMATCHING: the game stores m_decel.m_bank/m_sound before loading the vtable for Release(); ours loads the vtable first; tried: store order, this->Release())
// Stops the car's voices and releases the deceleration bank, the layers and the sound slot.
void CVehicleAudio::Stop()
{
    for (int i = 0; i < 4; i++) {
        CSfxVoice *voice = (CSfxVoice *)m_voices[i];
        m_ids[i] = 0;
        if (voice) {
            RwSoundStop(voice->sound, 0);
            RwSoundSetCallback(voice->sound, 0);
            voice->active = false;
            voice->level = 0.0f;
            voice->flags &= 1;
            m_voices[i] = 0;
        }
    }
    if (m_decel.m_bank)
        g_soundMgr.m_banks.Unload(m_decel.m_bank);
    m_decel.m_bank = 0;
    m_decel.m_sound = 0;
    this->Release();
    m_layers.Stop();
    if (m_slot) {
        m_slot->Update();
        if (m_slot)
            m_slot->m_inUse = false;
        m_slot = 0;
    }
}

#pragma inline_depth(0)
// FUNCTION: 0x00136c50  (NONMATCHING: register allocation of the voice/zero registers in the tail: game keeps the voice in EDX across the params ctor and zero in ESI; ours ESI and EDI; tried: store order, comparison direction)
// Plays the gear-change sound when the racer's gear counter has gone up, and keeps its voice with
// the car (this=EBX, racer on the stack).
void CVehicleAudio::UpdateGearSound(CRacer *racer)
{
    const CRacerVA *r = (const CRacerVA *)racer;
    if (m_prevGear != 0 && m_prevGear != -1 && r->m_gearCount > m_prevGear) {
        CSoundParams params;
        params.m_volume = m_cfg->m_gearVolume;
        params.m_sound = m_sound18C;
        params.m_x = r->m_soundPos.x;
        params.m_y = r->m_soundPos.y;
        params.m_z = r->m_soundPos.z;
        params.m_priority = 4;
        m_voice190 = g_soundMgr.m_player.Play(&params);
        if (m_voice190) {
            m_voice190->SetMixLevels(1.0f, 1.0f, 0.0f, 0.0f, 0.708f, 0.708f, 1);
            m_id194 = m_voice190->m_id;
        }
    }
    m_prevGear = r->m_gearCount;
    if (m_voice190 && m_voice190->IsPlaying() && m_voice190->m_id == m_id194) {
        CSoundParams params;
        params.m_x = r->m_soundPos.x;
        params.m_y = r->m_soundPos.y;
        params.m_z = r->m_soundPos.z;
        m_voice190->SetParams(&params);
        return;
    }
    m_voice190 = 0;
    m_id194 = 0;
}
#pragma inline_depth()

// FUNCTION: 0x00136460
// Drops the ValueDB registrations of the car's tuning block and frees the block.
void CVehicleAudio::Release()
{
    if (m_registered) {
        UnregisterValue(&m_cfg->m_24);
        UnregisterValue(m_cfg);
        UnregisterValue(&m_cfg->m_decel.m_minRise);
        UnregisterValue(&m_cfg->m_decel.m_maxRise);
        UnregisterValue(&m_cfg->m_decel.m_fadeStart);
        UnregisterValue(&m_cfg->m_decel.m_fadeEnd);
        UnregisterValue(&m_cfg->m_decel.m_trigger);
        UnregisterValue(&m_cfg->m_decel.m_maxFall);
        UnregisterValue(&m_cfg->m_decel.m_volMin);
        UnregisterValue(&m_cfg->m_decel.m_volMax);
        UnregisterValue(&m_cfg->m_gearVolume);
        if (m_registered) {
            m_cfg->m_inUse = false;
            int numCfgs = g_numVehicleCfgs - 1;
            m_cfg = 0;
            g_numVehicleCfgs = numCfgs;
            m_registered = false;
        }
    }
}

// An int variable registered by hand (0x1AEDB0 plus the entry set-up), as in ai/aituning.cpp.
// TODO(merge): belongs in core/valuedb.h.
static __forceinline void RegisterIntValue(int *var, const char *name, const char *group, const char *cfg)
{
    CValueRegistry *r = &g_valueDB->m_registry;
    CValueEntry *e = r->Register(name, group, cfg, 0);
    e->type = VALUE_INT;
    e->var = var;
    e->count = 0;
    *(int *)&e->min = 0;
    *(int *)&e->max = 0;
    r->Apply(e);
    if (r->IsFileEnabled(cfg) == true) {
        r->Notify(e);
    } else {
        e->type = VALUE_FREE;
        r->m_count--;
    }
}

// FUNCTION: 0x00136210
// Picks the tuning block of the car model and registers its values with the ValueDB
// (../Export/ValueDB/VehicleAudio/<model>.cfg).
void CVehicleAudio::Load(CgsID id)
{
    FindConfig(id);
    if (m_registered) {
        char name[16];
        CgsIDToTrimmedString(id, name);
        sprintf(m_cfgPath, "../Export/ValueDB/VehicleAudio/%s.cfg", name);
        g_valueDB->m_registry.RegisterFloat("Car Volume", "VehicleAudio", &m_cfg->m_24, m_cfgPath, 0.0f, 0.0f, 0, 0);
        RegisterIntValue(&m_cfg->m_decel.m_offsetRange, "Wave Attack Offset", "VehicleAudio/Turbo", m_cfgPath);
        g_valueDB->m_registry.RegisterFloat("Rpm to Turbo Falloff Lag", "VehicleAudio/Turbo", &m_cfg->m_decel.m_minRise, m_cfgPath, 0.0f, 0.0f, 0, 0);
        g_valueDB->m_registry.RegisterFloat("Rpm to Turbo Rising Lag", "VehicleAudio/Turbo", &m_cfg->m_decel.m_maxRise, m_cfgPath, 0.0f, 0.0f, 0, 0);
        g_valueDB->m_registry.RegisterFloat("Rpm to Turbo Min Rpm", "VehicleAudio/Turbo", &m_cfg->m_decel.m_fadeStart, m_cfgPath, 0.0f, 0.0f, 0, 0);
        g_valueDB->m_registry.RegisterFloat("Rpm to Turbo Max Rpm Volume", "VehicleAudio/Turbo", &m_cfg->m_decel.m_fadeEnd, m_cfgPath, 0.0f, 0.0f, 0, 0);
        g_valueDB->m_registry.RegisterFloat("Dump Valve Kick-in Min Falloff", "VehicleAudio/Turbo", &m_cfg->m_decel.m_trigger, m_cfgPath, 0.0f, 0.0f, 0, 0);
        g_valueDB->m_registry.RegisterFloat("Dump Valve Kick-in Max Falloff", "VehicleAudio/Turbo", &m_cfg->m_decel.m_maxFall, m_cfgPath, 0.0f, 0.0f, 0, 0);
        g_valueDB->m_registry.RegisterFloat("Dump Valve Volume Min", "VehicleAudio/Turbo", &m_cfg->m_decel.m_volMin, m_cfgPath, 0.0f, 0.0f, 0, 0);
        g_valueDB->m_registry.RegisterFloat("Dump Valve Volume Max", "VehicleAudio/Turbo", &m_cfg->m_decel.m_volMax, m_cfgPath, 0.0f, 0.0f, 0, 0);
        g_valueDB->m_registry.RegisterFloat("Gear Change Volume", "VehicleAudio", &m_cfg->m_gearVolume, m_cfgPath, 0.0f, 0.0f, 0, 0);
    }
}

// Releases a looping voice without clearing the owner's pointer (the stores come later).
static inline void StopLoop(CSfxVoice *v)
{
    RwSoundStop(v->sound, 0);
    RwSoundSetCallback(v->sound, 0);
    v->active = false;
    v->level = 0.0f;
    v->flags &= 1;
}

static const CgsID kEngineSoundD = 0xA3A389300F680000ui64;     // looked up for the drift loop (0x0039BE18)

// FUNCTION: 0x00136f80
// Shared initialisation of the player and AI car sounds (this=ECX): looks up the boost sounds,
// stops the voices and loads the layers.
bool CVehicleAudio::InitCommon(CgsID id, int c)
{
    m_gain = 1.0f;
    CgsID boostLoop = CgsIDFromString("BoostLoop");
    m_soundA4 = g_soundMgr.m_banks.FindSound(&boostLoop, 0);
    CgsID fire = CgsIDFromString("fire");
    m_soundA8 = g_soundMgr.m_banks.FindSound(&fire, 0);
    CgsID boostIn = CgsIDFromString("BoostIn");
    m_soundAC = g_soundMgr.m_banks.FindSound(&boostIn, 0);
    CgsID boostOut = CgsIDFromString("BoostOut");
    m_soundB0 = g_soundMgr.m_banks.FindSound(&boostOut, 0);
    m_bc = 0;
    m_c4 = true;
    if (g_soundMgr.m_surround && !g_surroundTuned) {
        g_vehicleTuned479EC0 = g_vehicleTuned479EC0 * 0.625f;
        g_surroundTuned = true;
    }
    CSfxVoice *voice = m_voiceB;
    if (voice)
        StopLoop(voice);
    voice = m_voiceA;
    m_voiceB = 0;
    if (voice)
        StopLoop(voice);
    voice = m_voiceC;
    m_voiceB = 0;
    m_7c = 0;
    if (voice)
        StopLoop(voice);
    voice = m_voiceD;
    m_voiceC = 0;
    if (voice) {
        voice->flags |= 4;
        ((CVoice *)voice)->m_fadeA = ((CVoice *)voice)->m_fadeB = 0.1f;
        m_voiceD = 0;
    }
    m_id88 = -1;
    m_idC = -1;
    m_timer = 0.0f;
    m_soundD = g_soundMgr.m_banks.FindSound(&kEngineSoundD, 0);
    if (!m_cfg)
        Load(id);
    return m_layers.Load();
}

static const CgsID kEngineSoundId = 0x711E55A786FFF9C0ui64;    // the engine sound in the generic bank (0x0039BD30)

// Takes a free sound set: the wave-dictionary bank first, then the five slots (inlined at 0x135F40).
static __forceinline CVehicleSoundSet *AllocSoundSet()
{
    CVehicleSoundBank *banks = &g_vehicleAudioMgr.m_bank;
    for (unsigned i = 0; i < 1; i++) {
        if (!banks[i].m_inUse) {
            banks[i].m_inUse = true;
            return &banks[i];
        }
    }
    CVehicleSoundSlot *slots = g_vehicleAudioMgr.m_slots;
    for (unsigned i = 0; i < 5; i++) {
        if (!slots[i].m_inUse) {
            slots[i].m_inUse = true;
            return &slots[i];
        }
    }
    return 0;
}

// FUNCTION: 0x00135f40  (NONMATCHING: the voice-release loop uses ECX/EDX where the game uses EAX/ECX and the sound-set search ends 3 bytes shorter; everything else lines up; tried: forceinline search, unsigned loop counters, explicit release statements)
// Sets the player car's engine sound up: sound set, deceleration bank and engine sound.
bool CVehicleAudio::Init(CgsID id, int c)
{
    bool ok = InitCommon(id, c);
    if (g_soundMgr.m_surround && !m_boostBoosted) {
        m_cfg->m_gearVolume = m_cfg->m_gearVolume * 1.2f;
        if (m_cfg->m_gearVolume > 1.0f)
            m_cfg->m_gearVolume = 1.0f;
        m_boostBoosted = true;
    } else {
        m_boostBoosted = false;
    }
    if (ok) {
        if (!m_slot)
            m_slot = (CVehicleSoundSlot *)AllocSoundSet();
        char kind = m_kind;
        ok = m_slot->Play(kind, id, c);
        if (ok) {
            ok = m_decel.Init(m_slot->m_bank->m_name);
            m_sound18C = FindBankSound(&kEngineSoundId, m_slot->m_bank, 0);
            if (!m_sound18C)
                m_sound18C = g_soundMgr.m_banks.FindSound(&kEngineSoundId, 0);
        }
    }
    m_prevGear = 0;
    m_voice190 = 0;
    for (int i = 0; i < 4; i++) {
        CSfxVoice *voice = (CSfxVoice *)m_voices[i];
        m_ids[i] = 0;
        if (voice) {
            RwSoundStop(voice->sound, 0);
            RwSoundSetCallback(voice->sound, 0);
            voice->active = false;
            voice->level = 0.0f;
            voice->flags &= 1;
            m_voices[i] = 0;
        }
    }
    return ok;
}

// FUNCTION: 0x00136da0
void CVehicleAudio::ResetState()
{
    m_slot = 0;
    m_c5 = false;
    m_layers.Clear();
    if (g_boostVolumesRegistered) {
        m_kind = 0;
        m_registered = false;
        m_cfg = 0;
        *(int *)padB8 = 0;
        *(int *)padB4 = 0;
        m_soundB0 = 0;
        m_soundAC = 0;
        m_soundA8 = 0;
        m_soundA4 = 0;
        m_voiceA = 0;
        m_voiceB = 0;
        return;
    }
    m_kind = 0;
    m_registered = false;
    m_cfg = 0;
    *(int *)padB8 = 0;
    *(int *)padB4 = 0;
    m_soundB0 = 0;
    m_soundAC = 0;
    m_soundA8 = 0;
    m_soundA4 = 0;
    m_voiceA = 0;
    m_voiceB = 0;
    g_valueDB->m_registry.RegisterFloat("Boost Volume", g_boostGroupA, &g_boostVolume, g_boostCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Boost Ready Volume", g_boostGroupB, &g_boostReadyVolume, g_boostCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Boost In Volume", g_boostGroupB, &g_boostInVolume, g_boostCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Boost Out Volume", g_boostGroupB, &g_boostOutVolume, g_boostCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Boost Chain Volume", g_boostGroupB, &g_boostChainVolume, g_boostCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Boost Loop Volume", g_boostGroupB, &g_vehicleTuned479EC0, g_boostCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("AI Boost In Volume", g_boostGroupB, &g_aiBoostInVolume, g_boostCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("AI Boost Out Volume", g_boostGroupB, &g_audio47A020, g_boostCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("AI Boost Loop Volume", g_boostGroupB, &g_aiBoostLoopVolume, g_boostCfgPath, 0.0f, 0.0f, 0, 0);
    g_boostVolumesRegistered = true;
}

// FUNCTION: 0x001371a0  (NONMATCHING: one instruction: the game forms the new block's address with `lea eax,[eax+0x479EC8]` where ours emits `add eax, imm` (1 byte shorter); the rest is identical; tried: pointer arithmetic forms, loop shapes)
// Finds the tuning block of a car model that another car of the same kind already loaded, or takes
// a free one and fills in its defaults (this=ECX, id on the stack).
void CVehicleAudio::FindConfig(CgsID id)
{
    unsigned char i;
    for (i = 0; i < 6; i++) {
        if (g_vehicleCfgs[i].m_id == id && g_vehicleCfgs[i].m_kind == m_kind && g_vehicleCfgs[i].m_inUse) {
            m_cfg = &g_vehicleCfgs[i];
            m_registered = false;
            return;
        }
    }
    if (!m_cfg) {
        for (i = 0; i < 6; i++) {
            if (g_vehicleCfgs[i].m_inUse)
                continue;
            CVehicleAudioCfg *cfg = g_vehicleCfgs + i;
            m_cfg = cfg;
            cfg->m_decel.m_minRise = -100.0f;
            cfg->m_decel.m_maxRise = 100.0f;
            cfg->m_decel.m_trigger = -100.0f;
            cfg->m_decel.m_maxFall = -1000.0f;
            cfg->m_decel.m_fadeStart = 2000.0f;
            cfg->m_decel.m_fadeEnd = 7500.0f;
            cfg->m_decel.m_volMin = 0.0f;
            cfg->m_decel.m_volMax = 0.0f;
            cfg->m_gearVolume = 0.5f;
            cfg->m_decel.m_offsetRange = 0;
            cfg->m_kind = 0;
            cfg->m_inUse = false;
            cfg->m_id = 0;
            cfg->m_24 = 1.0f;
            m_cfg->m_id = id;
            m_cfg->m_inUse = true;
            m_cfg->m_kind = m_kind;
            g_numVehicleCfgs++;
            m_registered = true;
            break;
        }
    }
}

// Tuning scales of the per-racer sound update (.data, initialised; 0x003EC0C0..0x003EC0D8).
float g_vehicleSoundTwoPlayerSelf = 0.65f;      // 0x003EC0C0 volume scale of the human slot in split screen
float g_vehicleSoundTwoPlayerOther = 1.0f;      // 0x003EC0C4
float g_vehicleSoundCfgVolume = 1.0f;           // 0x003EC0CC scales the config volume at cfg+0x24
float g_vehicleSoundSpeedLow = 0.6f;            // 0x003EC0D0 low speed bound as a fraction of the car's top speed
float g_vehicleSoundSpeedHigh = 0.85f;          // 0x003EC0D4
float g_vehicleSoundLayerMin = 0.5f;            // 0x003EC0D8 layer scale at full speed

// FUNCTION: 0x0013b270 (NONMATCHING first loop, stack slots, calls and compare shapes match; ours hoists the constant 1 into EBX (push ebx; mov ebx,1 for the numLocal>1 and slot==1 compares, 3 uses with the loop increment) where the game compares against literal 1, and lo/hi land in XMM3/XMM2 where the game has XMM2/XMM3; tried: clamp forms, local order, struct of the three Set arguments (fixes the slot order), unsigned char flags, numLocal>=2 (drops EBX but flips the branch))
// Updates every racer's engine voice, then drives its sound slot with a volume, the engine load and a layer scale
// derived from the car's speed between 60% and 85% of its top speed. set = &g_vehicleAudioMgr.m_set.
void __stdcall UpdateRacerSounds(CVehicleAudioSet *set)
{
    struct Model { char pad00[0x11D4]; float m_boost; char pad11D8[0x11EE - 0x11D8]; bool m_boosting; char pad11EF[0x27D0 - 0x11EF]; int m_layer; };
    struct Car { char pad00[0xBC]; float m_speed; char pad0C0[0x13D4 - 0xC0]; float m_topSpeed; char pad13D8[0x13F4 - 0x13D8]; Model *m_model; };
    struct Racer { char pad00[0x1924]; CVehicleAudioAI *m_voice; char pad1928[0x19BC - 0x1928]; signed char m_slot; };
    struct Voice { char pad00[0x70]; struct { char pad00[0x24]; float m_volume; } *m_cfg; char pad74[0xC6 - 0x74]; bool m_c6; char pad_c7[0x158 - 0xC7]; float m_f18; };
    CVehicleSoundSlot *slots[6];
    for (int i = 0; i < g_raceState.numRacers; i++) {
        Racer *racer = (Racer *)g_raceState.racers[i];
        CVehicleAudioAI *voice = racer->m_voice;
        if (voice) {
            voice->Update((int)racer);
            slots[i] = voice->m_slot;
        } else {
            slots[i] = 0;
        }
    }
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CVehicleSoundSlot *slot = slots[i];
        if (slot) {
            Racer *racer = (Racer *)g_raceState.racers[i];
            Voice *voice = (Voice *)racer->m_voice;
            struct { float layer, volume, load; } p;
            p.layer = 1.0f;
            p.volume = voice->m_cfg->m_volume * g_vehicleSoundCfgVolume;
            p.load = 0.0f;
            if (voice->m_c6) {
                p.load = voice->m_f18;
                Car *car = (Car *)g_slotCars[racer->m_slot].car;
                float lo = car->m_topSpeed * g_vehicleSoundSpeedLow;
                float hi = car->m_topSpeed * g_vehicleSoundSpeedHigh;
                float t = car->m_speed * 2.2369363f;
                if (t < lo)
                    t = lo;
                else if (t > hi)
                    t = hi;
                if (Abs(hi - lo) > 1.5258789e-05f) {
                    t = (t - lo) / (hi - lo);
                    ((float *)((char *)set + 0x1E0))[car->m_model->m_layer] = t;
                    p.layer = (g_vehicleSoundLayerMin - 1.0f) * t + 1.0f;
                }
                if (car->m_model->m_boosting)
                    p.layer = ((1.0f - car->m_model->m_boost / g_boostBarSizes[3]) * 0.5f + 0.5f) * p.layer;
                if (g_raceState.numLocal > 1)
                    p.volume = (*((char *)slot + 0x5E) == 1 ? g_vehicleSoundTwoPlayerSelf : g_vehicleSoundTwoPlayerOther) * p.volume;
            }
            slot->Set((int)racer, *(int *)&p.volume, *(int *)&p.load, *(int *)&p.layer);
        }
    }
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
float g_vehicleTuned479EC0;                              // 0x00479ec0
// ==== end datadefs ====
