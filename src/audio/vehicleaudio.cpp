// The sounds of a racer's car: gear changes, boost and the horn, with their tuning values. The tyres are in tyresounds.cpp, the
// sounds of all cars together in vehicleaudioset.cpp.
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
// Explicit zeros in the game's order.
int g_numVehicleCfgs = 0;                                       // 0x004A1DC0
bool g_surroundTuned = false;                                   // 0x004A1DC4
bool g_boostVolumesRegistered = false;                          // 0x004A1DC5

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
// The initialised globals 0x3EC07C-0x3EC088 stand in the game's order: the compiler lays them out as defined.
int g_playerCarSoundMonitorId = -1;                  // 0x003EC07C reset to 0 once the player voices are cleared (CVehicleAudioSet::Init)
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
    g_valueDB->m_registry.RegisterFloat("Boost Volume", g_boostGroupA, &_grBoostVol, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Boost Ready Volume", g_boostGroupB, &_grBoostReadyVol, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Boost In Volume", g_boostGroupB, &_grBoostInVol, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Boost Out Volume", g_boostGroupB, &_grBoostOutVol, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Boost Chain Volume", g_boostGroupB, &_grBoostChainVol, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Boost Loop Volume", g_boostGroupB, &_grBoostLoopVol, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("AI Boost In Volume", g_boostGroupB, &_grAIBoostInVol, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("AI Boost Out Volume", g_boostGroupB, &_grAIBoostOutVol, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("AI Boost Loop Volume", g_boostGroupB, &_grAIBoostLoopVol, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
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
        _grBoostLoopVol = _grBoostLoopVol * krBoostLoopSurroundScale;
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
        if (_gRaceCarAttributes[i].m_id == id) {
            if (_gRaceCarAttributes[i].m_kind == m_kind) {
                if (_gRaceCarAttributes[i].m_id == id && _gRaceCarAttributes[i].m_kind == m_kind && _gRaceCarAttributes[i].m_inUse) {
                    m_cfg = &_gRaceCarAttributes[i];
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
        if (_gRaceCarAttributes[i].m_inUse)
            continue;
        CVehicleAudioCfg *cfg = _gRaceCarAttributes + i;
        m_cfg = i + _gRaceCarAttributes;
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
            params.m_volume = _grAIBoostInVol;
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
        params.m_volume = _grAIBoostOutVol;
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

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py), in predicted name-hash order (docs/research/bss-order.md).
float _grBoostLoopVol;                              // 0x00479ec0
float _grBoostOutVol;                                  // 0x00479EC4
CVehicleAudioCfg _gRaceCarAttributes[6];                       // 0x00479EC8
float _grAIBoostLoopVol;                               // 0x0047A018
float _grBoostReadyVol;                                // 0x0047A01C
float _grAIBoostOutVol;                                     // 0x0047A020
float _grBoostVol;                                     // 0x0047A024
float _grBoostChainVol;                                // 0x0047A028
float _grAIBoostInVol;                                 // 0x0047A02C
float _grBoostInVol;                                   // 0x0047A030
// ==== end of data ====
