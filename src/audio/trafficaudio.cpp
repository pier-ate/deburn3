// Sounds of the traffic around the player: sixteen slots (CAmbientSlot) for cars that drive by (engine, horn, whoosh, the
// squeaks and rails of a train) and sixteen loops (CB3SoundCrashedTraffic) for crashed cars that slide.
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
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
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

// The file's own constants, in the game's order.
const float krHornShare        = 0.7f;
const float krHornLimitScale   = 1.25f;
const float krEngineStepPeriod = 40.0f;
const CgsID kTrainSound = 0xBEADEA07CF400000ui64;  // 0x0039C770
const CgsID kTrainSqueakSound = 0xB8C9123D315C0000ui64;  // 0x0039C778
// Ten rhythms of a horn, 16 times each, in frames: a tone, a pause, a tone, .. (CAmbientSlot::m_hornPattern is the row).
extern const unsigned char g_ambHornTable[160] = {       // 0x0039C780
    6, 2, 8, 3, 8, 2, 43, 30, 6, 2, 8, 3, 8, 2, 43, 30, 6, 2, 16, 2, 28, 1, 0, 1, 6, 2, 16, 2, 28, 1, 0, 1, 6, 2, 8, 2,
    20, 3, 46, 20, 6, 2, 8, 2, 20, 3, 46, 20, 9, 5, 11, 2, 8, 16, 45, 28, 9, 5, 11, 2, 8, 16, 45, 28, 16, 3, 7, 5, 70,
    30, 30, 30, 16, 3, 7, 5, 70, 30, 30, 30, 7, 2, 7, 3, 26, 4, 9, 1, 27, 4, 8, 3, 27, 90, 10, 10, 16, 8, 12, 127, 0, 0,
    0, 0, 0, 0, 0, 5, 70, 30, 30, 30, 7, 2, 18, 127, 6, 0, 0, 0, 0, 0, 0, 3, 27, 90, 10, 10, 12, 6, 16, 127, 0, 0, 0, 0,
    0, 0, 0, 5, 70, 30, 30, 30, 8, 4, 12, 127, 6, 0, 0, 0, 0, 0, 0, 3, 27, 90, 10, 10,
};

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants401(float r) { return r * krHornShare + r * krEngineStepPeriod; }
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
extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)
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

// ---- The noise of the wrecks ----
#include <stdio.h>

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

// Stops a stream-type voice (the body of 0x1CB1C0, inlined).
static inline void StopStreamVoice(void *voice)
{
    struct Raw { char pad[0x14]; void *h; char pad18[8]; void *h2; char pad24[10]; unsigned char type; char pad2f[2]; unsigned char flags; };
    Raw *r = (Raw *)voice;
    RwVoicePlay(r->h, 0);
    RwVoiceSetWave(r->h, 0);
    if (r->h2) {
        RwVoicePlay(r->h2, 0);
        RwVoiceSetWave(r->h2, 0);
    }
    r->type = 0;
    r->flags &= 1;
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

// Tuning tables of CSoundCurve::EvalPitch (soundcurve.cpp).
extern float g_pitchCurveGainA[4];      // 0x0047A034
extern float g_pitchCurveGainB[4];      // 0x0047A044
extern float g_dopplerPointDistances[4];      // 0x0047A054 distances, not speeds: 50, 2.5, -2.5 and -50

// Slot lookup of CAmbientSlotsPlace::Update: the first slot following `carId` for `racer`.
static __forceinline int FindAmbientSlot(const CAmbientSlot *slots, int carId, signed char racer)
{
    for (int i = 0; i < 16; i++) {
        const CAmbientSlot *s = &slots[i];
        if (s->m_carId == carId && s->m_racer == racer)
            return i;
    }
    return -1;
}


// The groups and files of the tuning values that CAmbientSlotsPlace::Init (soundcurve.cpp) registers with the ValueDB.
extern const char *g_trafficCfgPath;        // 0x003EC274 "../export/ValueDB/Sound/Traffic.cfg"
extern const char *g_trafficGroup;          // 0x003EC278 "Sound/Traffic"
extern const char *g_trafficGroupLarge;     // 0x003EC27C "Sound/CrashingTraffic/Skids/Large"
extern const char *g_trafficGroupSmall;     // 0x003EC280 "Sound/CrashingTraffic/Skids/Small"
extern const char *g_boostCfgPath;          // 0x003EC284 "../export/ValueDB/Sound/Boost.cfg"
extern const char *g_boostGroup;            // 0x003EC288 "Sound/Boost"
extern const char *g_pitchCurveGroup;      // 0x003EC28C "Sound/Doppler" (group of the pitch curve tables)
extern int         g_trafficSoundMonitorId;        // 0x003EC290 (-1 until Init has run)

// FUNCTION: 0x00145f00
bool CAmbientSlots::Reset()
{
    for (int i = 0; i < 16; i++) {
        m_slots[i].Reset();
        m_loops[i].Init();
    }
    m_cycleHigh = 0;
    m_cycleLow = 0;
    m_isMuted = false;
    return true;
}

// The slot must stay the first parameter: the order of the parameters decides the caller's registers.
void AssignAmbientSlot(CAmbientSlot *slot, CB3TrafficVehicle *driver, int carId, int racer);

// FUNCTION: 0x00145f60 ?Update@CAmbientSlotsPlace@@QAEXXZ
// Per-frame update of the ambient traffic sounds: fades the per-racer levels towards 1 while the racer is boosting and
// towards 0 otherwise, gives every near traffic car of each local racer (up to 25 within 100 m, trafficvehicle.cpp) a slot while
// there are free ones, retires the slots whose car is no longer near, counts the horns and updates the slots and loops.
// The search for cars no longer near reads the list of the slot's racer once per local racer, but with the count of the loop's:
// with two players a slot can live on from a stale end of the list. Probably a mistake of the game.
// `j` must be set at the top of the racer loop, and `found |= boosting` must stay although nothing reads it.
void CAmbientSlotsPlace::Update()
{
    CONV_STACK_THIS();
    CAmbientSlots *r = (CAmbientSlots *)this;
    if (r->m_isMuted) {
        for (int i = 0; i < 16; i++) {
            if (r->m_slots[i].m_driver)
                r->m_slots[i].Retire();
        }
        return;
    }
    bool found = false;
    CONV_EXPOSE_BYTE(found);
    r->m_numNearCars = 0;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        int j = 0;
        const CRacer *racer = &g_raceState.racerPool[i];
        float *level = &r->m_racerLevels[i];
        int racerSlot = (signed char)racer->progress.slot;
        int count = g_aiNearCarCount[racerSlot];
        r->m_numNearCars += count;
        bool boosting = racer->progress.boostBar.m_boosting;
        found |= boosting;
        if (boosting) {
            if (*level < 1.0f) {
                *level += 0.01f;
                if (*level > 1.0f)
                    *level = 1.0f;
            }
        } else {
            if (*level > 0.0f) {
                *level -= 0.1f;
                if (*level < 0.0f)
                    *level = 0.0f;
            }
        }
        for (j = 0; j < count; j++) {
            int id = g_aiNearCarIds[racerSlot][j];
            if (FindAmbientSlot(r->m_slots, id, (signed char)racerSlot) == -1) {
                int freeIdx = FindAmbientSlot(r->m_slots, -1, -1);
                if (freeIdx != -1)
                    AssignAmbientSlot(&r->m_slots[freeIdx], &g_trafficDrivers[id], id, racerSlot);
            }
        }
    }
    for (int s = 0; s < 16; s++) {
        // Must be one pointer for the reads and the Retire call.
        CAmbientSlot *slot = &r->m_slots[s];
        found = false;
        int carId = slot->m_carId;
        if (carId != -1) {
            for (int i = 0; i < g_raceState.numLocal; i++) {
                const CRacer *racer = &g_raceState.racerPool[i];
                int count = g_aiNearCarCount[(signed char)racer->progress.slot];
                for (int k = 0; k < count; k++) {
                    if (g_aiNearCarIds[slot->m_racer][k] == carId) {
                        found = true;
                        break;
                    }
                }
            }
            if (!found)
                slot->Retire();
        }
    }
    r->m_numHorns = 0;
    for (int i = 0; i < 16; i++) {
        if (r->m_slots[i].m_hornVoice)
            r->m_numHorns++;
    }
    for (int i = 0; i < 16; i++) {
        if (r->m_slots[i].m_driver)
            r->m_slots[i].UpdateSlot(r->m_racerLevels[0]);
    }
    for (int i = 0; i < 16; i++) {
        if (r->m_loops[i].m_owner)
            r->m_loops[i].Update();
    }
}

// FUNCTION: 0x00146280
void CAmbientSlots::ReleaseAll()
{
    for (int i = 0; i < 16; i++) {
        m_slots[i].Release();
        m_loops[i].Release();
    }
}

// FUNCTION: 0x001462b0
// Called in every frame for every crashed traffic car (FxCrashUpdate): keeps its loop going for five more frames, or gives it a
// free loop (which begins to sound with the next call). `snd` = g_ambientAudio.
void KeepWreckNoise(char *snd, CVehicle *car)
{
    CAmbientSlots *slots = (CAmbientSlots *)snd;
    int freeSlot = -1;
    int i;
    for (i = 0; i < 16; i++) {
        if (slots->m_loops[i].m_owner == (CPoolCar *)car)
            break;
        if (freeSlot == -1 && slots->m_loops[i].m_owner == 0)
            freeSlot = i;
    }
    if (i < 16) {
        slots->m_loops[i].m_framesLeft = 5;
        return;
    }
    if (freeSlot != -1 && freeSlot < 16)
        slots->m_loops[freeSlot].m_owner = (CPoolCar *)car;
}

// FUNCTION: 0x00146360
// Picks the next variant of a horn sound: the id's last character is the number of variants, the one before it is replaced
// by the counter (1 to 9, then A to Z). variantCount and variantChar stay unset for any other character, as in the game.
CgsID NextHornSoundId(bool high, CAmbientSlots *state)
{
    char name[CGSID_MAX_CHARS + 1];
    unsigned char variantCount;
    char variantChar;
    CgsIDToString(high ? 0xBEADD71AAF0A9F27ui64 : 0xBEC06656E82A9F25ui64, name);
    for (char *p = &name[CGSID_MAX_CHARS - 1]; *p == ' ' && p >= name; p--)
        *p = 0;
    char lastChar = name[CGSID_MAX_CHARS - 1];
    if (lastChar >= 'A' && lastChar <= 'Z')
        variantCount = lastChar - 'A' + 10;
    else if (lastChar >= 'a' && lastChar <= 'z')
        variantCount = lastChar - 'a' + 10;
    else if (lastChar >= '0' && lastChar <= '9')
        variantCount = lastChar - '0';
    unsigned char variant;
    if (high) {
        state->m_cycleHigh = (unsigned char)(state->m_cycleHigh + 1) % variantCount;
        variant = state->m_cycleHigh + 1;
        if (variant >= 10 && variant < 36) {
            name[CGSID_MAX_CHARS - 2] = (char)(variant + 'A' - 10);
            return CgsIDFromString(name);
        }
    } else {
        state->m_cycleLow = (unsigned char)(state->m_cycleLow + 1) % variantCount;
        variant = state->m_cycleLow + 1;
        if (variant >= 10 && variant < 36) {
            name[CGSID_MAX_CHARS - 2] = (char)(variant + 'A' - 10);
            return CgsIDFromString(name);
        }
    }
    if (variant <= 10)
        variantChar = (char)('0' + variant);
    name[CGSID_MAX_CHARS - 2] = variantChar;
    return CgsIDFromString(name);
}

// FUNCTION: 0x00146480
// True while the whoosh of a passing car has just begun (its first 8 frames) and is louder than a quarter.
bool CAmbientSlots::IsAnyAudible()
{
    float limit = 0.25f;
    for (int i = 0; i < 16; i++) {
        CAmbientSlot &slot = m_slots[i];
        if (slot.m_driver && slot.m_whoosh.m_voice && slot.m_whoosh.m_voice->IsPlaying() && slot.m_whoosh.m_count < 8) {
            float level = slot.m_whoosh.m_volume;
            if (level > limit)
                return true;
        }
    }
    return false;
}

// FUNCTION: 0x001464d0
bool CAmbientVoice::Reset(int kind, int racer)
{
    if (m_voice) {
        if (m_voice->IsPlaying()) {
            if (m_voice->m_id == m_voiceId)
                m_voice->Stop();
        }
        m_voice = 0;
    }
    m_voiceId = 0;
    m_voice = 0;
    m_count = 0;
    m_state = WHOOSH_WAITS;
    m_timer = 0;
    m_closing = -1.0f;
    m_prevClosing = -1.0f;
    m_kind = kind;
    m_racer = racer;
    return true;
}

// The closing-speed measurement of UpdateWhoosh. Must stay a helper that holds all of its vectors: FindSound
// (0x1C9E50) gets other registers when its caller has aligned objects of its own. inline_depth(2) expands the vector
// operators, Abs, ClampF and CRandom::Int; Dot goes through AmbDot, one level deeper, so that it stays a call (0x13C60).
#pragma inline_depth(2)
static __forceinline float AmbDot(const CVec4 &a, const CVec4 &b)
{
    return a.Dot(b);
}
static __forceinline void AmbSlotMeasure(CAmbientVoice *v, CVec4 *velocity, const CVec4 *playerPos, const CVec4 *trafficPos,
                                         const CVec4 *trafficDir, float &closingSpeed, float &t, float &centred, float &base)
{
    // heading: the player's; d: the traffic car's direction, then the way from v->m_pos to it (one place on the stack)
    CVec4 heading, d;
    heading.v = velocity->v;
    d.v = trafficDir->v;
    heading.NormaliseFast();
    d.NormaliseFast();
    t = Abs(AmbDot(heading, d));
    t *= t;
    float width = g_ambientAudio.m_planeWidth;
    width *= t;
    velocity->NormaliseFast();
    v->m_pos = Vec4Add(*playerPos, *velocity * v->m_lead);
    d = Vec4Sub(*trafficPos, v->m_pos);      // v->m_pos reloaded after the store, as in the game
    CVec4 offset;
    offset.v = d.v;                             // (`offset = d` is a memberwise integer copy)
    d.NormaliseFast();
    // How far to the player's side it passes: louder and higher the nearer.
    CCarEntity *car = g_slotCars[v->m_racer].car;
    float sideways = Abs(AmbDot(offset, car->m_matrix->row[0]));
    if (sideways > width)
        sideways = width;
    centred = (width - sideways) / width;
    float sidePitch = (g_ambientAudio.m_centrePitch - g_ambientAudio.m_edgePitch) * centred + g_ambientAudio.m_edgePitch;
    // How fast. Here the closing speed is always below -m_minSpeed (UpdateWhoosh returns otherwise), so this is always 1:
    // m_minVolume and m_minPitch are never heard. Probably a mistake of the game about the sign.
    float range = g_ambientAudio.m_maxSpeed - g_ambientAudio.m_minSpeed;
    float speedPart = ClampF((range - (closingSpeed - g_ambientAudio.m_minSpeed)) / range, 0.0f, 1.0f);
    // The volume by speed; the whoosh multiplies it by the kind's own level (0x146953).
    base = (g_ambientAudio.m_maxVolume - g_ambientAudio.m_minVolume) * speedPart + g_ambientAudio.m_minVolume;
    v->m_pitch = (g_ambientAudio.m_maxPitch - g_ambientAudio.m_minPitch) * speedPart + g_ambientAudio.m_minPitch;
    float newPitch = ((float)(g_trafficSoundRandom.Int() % 2000) * 0.0001f - 0.1f + v->m_pitch) * sidePitch;
    v->m_pitch = newPitch;
    v->m_lead = -(g_ambientAudio.m_sampleMidpoint / newPitch * closingSpeed) - g_ambientAudio.m_carLength * 0.5f;
    v->m_prevClosing = v->m_closing;
    v->m_closing = AmbDot(d, *velocity);
}

// FUNCTION: 0x00146530 ?UpdateWhoosh@@YGXPAUCAmbientVoice@@MPBUCVec4@@PAU2@11M@Z
// Per-frame update of the whoosh of one passing traffic car. While the whoosh plays it is kept at the traffic car's
// position. While it waits, and the two cars come nearer fast enough, the function measures whether the car has just passed
// a point ahead of the player (m_pos, m_lead metres on; m_closing < 0 after being >= 0): from there the loudest moment of the
// sound falls together with the meeting. It then starts a one-shot "bstpsl0N" (big vehicles) or "bstpss0N". The volume comes
// from the angle between the two ways, from how far to the side it passes and from the boost, the pitch from the side too.
// boostLevel = the first player's (0..1: louder while boosting), playerPos = the position of the player's car, playerVelocity =
// its velocity (normalised in place), closingSpeed below 0 while the two cars come nearer.
// The products written as statements of their own, and the block around the whoosh, must stay.
void __stdcall UpdateWhoosh(CAmbientVoice *whoosh, float boostLevel, const CVec4 *playerPos, CVec4 *playerVelocity,
                                 const CVec4 *trafficPos, const CVec4 *trafficDir, float closingSpeed)
{
    CONV_STACK(whoosh); CONV_STACK(boostLevel); CONV_STACK(playerPos); CONV_STACK(playerVelocity);
    CONV_STACK(trafficPos); CONV_STACK(trafficDir); CONV_STACK(closingSpeed);
    CAmbientVoice *v = whoosh;
    CVec4 *velocity = playerVelocity;
    float t, centred, base;                 // from AmbSlotMeasure: how parallel the two ways are, squared; 1 = right beside, 0 = far
                                            // to the side; the volume by speed
    if (v->m_kind == TRAFFIC_SOUND_TRAIN)
        return;
    if (0.09f > boostLevel)                 // without boost the whoosh keeps 0.18 of its volume, with it twice
        boostLevel = 0.09f;
    boostLevel = boostLevel * 2.0f;
    unsigned char state = v->m_state;
    if (state == WHOOSH_WAITS && closingSpeed > 0.0f - g_ambientAudio.m_minSpeed)
        return;
    // At least a second between two sounds of one car.
    if (state != WHOOSH_PLAYS || v->m_voice == 0) {
        if (v->m_timer > 0x3C)
            v->m_timer = 0x3C;
        if (v->m_timer != 0) {
            v->m_timer--;
            return;
        }
    }
    // The sound that plays stays with the car, until it has come to its end.
    if (state == WHOOSH_PLAYS && v->m_voice != 0) {
        if (!v->m_voice->IsPlaying() || v->m_voice->m_id != v->m_voiceId) {
            v->m_timer = 0x3C;
            v->m_state = WHOOSH_WAITS;
            v->m_voice = 0;
            return;
        }
        CgsSoundParams params;
        CgsID id = CgsIDFromString("cardry1");      // not the sound that plays: SetParams takes only the numbers
        params.m_sound = g_soundMgr.m_banks.FindSound(&id, 0);
        params.m_x = trafficPos->x;
        params.m_y = trafficPos->y;
        params.m_z = trafficPos->z;
        v->m_voice->SetParams(&params);
        v->m_count++;
    }
    // Has the car just passed the point ahead of the player?
    if (v->m_state == WHOOSH_WAITS)
        AmbSlotMeasure(v, velocity, playerPos, trafficPos, trafficDir, closingSpeed, t, centred, base);
    if (!(v->m_prevClosing >= 0.0f))
        return;
    if (!(0.0f > v->m_closing))
        return;
    // Must be a block, not an early return: `name` then shares its place on the stack with a vector of AmbSlotMeasure.
    if (v->m_state == WHOOSH_WAITS) {
        char name[12];
        float level;                                // the kind's level times the volume by speed
        if (v->m_kind != TRAFFIC_SOUND_VAN && v->m_kind != TRAFFIC_SOUND_CAR) {
            sprintf(name, "bstpsl0%i", rand() % 4 + 1);
            level = g_ambientAudio.m_bigPassScalar * base;
        } else {
            sprintf(name, "bstpss0%i", rand() % 4 + 1);
            level = g_ambientAudio.m_littlePassScalar * base;
        }
        CgsSoundParams params;
        CgsID id = CgsIDFromString(name);
        CSound *sound = g_soundMgr.m_banks.FindSound(&id, 0);
        params.m_x = playerPos->x;
        params.m_y = playerPos->y;
        params.m_z = playerPos->z;
        float volume = level * centred;
        volume *= t;
        volume *= boostLevel;
        params.m_sound = sound;                     // must stay behind the reads of *playerPos
        params.m_volume = volume;
        v->m_volume = volume;
        params.m_looped = false;
        params.m_group = 10;
        CgsID id2 = CgsIDFromString("bstpss01");
        CSound *whoosh = g_soundMgr.m_banks.FindSound(&id2, 0);
        params.m_frequency = (float)whoosh->m_data->m_sampleRate * v->m_pitch;
        CVoice *nv = g_soundMgr.m_player.Play(&params);
        v->m_voice = nv;
        v->m_count = 0;
        if (nv) {
            nv->m_rwSound->m_priority = 0xFF;
            v->m_voiceId = v->m_voice->m_id;
            v->m_state = WHOOSH_PLAYS;
        }
    }
}
#pragma inline_depth()

extern float g_ambMinDistance, g_ambMaxDistance;                 // 0x003EC2B8 / 2B4
extern float g_ambMaxPitchGain, g_ambMinPitchGain, g_ambPitchGainStep;   // 0x003EC294 / 298 / 29C
extern int   g_ambSqueakLength, g_ambSqueakGap, g_ambSqueakLengthVar, g_ambSqueakGapVar;   // 0x003EC2A0 / 2A4 / 2BC / 2C0
extern float g_ambSqueakBasePitch, g_ambSqueakPitchRange, g_ambSqueakBaseVolume, g_ambSqueakVolumeRange, g_ambRailsVolume;   // 0x003EC2C4 / 2C8 / 2A8 / 2AC / 2B0

extern int   g_ambSqueakGap;                                  // 0x003EC2A4
extern float g_ambSqueakBaseVolume, g_ambRailsVolume;          // 0x003EC2A8 / 2B0

// Ambient (train/rails) squeak tuning registered by CAmbientSlot::InitTuning (.data at 0x003EC294..0x003EC2D0).
extern float g_ambMaxPitchGain, g_ambMinPitchGain, g_ambPitchGainStep;      // 0x003EC294 / 298 / 29C
extern int   g_ambSqueakLength, g_ambSqueakGap;                              // 0x003EC2A0 / 2A4
extern float g_ambSqueakBaseVolume, g_ambSqueakVolumeRange, g_ambRailsVolume;    // 0x003EC2A8 / 2AC / 2B0
extern float g_ambMaxDistance, g_ambMinDistance;                             // 0x003EC2B4 / 2B8
extern int   g_ambSqueakLengthVar, g_ambSqueakGapVar;                        // 0x003EC2BC / 2C0
extern float g_ambSqueakBasePitch, g_ambSqueakPitchRange;                    // 0x003EC2C4 / 2C8
extern const char *g_ambGroup;          // 0x003EC2CC "Sound/L Train/"
extern const char *g_ambCfgPath;        // 0x003EC2D0 "../export/ValueDB/Sound/LTrain.cfg"
extern bool g_ambTuningRegistered;      // 0x004A1DCC

// An int variable registered by hand (0x1AEDB0 plus the entry set-up), as in vehicleaudio.cpp.
static __forceinline void RegisterIntValue14(int *var, const char *name, const char *group, const char *cfg)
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

// FUNCTION: 0x00146a70
// Registers the train/rails squeak tuning values with the ValueDB the first time a slot is set up
// (m_active is cleared first).
void CAmbientSlot::InitTuning()
{
    m_active = 0;
    if (g_ambTuningRegistered)
        return;
    g_valueDB->m_registry.RegisterFloat("Max distance", g_ambGroup, &g_ambMaxDistance, g_ambCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min distance", g_ambGroup, &g_ambMinDistance, g_ambCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max pitch gain", g_ambGroup, &g_ambMaxPitchGain, g_ambCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min pitch gain", g_ambGroup, &g_ambMinPitchGain, g_ambCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Pitch gain step", g_ambGroup, &g_ambPitchGainStep, g_ambCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Squeak base pitch", g_ambGroup, &g_ambSqueakBasePitch, g_ambCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Squeak pitch range", g_ambGroup, &g_ambSqueakPitchRange, g_ambCfgPath, 0.0f, 0.0f, 0, 0);
    RegisterIntValue14(&g_ambSqueakLength, "Length of squeak (frames)", g_ambGroup, g_ambCfgPath);
    RegisterIntValue14(&g_ambSqueakGap, "Frames between squeaks", g_ambGroup, g_ambCfgPath);
    RegisterIntValue14(&g_ambSqueakLengthVar, "Squeak duration variation (frames)", g_ambGroup, g_ambCfgPath);
    RegisterIntValue14(&g_ambSqueakGapVar, "Time between squeaks variation (frames)", g_ambGroup, g_ambCfgPath);
    g_valueDB->m_registry.RegisterFloat("Rails volume", g_ambGroup, &g_ambRailsVolume, g_ambCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Squeak base volume", g_ambGroup, &g_ambSqueakBaseVolume, g_ambCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Squeak volume range", g_ambGroup, &g_ambSqueakVolumeRange, g_ambCfgPath, 0.0f, 0.0f, 0, 0);
    g_ambTuningRegistered = true;
}

// The response curve's default tuning (the game has no out-of-line copy: expanded in CVehicleSoundBank::LoadSet
// 0x149510 and twice in CAmbientSlot::Reset 0x146DD0, same constants and store set).
// TODO(header): a CSoundCurve member of include/audio/trafficaudio.h.
static inline void SoundCurveSetDefaults(CSoundCurve *c)
{
    c->m_pitchBase = 0.5f;
    if (g_crashSceneActive)
        c->m_maxDistance = k500;                 // 500.0f; must stay the named constant
    else
        c->m_maxDistance = 50.0f;
    c->m_maxSpeed = 150.0f;
    c->m_midSquarings = 2;
    c->m_nearSquarings = 3;
    c->m_pitchSpeedScale = 1.0f;
    c->m_pitchMaxSpeed = 150.0f;
    c->m_idleGain = 0.153f;
    c->m_midGain = 0.6f;
    c->m_nearGain = 0.35f;
}

// FUNCTION: 0x00146dd0
// Drops the slot's three voices and puts its tuning parameters back to their defaults (this=ESI).
bool CAmbientSlot::Reset()
{
    CSfxVoice *voice = (CSfxVoice *)m_hornVoice;
    m_racer = -1;
    m_carId = -1;
    m_active = 0;
    if (voice) {
        RwSoundPlay(voice->sound, 0);
        RwSoundSetWave(voice->sound, 0);
        voice->active = false;
        voice->startDelay = 0.0f;
        voice->flags &= 1;
        m_hornVoice = 0;
    }
    ReleaseVoice(*(CSfxVoice **)&m_voiceA);
    ReleaseVoice(*(CSfxVoice **)&m_voiceB);
    SoundCurveSetDefaults(&m_curve);
    SoundCurveSetDefaults(&m_curve2);
    m_pitchA = 1.0f;
    m_gainA = 1.0f;
    m_pitchB = 1.0f;
    m_gainB = 1.0f;
    return true;
}
extern const unsigned char g_ambHornTable[];                     // 0x0039C780 (16 entries per rhythm)

// Header Dot written out (the function below is compiled with Length/IsNearZero out of line).
#define DOT4(res, a, b) do { __m128 sq_ = _mm_mul_ps((a).v, (b).v); __m128 yzwx_ = _mm_shuffle_ps(sq_, sq_, 0x39);     __m128 len_ = _mm_add_ss(sq_, yzwx_); __m128 zwxy_ = _mm_shuffle_ps(yzwx_, yzwx_, 0x39); len_ = _mm_add_ss(len_, zwxy_);     _mm_store_ss(&(res), len_); } while (0)

// B3_MVP is a test build in which CVehicleAudioSet::Init (0x137F50) may be missing: the horn/squeak ranges
// (m_hornMinOnTime .. m_hornMaxOffTime) are then 0 and the plain modulo, which is the original, divides by zero.
#ifdef B3_MVP
#define SND_MOD(n, d) ((d) ? (n) % (d) : 0u)
#else
#define SND_MOD(n, d) ((n) % (d))
#endif

#pragma inline_depth(1)
// UpdateSlot's geometry: the player's heading against the traffic car's direction (along: below 0 = it comes the other way),
// the direction from the player to the traffic car against it (toward: below 0 = it drives towards the player) and the
// distance. All vectors of 0x146FA0 must live in these two helpers:
// FindSound (0x1C9E50) gets other registers otherwise. Length/IsNearZero/NormaliseFast stay calls (inline_depth(1)).
static __forceinline float AmbSlotGeometry(const CCarEntity *car, const CVec4 *slotPos, const CVec4 *trafficDir,
                                           float &along, float &toward)
{
    CVec4 vel, ownerDir, rel, carPos, p;
    vel.v = ((const CVec4 *)&car->m_velocityX)->v;
    ownerDir.v = trafficDir->v;
    if (1.0f > vel.Length())
        vel.v = car->m_matrix->row[2].v;
    else
        vel.NormaliseFast();
    carPos.v = car->m_matrix->row[3].v;
    p.v = slotPos->v;
    rel.v = _mm_sub_ps(p.v, carPos.v);
    if (!IsNearZero(rel))
        rel.NormaliseFast();
    if (!IsNearZero(ownerDir))
        ownerDir.NormaliseFast();
    DOT4(along, ownerDir, vel);
    DOT4(toward, rel, ownerDir);
    CVec4 off;
    off.v = _mm_sub_ps(carPos.v, p.v);
    return off.Length();
}

// |car velocity| (Length out of line, depth 2).
static __forceinline float AmbSlotCarSpeed(int slot)
{
    CVec4 p;
    p.v = ((const CVec4 *)&g_slotCars[slot].car->m_velocityX)->v;     // not Velocity(): the bytes need the direct read
    return p.Length();
}

// FUNCTION: 0x00146fa0
// Per-frame update of the sounds of one traffic car: its engine or tyres with the pitch of a passing car, its horn on and
// off while it comes towards the player, the rails and the squeak of a train, and last (UpdateVoice) the whoosh.
// `level` is 0..1 by the boost of the first player, also for a slot that follows the second. A train's two voices are used without
// a test: with no free voice the game would crash.
void CAmbientSlot::UpdateSlot(float level)
{
    if (!m_driver || !m_active)
        return;
    m_pos.v = m_driver->m_matrix.row[3].v;
    UpdateDoppler(&m_dopplerPitch, &m_dopplerGain, level);
    if (m_kind == TRAFFIC_SOUND_BUS || m_kind == TRAFFIC_SOUND_LORRY) {
        if (!m_voiceB)
            AmbientSlotStartB(this);
        else
            UpdateParamsB(m_dopplerGain);
    }
    CCarEntity *car = g_slotCars[m_racer].car;
    // The car has passed the player. Set below but never read, as in the game (0x14747F). ONLY-MATCHING: a plain bool is deleted.
    MATCH_VOLATILE bool passed;
    float along, toward;
    float dist = AmbSlotGeometry(car, &m_pos, &m_driver->m_matrix.row[2], along, toward);
    // The horn, only of a car that comes the other way. -1 = it drives straight at the player, -0.55 = up to 57 degrees beside that,
    // -0.998 = up to 4. It starts within 50 m; one within 15 m that heads straight at the player gets a horn even if it had none.
    if (!(along > 0.0f)) {
        if (!m_hornVoice) {
            if (toward < -0.55) {
                if (15.0f > dist && toward < -0.998 && !(m_flags & AMBIENT_HORN)) {
                    if (m_kind == TRAFFIC_SOUND_BUS || m_kind == TRAFFIC_SOUND_VAN || m_kind == TRAFFIC_SOUND_TRUCK ||
                        m_kind == TRAFFIC_SOUND_LORRY || m_kind == TRAFFIC_SOUND_CAR)
                        m_flags |= AMBIENT_HORN;
                }
                if (50.0f > dist) {
                    // The horn begins with a pause of random length (SND_MOD is a plain %).
                    AmbientSlotStartHorn(this);
                    m_hornRising = 1;
                    m_hornOnFrames = 0;
                    m_hornOffFrames = (char)(SND_MOD((unsigned)((CRandomGen *)&g_trafficSoundRandom)->Next(), (unsigned)(g_ambientAudio.m_hornMaxOffTime - g_ambientAudio.m_hornMinOffTime)) + g_ambientAudio.m_hornMinOffTime);
                }
            }
        } else {
            float horn;                 // the horn voice's volume level
            if (AmbSlotCarSpeed(m_racer) > 15.0f) {     // m/s
                // 0 at 100 m, 1 at the player: the larger of its square (while boosting its 4th power) and a straight share of it
                float nearness = ClampF((100.0f - dist) * 0.01f, 0.0f, 1.0f);
                float curved = nearness * nearness;
                if (level > 0.5f)
                    curved = curved * curved;
                horn = nearness * g_ambientAudio.m_hornLinearScalar;
                if (curved > horn)
                    horn = curved;
            } else
                horn = 0.0f;            // nobody sounds the horn at a slow player
            unsigned flags = m_flags;
            // A horn that goes on and off (within 5 m every horn is steady): m_hornLevel then takes the place of `horn`. How long
            // the next pause or tone is comes from the slot's row of g_ambHornTable, or is random.
            if (!(flags & AMBIENT_HORN_STEADY) && dist > 5.0f) {
                if (m_hornOffFrames != 0) {
                    // a pause: silent within 4 frames
                    m_hornOffFrames--;
                    if (m_hornLevel > 0.0f) {
                        m_hornLevel -= 0.25f;
                        if (0.0f > m_hornLevel)
                            m_hornLevel = 0.0f;
                    }
                    horn = m_hornLevel;
                    if (m_hornOffFrames <= 0) {
                        if (flags & AMBIENT_HORN_PATTERN) {
                            m_hornOnFrames = g_ambHornTable[m_hornPattern * 16 + m_hornStep];
                            m_hornStep = (signed char)((signed char)(m_hornStep + 1) % 16);
                        } else
                            m_hornOnFrames = (char)(SND_MOD((unsigned)((CRandomGen *)&g_trafficSoundRandom)->Next(), (unsigned)(g_ambientAudio.m_hornMaxOnTime - g_ambientAudio.m_hornMinOnTime)) + g_ambientAudio.m_hornMinOnTime);
                    }
                } else {
                    // a tone: up to 1.25 times the level by the distance, then slowly down to that. m_hornRising is set only when
                    // the horn starts, so that no later tone rises again: what a pause of 4 frames or more has silenced stays
                    // silent. Probably a mistake of the game.
                    m_hornOnFrames--;
                    if (m_hornRising) {
                        float highest = horn * krHornLimitScale;
                        if (highest >= m_hornLevel) {
                            m_hornLevel += 0.25f;
                            if (m_hornLevel > highest) {
                                m_hornRising = 0;
                                m_hornLevel = highest;
                            }
                        }
                    } else if (m_hornLevel >= horn) {
                        m_hornLevel -= kTwentieth;
                        if (horn > m_hornLevel)
                            m_hornLevel = horn;
                    }
                    horn = m_hornLevel;
                    if (m_hornOnFrames <= 0) {
                        if (flags & AMBIENT_HORN_PATTERN) {
                            m_hornOffFrames = g_ambHornTable[m_hornPattern * 16 + m_hornStep];
                            m_hornStep = (signed char)((signed char)(m_hornStep + 1) % 16);
                        } else
                            m_hornOffFrames = (char)(SND_MOD((unsigned)((CRandomGen *)&g_trafficSoundRandom)->Next(), (unsigned)(g_ambientAudio.m_hornMaxOffTime - g_ambientAudio.m_hornMinOffTime)) + g_ambientAudio.m_hornMinOffTime);
                    }
                }
            }
            passed = false;
            if (toward > 0.0f)
                passed = true;
            UpdateHornDoppler((level * 0.75f + 0.25) * horn);   // a quarter as loud without boost
        }
    }
    if (m_kind == TRAFFIC_SOUND_TRAIN) {
        if (!m_voiceB) {
            AmbientPlayAt(m_soundB, this, g_ambRailsVolume, g_ambMaxDistance, g_ambMinDistance, m_pitchB, &m_voiceB);
            m_voiceBId = m_voiceB->m_id;
        } else
            UpdateRailVoice(m_soundB, g_ambRailsVolume, m_pitchB, m_voiceB);
        if (!m_voiceA) {
            if (!m_squeakFrames && (m_flags & AMBIENT_SQUEAKS)) {
                m_pitchA = g_trafficSoundRandom.Float() * g_ambSqueakPitchRange + g_ambSqueakBasePitch;
                float vol = g_trafficSoundRandom.Float() * g_ambSqueakVolumeRange + g_ambSqueakBaseVolume;
                m_gainA = vol;
                AmbientPlayAt(m_soundA, this, vol, g_ambMaxDistance, g_ambMinDistance, m_pitchA, &m_voiceA);
                m_voiceAId = m_voiceA->m_id;
                m_squeakFrames = (char)((unsigned)((CRandomGen *)&g_trafficSoundRandom)->Next() % (unsigned)g_ambSqueakLengthVar + g_ambSqueakLength);
            }
        } else if (!m_squeakFrames) {
            m_voiceA->Stop();
            m_voiceA = 0;
            m_squeakFrames = (char)((unsigned)((CRandomGen *)&g_trafficSoundRandom)->Next() % (unsigned)g_ambSqueakGapVar + g_ambSqueakGap);
        } else
            UpdateRailVoice(m_soundA, m_gainA, m_pitchA, m_voiceA);
        m_squeakFrames--;
        if (m_flags & AMBIENT_PITCH_RISES) {
            m_pitchB += g_ambPitchGainStep;
            if (m_pitchB >= g_ambMaxPitchGain)
                m_flags &= ~AMBIENT_PITCH_RISES;
        } else {
            m_pitchB -= g_ambPitchGainStep;
            if (g_ambMinPitchGain >= m_pitchB)
                m_flags |= AMBIENT_PITCH_RISES;
        }
    } else if (!m_voiceA)
        AmbientSlotStartA(this);
    else
        UpdateParams(m_dopplerPitch, m_dopplerGain);
    UpdateVoice(level);
}
#pragma inline_depth()

static __forceinline void DropSlotVoice(CAmbientVoice *s)
{
    CVoice *v = s->m_voice;
    if (v) {
        if (v->IsPlaying()) {
            v = s->m_voice;
            if (v->m_id == s->m_voiceId)
                v->Stop();
        }
        s->m_voice = 0;
    }
    s->m_state = WHOOSH_WAITS;
    s->m_voiceId = 0;
    s->m_timer = 0x3C;
}

// FUNCTION: 0x00147700
void CAmbientSlot::Release()
{
    ReleaseVoice(*(CSfxVoice **)&m_voiceA);
    ReleaseVoice(*(CSfxVoice **)&m_voiceB);
    ReleaseVoice(*(CSfxVoice **)&m_hornVoice);
    m_carId = -1;
    m_driver = 0;
    m_active = 0;
    DropSlotVoice(&m_whoosh);
}

// FUNCTION: 0x00147800 AssignAmbientSlot
// Hands a traffic car to a free ambient slot. Randomises the slot's flags and horn and, by the car's type, picks its
// tuning and bank sounds: a train the rails and the squeak, all others one of "cartar01".."cartar05" (a tram and a monorail at
// volume 0), buses and lorries an engine too. `m_flags = 0` must stay in front of the store to m_racer.
void AssignAmbientSlot(CAmbientSlot *slot, CB3TrafficVehicle *driver, int carId, int racer)
{
    CgsID a, b;
    char name[16];
    slot->m_carId = carId;
    slot->m_active = 1;
    slot->m_driver = driver;
    slot->m_kind = driver->m_type;
    slot->m_whoosh.Reset(slot->m_kind, racer);
    sprintf(name, "cartar0%i", rand() % 5 + 1);
    slot->m_flags = 0;
    slot->m_racer = (char)racer;
    unsigned pattern = g_trafficSoundRandom.Int() % 10;
    slot->m_hornStep = 0;
    slot->m_hornPattern = (unsigned char)pattern;
    if ((g_trafficSoundRandom.Int() & 1) == 0)
        slot->m_flags |= AMBIENT_HORN_PATTERN;
    if (g_trafficSoundRandom.Int() % 100 < 60)
        slot->m_flags |= AMBIENT_HORN_STEADY;
    slot->m_flags |= AMBIENT_HORN;
    slot->m_hornOffFrames = 0;
    slot->m_hornOnFrames = 0;
    slot->m_hornPitch = (float)(unsigned)g_trafficSoundRandom.Int() * g_breakerRandScale;
    slot->m_hornPitch = slot->m_hornPitch * g_ambientAudio.m_hornPitchVariance * 2.0f + (1.0f - g_ambientAudio.m_hornPitchVariance);
    slot->m_speedOfSound = (float)(unsigned)g_trafficSoundRandom.Int() * g_breakerRandScale + 0.5f;
    slot->m_speedOfSound = slot->m_speedOfSound * g_ambientAudio.m_hornSpeedOfSound;
    switch (slot->m_kind) {
    case TRAFFIC_SOUND_BUS:
        slot->m_pitchA = g_ambientAudio.m_busPitch;
        slot->m_gainA = g_ambientAudio.m_busVolume;
        slot->m_gainB = g_ambientAudio.m_busEngineVolume;
        slot->m_pitchB = g_ambientAudio.m_busEnginePitch;
        a = CgsIDFromString("buseng01");
        slot->m_soundB = g_soundMgr.m_banks.FindSound(&a, 0);
        b = CgsIDFromString(name);
        slot->m_soundA = g_soundMgr.m_banks.FindSound(&b, 0);
        slot->m_hornVolume = g_ambientAudio.m_truckHornVolume;
        return;
    case TRAFFIC_SOUND_VAN:
    case TRAFFIC_SOUND_TRUCK:
        slot->m_pitchA = g_ambientAudio.m_vanPitch;
        slot->m_gainA = g_ambientAudio.m_vanVolume;
        slot->m_soundB = 0;
        a = CgsIDFromString(name);
        slot->m_soundA = g_soundMgr.m_banks.FindSound(&a, 0);
        slot->m_hornVolume = g_ambientAudio.m_carVolume;        // (not m_carHornVolume, which nothing reads)
        return;
    case TRAFFIC_SOUND_LORRY:
        slot->m_pitchA = g_ambientAudio.m_lorryPitch;
        slot->m_gainA = g_ambientAudio.m_lorryVolume;
        slot->m_gainB = g_ambientAudio.m_lorryEngineVolume;
        slot->m_pitchB = g_ambientAudio.m_lorryEnginePitch;
        a = CgsIDFromString("trkeng01");
        slot->m_soundB = g_soundMgr.m_banks.FindSound(&a, 0);
        b = CgsIDFromString(name);
        slot->m_soundA = g_soundMgr.m_banks.FindSound(&b, 0);
        slot->m_hornVolume = g_ambientAudio.m_truckHornVolume;
        return;
    case TRAFFIC_SOUND_CAR:
        slot->m_pitchA = g_ambientAudio.m_carPitch;
        slot->m_gainA = g_ambientAudio.m_carVolume;
        slot->m_soundB = 0;
        a = CgsIDFromString(name);
        slot->m_soundA = g_soundMgr.m_banks.FindSound(&a, 0);
        slot->m_hornVolume = g_ambientAudio.m_carVolume;
        return;
    case TRAFFIC_SOUND_TRAILER:
        slot->m_flags &= ~AMBIENT_HORN;
        slot->m_pitchA = g_ambientAudio.m_lorryPitch;
        slot->m_gainA = g_ambientAudio.m_lorryVolume;
        slot->m_soundB = 0;
        a = CgsIDFromString(name);
        slot->m_soundA = g_soundMgr.m_banks.FindSound(&a, 0);
        slot->m_hornVolume = 0.0f;
        return;
    case TRAFFIC_SOUND_TRAIN:
        slot->m_pitchA = 1.0f;
        slot->m_gainA = g_ambSqueakBaseVolume;
        slot->m_gainB = g_ambRailsVolume;
        slot->m_pitchB = 1.0f;
        slot->m_soundB = g_soundMgr.m_banks.FindSound(&kTrainSound, 0);
        slot->m_soundA = g_soundMgr.m_banks.FindSound(&kTrainSqueakSound, 0);
        slot->m_squeakFrames = (unsigned char)(g_trafficSoundRandom.Int() % g_ambSqueakGap);
        slot->m_flags &= ~7;                    // the same three
        if (g_activeTrains % 3 == 0)      // every third train squeaks (the count is of trains only)
            slot->m_flags |= 7;                 // AMBIENT_PITCH_RISES, 2 (nothing reads it), AMBIENT_SQUEAKS
        g_activeTrains++;
        slot->m_hornVolume = 0.0f;
        return;
    case TRAFFIC_SOUND_TRAM:
    case TRAFFIC_SOUND_MONORAIL:
        slot->m_pitchA = g_ambientAudio.m_carPitch;
        slot->m_gainA = 0.0f;
        slot->m_soundB = 0;
        a = CgsIDFromString(name);
        slot->m_soundA = g_soundMgr.m_banks.FindSound(&a, 0);
        slot->m_hornVolume = 0.0f;
        return;
    case 6:                                     // what these two are is not known
    case 10:
        slot->Retire();
        return;
    }
}

// FUNCTION: 0x00147ce0
// Frees the slot. The voice must be dropped through a pointer to m_whoosh: through `this` it is loaded too early.
void CAmbientSlot::Retire()
{
    ReleaseVoice(*(CSfxVoice **)&m_voiceA);
    ReleaseVoice(*(CSfxVoice **)&m_voiceB);
    ReleaseVoice(*(CSfxVoice **)&m_hornVoice);
    if (m_kind == TRAFFIC_SOUND_TRAIN)
        g_activeTrains--;
    m_racer = -1;
    m_carId = -1;
    m_active = 0;
    m_driver = 0;
    DropSlotVoice(&m_whoosh);
}

// Must stay a wrapper without vectors: called straight from UpdateVoice, UpdateWhoosh and FindSound get other registers.
static __forceinline void AmbSlotUpdateCall(CAmbientVoice *whoosh, float boostLevel, const CVec4 *playerPos, CVec4 *velocity,
                                            const CVec4 *trafficPos, const CVec4 *trafficDir, float closingSpeed)
{
    UpdateWhoosh(whoosh, boostLevel, playerPos, velocity, trafficPos, trafficDir, closingSpeed);
}
// FUNCTION: 0x00147df0
void CAmbientSlot::UpdateVoice(float boostLevel)
{
    // Hands the player's car and the traffic car to UpdateWhoosh, which plays the whoosh.
    // The nested scopes and the reuse of `speed` must stay: they decide the order of the copies.
    {
        CCarEntity *car = g_slotCars[m_racer].car;
        CVec4 velocity;                 // or the direction of the car while it stands
        CMatrix *mat = car->m_matrix;
        {
            float speed = kMpsToMph * car->m_speed;
            CVec4 playerPos = mat->row[3];
            if (1.0f > speed)
                velocity = mat->row[2];
            else
                velocity = car->Velocity();
            {
                speed = boostLevel;     // no speed any more
                AmbSlotUpdateCall(&m_whoosh, speed, &playerPos, &velocity, &m_pos, &m_driver->m_matrix.row[2], m_closingSpeed);
            }
        }
    }
}

// FUNCTION: 0x00147ea0
// Starts the slot's first looped voice, at a place in the sound that differs from car to car. Must be CONV_STACK_ASM: CONV_STACK
// takes the address of `slot`, which keeps a store of the parameters' constructor that the game does not have.
void __stdcall AmbientSlotStartA(CAmbientSlot *slot)
{
    CONV_STACK_ASM(slot);
    CSound *sound = slot->m_soundA;
    CSoundParams params;
    params.m_sound = sound;
    params.m_looped = true;
    params.m_group = 8;
    if (g_crashSceneActive)
        params.m_maxDistance = k500;
    params.m_startSample = slot->m_carId * 100 % 0xFD2;
    CVoice *v = g_soundMgr.m_player.Play(&params);
    slot->m_voiceA = v;
    if (v)
        slot->m_voiceAId = v->m_id;
}

// FUNCTION: 0x00147f90
// Starts the slot's second looped voice. CONV_STACK_ASM for the same reason as in AmbientSlotStartA.
void __stdcall AmbientSlotStartB(CAmbientSlot *slot)
{
    CONV_STACK_ASM(slot);
    CSound *sound = slot->m_soundB;
    CSoundParams params;
    params.m_sound = sound;
    params.m_group = 8;
    params.m_looped = true;
    if (g_crashSceneActive)
        params.m_maxDistance = k500;
    params.m_startSample = slot->m_carId * 100 % 0xF6E;
    CVoice *v = g_soundMgr.m_player.Play(&params);
    slot->m_voiceB = v;
    if (v)
        slot->m_voiceBId = v->m_id;
}

// FUNCTION: 0x00148080
// Starts the horn of an ambient slot (cars, vans and trucks the high horn, lorries and buses the low one), at most two at a
// time. NextHornSoundId and FindSound must be called in each arm of the switch.
void __stdcall AmbientSlotStartHorn(CAmbientSlot *slot)
{
    CONV_STACK_ASM(slot);    // not CONV_STACK, as in AmbientSlotStartA
    if (!(slot->m_flags & AMBIENT_HORN))
        return;
    if (slot->m_hornVolume == 0.0f)
        return;
    if (g_ambientAudio.m_numHorns >= 2)
        return;
    CgsID id;
    switch (slot->m_kind) {
    case TRAFFIC_SOUND_LORRY:
    case TRAFFIC_SOUND_BUS:
        id = NextHornSoundId(false, &g_ambientAudio);
        slot->m_hornSound = g_soundMgr.m_banks.FindSound(&id, 0);
        break;
    case TRAFFIC_SOUND_CAR:
    case TRAFFIC_SOUND_VAN:
    case TRAFFIC_SOUND_TRUCK:
        id = NextHornSoundId(true, &g_ambientAudio);
        slot->m_hornSound = g_soundMgr.m_banks.FindSound(&id, 0);
        break;
    default:
        return;
    }
    CgsSoundParams params;
    params.m_maxDistance = g_ambientAudio.m_hornMaxDistance;
    params.m_sound = slot->m_hornSound;
    params.m_volume = 0.0f;
    params.m_x = slot->m_pos.x;
    params.m_y = slot->m_pos.y;
    params.m_z = slot->m_pos.z;
    params.m_looped = true;
    params.m_group = 9;
    slot->m_hornLevel = 0.0f;
    slot->m_hornVoice = g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x001481a0
// Doppler-shifts the horn: the pitch follows the closing speed between the listener (its velocity) and the traffic car
// (its direction times its speed), along the line from the listener to the slot. Only for slots with AMBIENT_HORN that
// have a sound.
void CAmbientSlot::UpdateHornDoppler(float level)
{
    if (m_flags & AMBIENT_HORN) {
        CSoundParams params;
        const CVec4 &pos = m_pos;
        params.m_x = pos.x;
        params.m_y = pos.y;
        params.m_z = pos.z;
        params.m_maxDistance = g_ambientAudio.m_hornMaxDistance;
        if (m_hornSound) {
            CB3TrafficVehicle *owner = m_driver;
            float speed = owner->m_speed;
            CListenerRef *listener = g_soundMgr.m_listeners.Find(&m_pos.x);
            CVec3f t = listener->m_data->m_pos;
            CVec4 listenerPos;
            listenerPos.x = t.x;
            listenerPos.y = t.y;
            listenerPos.z = t.z;
            t = listener->m_data->m_velocity;
            CVec4 listenerVel;
            listenerVel.x = t.x;
            listenerVel.y = t.y;
            listenerVel.z = t.z;
            CVec4 dir;
            dir.v = _mm_sub_ps(pos.v, listenerPos.v);
            dir.Normalise();
            CVec4 rel;
            rel.v = _mm_sub_ps(listenerVel.v, _mm_mul_ps(owner->m_matrix.row[2].v, _mm_load1_ps(&speed)));
            float closing = dir.Dot(rel);
            params.m_frequency = (float)m_hornSound->m_data->m_sampleRate * (m_speedOfSound / (m_speedOfSound - closing)) * m_hornPitch;
            params.m_vx = t.x;
            params.m_vy = t.y;
            params.m_vz = t.z;
            params.m_volume = m_hornVolume * level;
            m_hornVoice->SetParams(&params);
        }
    }
}

// FUNCTION: 0x00148400
// Gives the slot's first looped voice its position, volume and pitch.
void CAmbientSlot::UpdateParams(float rateMul, float volMul)
{
    if (!m_soundA)
        return;
    CSoundParams params;
    params.m_x = m_pos.x;
    params.m_y = m_pos.y;
    params.m_z = m_pos.z;
    params.m_volume = m_volumeA * volMul;
    params.m_frequency = (float)m_soundA->m_data->m_sampleRate * m_pitchA * rateMul;
    if (g_crashSceneActive)
        params.m_maxDistance = k500;
    m_voiceA->SetParams(&params);
}

// FUNCTION: 0x00148520
// Plays `sound` as a looped 3D voice at the slot's position with the listener's velocity (for the rails and the squeak of a
// train); without a sound it only reserves a voice.
void __stdcall AmbientPlayAt(CSound *sound, const CAmbientSlot *slot, float volume, float maxDistance,
                             float minDistance, float pitch, CVoice **out)
{
    CONV_STACK(slot); CONV_STACK(volume); CONV_STACK(maxDistance); CONV_STACK(minDistance);
    CONV_STACK(pitch); CONV_STACK(out);
    CONV_ALIGN16_OBJ();
    if (!sound) {
        *out = (CVoice *)((CVoiceSlotPool *)&g_soundMgr.m_player)->Alloc();
        return;
    }
    CSoundParams params;
    CONV_EXPOSE(params);
    const CVec4 &pos = slot->m_pos;
    CListenerRef *listener = g_soundMgr.m_listeners.Find(&pos.x);
    CVec3f vel = listener->m_data->m_velocity;
    params.m_x = pos.x;
    params.m_y = pos.y;
    params.m_z = pos.z;
    params.m_vx = vel.x;
    params.m_vy = vel.y;
    params.m_vz = vel.z;
    params.m_volume = volume;
    params.m_maxDistance = maxDistance;
    params.m_minDistance = minDistance;
    params.m_sound = sound;
    params.m_frequency = (float)sound->m_data->m_sampleRate * pitch;
    params.m_looped = true;
    params.m_group = 8;
    if (g_crashSceneActive)
        params.m_maxDistance = maxDistance * 10.0f;
    *out = g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x001486d0
// Re-applies the slot's position, the listener's velocity, volume and pitch to a playing squeak/rails
// voice.
void CAmbientSlot::UpdateRailVoice(CSound *sound, float volume, float pitch, CVoice *voice)
{
    CONV_ALIGN16_OBJ();
    CSoundParams params;
    const CVec4 &pos = m_pos;
    params.m_x = pos.x;
    params.m_y = pos.y;
    params.m_z = pos.z;
    CListenerRef *listener = g_soundMgr.m_listeners.Find(&pos.x);
    CVec3f vel = listener->m_data->m_velocity;
    params.m_vx = vel.x;
    params.m_vy = vel.y;
    params.m_vz = vel.z;
    params.m_volume = volume;
    params.m_sound = sound;
    params.m_frequency = (float)sound->m_data->m_sampleRate * pitch;
    if (g_game.IsCrashMode())
        params.m_maxDistance = k500;
    voice->SetParams(&params);
}

// FUNCTION: 0x00148820
// Re-applies position, volume and pitch to the engine of a bus or lorry: the volume follows `level` (the gain by distance;
// at least 0.2), the pitch rises with the vehicle's speed up to 10 m/s (at least half the rate).
void CAmbientSlot::UpdateParamsB(float level)
{
    CSoundParams params;
    params.m_x = m_pos.x;
    params.m_y = m_pos.y;
    params.m_z = m_pos.z;
    float t = ClampF(m_driver->m_speed * kTenth, 0.0f, 1.0f);
    params.m_volume = m_volumeB * level;
    if (params.m_volume < kFifth)
        params.m_volume = kFifth;
    params.m_frequency = m_pitchB * t;
    if (params.m_frequency < 0.5f)
        params.m_frequency = 0.5f;
    params.m_frequency = (float)m_soundB->m_data->m_sampleRate * params.m_frequency;
    if (g_game.IsCrashMode())
        params.m_maxDistance = k500;
    m_voiceB->SetParams(&params);
}


// FUNCTION: 0x001489b0
// Doppler/distance response of an ambient slot's traffic car: derives the closing speed (below 0 while they come nearer)
// between the player's car and the traffic car along their line, then feeds the slot's curve:
// *pitchOut = EvalPitch(closing speed, distance), *gainOut = Eval(|distance|, |speed of the player in mph|).
// `dist` must be read back from m_distance after the speed.
void CAmbientSlot::UpdateDoppler(float *pitchOut, float *gainOut, float curveGain)
{
    unsigned index = m_driver->m_index;
    CCarEntity *car = g_slotCars[m_racer].car;
    ClampF(m_driver->m_speed * 0.025f, 0.0f, 1.0f);
    float k = ClampF(m_driver->m_speed * 0.025f, 0.0f, 1.0f);
    m_volumeA = m_gainA * k;
    m_volumeB = m_gainB * k;
    m_distance = g_trafficRacerDist[m_racer][index];
    CB3TrafficVehicle *drv = m_driver;
    float spd = drv->m_speed;
    float dist = m_distance;
    CVec4 pos = car->m_matrix->row[3];
    CVec4 dir;
    dir.v = _mm_div_ps(_mm_sub_ps(pos.v, drv->m_matrix.row[3].v), _mm_load1_ps(&dist));
    CVec4 velocity;
    velocity.v = _mm_mul_ps(drv->m_matrix.row[2].v, _mm_load1_ps(&spd));
    float closing = car->Velocity().Dot(dir) - velocity.Dot(dir);
    m_closingSpeed = closing;
    float d = m_distance;
    float mph = g_slotCars[m_racer].car->m_speed * 2.2369363f;
    CSoundCurve *curve = &m_curve;
    curve->m_level = curveGain;
    *pitchOut = curve->EvalPitch(closing, d);
    *gainOut = curve->Eval(Abs(d), Abs(mph));
}

// Tuning constants of ShakeEngineOffRoad (.data at 0x003EC308..0x003EC324).
extern float g_offroadSaturationTime;           // 0x003EC308 2.0
extern float g_offroadMaxAmplitude;            // 0x003EC310 250
extern float g_offroadStartSpeed;          // 0x003EC314 0.3
extern float g_offroadEndSpeed;          // 0x003EC318 0.8
extern float g_offroadLerpTime;           // 0x003EC31C 0.5
extern float g_offroadPeriodMin;       // 0x003EC320 10
extern float g_offroadPeriodMax;       // 0x003EC324 40

// Sound/Esm value-DB registration state (.data). The two ids are lazily reset from -1.
extern const char *g_esmCfgPath;        // 0x003EC2DC "../export/ValueDB/Sound/Esm.cfg"
extern const char *g_esmGroup;          // 0x003EC2E0 "Sound/Esm"
extern int g_esmMonitorId1;                    // 0x003EC2E4
extern int g_esmMonitorId2;                    // 0x003EC2E8
extern bool g_esmRegistered;            // 0x004A1DCD
extern float g_esmAirSatTime;           // 0x003EC2FC
extern float g_esmAirSatScalar;         // 0x003EC300
extern float g_esmLandModTime;          // 0x003EC304
extern float g_esmOffroadPeriod;        // 0x003EC30C
extern float g_offroadSaturationTime, g_offroadMaxAmplitude, g_offroadStartSpeed, g_offroadEndSpeed, g_offroadLerpTime,
             g_offroadPeriodMin, g_offroadPeriodMax;

struct CCarEntity;
const char *g_menuBankPath = "sound\\generic.awd";       // 0x003EC270
const char *g_trafficCfgPath = "../export/ValueDB/Sound/Traffic.cfg"; // 0x003EC274
const char *g_trafficGroup = "Sound/Traffic";            // 0x003EC278
const char *g_trafficGroupLarge = "Sound/CrashingTraffic/Skids/Large"; // 0x003EC27C
const char *g_trafficGroupSmall = "Sound/CrashingTraffic/Skids/Small"; // 0x003EC280
const char *g_boostCfgPath = "../export/ValueDB/Sound/Boost.cfg"; // 0x003EC284
const char *g_boostGroup = "Sound/Boost";                // 0x003EC288
const char *g_pitchCurveGroup = "Sound/Doppler";         // 0x003EC28C
int g_trafficSoundMonitorId = -1;                               // 0x003EC290
float g_ambMaxPitchGain = 1.05f;                         // 0x003EC294
float g_ambMinPitchGain = 0.95f;                         // 0x003EC298
float g_ambPitchGainStep = 0.01f;                        // 0x003EC29C
int g_ambSqueakLength = 45;                              // 0x003EC2A0
int g_ambSqueakGap = 120;                                // 0x003EC2A4
float g_ambSqueakBaseVolume = 0.9f;                      // 0x003EC2A8
float g_ambSqueakVolumeRange = 0.1f;                     // 0x003EC2AC
float g_ambRailsVolume = 1.0f;                           // 0x003EC2B0
float g_ambMaxDistance = 100.0f;                         // 0x003EC2B4
float g_ambMinDistance = 70.0f;                          // 0x003EC2B8
int g_ambSqueakLengthVar = 30;                           // 0x003EC2BC
int g_ambSqueakGapVar = 30;                              // 0x003EC2C0
float g_ambSqueakBasePitch = 0.9f;                       // 0x003EC2C4
float g_ambSqueakPitchRange = 0.2f;                      // 0x003EC2C8
const char *g_ambGroup = "Sound/L Train/";               // 0x003EC2CC
const char *g_ambCfgPath = "../export/ValueDB/Sound/LTrain.cfg"; // 0x003EC2D0
const char *g_modelSuffixLow = ".l";                     // 0x003EC2D4 (used in vehiclesoundset.cpp, like g_voiceJitter*)
const char *g_modelSuffixHigh = ".h";                    // 0x003EC2D8
const char *g_esmCfgPath = "../export/ValueDB/Sound/Esm.cfg"; // 0x003EC2DC
const char *g_esmGroup = "Sound/Esm";                    // 0x003EC2E0
int g_esmMonitorId1 = -1;                                       // 0x003EC2E4
int g_esmMonitorId2 = -1;                                       // 0x003EC2E8
float g_rpmModulationAmplitude = 250.0f;                         // 0x003EC2EC
float g_rpmModulationPeriod = 1.2f;                        // 0x003EC2F0
float g_rpmModulationTime = 0.5f;                          // 0x003EC2F4
float g_rpmModulationTimeVariance = 0.5f;                // 0x003EC2F8 nothing reads it (the PS2 prototype's name)
float g_esmAirSatTime = 0.5f;                            // 0x003EC2FC
float g_esmAirSatScalar = 1.08f;                         // 0x003EC300
float g_esmLandModTime = 1.0f;                           // 0x003EC304
float g_offroadSaturationTime = 2.0f;                            // 0x003EC308
float g_esmOffroadPeriod = 1.2f;                         // 0x003EC30C
float g_offroadMaxAmplitude = 250.0f;                           // 0x003EC310
float g_offroadStartSpeed = 0.3f;                           // 0x003EC314
float g_offroadEndSpeed = 0.8f;                           // 0x003EC318
float g_offroadLerpTime = 0.5f;                            // 0x003EC31C
float g_offroadPeriodMin = 10.0f;                       // 0x003EC320
float g_offroadPeriodMax = 40.0f;                       // 0x003EC324
float g_pitchCurveGainA[4];                              // 0x0047A034
float g_pitchCurveGainB[4];                              // 0x0047A044
float g_dopplerPointDistances[4];                              // 0x0047A054
int g_activeTrains = 0;                            // 0x004A1DC8
bool g_ambTuningRegistered = false;                      // 0x004A1DCC
bool g_esmRegistered = false;                            // 0x004A1DCD
