// The looped sounds of crashed traffic cars that slide (CB3SoundCrashedTraffic, sixteen of them in CAmbientSlots). That it is a
// file of its own shows in the order of its texts (0x3AE36C-0x3AE388, in front of soundcurve.cpp's).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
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
#include "vehicle/poolcar.h"
#define g_aiNearCarIds IN_OBJECT(g_world, 0x3aff8, unsigned char (*)[][25])  // 0x006499F8 (ai/aiavoidance.h)
#define g_aiNearCarCount IN_OBJECT(g_world, 0x3b136, unsigned char (*)[])  // 0x00649B36
#include "game/gameobj.h"
#include <stdio.h>

const char *g_menuBankPath = "sound\\generic.awd";       // 0x003EC270

// The field reset at the top of Init. The unused CVec2 must stay, and must stay in this helper: it aligns Init's stack
// without changing the registers of the bank loaders that Init calls (0x1C9C80, 0x1C9660).
static __forceinline void WreckLoopResetFields(CB3SoundCrashedTraffic *loop)
{
    CVec2 alignNeed(0.0f, 0.0f);        // deleted: the game's `and esp,-8` frame
    loop->m_framesLeft = 0;
    loop->m_owner = (CPoolCar *)loop->m_framesLeft;
    loop->m_wheelFade = 1.0f;
    loop->m_skidPitchOffset = 0.0f;
    loop->m_skidLevel = loop->m_skidPitch = 1.0f;
}

// FUNCTION: 0x00142550
// Resets the loop's fields, loads the generic bank (through both of its names) and looks up the crash and
// traffic-skid sounds. The result is always false, also when all went well; the caller does not look at it.
bool CB3SoundCrashedTraffic::Init()
{
    WreckLoopResetFields(this);
    if (m_skidBank == 0) {
        m_skidBank = g_soundMgr.m_banks.Load(g_menuBankPath, 1, 0x2000);
        if (!m_skidBank) {
            return false;
        }
    }
    if (!m_genericBank) {
        m_genericBank = g_soundMgr.m_banks.Load("sound\\generic.awd", 1, 0x2000);
    }
    if (m_genericBank) {
        CgsID crashId = CgsIDFromString("crashescap");
        m_crashSound = FindBankSound(m_genericBank, &crashId, 0);
        if (m_skidBank) {
            CgsID skidSmall1Id = CgsIDFromString("smltrafskd12");
            m_skidSmall1 = FindBankSound(m_skidBank, &skidSmall1Id, 0);
            CgsID skidSmall2Id = CgsIDFromString("smltrafskd22");
            m_skidSmall2 = FindBankSound(m_skidBank, &skidSmall2Id, 0);
            CgsID skidLargeId = CgsIDFromString("lrgtrafskd");
            m_skidLarge = FindBankSound(m_skidBank, &skidLargeId, 0);
        }
        StopVoice();
        StopVoices();
        return !m_skidBank;
    } else {
        return false;
    }
}

#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0
#define g_player1Crashing IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA (field of the first racer record; records are 0x27E0 apart)

// FUNCTION: 0x00142690
// Per-frame step of the sounds of a sliding wreck. While its life counter runs down, the wreck's wheels on the ground decide
// whether the skid gets louder (more than two) or quieter. While no wheel touches the ground and a local player is crashing, the
// two crash voices run (started on the first frame, updated afterwards), otherwise they stop. The skid voice is started or
// updated, and the two random countdowns re-arm each other with 30..59.
// When the life counter has run out the loop stops its skid voice and its two voices. It keeps its owner, though: until the
// next Init only a wreck in the same place of the pool can use it.
void CB3SoundCrashedTraffic::Update()
{
    bool anyCrashing = false;           // a local player is crashing
    if (m_framesLeft) {
        m_framesLeft--;
        const CPoolCar *car = m_owner;
        int wheelsDown = 0;
        if (car->m_wheels[0].m_onGround) wheelsDown++;
        if (car->m_wheels[1].m_onGround) wheelsDown++;
        if (car->m_wheels[2].m_onGround) wheelsDown++;
        if (car->m_wheels[3].m_onGround) wheelsDown++;
        if (wheelsDown > 2)
            m_wheelFade += kTwentieth;
        else
            m_wheelFade -= kFifth;
        m_wheelFade = ClampF(m_wheelFade, 0.0f, 1.0f);
        for (int i = 0; i < g_numLocalRacers; i++)
            anyCrashing = anyCrashing || *((const char *)&g_player1Crashing + i * 0x27E0);
        if (wheelsDown == 0 && anyCrashing) {
            m_voiceFrames++;
            if (m_voiceA == 0)
                WreckLoopStartCrash(this);
            else
                UpdateVoices();
        } else {
            m_voiceFrames = 0;
            StopVoices();
        }
        if (m_voice == 0)
            WreckLoopStartSkid(this);
        else
            UpdateSkid();
        if (m_riseFrames) {
            m_riseFrames--;
            if (m_riseFrames == 0)
                m_fallFrames = g_trafficSoundRandom.Int() % 30 + 30;
        }
        if (m_fallFrames) {
            m_fallFrames--;
            if (m_fallFrames == 0)
                m_riseFrames = g_trafficSoundRandom.Int() % 30 + 30;
        }
    } else {
        // StopVoice (0x142C80), expanded here
        CSfxVoice *v = m_voice;
        if (v) {
            RwSoundPlay(v->sound, 0);
            RwSoundSetWave(v->sound, 0);
            v->active = false;
            v->startDelay = 0.0f;
            v->flags &= 1;
            m_voice = 0;
            m_voiceId = 0;
        }
        m_framesLeft = 0;
        StopVoices();
    }
}

// FUNCTION: 0x00142890
void CB3SoundCrashedTraffic::Release()
{
    CSfxVoice *v = m_voice;
    if (v) {
        RwSoundPlay(v->sound, 0);
        RwSoundSetWave(v->sound, 0);
        v->active = false;
        v->startDelay = 0.0f;
        v->flags &= 1;
        m_voice = 0;
        m_voiceId = 0;
    }
    m_framesLeft = 0;
    StopVoices();
    if (m_genericBank) {
        g_soundMgr.m_banks.Unload(m_genericBank);
        m_genericBank = 0;
    }
    if (m_skidBank) {
        g_soundMgr.m_banks.Unload(m_skidBank);
        m_skidBank = 0;
    }
}

// FUNCTION: 0x00142910
void CB3SoundCrashedTraffic::StopVoices()
{
    CSfxVoice *v = (CSfxVoice *)m_voiceA;
    if (v) {
        RwSoundPlay(v->sound, 0);
        RwSoundSetWave(v->sound, 0);
        v->active = false;
        v->startDelay = 0.0f;
        v->flags &= 1;
        m_voiceA = 0;
        m_voiceAId = 0;
    }
    v = (CSfxVoice *)m_voiceB;
    if (v) {
        RwSoundPlay(v->sound, 0);
        RwSoundSetWave(v->sound, 0);
        v->active = false;
        v->startDelay = 0.0f;
        v->flags &= 1;
        m_voiceB = 0;
        m_voiceBId = 0;
    }
    m_voiceFrames = 0;
}

// FUNCTION: 0x00142990
// Starts the two crash voices of a sliding wreck (the same sound at 2x and 2.05x its rate) at its position, still silent.
void __stdcall WreckLoopStartCrash(CB3SoundCrashedTraffic *loop)
{
    CONV_STACK_ASM(loop);               // not CONV_STACK: that one takes the address of `loop`
    CSoundParams params;
    CONV_EXPOSE(params);
    const CVec4 *pos = &loop->m_owner->m_matrix->row[3];
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    CSound *snd = loop->m_crashSound;
    params.m_maxDistance = 25.0f;
    params.m_minDistance = 5.0f;
    params.m_looped = true;
    params.m_volume = 0.0f;
    params.m_sound = snd;
    params.m_frequency = (float)snd->m_data->m_sampleRate * 2.0f;
    loop->m_voiceA = g_soundMgr.m_player.Play(&params);
    snd = loop->m_crashSound;
    params.m_sound = snd;
    params.m_frequency = (float)snd->m_data->m_sampleRate * 2.05f;
    loop->m_voiceB = g_soundMgr.m_player.Play(&params);
    if (loop->m_voiceA)
        loop->m_voiceAId = loop->m_voiceA->m_id;
    if (loop->m_voiceB)
        loop->m_voiceBId = loop->m_voiceB->m_id;
}

// FUNCTION: 0x00142b00
// Per-frame update of the two crash voices: once m_voiceFrames counts, both get the wreck's position and velocity and a
// volume that rises with that count, to 0.85 within a second; at 0 they are stopped. The caller has tested m_voiceA only: if the
// second voice was not free, SetParams gets 0 and the game would crash.
void CB3SoundCrashedTraffic::UpdateVoices()
{
    CSoundParams params;
    const CVec4 *pos = &m_owner->m_matrix->row[3];
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    if (m_voiceFrames > 0) {
        params.m_volume = (float)m_voiceFrames * 0.0166666667f;
        params.m_volume = ClampF(params.m_volume, 0.0f, kPoint85);
        CVec4 vel;
        vel = m_owner->Velocity();
        params.m_vx = vel.x;
        params.m_vy = vel.y;
        params.m_vz = vel.z;
        m_voiceA->SetParams(&params);
        m_voiceB->SetParams(&params);
    } else {
        StopVoices();
    }
}

// FUNCTION: 0x00142c80
void CB3SoundCrashedTraffic::StopVoice()
{
    CSfxVoice *v = m_voice;
    if (v) {
        RwSoundPlay(v->sound, 0);
        RwSoundSetWave(v->sound, 0);
        v->active = false;
        v->startDelay = 0.0f;
        v->flags &= 1;
        m_voice = 0;
        m_voiceId = 0;
    }
    m_framesLeft = 0;
}

// FUNCTION: 0x00142cd0
// Starts the skid voice of a sliding wreck at its position, still silent: the large skid sound for a truck, lorry or bus,
// else one of the two small ones. The level rises for the first 30..59 frames (random; an even number means the first sound).
void __stdcall WreckLoopStartSkid(CB3SoundCrashedTraffic *loop)
{
    CONV_STACK_ASM(loop);               // not CONV_STACK: that one takes the address of `loop`
    CONV_ALIGN_NEED();
    CSoundParams params;
    CONV_EXPOSE(params);            // must stay: it keeps the constructor's default values that are overwritten below
    const CVec4 *pos = &loop->m_owner->m_matrix->row[3];
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_looped = true;
    params.m_volume = 0.0f;
    loop->m_skidPitchOffset = 0.0f;
    loop->m_riseFrames = g_trafficSoundRandom.Int() % 30 + 30;
    loop->m_fallFrames = 0;
    int kind = loop->m_owner->m_type;
    CSound *snd;
    if (kind == TRAFFIC_SOUND_TRUCK || kind == TRAFFIC_SOUND_LORRY || kind == TRAFFIC_SOUND_BUS) {
        snd = loop->m_skidLarge;
        params.m_sound = snd;
        params.m_frequency = (float)snd->m_data->m_sampleRate;
    } else if (loop->m_riseFrames % 2 == 0) {
        snd = loop->m_skidSmall1;
        params.m_sound = snd;
        params.m_frequency = (float)snd->m_data->m_sampleRate;
    } else {
        snd = loop->m_skidSmall2;
        params.m_sound = snd;
        params.m_frequency = (float)snd->m_data->m_sampleRate;
    }
    loop->m_voice = (CSfxVoice *)g_soundMgr.m_player.Play(&params);
    if (loop->m_voice)
        loop->m_voiceId = ((CVoice *)loop->m_voice)->m_id;
}

// FUNCTION: 0x00142e70 ?UpdateSkid@CB3SoundCrashedTraffic@@QAEXXZ
// Per-frame update of the skid voice: the level goes 0.05 down while m_fallFrames counts, else up, and stays in 0..1. Then the
// voice gets the wreck's position and velocity, and a volume and a pitch that follow the wreck's speed through the curves
// of a small or a large vehicle.
void CB3SoundCrashedTraffic::UpdateSkid()
{
    // m_crashSmall and m_crashLarge as one array. Must be reached through one pointer.
    const SSkidCurve *c = &g_ambientAudio.m_crashSmall;
    CSoundParams params;
    const CVec4 *pos = &m_owner->m_matrix->row[3];
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    g_trafficSoundRandom.Int();
    float level = m_skidLevel;
    if (m_fallFrames)
        level -= kTwentieth;
    else
        level += kTwentieth;
    m_skidLevel = level;
    level = ClampF(level, 0.0f, 1.0f);
    m_skidLevel = level;
    m_skidPitch = level * 0.25f + 1.0f;
    int kind = m_owner->m_type;
    float volume;
    if (kind == TRAFFIC_SOUND_TRUCK || kind == TRAFFIC_SOUND_LORRY || kind == TRAFFIC_SOUND_BUS) {
        float t = ClampF((m_owner->m_speed - c[1].minSpeed) / (c[1].maxSpeed - c[1].minSpeed), 0.0f, 1.0f);
        volume = (c[1].maxVolume - c[1].minVolume) * t + c[1].minVolume;
        params.m_frequency = (float)m_skidLarge->m_data->m_sampleRate *
                             (((c[1].maxPitch - c[1].minPitch) * t + c[1].minPitch) * (m_skidPitchOffset + 1.0f) * m_skidPitch);
    } else {
        float t = ClampF((m_owner->m_speed - c[0].minSpeed) / (c[0].maxSpeed - c[0].minSpeed), 0.0f, 1.0f);
        volume = (c[0].maxVolume - c[0].minVolume) * t + c[0].minVolume;
        params.m_frequency = (float)m_skidSmall1->m_data->m_sampleRate *
                             (((c[0].maxPitch - c[0].minPitch) * t + c[0].minPitch) * (m_skidPitchOffset + 1.0f) * m_skidPitch);
    }
    params.m_volume = m_wheelFade * m_skidLevel * volume;
    CVec4 vel;
    vel = m_owner->Velocity();
    params.m_vx = vel.x;
    params.m_vy = vel.y;
    params.m_vz = vel.z;
    ((CVoice *)m_voice)->SetParams(&params);
}
