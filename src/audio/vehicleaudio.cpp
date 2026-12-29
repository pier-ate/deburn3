// The sounds of a racer's car: gear changes, boost, the horn, and the skid layers of its wheels
// (CSkidLayers), with their tuning values.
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
#include "core/inobject.h"
#include <string.h>
#include "core/rdataconst.h"
#include "core/rdataconst.h"
#include "core/conv.h"
#include "audio/vehicleaudiomgr.h"
#include "physics/cardamage.h"
#include "audio/vehiclesoundpool.h"
#include "audio/soundmgr.h"
#include "audio/sound3d.h"
#include "core/maths.h"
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
#include "vehicle/surfacetypes.h"

// The file's own constants, in the game's order.
const CgsID kPlayerHornSound = 0xA3A389300F680000ui64;  // "P1HORN", the player's horn, 0x0039BE18
const float krSpeedVolumeLow    = 0.0f;
const float krSpeedVolumeHigh   = 0.85f;
const float krSpeedPitchLow     = 0.0f;
const float krSpeedPitchHigh    = 0.75f;
const float krLevelQuarter      = 0.25f;
const float krLoopMixFrontLeft  = 1.0f;
const float krLoopMixFrontRight = 1.0f;
const float krLoopMixCentre     = 1.0f;
const float krLoopMixSub        = 0.39f;
const float krLoopMixRearLeft   = 1.0f;
const float krLoopMixRearRight  = 1.0f;
const float krBoostLoopSurroundScale  = 0.625f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants389(float r) { return r * krSpeedVolumeLow + r * krSpeedVolumeHigh + r * krSpeedPitchLow + r * krSpeedPitchHigh; }
// Explicit zeros in the game's order. g_numVehicleCfgs must be defined in this file: CSkidLayers::Clear (0x13B480) differs otherwise.
int g_numVehicleCfgs = 0;                                       // 0x004A1DC0
bool g_surroundTuned = false;                                   // 0x004A1DC4
bool g_boostVolumesRegistered = false;                          // 0x004A1DC5
bool g_skidTuned = false;                                       // 0x004A1DC6
extern const char *g_soundSurfaceCfg;                                   // 0x003EC094
extern const char *g_soundSurfaceGroup[10];                             // 0x003EC098
#define REG_ROW_OUT(name, cv, sf, gi, fld) \
    g_valueDB->m_registry.RegisterFloat(name, g_soundSurfaceGroup[gi], &m_curves[cv].fld[sf], g_soundSurfaceCfg, 0.0f, 0.0f, 0, 0)

// ValueDB cfg and groups of the skid-layer tuning (Sound/Skids.cfg), .data 0x003EC0E0-0x003EC0FC. The pointers
// are reloaded for every registration, as in CVehicleAudioSet::Init.
extern const char *g_skidCfg;                                   // 0x003EC0E0
extern const char *g_skidGroup[7];                              // 0x003EC0E4
#define SKID_OUT(name, gi, var) \
    g_valueDB->m_registry.RegisterFloat(name, g_skidGroup[gi], var, g_skidCfg, 0.0f, 0.0f, 0, 0)



// The surface byte of a wheel record (+0xB0). Must be an 8-bit bitfield, as in the game.
struct CEngineWheelSurface {
    unsigned char pad00[0xB0];
    unsigned short kind : 8;            // +0xB0 surface kind
};

extern CSkidLayerCfg g_skidLayerCfg[3];              // 0x003EC108


// FUNCTION: 0x00136c50
// Plays the gear-change sound when the racer's gear counter has gone up, and keeps its voice with
// the car (this=EBX, racer on the stack).
void CVehicleAudio::UpdateGearSound(CRacer *racer)
{
    const CRacer *r = racer;
    if (m_prevGear != 0 && m_prevGear != -1 && r->Damage().gear > m_prevGear) {
        CgsSoundParams params;
        params.m_volume = m_cfg->m_gearVolume;
        params.m_sound = m_gearSound;
        params.m_x = r->Position().x;
        params.m_y = r->Position().y;
        params.m_z = r->Position().z;
        params.m_group = 4;
        m_gearVoice = g_soundMgr.m_player.Play(&params);
        if (m_gearVoice) {
            m_gearVoice->SetMixLevels(1.0f, 1.0f, 0.0f, 0.0f, 0.708f, 0.708f, 1);
            m_gearVoiceId = m_gearVoice->m_id;
        }
    }
    m_prevGear = r->Damage().gear;
    if (m_gearVoice && m_gearVoice->IsPlaying() && m_gearVoice->m_id == m_gearVoiceId) {
        CgsSoundParams params;
        params.m_x = r->Position().x;
        params.m_y = r->Position().y;
        params.m_z = r->Position().z;
        m_gearVoice->SetParams(&params);
        return;
    }
    m_gearVoice = 0;
    m_gearVoiceId = 0;
}
// The initialised globals 0x3EC07C-0x3EC228 stand in the game's order from here on: the compiler lays them out as defined.
int g_playerCarSoundMonitorId = -1;                  // 0x003EC07C reset to 0 once the player voices are cleared
const char *g_miscSoundCfgPath = "../export/ValueDB/Sound/Misc.cfg"; // 0x003EC080
const char *g_boostGroupA = "Sound/Misc";           // 0x003EC084
const char *g_boostGroupB = "Sound/Boost";          // 0x003EC088

// FUNCTION: 0x00136da0
// Empties the car's sound state and, the first time, registers the boost volumes with the ValueDB (Sound/Misc.cfg). Of the
// nine only "AI Boost In Volume" is heard (PlayBoostIn): the loops and one-shots of a local player have their volumes in the code.
void CVehicleAudio::ResetState()
{
    m_slot = 0;
    m_inUse = false;
    m_layers.Clear();
    if (g_boostVolumesRegistered) {
        m_kind = 0;
        m_registered = false;
        m_cfg = 0;
        *(int *)padB8 = 0;
        *(int *)padB4 = 0;
        m_boostOutSound = 0;
        m_boostInSound = 0;
        m_boostFireSound = 0;
        m_boostLoopSound = 0;
        m_boostLoopVoice = 0;
        m_boostFireVoice = 0;
        return;
    }
    m_kind = 0;
    m_registered = false;
    m_cfg = 0;
    *(int *)padB8 = 0;
    *(int *)padB4 = 0;
    m_boostOutSound = 0;
    m_boostInSound = 0;
    m_boostFireSound = 0;
    m_boostLoopSound = 0;
    m_boostLoopVoice = 0;
    m_boostFireVoice = 0;
    g_valueDB->m_registry.RegisterFloat("Boost Volume", g_boostGroupA, &g_boostVolume, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Boost Ready Volume", g_boostGroupB, &g_boostReadyVolume, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Boost In Volume", g_boostGroupB, &g_boostInVolume, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Boost Out Volume", g_boostGroupB, &g_boostOutVolume, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Boost Chain Volume", g_boostGroupB, &g_boostChainVolume, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Boost Loop Volume", g_boostGroupB, &g_boostLoopVolume, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("AI Boost In Volume", g_boostGroupB, &g_aiBoostInVolume, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("AI Boost Out Volume", g_boostGroupB, &g_aiBoostOutVolume, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("AI Boost Loop Volume", g_boostGroupB, &g_aiBoostLoopVolume, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_boostVolumesRegistered = true;
}

// Releases a looping voice without clearing the owner's pointer (the stores come later).
static inline void StopLoop(CSfxVoice *v)
{
    RwSoundPlay(v->sound, 0);
    RwSoundSetWave(v->sound, 0);
    v->active = false;
    v->startDelay = 0.0f;
    v->flags &= 1;
}


// FUNCTION: 0x00136f80
// Shared initialisation of the player and AI car sounds (this=ECX): looks up the boost sounds,
// stops the voices and loads the layers.
bool CVehicleSound::Init(CgsID id, int racerSlot)
{
    CVehicleAudio *self = (CVehicleAudio *)this;       // the base is a view: the fields live in CVehicleAudio / CVehicleAudioAI
    self->m_boostInGain = 1.0f;
    CgsID boostLoop = CgsIDFromString("BoostLoop");
    self->m_boostLoopSound = g_soundMgr.m_banks.FindSound(&boostLoop, 0);
    CgsID fire = CgsIDFromString("fire");
    self->m_boostFireSound = g_soundMgr.m_banks.FindSound(&fire, 0);
    CgsID boostIn = CgsIDFromString("BoostIn");
    self->m_boostInSound = g_soundMgr.m_banks.FindSound(&boostIn, 0);
    CgsID boostOut = CgsIDFromString("BoostOut");
    self->m_boostOutSound = g_soundMgr.m_banks.FindSound(&boostOut, 0);
    self->m_bc = 0;
    self->m_boostInReady = true;
    if (g_soundMgr.m_surround && !g_surroundTuned) {
        g_boostLoopVolume = g_boostLoopVolume * krBoostLoopSurroundScale;
        g_surroundTuned = true;
    }
    CSfxVoice *voice = self->m_boostFireVoice;
    if (voice)
        StopLoop(voice);
    voice = self->m_boostLoopVoice;
    self->m_boostFireVoice = 0;
    if (voice)
        StopLoop(voice);
    voice = self->m_boostOutVoice;
    self->m_boostFireVoice = 0;
    self->m_unusedVoice = 0;
    if (voice)
        StopLoop(voice);
    voice = self->m_hornVoice;
    self->m_boostOutVoice = 0;
    if (voice) {
        voice->flags |= 4;
        ((CVoice *)voice)->m_fadeA = ((CVoice *)voice)->m_fadeB = kTenth;
        self->m_hornVoice = 0;
    }
    self->m_id88 = -1;
    self->m_boostOutId = -1;
    self->m_boostSoundEnd = 0.0f;
    self->m_hornSound = g_soundMgr.m_banks.FindSound(&kPlayerHornSound, 0);
    if (!self->m_cfg)
        Load(id);
    return self->m_layers.Load();
}

// FUNCTION: 0x001371a0
// Finds the tuning block of a car model that another car of the same kind already loaded, or takes
// a free one and fills in its defaults (this=ECX, id on the stack).
void CVehicleAudio::FindConfig(CgsID id)
{
    unsigned char i = 0;
    while (i < 6) {
        if (g_vehicleCfgs[i].m_id == id) {
            if (g_vehicleCfgs[i].m_kind == m_kind) {
                if (g_vehicleCfgs[i].m_id == id && g_vehicleCfgs[i].m_kind == m_kind && g_vehicleCfgs[i].m_inUse) {
                    m_cfg = &g_vehicleCfgs[i];
                    m_registered = false;
                    return;
                }
            }
        }
        i++;
    }
    if (m_cfg) {
        return;
    }
    for (i = 0; i < 6; i++) {
        if (g_vehicleCfgs[i].m_inUse)
            continue;
        CVehicleAudioCfg *cfg = g_vehicleCfgs + i;
        m_cfg = i + g_vehicleCfgs;
        cfg->m_decel.m_maxFallStep = -100.0f;       // the game's own -100.0f constant (0x3B1748), not -kHundred
        cfg->m_decel.m_maxRise = kHundred;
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
        cfg->m_volume = 1.0f;
        m_cfg->m_id = id;
        m_cfg->m_inUse = true;
        m_cfg->m_kind = m_kind;
        g_numVehicleCfgs++;
        m_registered = true;
        break;
    }
}

void UpdateBoostSound(CRacer *racer, CVehicleAudio *va);

// FUNCTION: 0x001372f0
// The per-frame update that the sounds of players' and other cars share (this=ECX, racer on the stack): the tyres, the
// boost (its two loops at +0x74/+0x78 while the racer boosts, and for 1.2 seconds after a boost start, the reward for the
// right touch of the accelerator before the start of the race) and the horn.
// A boost soon after the last one begins more quietly: m_boostInGain takes five seconds to come back.
void CVehicleSound::Update(int a)
{
    CVehicleAudio *self = (CVehicleAudio *)this;       // the base is a view: the fields live in CVehicleAudio / CVehicleAudioAI
    CRacer *racer = (CRacer *)a;
    const CRacer *r = racer;
    self->m_layers.Update(racer);
    if (1.0f > self->m_boostInGain)
        self->m_boostInGain += g_timeStep * kFifth;
    if (r->progress.boostBar.m_boosting) {
        StartBoostSound(self, racer);
        UpdateBoostSound(racer, self);
        self->m_boostSoundEnd = 0.0f;
    } else {
        if (self->m_boostSoundEnd == 0.0f)
            ((CRacerSound *)racer)->StopBoostSound(self);
        if (self->m_boostSoundEnd > g_worldTime) {
            if (self->m_boostLoopVoice)
                UpdateBoostSound(racer, self);
        } else {
            if (self->m_boostLoopVoice) {
                CVoice *voice = (CVoice *)self->m_boostLoopVoice;
                voice->flags37 |= VOICEF_RELEASE;
                voice->m_fadeA = voice->m_fadeB = 0.3f;
                self->m_boostLoopVoice = 0;
            }
            if (self->m_boostFireVoice) {
                CVoice *voice = (CVoice *)self->m_boostFireVoice;
                voice->flags37 |= VOICEF_RELEASE;
                voice->m_fadeA = voice->m_fadeB = 0.3f;
                self->m_boostFireVoice = 0;
            }
            self->m_boostSoundEnd = 0.0f;
        }
    }
    if (r->progress.kind == RACERKIND_PLAYER && r->Damage().boostStart) {
        if (Abs(r->progress.startTime - g_worldTime) < kHundredth) {
            self->m_boostSoundEnd = g_worldTime + 1.2f;
            StartBoostSound(self, racer);
        }
    }
    if (!r->progress.boostBar.m_boosting)
        self->m_boostInReady = true;
    CVehicleAudio::UpdateBoostOut(self, racer);
    CVehicleAudio::UpdateHorn(self, racer);
}


// FUNCTION: 0x00137460
// The boost begins (va and racer on the stack, ret 8): starts the two loops of a local player's boost (roar and fire), then
// the one-shot sound. In a replay a local player's boost makes neither.
void __stdcall StartBoostSound(CVehicleAudio *va, CRacer *racer)
{
    const CRacer *r = racer;
    if (va->m_boostLoopVoice)
        return;
    CSoundParams params;
    params.m_x = r->Position().x;
    params.m_y = r->Position().y;
    params.m_z = r->Position().z;
    if (r->progress.kind == RACERKIND_PLAYER) {
        if (g_replayPlaying == 1)
            return;
        va->m_boostFade = 0.0f;
        params.m_group = 1;
        params.m_volume = 0.0f;
        params.m_looped = true;
        params.m_sound = va->m_boostLoopSound;
        va->m_boostLoopVoice = (CSfxVoice *)g_soundMgr.m_player.Play(&params);
        if (!va->m_boostLoopVoice)
            return;
        ((CVoice *)va->m_boostLoopVoice)->SetMixLevels(krLoopMixFrontLeft, krLoopMixFrontRight, krLoopMixCentre, krLoopMixSub, krLoopMixRearLeft, krLoopMixRearRight, 1);
        va->m_boostLoopId = ((CVoice *)va->m_boostLoopVoice)->m_id;
        params.m_sound = va->m_boostFireSound;
        va->m_boostFireVoice = (CSfxVoice *)g_soundMgr.m_player.Play(&params);
        if (!va->m_boostFireVoice)
            return;
        ((CVoice *)va->m_boostFireVoice)->SetMixLevels(krLoopMixFrontLeft, krLoopMixFrontRight, krLoopMixCentre, krLoopMixSub, krLoopMixRearLeft, krLoopMixRearRight, 1);
    }
    PlayBoostIn(racer, va);
}

// The engines are quieter until this world time, so that a sound in front of them is heard (0x0040E12C).
#define g_engineDuckTime IN_OBJECT(g_vehicleAudioMgr, 0xc, float *)  // 0x0040E12C

// FUNCTION: 0x00137600
// The tail of 0x137460 (racer=EAX, va on the stack, ret 4): turns the racer's boost fill into the
// volumes of the "BoostSml" / "BoostIn" / "BoostBig" one-shot layers and plays each twice (a local player, kind 0),
// or plays "BoostIn" once (a player on another console, kind 2). AI cars make no such sound.
void __stdcall PlayBoostIn(CRacer *racer, CVehicleAudio *va)
{
    const CRacer *r = racer;
    CSoundParams params;
    params.m_x = r->Position().x;
    params.m_y = r->Position().y;
    params.m_z = r->Position().z;
    float level;
    if (g_worldTime > va->m_boostSoundEnd)
        level = r->progress.boostBar.m_fill / g_boostBarSizes[3];
    else
        level = 0.6f;
    params.m_looped = false;
    params.m_sound = va->m_boostInSound;
    if (r->progress.kind == RACERKIND_PLAYER) {
        if (level > va->m_boostInGain)
            level = va->m_boostInGain;
        g_engineDuckTime = g_worldTime + kTenth;
        params.m_group = 1;
        float sml, mid, big;
        if (level < krLevelQuarter) {
            float t = level * 3.3333332008785725;     // the game's own double (0x3B1D60), not 10/3
            sml = t * 0.179999992f + 0.24f;
            mid = 0.0f;
            big = 0.0f;
        } else if (level < 0.5f) {
            float t = (level - krLevelQuarter) * 4.0;
            sml = t * kPoint28 + kPoint42;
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
                g_soundMgr.m_player.PlayOnStream(&params);
                g_soundMgr.m_player.PlayOnStream(&params);
            }
        }
        if (mid != 0.0f) {
            params.m_sound = va->m_boostInSound;
            if (params.m_sound) {
                params.m_volume = mid;
                g_soundMgr.m_player.PlayOnStream(&params);
                g_soundMgr.m_player.PlayOnStream(&params);
            }
        }
        if (big != 0.0f) {
            CgsID id = CgsIDFromString("BoostBig");
            params.m_sound = g_soundMgr.m_banks.FindSound(&id, 0);
            if (params.m_sound) {
                params.m_volume = big;
                g_soundMgr.m_player.PlayOnStream(&params);
                g_soundMgr.m_player.PlayOnStream(&params);
            }
        }
        va->m_boostInGain = 0.0f;
    } else if (r->progress.kind == RACERKIND_NETWORK) {
        if (va->m_boostInReady) {
            params.m_group = 1;
            params.m_volume = g_aiBoostInVolume;
            g_soundMgr.m_player.Play(&params);
            va->m_boostInReady = false;
        }
    }
}

// FUNCTION: 0x00137950
// The boost ends: fades its two loops out and plays "BoostOut", louder and lower the more boost is left.
// `this` is the racer. Only a local player's car has the loops, so for the others it returns at once and their volume of
// "BoostOut" is never used.
void CRacerSound::StopBoostSound(CVehicleAudio *va)
{
    const CRacer *r = (const CRacer *)this;
    if (!va->m_boostLoopVoice && !va->m_boostFireVoice)
        return;
    if (va->m_boostLoopVoice) {
        CVoice *voice = (CVoice *)va->m_boostLoopVoice;
        voice->flags37 |= VOICEF_RELEASE;
        voice->m_fadeA = voice->m_fadeB = 0.3f;
        va->m_boostLoopVoice = 0;
    }
    if (va->m_boostFireVoice) {
        CVoice *voice = (CVoice *)va->m_boostFireVoice;
        voice->flags37 |= VOICEF_RELEASE;
        voice->m_fadeA = voice->m_fadeB = 0.3f;
        va->m_boostFireVoice = 0;
    }
    va->m_bc = 0;
    CSoundParams params;
    params.m_x = r->Position().x;
    params.m_y = r->Position().y;
    params.m_z = r->Position().z;
    params.m_sound = va->m_boostOutSound;
    float boost = r->progress.boostBar.m_fill / g_boostBarSizes[3];
    if (r->progress.kind == RACERKIND_PLAYER) {
        float scaled = boost * 0.25f;
        params.m_volume = scaled + 0.25f;
        params.m_frequency = ((1.0f - boost) * kFifth + kPoint9) * (float)va->m_boostOutSound->m_data->m_sampleRate;
    } else {
        params.m_volume = g_aiBoostOutVolume;
    }
    params.m_group = 1;
    params.m_looped = false;
    va->m_boostOutVoice = (CSfxVoice *)g_soundMgr.m_player.Play(&params);
    if (va->m_boostOutVoice)
        va->m_boostOutId = ((CVoice *)va->m_boostOutVoice)->m_id;
}

// FUNCTION: 0x00137af0
// Moves the two loops of the boost with the car and sets their volumes from the fill of the boost bar
// (racer=ECX, va=ESI; the stack frame is realigned for the 16-byte velocity copy).
void UpdateBoostSound(CRacer *racer, CVehicleAudio *va)
{
    const CRacer *r = racer;
    if (!va->m_boostLoopVoice)
        return;
    if (va->m_boostFade < 1.0f)
        va->m_boostFade += kTwentieth;
    CSound3DParams params;
    CVec4 vel;
    vel = g_slotCars[r->progress.slot].car->Velocity();
    params.vel.x = vel.x;
    params.vel.y = vel.y;
    params.vel.z = vel.z;
    params.pos.x = r->Position().x;
    params.pos.y = r->Position().y;
    params.pos.z = r->Position().z;
    float boost = r->progress.boostBar.m_fill / g_boostBarSizes[3];
    params.frequency = ((1.0f - boost) * 0.4f + 0.7f) * (float)va->m_boostLoopSound->m_data->m_sampleRate;  // the frequency: higher as the bar empties
    // The roar: silent below an eighth of the bar, 0.75 at a half; there it falls back to 0.375 (as the game has it), and rises
    // to 0.75 at three quarters and 1 at the full bar.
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
    params.volume = v * va->m_boostFade;
    ((CSound3D *)va->m_boostLoopVoice)->SetParams(&params);
    // The fire: from 0.3 at the empty bar up to 0.85 at three eighths, down to nothing at three quarters, up again to 0.85.
    if (boost < kThreeEighths) {
        float t = boost * 2.666f;
        v = t * kPoint85;
        if (v < 0.3f)
            v = 0.3f;
    } else if (boost < 0.75f) {
        float t = (boost - kThreeEighths) * 2.666f;
        t = t * kPoint85;
        v = kPoint85 - t;
    } else {
        float t = (boost - 0.75f) * 4.0f;
        v = t * kPoint85;
    }
    params.volume = v * va->m_boostFade;
    ((CSound3D *)va->m_boostFireVoice)->SetParams(&params);
}

// The game calls the audio engine's plain constructor here (CgsSoundParams, 0x1CD180) and expands the inline
// CSoundParams() in UpdateHorn below: the two types must stay.
// FUNCTION: 0x00137d90
// Moves the "BoostOut" sound with the car, or forgets it once it has finished. The early returns must stay.
void CVehicleAudio::UpdateBoostOut(CVehicleAudio *va, CRacer *racer)
{
    if (!va->m_boostOutVoice)
        return;
    if (!((CVoice *)va->m_boostOutVoice)->IsPlaying()) {
        if (va->m_boostOutId == ((CVoice *)va->m_boostOutVoice)->m_id)
            ((CVoice *)va->m_boostOutVoice)->Stop();
        va->m_boostOutVoice = 0;
        return;
    }
    if (va->m_boostOutId != ((CVoice *)va->m_boostOutVoice)->m_id) {
        va->m_boostOutVoice = 0;
        return;
    }
    CgsSoundParams params;
    const CRacer *r = racer;
    params.m_x = r->Position().x;
    params.m_y = r->Position().y;
    params.m_z = r->Position().z;
    ((CVoice *)va->m_boostOutVoice)->SetParams(&params);
}

// FUNCTION: 0x00137e20
// The horn of a racer's car: started while it is held, moved with the car, faded out afterwards. It starts with the volume 0 and
// nothing here raises it (SetParams leaves a volume that is not set as it is), so it is not heard.
void CVehicleAudio::UpdateHorn(CVehicleAudio *va, CRacer *racer)
{
    const CRacer *r = racer;
    if (r->progress.hornOn) {
        CSoundParams params;
        params.m_x = r->Position().x;
        params.m_y = r->Position().y;
        params.m_z = r->Position().z;
        if (!va->m_hornVoice) {
            params.m_group = 1;
            params.m_looped = true;
            params.m_volume = 0.0f;
            params.m_sound = va->m_hornSound;
            if (va->m_hornSound)
                va->m_hornVoice = (CSfxVoice *)g_soundMgr.m_player.Play(&params);
        } else {
            ((CVoice *)va->m_hornVoice)->SetParams(&params);
        }
    } else if (va->m_hornVoice) {
        CVoice *voice = (CVoice *)va->m_hornVoice;
        voice->flags37 |= VOICEF_RELEASE;
        voice->m_fadeA = voice->m_fadeB = kTenth;
        va->m_hornVoice = 0;
    }
}

// .data words that CVehicleAudioSet::Init (0x137F50) reads and writes (initialised in the image).
extern int g_aiCarSoundMonitorId;                    // 0x003EC068 (vehicleaudiomgr.cpp)
const char *g_soundMiscCfg = "../export/ValueDB/Sound/Misc.cfg";    // 0x003EC08C ValueDB cfg of the misc tuning
const char *g_soundMiscGroup = "Sound/Misc/Vehicle Volume Tailoff"; // 0x003EC090
const char *g_soundSurfaceCfg = "../export/ValueDB/Sound/Surface.cfg";  // 0x003EC094
// 0x003EC098: ValueDB groups of the surface rows, in address order (the rows of m_curves are not).
const char *g_soundSurfaceGroup[10] = { "None", "Tarmac", "Offline Tarmac", "Gravel", "Pavement", "Snow",
                                        "Offline Gravel", "Metal", "Wood", "Concrete" };
// Tuning scales of the per-racer sound update (0x003EC0C0..0x003EC0D8).
float g_vehicleSoundTwoPlayerHighDetail = 0.65f;          // 0x003EC0C0 volume scale in split screen: of the car with the bank of high detail, and of the others
float g_vehicleSoundTwoPlayerLowDetail = 1.0f;          // 0x003EC0C4
float g_vehicleSoundMasterScale = 0.88f;            // 0x003EC0C8 applied to the master gain after its ValueDB load
float g_vehicleSoundCfgVolume = 1.0f;               // 0x003EC0CC scales the config volume at cfg+0x24
float g_vehicleSoundSpeedLow = 0.6f;                // 0x003EC0D0 low speed bound as a fraction of the car's top speed
float g_vehicleSoundSpeedHigh = 0.85f;              // 0x003EC0D4 (initialised .data in the game, not a run-time copy of kPoint85)
float g_vehicleSoundLayerMin = 0.5f;                // 0x003EC0D8 layer scale at full speed
int g_vehicleSoundMonitorId = -1;                     // 0x003EC0DC set to 0 after the surface rows are filled in
const char *g_skidCfg = "../export/ValueDB/Sound/Skids.cfg";    // 0x003EC0E0
const char *g_skidGroup[7] = { "Sound/Skids", "Sound/Skids/Sample1", "Sound/Skids/Sample1/Variant1",
                               "Sound/Skids/Sample2", "Sound/Skids/Sample2/Variant1",
                               "Sound/Skids/Sample3", "Sound/Skids/Sample3/Variant1" };    // 0x003EC0E4

// CValueRegistry::RegisterFloat (0x1AEE20) with the tuning arguments of this module (no range, count 0,
// flags 0) as the game's compiler inlined it into 0x137F50 for the first registrations.
// CValueRegistry::Register (0x1AEDB0) as the game inlined it into RegisterFloat. Must stay a function of its own.
static __forceinline CValueEntry *RegisterEntryInline(CValueRegistry *r, const char *name, const char *group,
                                                      const char *cfg)
{
    char tag[16];
    unsigned hash = ValueDBMakeKey(name, group, cfg);
    int slot = r->m_cursor;
    while (r->m_entries[slot].type != VALUE_FREE) {
        if (++slot >= r->m_capacity)
            slot = 0;
    }
    r->m_cursor = slot;
    sprintf(tag, "GtCommVa%04d", slot);
    CValueEntry *e = &r->m_entries[slot];
    e->name  = name;
    e->group = group;
    e->cfg   = cfg;
    e->hash  = hash;
    e->flags = 0;
    r->m_count++;
    return e;
}

static __forceinline void RegisterFloatInline(const char *name, const char *group, float *var, const char *cfg)
{
    CValueDB *db = g_valueDB;
    CValueRegistry *r = &db->m_registry;
    CValueEntry *e = RegisterEntryInline(r, name, group, cfg);
    e->type  = VALUE_FLOAT;
    e->var   = var;
    e->count = 0;
    e->min   = 0.0f;
    e->max   = 0.0f;
    r->Apply(e);
    if (r->IsFileEnabled(cfg) == true) {
        r->Notify(e);
    } else {
        e->type = VALUE_FREE;
        r->m_count--;
    }
}

#define REG_ROW_INL(name, cv, sf, gi, fld) \
    RegisterFloatInline(name, g_soundSurfaceGroup[gi], &m_curves[cv].fld[sf], g_soundSurfaceCfg)

// One surface row of curve 0 ("Tarmac ..." names) / curve 1 (plain names): min/max speed, volume, pitch.
#define REG_C0(K, s, gi) \
    K("Tarmac Min Speed", 0, s, gi, m_lo); K("Tarmac Max Speed", 0, s, gi, m_hi); \
    K("Tarmac Min Vol", 0, s, gi, m_volLo); K("Tarmac Max Vol", 0, s, gi, m_volHi); \
    K("Tarmac Min Pitch", 0, s, gi, m_pitchLo); K("Tarmac Max Pitch", 0, s, gi, m_pitchHi)
#define REG_C1(K, s, gi) \
    K("Min Speed", 1, s, gi, m_lo); K("Max Speed", 1, s, gi, m_hi); \
    K("Min Vol", 1, s, gi, m_volLo); K("Max Vol", 1, s, gi, m_volHi); \
    K("Min Pitch", 1, s, gi, m_pitchLo); K("Max Pitch", 1, s, gi, m_pitchHi)

// The address of g_playerCarSoundMonitorId / AIMark / RowMark must not be taken anywhere: Init below differs otherwise.

// FUNCTION: 0x00137f50
// Clears the player and AI voice sets, fills in the default surface curves and registers every tuning
// value of the vehicle sounds with the ValueDB (Sound/Misc.cfg, Sound/Surface.cfg).
// The pointer locals of the two clearing loops must stay.
void CVehicleAudioSet::Init()
{
    for (unsigned i = 0; i < 2; i++) {
        CVehicleAudio *player = &m_player[i];
        player->ResetState();
        CEngineDecel *decel = &player->m_decel;
        decel->m_bank = 0;
        decel->m_sound = 0;
        decel->m_voice = 0;
        player->m_kind = 1;
        if (g_playerCarSoundMonitorId == -1)
            g_playerCarSoundMonitorId = 0;
        *(int *)player->padC0 = i;
    }
    for (unsigned i = 0; i < 5; i++) {
        CVehicleAudioAI *aiCar = &m_ai[i];
        ((CVehicleAudio *)aiCar)->ResetState();
        if (g_aiCarSoundMonitorId == -1)
            g_aiCarSoundMonitorId = 0;
        CVoice **voices = (CVoice **)aiCar->m_flightVoices;
        aiCar->m_bank = 0;
        voices[0] = 0;
        voices[1] = 0;
        aiCar->m_player = i;
    }
    for (int s = 0; s < 10; s++) {
        m_curves[0].m_lo[s] = 0.0f;
        m_curves[0].m_hi[s] = kHundred;
        m_curves[0].m_volLo[s] = 0.0f;
        m_curves[0].m_volHi[s] = 1.0f;
        m_curves[0].m_pitchLo[s] = 0.5f;
        m_curves[0].m_pitchHi[s] = 1.0f;
        m_curves[1].m_lo[s] = 0.0f;
        m_curves[1].m_hi[s] = kHundred;
        m_curves[1].m_volLo[s] = 0.0f;
        m_curves[1].m_volHi[s] = 1.0f;
        m_curves[1].m_pitchLo[s] = 0.5f;
        m_curves[1].m_pitchHi[s] = 1.0f;
    }

    RegisterFloatInline("Start Speed (Percent of MaxSpeed)", g_soundMiscGroup, &g_vehicleSoundSpeedLow, g_soundMiscCfg);
    RegisterFloatInline("End Speed (Percent of MaxSpeed)", g_soundMiscGroup, &g_vehicleSoundSpeedHigh, g_soundMiscCfg);
    RegisterFloatInline("End Volume", g_soundMiscGroup, &g_vehicleSoundLayerMin, g_soundMiscCfg);
    RegisterFloatInline("Race Car Master Gain", g_soundMiscGroup, &g_vehicleSoundCfgVolume, g_soundMiscCfg);
    g_vehicleSoundCfgVolume = g_vehicleSoundMasterScale * g_vehicleSoundCfgVolume;
    RegisterFloatInline("High Detail ESM 2 player gain", g_soundMiscGroup, &g_vehicleSoundTwoPlayerHighDetail, g_soundMiscCfg);
    RegisterFloatInline("Low Detail ESM 2 player gain", g_soundMiscGroup, &g_vehicleSoundTwoPlayerLowDetail, g_soundMiscCfg);

    // Curve 0 (the tarmac voices 0 and 1 of UpdateRoadNoise). The numbers are the row of the curves (NOISEROW_) and
    // the place of its group in g_soundSurfaceGroup.
    REG_C0(REG_ROW_INL, 0, 0);
    REG_C0(REG_ROW_INL, 1, 1);
    REG_C0(REG_ROW_INL, 2, 9);
    REG_C0(REG_ROW_INL, 3, 2);
    REG_C0(REG_ROW_INL, 4, 3);
    REG_ROW_INL("Tarmac Min Speed", 0, 7, 6, m_lo);
    REG_ROW_INL("Tarmac Max Speed", 0, 7, 6, m_hi);
    REG_ROW_INL("Tarmac Min Vol", 0, 7, 6, m_volLo);
    REG_ROW_OUT("Tarmac Max Vol", 0, 7, 6, m_volHi);
    REG_ROW_OUT("Tarmac Min Pitch", 0, 7, 6, m_pitchLo);
    REG_ROW_OUT("Tarmac Max Pitch", 0, 7, 6, m_pitchHi);
    REG_C0(REG_ROW_OUT, 5, 4);
    REG_C0(REG_ROW_OUT, 6, 5);
    REG_C0(REG_ROW_OUT, 8, 7);
    REG_C0(REG_ROW_OUT, 9, 8);
    // Curve 1 (its voices 2 and 3, of the surface itself).
    REG_C1(REG_ROW_OUT, 0, 0);
    REG_C1(REG_ROW_OUT, 1, 1);
    REG_C1(REG_ROW_OUT, 2, 9);
    REG_C1(REG_ROW_OUT, 3, 2);
    REG_C1(REG_ROW_OUT, 4, 3);
    REG_C1(REG_ROW_OUT, 7, 6);
    REG_C1(REG_ROW_OUT, 5, 4);
    REG_C1(REG_ROW_OUT, 6, 5);
    REG_C1(REG_ROW_OUT, 8, 7);
    REG_C1(REG_ROW_OUT, 9, 8);

    // The row for each kind of surface that a wheel can stand on (those not set: 0, None).
    m_row[SURFACE_ROAD_SNOW] = NOISEROW_SNOW;
    m_row[SURFACE_OFFLINE_SNOW] = NOISEROW_SNOW;
    m_row[SURFACE_ROAD_COBBLES] = NOISEROW_WOOD;
    m_row[SURFACE_ROAD_SNOWY_COBBLES] = NOISEROW_WOOD;
    m_row[SURFACE_ROAD_RUMBLE_STRIP] = NOISEROW_WOOD;
    m_row[SURFACE_OFFLINE_RUMBLE_STRIP] = NOISEROW_WOOD;
    m_row[SURFACE_NONE] = NOISEROW_NONE;
    m_row[SURFACE_ROAD_TARMAC] = NOISEROW_TARMAC;
    m_row[SURFACE_ROAD_CHEVRONS] = NOISEROW_TARMAC;
    m_row[SURFACE_OFFLINE_TARMAC] = NOISEROW_TARMAC;
    m_row[SURFACE_ROAD_DIRT] = NOISEROW_GRAVEL;
    m_row[SURFACE_ROAD_GRAVEL] = NOISEROW_GRAVEL;
    m_row[SURFACE_ROAD_CONCRETE] = NOISEROW_CONCRETE;
    m_row[SURFACE_OFFLINE_CONCRETE] = NOISEROW_CONCRETE;
    m_row[SURFACE_OFFLINE_DIRT] = NOISEROW_GRAVEL;
    m_row[SURFACE_OFFLINE_GRASS] = NOISEROW_GRAVEL;
    m_row[SURFACE_OFFLINE_GRAVEL] = NOISEROW_GRAVEL;
    m_row[SURFACE_FOLIAGE] = NOISEROW_GRAVEL;
    m_row[SURFACE_ROAD_PAVING] = NOISEROW_PAVEMENT;
    m_row[SURFACE_OFFLINE_PAVEMENT] = NOISEROW_PAVEMENT;
    m_row[SURFACE_ROAD_METAL_GRILLE] = NOISEROW_METAL;
    if (g_vehicleSoundMonitorId == -1)
        g_vehicleSoundMonitorId = 0;
}

// FUNCTION: 0x0013b270
// Updates every racer's car sounds, then drives its sound slot with a volume, the level of the turbo and a layer scale
// derived from the car's speed between 60% and 85% of its top speed. set = &g_vehicleAudioMgr.m_set.
// Must stay: the three arms that set `t`, the boost factor in two statements, and racers[i] read again for Update.
void __stdcall UpdateRacerSounds(CVehicleAudioSet *set)
{
    CVehicleSoundSlot *slots[6];
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CRacer *racer = g_raceState.racers[i];
        CVehicleAudio *voice = (CVehicleAudio *)racer->progress.voice;    // or a CVehicleAudioAI; both have m_slot, m_cfg and m_kind at the same places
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
            CRacer *racer = g_raceState.racers[i];
            CVehicleAudio *voice = (CVehicleAudio *)racer->progress.voice;
            struct { float layer, volume, load; } p;
            p.load = 0.0f;
            p.layer = 1.0f;
            p.volume = voice->m_cfg->m_volume * g_vehicleSoundCfgVolume;
            if (voice->m_kind) {
                p.load = voice->m_decel.m_level;
                CCarEntity *car = (CCarEntity *)g_slotCars[racer->progress.slot].car;
                float lo = car->m_maxSpeedInBoost * g_vehicleSoundSpeedLow;
                float hi = car->m_maxSpeedInBoost * g_vehicleSoundSpeedHigh;
                float speed = car->m_speed * 2.2369363f;    // m/s to mph
                float t;
                if (lo > speed)
                    t = lo;
                else if (speed > hi)
                    t = hi;
                else
                    t = speed;
                if (!(Abs(hi - lo) <= kNearZero)) {       // must stay `!(<=)`: a NaN range enters
                    t = (t - lo) / (hi - lo);
                    set->m_whooshPitch[car->m_racer->progress.playerIndex] = t;
                    p.layer = (g_vehicleSoundLayerMin - 1.0f) * t + 1.0f;
                }
                if (car->m_racer->progress.boostBar.m_boosting) {
                    float f = (1.0f - car->m_racer->progress.boostBar.m_fill / g_boostBarSizes[3]) * 0.5f;
                    p.layer = (f + 0.5f) * p.layer;
                }
                if (g_raceState.numLocal > 1)
                    p.volume = (slot->m_isHighDetail == 1 ? g_vehicleSoundTwoPlayerHighDetail : g_vehicleSoundTwoPlayerLowDetail) * p.volume;
            }
            slot->Update((CEngineAudioSource *)g_raceState.racers[i], p.volume, p.load, p.layer);
        }
    }
}

// The three layer blocks are 0x48 bytes apart from 0x003EC108; the tuned floats start at +8 of each.
#define LCF(base, k) ((float *)g_skidLayerCfg + (base) + (k))
#define SKID_INL(name, gi, var) RegisterFloatInline(name, g_skidGroup[gi], var, g_skidCfg)

// FUNCTION: 0x0013b480
// Empties the skid layers (voices, sounds, bank), restarts the sample-start generator and, the first time, registers
// the skid-layer tuning (Sound/Skids.cfg) with the ValueDB. The first 43 registrations are expanded inline.
// The clearing loops must walk a pointer: memset and index loops give other code.
void CSkidLayers::Clear()
{
    CSfxVoice **voice = m_voices;
    for (int n = 6; n != 0; n--)
        *voice++ = 0;
    CSound **sound = m_sounds;
    for (int n = 3; n != 0; n--)
        *sound++ = 0;
    m_bank = 0;
    m_randB = 0x2B9D6F8;
    m_randA = (int)0xFD462907;
    if (g_skidTuned)
        return;

    SKID_INL("Maximum Slip", 0, &g_maxSlip);
    SKID_INL("Maximum Spin", 0, &g_maxSpin);
    SKID_INL("Emitter Distance AT", 0, &g_skidEmitterForward);
    SKID_INL("Emitter Distance RIGHT", 0, &g_skidEmitterSide);
    SKID_INL("SlipSpin Lag Min", 0, &g_slipRateLo);
    SKID_INL("SlipSpin Lag Max", 0, &g_slipRateHi);
    SKID_INL("Wheel Mode 'Driving' Multipler", 0, &g_wheelSlipScale[0]);
    SKID_INL("Wheel Mode 'StartLine' Multipler", 0, &g_wheelSlipScale[1]);
    SKID_INL("Wheel Mode 'Donuts' Multipler", 0, &g_wheelSlipScale[2]);
    SKID_INL("Wheel Mode 'Drift' Multipler", 0, &g_wheelSlipScale[3]);
    SKID_INL("Wheel Mode 'Skid' Multipler", 0, &g_wheelSlipScale[4]);
    SKID_INL("Wheel Mode 'LockUp' Multipler", 0, &g_wheelSlipScale[5]);
    SKID_INL("Wheel Mode 'OutOfControl' Multipler", 0, &g_wheelSlipScale[6]);
    SKID_INL("Left Pitch Offset", 0, &g_skidPitchOffset[0]);
    SKID_INL("Right Pitch Offset", 0, &g_skidPitchOffset[1]);
    SKID_INL("Crash Volume Multipler", 0, &g_skidCrashVolumeScale);
    SKID_INL("Slip Speed Multipler", 0, &g_slipPositiveScale);

    // Sample 1: curve points of the slip and spin volume (group 1) and frequency (group 2).
    SKID_INL("Sample 1 Slip Volume Input Point  0 (X)", 1, LCF(2, 0));
    SKID_INL("Sample 1 Slip Volume Output Point 0 (Y)", 1, LCF(2, 1));
    SKID_INL("Sample 1 Slip Volume Input Point  1 (X)", 1, LCF(2, 2));
    SKID_INL("Sample 1 Slip Volume Output Point 1 (Y)", 1, LCF(2, 3));
    SKID_INL("Sample 1 Slip Frequency Input Point  0 (X)", 2, LCF(2, 4));
    SKID_INL("Sample 1 Slip Frequency Output Point 0 (Y)", 2, LCF(2, 5));
    SKID_INL("Sample 1 Slip Frequency Input Point  1 (X)", 2, LCF(2, 6));
    SKID_INL("Sample 1 Slip Frequency Output Point 1 (Y)", 2, LCF(2, 7));
    SKID_INL("Sample 1 Spin Volume Input Point  0 (X)", 1, LCF(2, 8));
    SKID_INL("Sample 1 Spin Volume Output Point 0 (Y)", 1, LCF(2, 9));
    SKID_INL("Sample 1 Spin Volume Input Point  1 (X)", 1, LCF(2, 10));
    SKID_INL("Sample 1 Spin Volume Output Point 1 (Y)", 1, LCF(2, 11));
    SKID_INL("Sample 1 Spin Frequency Input Point  0 (X)", 2, LCF(2, 12));
    SKID_INL("Sample 1 Spin Frequency Output Point 0 (Y)", 2, LCF(2, 13));
    SKID_INL("Sample 1 Spin Frequency Input Point  1 (X)", 2, LCF(2, 14));
    SKID_INL("Sample 1 Spin Frequency Output Point 1 (Y)", 2, LCF(2, 15));
    // Sample 2 (groups 3 and 4).
    SKID_INL("Sample 2 Slip Volume Input Point  0 (X)", 3, LCF(20, 0));
    SKID_INL("Sample 2 Slip Volume Output Point 0 (Y)", 3, LCF(20, 1));
    SKID_INL("Sample 2 Slip Volume Input Point  1 (X)", 3, LCF(20, 2));
    SKID_INL("Sample 2 Slip Volume Output Point 1 (Y)", 3, LCF(20, 3));
    SKID_INL("Sample 2 Slip Frequency Input Point  0 (X)", 4, LCF(20, 4));
    SKID_INL("Sample 2 Slip Frequency Output Point 0 (Y)", 4, LCF(20, 5));
    SKID_INL("Sample 2 Slip Frequency Input Point  1 (X)", 4, LCF(20, 6));
    SKID_INL("Sample 2 Slip Frequency Output Point 1 (Y)", 4, LCF(20, 7));
    SKID_INL("Sample 2 Spin Volume Input Point  0 (X)", 3, LCF(20, 8));
    SKID_INL("Sample 2 Spin Volume Output Point 0 (Y)", 3, LCF(20, 9));
    SKID_OUT("Sample 2 Spin Volume Input Point  1 (X)", 3, LCF(20, 10));
    SKID_OUT("Sample 2 Spin Volume Output Point 1 (Y)", 3, LCF(20, 11));
    SKID_OUT("Sample 2 Spin Frequency Input Point  0 (X)", 4, LCF(20, 12));
    SKID_OUT("Sample 2 Spin Frequency Output Point 0 (Y)", 4, LCF(20, 13));
    SKID_OUT("Sample 2 Spin Frequency Input Point  1 (X)", 4, LCF(20, 14));
    SKID_OUT("Sample 2 Spin Frequency Output Point 1 (Y)", 4, LCF(20, 15));
    // Sample 3 (groups 5 and 6).
    SKID_OUT("Sample 3 Slip Volume Input Point  0 (X)", 5, LCF(38, 0));
    SKID_OUT("Sample 3 Slip Volume Output Point 0 (Y)", 5, LCF(38, 1));
    SKID_OUT("Sample 3 Slip Volume Input Point  1 (X)", 5, LCF(38, 2));
    SKID_OUT("Sample 3 Slip Volume Output Point 1 (Y)", 5, LCF(38, 3));
    SKID_OUT("Sample 3 Slip Frequency Input Point  0 (X)", 6, LCF(38, 4));
    SKID_OUT("Sample 3 Slip Frequency Output Point 0 (Y)", 6, LCF(38, 5));
    SKID_OUT("Sample 3 Slip Frequency Input Point  1 (X)", 6, LCF(38, 6));
    SKID_OUT("Sample 3 Slip Frequency Output Point 1 (Y)", 6, LCF(38, 7));
    SKID_OUT("Sample 3 Spin Volume Input Point  0 (X)", 5, LCF(38, 8));
    SKID_OUT("Sample 3 Spin Volume Output Point 0 (Y)", 5, LCF(38, 9));
    SKID_OUT("Sample 3 Spin Volume Input Point  1 (X)", 5, LCF(38, 10));
    SKID_OUT("Sample 3 Spin Volume Output Point 1 (Y)", 5, LCF(38, 11));
    SKID_OUT("Sample 3 Spin Frequency Input Point  0 (X)", 6, LCF(38, 12));
    SKID_OUT("Sample 3 Spin Frequency Output Point 0 (Y)", 6, LCF(38, 13));
    SKID_OUT("Sample 3 Spin Frequency Input Point  1 (X)", 6, LCF(38, 14));
    SKID_OUT("Sample 3 Spin Frequency Output Point 1 (Y)", 6, LCF(38, 15));
    g_skidTuned = true;
}

// Takes a voice record from the free list (inlined at 0x13DBC0).
// The voice pool inside g_soundMgr.m_player (0x0040B844): records at +4 (0x0040B848; there are 140, the last 18 of this
// view are the channels and the groups' levels: CVoiceSlotPool), the free
// stack at +0x2784 (0x0040DFC8) and its depth at +0x2884 (0x0040E0C8). One aggregate: the game
// reloads the depth after the flag store.
struct CSoundPlayerVoices
{
    char          pad0000[4];
    CVoiceRec     records[158];         // +0x0004
    unsigned char freeList[256];        // +0x2784
    unsigned int  numFree;              // +0x2884
    char          pad2888[0x2890 - 0x2888];
};

static inline CSfxVoice *AllocVoice()
{
    CSoundPlayerVoices *pool = (CSoundPlayerVoices *)&g_soundMgr.m_player;
    if (pool->numFree > 0) {
        pool->numFree--;
        CVoiceRec *rec = &pool->records[pool->freeList[pool->numFree]];
        rec->flags |= 1;
        return (CSfxVoice *)&pool->records[pool->freeList[pool->numFree]];
    }
    return 0;
}

// FUNCTION: 0x0013dbc0
// Loads the generic bank, takes six voices and looks up the three layer sounds. Must stay: cfg and sound counted up in
// statements of their own, and the state cleared by two loops that walk a pointer (not memset).
bool CSkidLayers::Load()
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
        const CSkidLayerCfg *cfg = g_skidLayerCfg;
        for (int n = 3; n != 0; n--) {
            *sound = FindBankSound(m_bank, &cfg->id, 0);
            cfg++;
            sound++;
        }
    }
    int *st = m_state;
    for (int i = 4; i != 0; i--)
        *st++ = 0;
    int *rest = &m_state[4];
    for (int i = 6; i != 0; i--)
        *rest++ = 0;
    return true;
}

// FUNCTION: 0x0013dca0
// The tyre sounds of a car: the wheels of the left and of the right side each sound from a place 3 m to that side. The
// two side products (the same vector, to the left) must be taken into vectors of their own first.
void CSkidLayers::Update(const CRacer *racer)
{
    const CRacer *r = racer;
    bool isLocalPlayer = r->progress.kind == RACERKIND_PLAYER;
    CCarEntity *car = g_slotCars[r->progress.slot].car;
    // The front and the last wheel of each side, the left one first.
    const void *wheels[2][2] = { { &car->m_wheels[1], &car->m_wheels[car->m_numWheels - 1] },
                                 { &car->m_wheels[0], &car->m_wheels[car->m_numWheels - 2] } };
    CVec4 pos[2];
    CVec4 toLeft = r->Left() * g_skidEmitterSide;
    CVec4 offRight = r->Left() * g_skidEmitterSide;     // taken off
    pos[0] = Vec4Add(Vec4Add(r->Position(), toLeft), r->At() * g_skidEmitterForward);
    pos[1] = Vec4Add(Vec4Sub(r->Position(), offRight), r->At() * g_skidEmitterForward);
    UpdateSkidSide(wheels[0], this, car->m_speed, &m_voices[0], &pos[0], 1, m_slip, r->progress.crashing, isLocalPlayer, car->m_gearbox.m_gear == -1);
    UpdateSkidSide(wheels[1], this, car->m_speed, &m_voices[3], &pos[1], 0, &m_slip[2], r->progress.crashing, isLocalPlayer, car->m_gearbox.m_gear == -1);
}

// A point of the one-segment piecewise-linear curves that SideVolume and SidePitch look up at `level`.
struct SLayerCurvePt { float x, y; };
// The curves of one slip direction: volume, and one pitch curve per row (m_row is always 0). CSkidLayerCfg::m_cfg holds two:
// "Slip", the car is faster than the wheel, and "Spin", the wheel is faster than the car.
struct SLayerSide { SLayerCurvePt vol[2]; SLayerCurvePt pitch[1][2]; };
struct SLayerCfgSides { CgsID id; SLayerSide side[2]; };        // slip, spin: CSkidLayerCfg with its curves typed (TODO: merge the two)
static __forceinline float LayerClamp(float v, float lo, float hi)
{
    if (lo > v)
        v = lo;
    else if (v > hi)
        v = hi;
    return v;
}

// Limits a wheel's slip to [-g_maxSpin, g_maxSlip].
static __forceinline void SlipClamp(float &v)
{
    if (v > 0.0f) {
        if (v > g_maxSlip)
            v = g_maxSlip;
    } else {
        float t = 0.0f - v;
        if (t < 0.0f)
            t = 0.0f;
        else if (t > g_maxSpin)
            t = g_maxSpin;
        v = 0.0f - t;
    }
}

static __forceinline void SetLayerPos(CSoundParams &params, const CVec4 &pos)
{
    params.m_pos.x = pos.x;
    params.m_pos.y = pos.y;
    params.m_pos.z = pos.z;
}

static __forceinline float SideVolume(const SLayerSide *s, float level)
{
    float v = LayerClamp(level, s->vol[0].x, s->vol[1].x);
    unsigned int j = 0;
    do {
        if (v >= s->vol[j].x && s->vol[j + 1].x > v)
            break;
        j++;
    } while (j < 1);
    float d = s->vol[j + 1].x - s->vol[j].x;
    if (d != 0.0f) {
        float y0 = s->vol[j].y;
        return ((v - s->vol[j].x) / d) * (s->vol[j + 1].y - y0) + y0;
    }
    return s->vol[j].y;
}

static __forceinline float SidePitch(const SLayerSide *s, signed char rowByte, float level)
{
    int row = rowByte;
    float v = LayerClamp(level, s->pitch[row][0].x, s->pitch[row][1].x);
    unsigned int j = 0;
    do {
        if (v >= s->pitch[row][j].x && s->pitch[row][j + 1].x > v)
            break;
        j++;
    } while (j < 1);
    float d = s->pitch[row][j + 1].x - s->pitch[row][j].x;
    if (d != 0.0f) {
        float y0 = s->pitch[row][j].y;
        return ((v - s->pitch[row][j].x) / d) * (s->pitch[row][j + 1].y - y0) + y0;
    }
    return s->pitch[row][j].y;
}

// A wheel that turns too slowly for the car's speed (it brakes) counts more the faster the car is.
static __forceinline float SlipWithSign(float v, float signedSpeed)
{
    if (v > 0.0f)
        return v * g_slipPositiveScale * signedSpeed;
    return v;
}

// One step of the layers' additive generator (CSkidLayers::m_randA / m_randB).
struct SLayerRand { int a, b; };
static __forceinline int LayerRandStep(SLayerRand *r)
{
    r->a = (r->a << 16) + ((r->a >> 16) + r->b);
    r->b = r->a + r->b;
    return r->a;
}

// FUNCTION: 0x0013de10
// The skid sounds of the wheels of one side: the wheels' smoothed slip makes a level (fully on tarmac, concrete, pavement and
// most wood, half on metal and snow, not at all on gravel: the kinds are those of CVehicleAudioSet::Init); by their curves three
// layers get a volume and a pitch from it and start, retune or stop their voice.
// crashing = the racer is crashing (quieter by g_skidCrashVolumeScale), reversing = in reverse gear.
// Most of the odd forms here (small helpers, results in locals of their own, calls repeated in each arm) are needed for
// the bytes.
void __stdcall UpdateSkidSide(const void *const *wheels, CSkidLayers *layers, float speed, CSfxVoice **voices,
                                const CVec4 *pos, unsigned char side, float *state, bool crashing,
                                bool isLocalPlayer, bool reversing)
{
    float level = 0.0f;
    float signedSpeed = reversing ? 0.0f - speed : speed;
    for (int w = 0; w < 2; w++) {
        const CWheelRec *wh = (const CWheelRec *)wheels[w];
        float v;
        if (wh->m_onGround) {
            float circumference = wh->m_radius * 6.2831855f;
            float turns = wh->m_spinRate * 0.15915494f;               // turns a second
            v = SlipWithSign((signedSpeed - turns * circumference) * g_wheelSlipScale[wh->m_skidState], signedSpeed);
        } else {
            v = 0.0f;
        }
        float cur = state[w];
        float d = v - cur;
        if (d < g_slipRateLo)
            d = g_slipRateLo;
        else if (d > g_slipRateHi)
            d = g_slipRateHi;
        v = d + cur;
        SlipClamp(v);
        state[w] = v;
        float weight;
        switch (((const CEngineWheelSurface *)wheels[w])->kind) {
        case SURFACE_ROAD_TARMAC: case SURFACE_ROAD_CONCRETE: case SURFACE_ROAD_CHEVRONS: case SURFACE_ROAD_COBBLES:
        case SURFACE_ROAD_PAVING: case SURFACE_ROAD_RUMBLE_STRIP: case SURFACE_OFFLINE_TARMAC: case SURFACE_OFFLINE_CONCRETE:
        case SURFACE_OFFLINE_PAVEMENT: case SURFACE_OFFLINE_RUMBLE_STRIP:
            weight = 1.0f;
            break;
        default:
            weight = 0.0f;
            break;
        case SURFACE_ROAD_SNOWY_COBBLES: case SURFACE_ROAD_METAL_GRILLE: case SURFACE_ROAD_SNOW: case SURFACE_OFFLINE_SNOW:
            weight = 0.5f;
            break;
        }
        level += weight * v;
    }
    SlipClamp(level);
    const SLayerCfgSides *cfg = (const SLayerCfgSides *)g_skidLayerCfg;
    for (int i = 0; i < 3; i++, cfg++) {
        // Must start from side[1].
        const SLayerSide *spinCurves = &cfg->side[1];
        const SLayerSide *slipCurves = spinCurves - 1;
        CSoundParams params;
        if (isLocalPlayer)
            params.m_group = 5;
        else
            params.m_group = 7;
        float rate = (float)layers->m_sounds[i]->m_data->m_sampleRate;
        int u = (side + i) ? 0 : 3;
        float vol, pitch;
        // Never runs, but both calls must stay: the compiler builds the first expansion of a helper differently.
        if (0) {
            vol = SideVolume(slipCurves, level);
            pitch = SidePitch(slipCurves, layers->m_row[u], level);
        }
        if (level >= 0.0f) {
            float v = SideVolume(slipCurves, level);       // must stay a local of its own
            // The byte local and the border behind it must stay, in both arms.
            signed char row = (signed char)layers->m_row[u];
            BLOCK_BORDER(row_fwd);
            vol = v;
            float f = SidePitch(slipCurves, row, level);
            pitch = f + rate;                       // must be added in each arm
        } else {
            level = 0.0f - level;
            float v = SideVolume(spinCurves, level);
            signed char row = (signed char)layers->m_row[u];
            BLOCK_BORDER(row_back);
            vol = v;
            float f = SidePitch(spinCurves, row, level);
            pitch = f + rate;
        }
        float freq = (side ? g_skidPitchOffset[0] : g_skidPitchOffset[1]) + pitch;
        if (crashing)
            vol = g_skidCrashVolumeScale * vol;
        params.m_frequency = freq;
        params.m_volume = vol;
        SetLayerPos(params, *pos);
        float av = Abs(vol);
        // IsPlaying must be asked in each arm.
        if (kNearZero >= av) {
            if (((CVoice *)voices[i])->IsPlaying()) {
                CSfxVoice *sv = voices[i];
                RwSoundPlay(sv->sound, 0);
                RwSoundSetWave(sv->sound, 0);
                sv->active = false;
                sv->startDelay = 0.0f;
                sv->flags &= 1;
            }
        } else {
            if (!((CVoice *)voices[i])->IsPlaying()) {
                params.m_sound = layers->m_sounds[i];
                LayerRandStep((SLayerRand *)&layers->m_randA);
                params.m_looped = true;
                CSoundFormat fmt = params.m_sound->m_data->m_format;
                params.m_startSample = (unsigned int)layers->m_randA % (unsigned int)((8.0f / fmt.m_bits) * (float)fmt.m_size);
                StartVoice((CVoice *)voices[i], &params);
            } else {
                ((CVoice *)voices[i])->SetParams(&params);
            }
        }
    }
}

// FUNCTION: 0x0013e4f0
// Stops every layer voice (this on the stack) and drops the bank.
void CSkidLayers::Stop()
{
    CONV_STACK_THIS();
    if (m_voices[0]) {
        for (int i = 0; i < 6; i++) {
            if (((CVoice *)m_voices[i])->IsPlaying()) {
                CSfxVoice *v = m_voices[i];
                RwSoundPlay(v->sound, 0);
                RwSoundSetWave(v->sound, 0);
                v->active = false;
                v->startDelay = 0.0f;
                v->flags &= 1;
            }
            CSfxVoice *v = m_voices[i];
            RwSoundPlay(v->sound, 0);
            RwSoundSetWave(v->sound, 0);
            v->active = false;
            v->startDelay = 0.0f;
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

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
float g_boostLoopVolume;                              // 0x00479ec0
const char *g_genericBankPath = "sound\\generic.awd";    // 0x003EC100
CSkidLayerCfg g_skidLayerCfg[3] = {                  // 0x003EC108
    { 0x5B568666B7D60000ui64, 0.0f, 0.0f, 5.0f, 0.75f, 2.0f, 100.0f, 7.0f, -2000.0f, 2.0f, 0.0f, 10.0f, 0.5f, 2.0f,
      -100.0f, 7.0f, 100.0f },
    { 0x5B568666BDF08000ui64, 4.0f, 0.0f, 7.0f, 0.95f, 4.0f, 100.0f, 7.0f, -1000.0f, 5.0f, 0.0f, 15.0f, 0.75f, 3.0f,
      300.0f, 15.0f, -4500.0f },
    { 0x5B568666C40B0000ui64, 6.0f, 0.0f, 10.0f, 1.0f, 4.0f, 400.0f, 15.0f, -500.0f, 5.0f, 0.0f, 10.0f, 0.75f, 5.0f,
      100.0f, 10.0f, -200.0f },
};
float g_slipRateLo = -0.4f;                              // 0x003EC1E0
float g_slipRateHi = 1.0f;                               // 0x003EC1E4
float g_skidCrashVolumeScale = 0.5f;                          // 0x003EC1E8
float g_wheelSlipScale[7] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f }; // 0x003EC1EC
float g_skidEmitterForward = 1.0f;                              // 0x003EC208
float g_skidEmitterSide = 3.0f;                              // 0x003EC20C
float g_skidPitchOffset[2] = { 1000.0f, -1000.0f };       // 0x003EC210
float g_slipPositiveScale = 0.025f;                      // 0x003EC218
float g_maxSlip = 20.0f;                             // 0x003EC21C
float g_maxSpin = 20.0f;                             // 0x003EC220
const char *g_soundTurboCfg = "../export/ValueDB/Sound/Turbo.cfg"; // 0x003EC224 (nothing reads these two)
const char *g_soundTurboGroup = "Sound/Turbo";           // 0x003EC228
float g_boostOutVolume;                                  // 0x00479EC4
CVehicleAudioCfg g_vehicleCfgs[6];                       // 0x00479EC8
float g_aiBoostLoopVolume;                               // 0x0047A018
float g_boostReadyVolume;                                // 0x0047A01C
float g_aiBoostOutVolume;                                     // 0x0047A020
float g_boostVolume;                                     // 0x0047A024
float g_boostChainVolume;                                // 0x0047A028
float g_aiBoostInVolume;                                 // 0x0047A02C
float g_boostInVolume;                                   // 0x0047A030
// ==== end of data ====
