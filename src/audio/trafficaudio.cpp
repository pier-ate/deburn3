// Sounds of the traffic around the player: sixteen slots (CAmbientSlot) for cars that drive by (engine, horn, whoosh, the
// squeaks and rails of a train) and sixteen loops (CAmbientLoop) for crashed cars that slide.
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
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "audio/trafficaudio.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/soundmgr.h"
#include "audio/sound3d.h"
#include "camera/enginedsp.h"
#include "audio/ambientaudio.h"
#include "audio/trackaudio.h"             // ClampedDot
#include "audio/listener.h"

// The file's own constants, in the game's order.
const float krHornShare        = 0.7f;
const float krHornLimitScale   = 1.25f;
const float krEngineStepPeriod = 40.0f;
const CgsID kTrainSound = 0xBEADEA07CF400000ui64;  // 0x0039C770
const CgsID kTrainSqueakSound = 0xB8C9123D315C0000ui64;  // 0x0039C778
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
extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)
#include <stdio.h>
#include <stdlib.h>
#include "camera/emitterspec.h"
#include "cg1/cgsid.h"
#include "core/valuedb.h"
#include "game/racers.h"
#include "traffic/trafficcar.h"
#define g_aiNearCarIds IN_OBJECT(g_world, 0x3aff8, unsigned char (*)[][25])  // 0x006499F8 (ai/aiavoidance.h)
#define g_aiNearCarCount IN_OBJECT(g_world, 0x3b136, unsigned char (*)[])  // 0x00649B36
#include "game/gameobj.h"

// ---- The vehicle sound bank load step, polled by both Play overrides. ----
#include <stdio.h>

// The field reset at the top of Init. The unused CVec2 must stay, and must stay in this helper: it aligns Init's stack
// without changing the registers of the bank loaders that Init calls (0x1C9C80, 0x1C9660).
static __forceinline void AmbientLoopResetFields(CAmbientLoop *loop)
{
    CVec2 alignNeed(0.0f, 0.0f);        // deleted: the game's `and esp,-8` frame
    loop->m_framesLeft = 0;
    loop->m_owner = loop->m_framesLeft;
    *(float *)&((char *)loop)[0x20] = 1.0f;
    *(float *)&((char *)loop)[0x24] = 0.0f;
    *(float *)&((char *)loop)[0x34] = *(float *)&((char *)loop)[0x30] = 1.0f;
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

// FUNCTION: 0x00142550
// Resets the loop's fields, loads the menu bank and the generic bank, and looks up the crash and
// traffic-skid sounds. Returns false when a bank fails to load.
bool CAmbientLoop::Init()
{
    struct Raw
    {
        char    pad00[0x08];
        void   *m_bankA;                // +0x08
        CSound *m_skidSmall1;           // +0x0C
        CSound *m_skidSmall2;           // +0x10
        CSound *m_skidLarge;            // +0x14
        char    pad18[0x44 - 0x18];
        void   *m_bankGeneric;          // +0x44
        CSound *m_crash;                // +0x48
    };
    AmbientLoopResetFields(this);
    Raw *self = (Raw *)this;
    if (self->m_bankA == 0) {
        self->m_bankA = g_soundMgr.m_banks.Load(g_menuBankPath, 1, 0x2000);
        if (!self->m_bankA) {
            return false;
        }
    }
    if (!self->m_bankGeneric) {
        self->m_bankGeneric = g_soundMgr.m_banks.Load("sound\\generic.awd", 1, 0x2000);
    }
    if (self->m_bankGeneric) {
        CgsID crashId = CgsIDFromString("crashescap");
        self->m_crash = FindBankSound(self->m_bankGeneric, &crashId, 0);
        if (self->m_bankA) {
            CgsID skidSmall1Id = CgsIDFromString("smltrafskd12");
            self->m_skidSmall1 = FindBankSound(self->m_bankA, &skidSmall1Id, 0);
            CgsID skidSmall2Id = CgsIDFromString("smltrafskd22");
            self->m_skidSmall2 = FindBankSound(self->m_bankA, &skidSmall2Id, 0);
            CgsID skidLargeId = CgsIDFromString("lrgtrafskd");
            self->m_skidLarge = FindBankSound(self->m_bankA, &skidLargeId, 0);
        }
        StopVoice();
        StopVoices();
        return !self->m_bankA;
    } else {
        return false;
    }
}

#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0
#define g_hudHidden IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA (field of the first racer record; records are 0x27E0 apart)

// FUNCTION: 0x00142690
// Per-frame step of an ambient loop. While its life counter (+0x04) runs down, the owner's wheels on
// the ground (four flags, 0xC0 apart from +0x8D3) decide whether the fade level (+0x20) rises (more
// than two) or falls; with none on the ground and the HUD hidden for some local racer the voices
// run (started on the first frame, updated afterwards), otherwise they stop. The skid voice is
// started or updated, and the two random countdowns (+0x28, +0x2C) re-arm each other with 30..59.
// When the life counter has run out the loop stops its skid voice and its two voices.
void CAmbientLoop::Update()
{
    struct Raw { const char *owner; int m_04; char pad08[0x10]; CSfxVoice *voice; int m_1c; float m_20; char pad24[4]; int m_28; int m_2c; char pad30[8]; int m_38; char pad3c[0x10]; CVoice *voiceA; };
    Raw *r = (Raw *)this;
    bool hidden = false;
    if (r->m_04) {
        r->m_04--;
        const char *car = r->owner;
        int n = 0;
        if (car[0x8D3]) n++;
        if (car[0x993]) n++;
        if (car[0xA53]) n++;
        if (car[0xB13]) n++;
        if (n > 2)
            r->m_20 += g_k3A69BC;
        else
            r->m_20 -= g_k3A69B4;
        r->m_20 = ClampF(r->m_20, 0.0f, 1.0f);
        for (int i = 0; i < g_numLocalRacers; i++)
            hidden = hidden || *((const char *)&g_hudHidden + i * 0x27E0);
        if (n == 0 && hidden) {
            r->m_38++;
            if (r->voiceA == 0)
                AmbientLoopStart(this);
            else
                UpdateVoices();
        } else {
            r->m_38 = 0;
            StopVoices();
        }
        if (r->voice == 0)
            AmbientLoopStartSkid(this);
        else
            UpdateSkid();
        if (r->m_28) {
            r->m_28--;
            if (r->m_28 == 0)
                r->m_2c = g_trafficSoundRandom.Int() % 30 + 30;
        }
        if (r->m_2c) {
            r->m_2c--;
            if (r->m_2c == 0)
                r->m_28 = g_trafficSoundRandom.Int() % 30 + 30;
        }
    } else {
        // StopVoice (0x142C80), expanded here
        CSfxVoice *v = r->voice;
        if (v) {
            RwSoundStop(v->sound, 0);
            RwSoundSetCallback(v->sound, 0);
            v->active = false;
            v->level = 0.0f;
            v->flags &= 1;
            r->voice = 0;
            r->m_1c = 0;
        }
        r->m_04 = 0;
        StopVoices();
    }
}

// FUNCTION: 0x00142890
void CAmbientLoop::Release()
{
    CSfxVoice *v = m_voice;
    if (v) {
        RwSoundStop(v->sound, 0);
        RwSoundSetCallback(v->sound, 0);
        v->active = false;
        v->level = 0.0f;
        v->flags &= 1;
        m_voice = 0;
        m_voiceId = 0;
    }
    m_framesLeft = 0;
    StopVoices();
    struct Raw { char pad00[8]; void *m_08; char pad0c[0x44 - 0x0c]; void *m_44; };
    Raw *r = (Raw *)this;
    if (r->m_44) {
        g_soundMgr.m_banks.Unload(r->m_44);
        r->m_44 = 0;
    }
    if (r->m_08) {
        g_soundMgr.m_banks.Unload(r->m_08);
        r->m_08 = 0;
    }
}

// FUNCTION: 0x00142910
void CAmbientLoop::StopVoices()
{
    struct Raw { char pad00[0x38]; int m_38; char pad3c[0x10]; CSfxVoice *a; CSfxVoice *b; int m_54; int m_58; };
    Raw *r = (Raw *)this;
    CSfxVoice *v = r->a;
    if (v) {
        RwSoundStop(v->sound, 0);
        RwSoundSetCallback(v->sound, 0);
        v->active = false;
        v->level = 0.0f;
        v->flags &= 1;
        r->a = 0;
        r->m_54 = 0;
    }
    v = r->b;
    if (v) {
        RwSoundStop(v->sound, 0);
        RwSoundSetCallback(v->sound, 0);
        v->active = false;
        v->level = 0.0f;
        v->flags &= 1;
        r->b = 0;
        r->m_58 = 0;
    }
    r->m_38 = 0;
}

// FUNCTION: 0x00142990
// Starts the two pitched voices of an ambient loop (the same sound at 2x and 2.05x its rate), at the owner's position.
void __stdcall AmbientLoopStart(CAmbientLoop *loop)
{
    struct Raw { char *owner; char pad04[0x44]; CSound *sound; CVoice *voiceA; CVoice *voiceB; int idA; int idB; };
    CONV_STACK_ASM(loop);               // not CONV_STACK: that one takes the address of `loop`
    Raw *r = (Raw *)loop;
    CSoundParams params;
    CONV_EXPOSE(params);
    const float *pos = (const float *)(*(char **)(r->owner + 0x204) + 0x30);
    params.m_x = pos[0];
    params.m_y = pos[1];
    params.m_z = pos[2];
    CSound *snd = r->sound;
    params.m_maxDistance = 25.0f;
    params.m_minDistance = 5.0f;
    params.m_looped = true;
    params.m_volume = 0.0f;
    params.m_sound = snd;
    params.m_frequency = (float)snd->m_data->m_sampleRate * 2.0f;
    r->voiceA = g_soundMgr.m_player.Play(&params);
    snd = r->sound;
    params.m_sound = snd;
    params.m_frequency = (float)snd->m_data->m_sampleRate * 2.05f;
    r->voiceB = g_soundMgr.m_player.Play(&params);
    if (r->voiceA)
        r->idA = r->voiceA->m_id;
    if (r->voiceB)
        r->idB = r->voiceB->m_id;
}

// FUNCTION: 0x00142b00
// Per-frame update of an ambient loop's two pitched voices: while the fade counter (+0x38) is
// positive both voices get the owner's position and velocity and a volume that follows the
// counter; otherwise they are stopped.
void CAmbientLoop::UpdateVoices()
{
    struct Raw { char *owner; char pad04[0x34]; int m_38; char pad3c[0x10]; CVoice *voiceA; CVoice *voiceB; };
    Raw *r = (Raw *)this;
    CSoundParams params;
    const float *pos = (const float *)(*(char **)(r->owner + 0x204) + 0x30);
    params.m_x = pos[0];
    params.m_y = pos[1];
    params.m_z = pos[2];
    if (r->m_38 > 0) {
        params.m_volume = (float)r->m_38 * 0.0166666667f;
        params.m_volume = ClampF(params.m_volume, 0.0f, g_k39CC00);
        CVec4 vel;
        vel = *(CVec4 *)(r->owner + 0xB0);
        params.m_vx = vel.x;
        params.m_vy = vel.y;
        params.m_vz = vel.z;
        r->voiceA->SetParams(&params);
        r->voiceB->SetParams(&params);
    } else {
        StopVoices();
    }
}

// FUNCTION: 0x00142c80
void CAmbientLoop::StopVoice()
{
    CSfxVoice *v = m_voice;
    if (v) {
        RwSoundStop(v->sound, 0);
        RwSoundSetCallback(v->sound, 0);
        v->active = false;
        v->level = 0.0f;
        v->flags &= 1;
        m_voice = 0;
        m_voiceId = 0;
    }
    m_framesLeft = 0;
}

// FUNCTION: 0x00142cd0
// Starts one skid voice of an ambient loop at the owner's position: picks a small or large skid
// sound by the owner's kind and a random length of 30..59 frames.
void __stdcall AmbientLoopStartSkid(CAmbientLoop *loop)
{
    struct Raw { char *owner; char pad04[8]; CSound *smallA; CSound *smallB; CSound *large; CVoice *voice; int id; char pad20[4]; float m_24; int m_28; int m_2c; };
    CONV_STACK_ASM(loop);               // not CONV_STACK: that one takes the address of `loop`
    CONV_ALIGN_NEED();
    Raw *r = (Raw *)loop;
    CSoundParams params;
    CONV_EXPOSE(params);            // must stay: it keeps the constructor's default values that are overwritten below
    const float *pos = (const float *)(*(char **)(r->owner + 0x204) + 0x30);
    params.m_x = pos[0];
    params.m_y = pos[1];
    params.m_z = pos[2];
    params.m_looped = true;
    params.m_volume = 0.0f;
    r->m_24 = 0.0f;
    r->m_28 = g_trafficSoundRandom.Int() % 30 + 30;
    r->m_2c = 0;
    int kind = *(int *)(r->owner + 0x2420);
    CSound *snd;
    if (kind == 3 || kind == 4 || kind == 5) {
        snd = r->large;
        params.m_sound = snd;
        params.m_frequency = (float)snd->m_data->m_sampleRate;
    } else if (r->m_28 % 2 == 0) {
        snd = r->smallA;
        params.m_sound = snd;
        params.m_frequency = (float)snd->m_data->m_sampleRate;
    } else {
        snd = r->smallB;
        params.m_sound = snd;
        params.m_frequency = (float)snd->m_data->m_sampleRate;
    }
    r->voice = g_soundMgr.m_player.Play(&params);
    if (r->voice)
        r->id = r->voice->m_id;
}


// Sound/*.cfg curve values of the skid loop (g_soundMgr + 0x4918, 0x0040FC28..0x0040FC57): the speed
// range, volume range and pitch range of the ground-contact loop (A) and of the airborne/crash cases (B).
struct SSkidCurves
{
    float speedLoA, speedHiA, volLoA, volHiA, pitchLoA, pitchHiA;
    float speedLoB, speedHiB, volLoB, volHiB, pitchLoB, pitchHiB;
};

// FUNCTION: 0x00142e70 ?UpdateSkid@CAmbientLoop@@QAEXXZ
// Per-frame update of an ambient loop's skid voice (+0x18): the level (+0x34) drifts by 0.05 up or down
// and is clamped to 0..1, then the voice gets the owner's position and velocity, a volume and a
// pitch that follow the owner's speed through the curves of the owner's state (3-5 use set B).
void CAmbientLoop::UpdateSkid()
{
    struct Raw { char *owner; char pad04[8]; CSound *soundA; char pad10[4]; CSound *soundB; CVoice *voice; char pad1c[4]; float m_20; float m_24; char pad28[4]; int m_2c; float m_30; float m_34; };
    Raw *r = (Raw *)this;
    const SSkidCurves *c = (const SSkidCurves *)((char *)&g_soundMgr + 0x4918);
    CSoundParams params;
    const float *pos = (const float *)(*(char **)(r->owner + 0x204) + 0x30);
    params.m_x = pos[0];
    params.m_y = pos[1];
    params.m_z = pos[2];
    g_trafficSoundRandom.Int();
    float level = r->m_34;
    if (r->m_2c)
        level -= g_k3A69BC;
    else
        level += g_k3A69BC;
    r->m_34 = level;
    level = ClampF(level, 0.0f, 1.0f);
    r->m_34 = level;
    r->m_30 = level * 0.25f + 1.0f;
    int state = *(int *)(r->owner + 0x2420);
    float volume;
    if (state == 3 || state == 4 || state == 5) {
        float t = ClampF((*(float *)(r->owner + 0xBC) - c->speedLoB) / (c->speedHiB - c->speedLoB), 0.0f, 1.0f);
        volume = (c->volHiB - c->volLoB) * t + c->volLoB;
        params.m_frequency = (float)r->soundB->m_data->m_sampleRate *
                             (((c->pitchHiB - c->pitchLoB) * t + c->pitchLoB) * (r->m_24 + 1.0f) * r->m_30);
    } else {
        float t = ClampF((*(float *)(r->owner + 0xBC) - c->speedLoA) / (c->speedHiA - c->speedLoA), 0.0f, 1.0f);
        volume = (c->volHiA - c->volLoA) * t + c->volLoA;
        params.m_frequency = (float)r->soundA->m_data->m_sampleRate *
                             (((c->pitchHiA - c->pitchLoA) * t + c->pitchLoA) * (r->m_24 + 1.0f) * r->m_30);
    }
    params.m_volume = r->m_20 * r->m_34 * volume;
    CVec4 vel;
    vel = *(CVec4 *)(r->owner + 0xB0);
    params.m_vx = vel.x;
    params.m_vy = vel.y;
    params.m_vz = vel.z;
    r->voice->SetParams(&params);
}

// Tuning tables of CSoundCurve::EvalPitch (0x0047A034, 0x0047A044, 0x0047A054; unnamed, next to g_boostInVolume).
extern float g_pitchCurveGainA[4];      // 0x0047A034
extern float g_pitchCurveGainB[4];      // 0x0047A044
extern float g_pitchCurveSpeed[4];      // 0x0047A054 (descending thresholds)

// The part of a CAmbientSlot (0x130 bytes) that the game-side update reads.
struct SAmbientSlotRaw
{
    char pad00[0xC8];
    int  m_hornVoice;                          // +0xC8 voice
    char padCC[0x110 - 0xCC];
    int  carId;                         // +0x110 near traffic car index (-1 = free)
    char pad114[0x12C - 0x114];
    signed char racer;                  // +0x12C racer slot it follows (-1 = free)
    char pad12D[3];
};

// Slot lookup of CAudioGame1A90::Update: the first slot following `carId` for `racer`.
static __forceinline int FindAmbientSlot(const CAmbientSlot *slots, int carId, signed char racer)
{
    for (int i = 0; i < 16; i++) {
        const SAmbientSlotRaw *s = (const SAmbientSlotRaw *)&slots[i];
        if (s->carId == carId && s->racer == racer)
            return i;
    }
    return -1;
}


// ---- CAudioGame1A90::Init (0x1434E0): the traffic/ambient sound tuning, registered with the ValueDB. ----
// ValueDB group and cfg path strings of Sound/Traffic.cfg (.data pointers, never written by the game).
extern const char *g_trafficCfgPath;        // 0x003EC274 "../export/ValueDB/Sound/Traffic.cfg"
extern const char *g_trafficGroup;          // 0x003EC278 "Sound/Traffic"
extern const char *g_trafficGroupLarge;     // 0x003EC27C "Sound/CrashingTraffic/Skids/Large"
extern const char *g_trafficGroupSmall;     // 0x003EC280 "Sound/CrashingTraffic/Skids/Small"
extern const char *g_boostCfgPath;          // 0x003EC284 "../export/ValueDB/Sound/Boost.cfg"
extern const char *g_boostGroup;            // 0x003EC288 "Sound/Boost"
extern const char *g_pitchCurveGroup;      // 0x003EC28C "Sound/Doppler" (group of the pitch curve tables)
extern int         g_trafficInit290;        // 0x003EC290 (-1 until Init has run)

// One looping ambient sound (0x5C bytes, sixteen at +0x13F0): the fields Init clears.
struct SAmbientLoopInit
{
    int   m00, m04, m08, m0c, m10, m14;
    void *voice;                            // +0x18
    int   m1c;
    float m20, m24;
    char  pad28[8];
    float m30, m34;
    char  pad38[0x44 - 0x38];
    int   m44;
    char  pad48[0x5C - 0x48];
};
typedef char CheckSize_SAmbientLoopInit[sizeof(SAmbientLoopInit) == 0x5C ? 1 : -1];

// The part of CAudioGame1A90 up to the loops (offsets from the object, +0x1A90 in CAudioGame).
struct SAudioTuningView
{
    char     pad00[8];
    unsigned m_08, m_0c;
    float    busVolume, lorryVolume, vanVolume, carVolume;                  // +0x10
    float    busPitch, lorryPitch, vanPitch, carPitch;                      // +0x20
    float    busEnginePitch, busEngineVolume, lorryEnginePitch, lorryEngineVolume;   // +0x30
    float    minSpeed, maxSpeed, minPitch, maxPitch, sampleMidpoint, carLength;      // +0x40
    int      dampTime;                                                      // +0x58
    float    minVolume, maxVolume, planeWidth, centrePitch, edgePitch, bigPassScalar, littlePassScalar;   // +0x5C
    float    crashSmall[6];                                                 // +0x78 (min/max speed, volume, pitch)
    float    crashLarge[6];                                                 // +0x90
    float    hornSpeedOfSound, hornMaxDistance, hornPitchVariance, carHornVolume, truckHornVolume, hornLinearScalar;   // +0xA8
    int      hornMinOnTime, hornMinOffTime, hornMaxOnTime, hornMaxOffTime;  // +0xC0
    char     padD0[0xF0 - 0xD0];
    CAmbientSlot slots[16];                                                 // +0xF0
    SAmbientLoopInit loops[16];                                             // +0x13F0
};
typedef char CheckSize_SAudioTuningView[sizeof(SAudioTuningView) == 0x19B0 ? 1 : -1];
#define TUNE_OUT(name, group, field) \
    g_valueDB->m_registry.RegisterFloat(name, group, &v->field, g_trafficCfgPath, 0.0f, 0.0f, 0, 0)

// FUNCTION: 0x00145f00
bool CAmbientSlots::Reset()
{
    for (int i = 0; i < 16; i++) {
        m_slots[i].Reset();
        m_loops[i].Init();
    }
    m_d1 = false;
    m_d2 = false;
    m_isMuted = false;
    return true;
}

// The slot must stay the first parameter: the order of the parameters decides the caller's registers.
void AssignAmbientSlot(CAmbientSlot *slot, CB3TrafficVehicle *driver, int carId, int racer);

// FUNCTION: 0x00145f60 ?Update@CAudioGame1A90@@QAEXXZ
// Per-frame update of the ambient traffic sounds: fades the per-racer levels (+0xD8) towards 1 while the racer is
// active and towards 0 otherwise, gives every near traffic car of each racer a slot (+0xF0, sixteen), retires the
// slots whose car is no longer near, counts the slots in use (+0xD4) and updates the slots and loops (+0x13F0, sixteen).
// `j` must be set at the top of the racer loop, and `found |= active` must stay although nothing reads it.
void CAudioGame1A90::Update()
{
    CONV_STACK_THIS();
    struct Raw
    {
        char pad00[0xD0];
        bool m_d0;
        char padD1[3];
        int m_d4;
        float m_d8[2];
        int m_e0;
        char padE4[0xF0 - 0xE4];
        CAmbientSlot slots[16];
        CAmbientLoop loops[16];
    };
    Raw *r = (Raw *)this;
    if (r->m_d0) {
        for (int i = 0; i < 16; i++) {
            if (r->slots[i].m_isUsed)
                r->slots[i].Retire();
        }
        return;
    }
    bool found = false;
    CONV_EXPOSE_BYTE(found);
    r->m_e0 = 0;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        int j = 0;
        const char *racer = (const char *)&g_raceState.racerPool[0] + i * 0x27E0;
        float *level = &r->m_d8[i];
        int ri = (signed char)racer[0x19BC];
        int count = g_aiNearCarCount[ri];
        r->m_e0 += count;
        bool active = *(const bool *)(racer + 0x11EE);
        found |= active;
        if (active) {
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
            int id = g_aiNearCarIds[ri][j];
            if (FindAmbientSlot(r->slots, id, (signed char)ri) == -1) {
                int freeIdx = FindAmbientSlot(r->slots, -1, -1);
                if (freeIdx != -1)
                    AssignAmbientSlot(&r->slots[freeIdx], &g_trafficDrivers[id], id, ri);
            }
        }
    }
    for (int s = 0; s < 16; s++) {
        // Must be one pointer for the reads and the Retire call.
        CAmbientSlot *slot = &r->slots[s];
        const SAmbientSlotRaw *rs = (const SAmbientSlotRaw *)slot;
        found = false;
        int carId = rs->carId;
        if (carId != -1) {
            for (int i = 0; i < g_raceState.numLocal; i++) {
                const char *racer = (const char *)&g_raceState.racerPool[0] + i * 0x27E0;
                int count = g_aiNearCarCount[(signed char)racer[0x19BC]];
                for (int k = 0; k < count; k++) {
                    if (g_aiNearCarIds[rs->racer][k] == carId) {
                        found = true;
                        break;
                    }
                }
            }
            if (!found)
                slot->Retire();
        }
    }
    r->m_d4 = 0;
    for (int i = 0; i < 16; i++) {
        if (((const SAmbientSlotRaw *)r->slots)[i].m_hornVoice)
            r->m_d4++;
    }
    for (int i = 0; i < 16; i++) {
        if (r->slots[i].m_isUsed)
            r->slots[i].UpdateSlot(r->m_d8[0]);
    }
    for (int i = 0; i < 16; i++) {
        if (r->loops[i].m_owner)
            r->loops[i].Update();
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
void FxSoundSub(char *snd, SFxCrashCar *car)
{
    CAmbientSlots *slots = (CAmbientSlots *)snd;
    int freeSlot = -1;
    int i;
    for (i = 0; i < 16; i++) {
        if (slots->m_loops[i].m_owner == (int)car)
            break;
        if (freeSlot == -1 && slots->m_loops[i].m_owner == 0)
            freeSlot = i;
    }
    if (i < 16) {
        slots->m_loops[i].m_framesLeft = 5;
        return;
    }
    if (freeSlot != -1 && freeSlot < 16)
        slots->m_loops[freeSlot].m_owner = (int)car;
}

// The two horn-variant counters of the ambient sound manager (g_soundMgr + 0x48A0).
struct CHornState
{
    char          pad00[0xD1];
    unsigned char m_cycleHigh;          // +0xD1 variant counter of the high horn
    unsigned char m_cycleLow;           // +0xD2 variant counter of the low horn
};

// FUNCTION: 0x00146360
// (The fallback character is not set, as in the game.)
// Picks the next variant of a horn sound: the id's last character is the number of variants, the
// one before it is replaced by the counter.
CgsID NextHornSoundId(bool high, CHornState *state)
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
bool CAmbientSlots::IsAnyAudible()
{
    float limit = 0.25f;
    for (int i = 0; i < 16; i++) {
        CAmbientSlot &slot = m_slots[i];
        if (slot.m_isUsed && slot.m_voice && slot.m_voice->IsPlaying() && slot.m_15 < 8) {
            float level = slot.m_level;
            if (level > limit)
                return true;
        }
    }
    return false;
}

// FUNCTION: 0x001464d0
bool CAmbientVoice::Reset(int param20, int param38)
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
    m_05 = false;
    m_04 = false;
    m_06 = false;
    m_24 = -1.0f;
    m_28 = -1.0f;
    m_20 = param20;
    m_38 = param38;
    return true;
}

// AmbientSlotUpdate's voice record (CAmbientSlot +0x10).
struct SAmbVoice
{
    CVoice       *voice;            // +0x00
    unsigned char state;            // +0x04 0 = none, 1 = the "cardry1" voice is playing
    unsigned char count;            // +0x05
    unsigned char timer;            // +0x06 frames to wait before looking again (max 0x3C)
    char          pad07;
    float         volume;           // +0x08
    char          pad0c[4];
    CVec4         pos;              // +0x10
    int           kind;             // +0x20 (7 = unused, 1 and 2 = the short whoosh)
    float         closing;          // +0x24
    float         prevClosing;      // +0x28
    float         pitch;            // +0x2C
    float         pitchRate;        // +0x30
    int           voiceId;          // +0x34
    int           carSlot;          // +0x38
};
struct SAmbCar { char pad00[0x204]; CVec4 *mat; };

#define AMB_DIST (*(float *)&arg)
#define AMB_F(off) (*(float *)&g_soundMgr.m_pad47A0[off])
// The closing-speed measurement of AmbientSlotUpdate. Must stay a helper that holds all of its vectors: FindSound
// (0x1C9E50) gets other registers when its caller has aligned objects of its own. inline_depth(2) expands the vector
// operators, Abs, ClampF and CRandom::Int; Dot goes through AmbDot, one level deeper, so that it stays a call (0x13C60).
#pragma inline_depth(2)
static __forceinline float AmbDot(const CVec4 &a, const CVec4 &b)
{
    return a.Dot(b);
}
static __forceinline void AmbSlotMeasure(SAmbVoice *v, CVec4 *velocity, const CVec4 *matCol30, void *pos,
                                         void *owner90, int &arg, float &t, float &ratio, float &base)
{
    CVec4 a, d;                                 // d: the owner's direction, then the offset to the listener (one slot)
    a.v = velocity->v;
    d.v = ((CVec4 *)owner90)->v;
    a.NormaliseFast();
    d.NormaliseFast();
    t = Abs(AmbDot(a, d));
    t *= t;
    float k = AMB_F(0x164);
    k *= t;
    velocity->NormaliseFast();
    v->pos = Vec4Add(*matCol30, *velocity * v->pitchRate);
    d = Vec4Sub(*(CVec4 *)pos, v->pos);         // v->pos reloaded after the store, as in the game
    CVec4 d2;
    d2.v = d.v;                                 // (`d2 = d` is a memberwise integer copy)
    d.NormaliseFast();
    SAmbCar *car = (SAmbCar *)g_slotCars[v->carSlot].car;
    float lat = Abs(AmbDot(d2, *car->mat));
    if (lat > k)
        lat = k;
    ratio = (k - lat) / k;
    float lerpA = (AMB_F(0x168) - AMB_F(0x16C)) * ratio + AMB_F(0x16C);
    float range = AMB_F(0x144) - AMB_F(0x140);
    float c = ClampF((range - (AMB_DIST - AMB_F(0x140))) / range, 0.0f, 1.0f);
    // The volume by distance; the whoosh multiplies it by the kind's own level (0x146953).
    base = (AMB_F(0x160) - AMB_F(0x15C)) * c + AMB_F(0x15C);
    v->pitch = (AMB_F(0x14C) - AMB_F(0x148)) * c + AMB_F(0x148);
    float newPitch = ((float)(g_trafficSoundRandom.Int() % 2000) * 0.0001f - 0.1f + v->pitch) * lerpA;
    v->pitch = newPitch;
    v->pitchRate = -(AMB_F(0x150) / newPitch * AMB_DIST) - AMB_F(0x154) * 0.5f;
    v->prevClosing = v->closing;
    v->closing = AmbDot(d, *velocity);
}

// FUNCTION: 0x00146530 ?AmbientSlotUpdate@@YGXPAXMPBUCVec4@@100H@Z
// Per-frame update of the voice of one ambient slot (a passing traffic car's whoosh): while the car is
// close enough it keeps a "cardry1" voice at the slot's position; otherwise it measures the closing speed
// and, when the car has just passed (closing < 0 after being >= 0), starts a one-shot "bstpsl0N"/"bstpss0N"
// whoosh whose volume and pitch come from the distance, the angle and the lateral offset.
// voice = the slot's +0x10 (SAmbVoice), param = the racer's fade level, matCol30 = the car's position, vel = its
// heading (normalised in place), pos = the slot's position (+0xB0), owner90 = the owner's direction (+0x90),
// arg = the distance to the listener (a float passed as an int).
// The products written as statements of their own, and the block around the whoosh, must stay.
void __stdcall AmbientSlotUpdate(void *voice, float param, const CVec4 *matCol30, const CVec4 *vel, void *pos, void *owner90, int arg)
{
    CONV_STACK(voice); CONV_STACK(param); CONV_STACK(matCol30); CONV_STACK(vel);
    CONV_STACK(pos); CONV_STACK(owner90); CONV_STACK(arg);
    SAmbVoice *v = (SAmbVoice *)voice;
    CVec4 *velocity = (CVec4 *)vel;
    float t, ratio, base;
    if (v->kind == 7)
        return;
    if (0.09f > param)
        param = 0.09f;
    param = param * 2.0f;
    unsigned char state = v->state;
    if (state == 0 && AMB_DIST > 0.0f - AMB_F(0x140))
        return;
    if (state != 1 || v->voice == 0) {
        if (v->timer > 0x3C)
            v->timer = 0x3C;
        if (v->timer != 0) {
            v->timer--;
            return;
        }
    }
    if (state == 1 && v->voice != 0) {
        if (!v->voice->IsPlaying() || v->voice->m_id != v->voiceId) {
            v->timer = 0x3C;
            v->state = 0;
            v->voice = 0;
            return;
        }
        CgsSoundParams params;
        CgsID id = CgsIDFromString("cardry1");
        params.m_sound = g_soundMgr.m_banks.FindSound(&id, 0);
        params.m_x = ((CVec3f *)pos)->x;
        params.m_y = ((CVec3f *)pos)->y;
        params.m_z = ((CVec3f *)pos)->z;
        v->voice->SetParams(&params);
        v->count++;
    }
    if (v->state == 0)
        AmbSlotMeasure(v, velocity, matCol30, pos, owner90, arg, t, ratio, base);
    if (!(v->prevClosing >= 0.0f))
        return;
    if (!(0.0f > v->closing))
        return;
    // Must be a block, not an early return: `name` then shares its place on the stack with a vector of AmbSlotMeasure.
    if (v->state == 0) {
        char name[12];
        float level;                                // the kind's level times the volume by distance
        if (v->kind != 2 && v->kind != 1) {
            sprintf(name, "bstpsl0%i", rand() % 4 + 1);
            level = AMB_F(0x170) * base;
        } else {
            sprintf(name, "bstpss0%i", rand() % 4 + 1);
            level = AMB_F(0x174) * base;
        }
        CgsSoundParams params;
        CgsID id = CgsIDFromString(name);
        CSound *sound = g_soundMgr.m_banks.FindSound(&id, 0);
        params.m_x = matCol30->x;
        params.m_y = matCol30->y;
        params.m_z = matCol30->z;
        float volume = level * ratio;
        volume *= t;
        volume *= param;
        params.m_sound = sound;                     // must stay behind the reads of *matCol30
        params.m_volume = volume;
        v->volume = volume;
        params.m_looped = false;
        params.m_priority = 10;
        CgsID id2 = CgsIDFromString("bstpss01");
        CSound *whoosh = g_soundMgr.m_banks.FindSound(&id2, 0);
        params.m_frequency = (float)whoosh->m_data->m_sampleRate * v->pitch;
        CVoice *nv = g_soundMgr.m_player.Play(&params);
        v->voice = nv;
        v->count = 0;
        if (nv) {
            *(unsigned char *)(*(char **)((char *)nv + 0xC) + 0x84) = 0xFF;
            v->voiceId = v->voice->m_id;
            v->state = 1;
        }
    }
#undef AMB_DIST
#undef AMB_F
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
// (the slot's byte at +0x124 is cleared first).
void CAmbientSlot::InitTuning()
{
    *((char *)this + 0x124) = 0;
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
        c->m_maxDistance = g_k3A2808;            // 500.0f; must stay the named constant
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
#define SLOT(T, off) (*(T *)((char *)this + (off)))
    CSfxVoice *voice = SLOT(CSfxVoice *, 0xC8);
    SLOT(char, 0x12c) = -1;
    SLOT(int, 0x110) = -1;
    SLOT(char, 0x124) = 0;
    if (voice) {
        RwSoundStop(voice->sound, 0);
        RwSoundSetCallback(voice->sound, 0);
        voice->active = false;
        voice->level = 0.0f;
        voice->flags &= 1;
        SLOT(CSfxVoice *, 0xC8) = 0;
    }
    ReleaseVoice(SLOT(CSfxVoice *, 0xC0));
    ReleaseVoice(SLOT(CSfxVoice *, 0xC4));
    SoundCurveSetDefaults(&SLOT(CSoundCurve, 0x50));    // the two response curves (+0x50, +0x7C)
    SoundCurveSetDefaults(&SLOT(CSoundCurve, 0x7c));
    SLOT(float, 0x100) = 1.0f;
    SLOT(float, 0x104) = 1.0f;
    SLOT(float, 0x108) = 1.0f;
    SLOT(float, 0x10c) = 1.0f;
    return true;
}
#undef SLOT
extern const unsigned char g_ambHornTable[];                     // 0x0039C780 (16 entries per type)
#define SndI(off) (*(int *)&g_soundMgr.m_pad47A0[off])
#define SndF(off) (*(float *)&g_soundMgr.m_pad47A0[off])

// Header Dot written out (the function below is compiled with Length/IsNearZero out of line).
#define DOT4(res, a, b) do { __m128 sq_ = _mm_mul_ps((a).v, (b).v); __m128 yzwx_ = _mm_shuffle_ps(sq_, sq_, 0x39);     __m128 len_ = _mm_add_ss(sq_, yzwx_); __m128 zwxy_ = _mm_shuffle_ps(yzwx_, yzwx_, 0x39); len_ = _mm_add_ss(len_, zwxy_);     _mm_store_ss(&(res), len_); } while (0)

// B3_MVP is a test build in which CVehicleAudioSet::Init (0x137F50) may be missing: the horn/squeak ranges
// SndI(0x1C0..0x1CC) are then 0 and the plain modulo, which is the original, divides by zero.
#ifdef B3_MVP
#define SND_MOD(n, d) ((d) ? (n) % (d) : 0u)
#else
#define SND_MOD(n, d) ((n) % (d))
#endif

struct SAmbSlotMat { char pad00[0x20]; CVec4 c20; CVec4 c30; };
struct SAmbSlotCar { char pad00[0xB0]; CVec4 velocity; char pad_c0[0x204 - 0xC0]; SAmbSlotMat *mat; };
#pragma inline_depth(1)
// UpdateSlot's geometry: the car's heading against the slot owner's direction (along), the direction from the
// car to the slot against it (toward) and the distance. All vectors of 0x146FA0 must live in these two helpers:
// FindSound (0x1C9E50) gets other registers otherwise. Length/IsNearZero/NormaliseFast stay calls (inline_depth(1)).
static __forceinline float AmbSlotGeometry(const SAmbSlotCar *car, const CVec4 *slotPos, const CVec4 *owner90,
                                           float &along, float &toward)
{
    CVec4 vel, ownerDir, rel, c30, p;
    vel.v = car->velocity.v;
    ownerDir.v = owner90->v;
    if (1.0f > vel.Length())
        vel.v = car->mat->c20.v;
    else
        vel.NormaliseFast();
    c30.v = car->mat->c30.v;
    p.v = slotPos->v;
    rel.v = _mm_sub_ps(p.v, c30.v);
    if (!IsNearZero(rel))
        rel.NormaliseFast();
    if (!IsNearZero(ownerDir))
        ownerDir.NormaliseFast();
    DOT4(along, ownerDir, vel);
    DOT4(toward, rel, ownerDir);
    CVec4 off;
    off.v = _mm_sub_ps(c30.v, p.v);
    return off.Length();
}

// |car velocity| (Length out of line, depth 2).
static __forceinline float AmbSlotCarSpeed(int slot)
{
    CVec4 p;
    p.v = ((const SAmbSlotCar *)g_slotCars[slot].car)->velocity.v;
    return p.Length();
}

// FUNCTION: 0x00146fa0
// Per-frame update of an ambient traffic-sound slot: derives the closing Doppler values, sounds the horn on and off
// while a car comes towards the player, keeps the squeak/rails voices of a train slot (kind 7) going and finally hands
// the car state to UpdateVoice. Kinds: 1 = car, 2 and 3 = van, 4 = lorry, 5 = bus, 7 = train.
void CAmbientSlot::UpdateSlot(float level)
{
    struct Owner { char pad00[0x90]; CVec4 m_90; CVec4 m_a0; };
    typedef SAmbSlotCar Car;
    struct Raw
    {
        Owner *owner;                   // +0x00
        char pad04[0xB0 - 4];
        CVec4 pos;                      // +0xB0
        CVoice *voiceA;                 // +0xC0
        CVoice *voiceB;                 // +0xC4
        CVoice *voiceC;                 // +0xC8
        CSound *soundCC;                // +0xCC
        CSound *soundD0;                // +0xD0
        char padd4[4];
        float m_d8;                     // +0xD8
        char paddc[4];
        float m_e0;                     // +0xE0
        float m_e4;                     // +0xE4
        char pade8[0x100 - 0xE8];
        float m_100;                    // +0x100
        float m_104;                    // +0x104
        float m_108;                    // +0x108
        char pad10c[0x114 - 0x10C];
        unsigned m_114;                 // +0x114
        int m_118;                      // +0x118
        int m_11c;                      // +0x11C
        int kind;                       // +0x120
        char active;                    // +0x124
        char m_125;
        char m_126;                     // +0x126
        signed char m_127;              // +0x127
        signed char m_128;              // +0x128
        char m_129;                     // +0x129
        char m_12a;                     // +0x12A
        char m_12b;                     // +0x12B
        signed char slot;               // +0x12C
    };
    Raw *r = (Raw *)this;
    if (!r->owner || !r->active)
        return;
    r->pos.v = r->owner->m_a0.v;
    UpdateDoppler(&r->m_e0, &r->m_e4, level);
    if (r->kind == 5 || r->kind == 4) {
        if (!r->voiceB)
            AmbientSlotStartB(this);
        else
            UpdateParamsB(r->m_e4);
    }
    Car *car = (Car *)g_slotCars[r->slot].car;
    // Set below but never read, as in the game (0x14747F). ONLY-MATCHING: a plain bool is deleted.
    MATCH_VOLATILE bool ahead;
    float along, toward;
    float dist = AmbSlotGeometry(car, &r->pos, &r->owner->m_90, along, toward);
    if (!(along > 0.0f)) {
        if (!r->voiceC) {
            if (toward < -0.55) {
                if (15.0f > dist && toward < -0.998 && !(r->m_114 & 8)) {
                    if (r->kind == 5 || r->kind == 2 || r->kind == 3 || r->kind == 4 || r->kind == 1)
                        r->m_114 |= 8;
                }
                if (50.0f > dist) {
                    AmbientSlotStartHorn(this);
                    r->m_126 = 1;
                    r->m_12a = 0;
                    r->m_12b = (char)(SND_MOD((unsigned)((CRandomGen *)&g_trafficSoundRandom)->Next(), (unsigned)(SndI(0x1CC) - SndI(0x1C4))) + SndI(0x1C4));
                }
            }
        } else {
            float horn;                 // the horn voice's volume level
            if (AmbSlotCarSpeed(r->slot) > 15.0f) {
                float k = ClampF((100.0f - dist) * 0.01f, 0.0f, 1.0f);
                float w = k * k;
                if (level > 0.5f)
                    w = w * w;
                horn = k * SndF(0x1BC);
                if (w > horn)
                    horn = w;
            } else
                horn = 0.0f;            // a slow car does not sound its horn
            unsigned flags = r->m_114;
            if (!(flags & 0x10) && dist > 5.0f) {
                if (r->m_12b != 0) {
                    r->m_12b--;
                    if (r->m_d8 > 0.0f) {
                        r->m_d8 -= 0.25f;
                        if (0.0f > r->m_d8)
                            r->m_d8 = 0.0f;
                    }
                    horn = r->m_d8;
                    if (r->m_12b <= 0) {
                        if (flags & 0x20) {
                            r->m_12a = g_ambHornTable[r->m_128 * 16 + r->m_127];
                            r->m_127 = (signed char)((signed char)(r->m_127 + 1) % 16);
                        } else
                            r->m_12a = (char)(SND_MOD((unsigned)((CRandomGen *)&g_trafficSoundRandom)->Next(), (unsigned)(SndI(0x1C8) - SndI(0x1C0))) + SndI(0x1C0));
                    }
                } else {
                    r->m_12a--;
                    if (r->m_126) {
                        float lim = horn * krHornLimitScale;
                        if (lim >= r->m_d8) {
                            r->m_d8 += 0.25f;
                            if (r->m_d8 > lim) {
                                r->m_126 = 0;
                                r->m_d8 = lim;
                            }
                        }
                    } else if (r->m_d8 >= horn) {
                        r->m_d8 -= g_k3A69BC;
                        if (horn > r->m_d8)
                            r->m_d8 = horn;
                    }
                    horn = r->m_d8;
                    if (r->m_12a <= 0) {
                        if (flags & 0x20) {
                            r->m_12b = g_ambHornTable[r->m_128 * 16 + r->m_127];
                            r->m_127 = (signed char)((signed char)(r->m_127 + 1) % 16);
                        } else
                            r->m_12b = (char)(SND_MOD((unsigned)((CRandomGen *)&g_trafficSoundRandom)->Next(), (unsigned)(SndI(0x1CC) - SndI(0x1C4))) + SndI(0x1C4));
                    }
                }
            }
            ahead = false;
            if (toward > 0.0f)
                ahead = true;
            UpdateParamsC((level * 0.75f + 0.25) * horn);
        }
    }
    if (r->kind == 7) {
        if (!r->voiceB) {
            AmbientPlayAt(r->soundD0, this, g_ambRailsVolume, g_ambMaxDistance, g_ambMinDistance, r->m_108, &r->voiceB);
            r->m_11c = r->voiceB->m_id;
        } else
            UpdateRailVoice(r->soundD0, g_ambRailsVolume, r->m_108, r->voiceB);
        if (!r->voiceA) {
            if (!r->m_129 && (r->m_114 & 4)) {
                r->m_100 = g_trafficSoundRandom.Float() * g_ambSqueakPitchRange + g_ambSqueakBasePitch;
                float vol = g_trafficSoundRandom.Float() * g_ambSqueakVolumeRange + g_ambSqueakBaseVolume;
                r->m_104 = vol;
                AmbientPlayAt(r->soundCC, this, vol, g_ambMaxDistance, g_ambMinDistance, r->m_100, &r->voiceA);
                r->m_118 = r->voiceA->m_id;
                r->m_129 = (char)((unsigned)((CRandomGen *)&g_trafficSoundRandom)->Next() % (unsigned)g_ambSqueakLengthVar + g_ambSqueakLength);
            }
        } else if (!r->m_129) {
            r->voiceA->Stop();
            r->voiceA = 0;
            r->m_129 = (char)((unsigned)((CRandomGen *)&g_trafficSoundRandom)->Next() % (unsigned)g_ambSqueakGapVar + g_ambSqueakGap);
        } else
            UpdateRailVoice(r->soundCC, r->m_104, r->m_100, r->voiceA);
        r->m_129--;
        if (r->m_114 & 1) {
            r->m_108 += g_ambPitchGainStep;
            if (r->m_108 >= g_ambMaxPitchGain)
                r->m_114 &= ~1u;
        } else {
            r->m_108 -= g_ambPitchGainStep;
            if (g_ambMinPitchGain >= r->m_108)
                r->m_114 |= 1;
        }
    } else if (!r->voiceA)
        AmbientSlotStartA(this);
    else
        UpdateParams(r->m_e0, r->m_e4);
    UpdateVoice(level);
}
#pragma inline_depth()

// The slot's own voice record (+0x10 voice, +0x14 flag, +0x16 volume step, +0x44 voice id).
struct CSlotVoice { CVoice *voice; char flag; char pad15; char step; char pad07[0x34 - 0x07]; int id; };
static __forceinline void DropSlotVoice(CSlotVoice *s)
{
    CVoice *v = s->voice;
    if (v) {
        if (v->IsPlaying()) {
            v = s->voice;
            if (v->m_id == s->id)
                v->Stop();
        }
        s->voice = 0;
    }
    s->flag = 0;
    s->id = 0;
    s->step = 0x3C;
}

// FUNCTION: 0x00147700
void CAmbientSlot::Release()
{
    struct Raw { char pad00[0x44]; int m_44; char pad48[0xC0 - 0x48]; CSfxVoice *voiceA, *voiceB, *voiceC; char pad_cc[0x110 - 0xCC]; int m_110; char pad114[0x124 - 0x114]; char m_124; };
    Raw *r = (Raw *)this;
    ReleaseVoice(r->voiceA);
    ReleaseVoice(r->voiceB);
    ReleaseVoice(r->voiceC);
    r->m_110 = -1;
    m_isUsed = 0;
    r->m_124 = 0;
    DropSlotVoice((CSlotVoice *)&m_voice);
}
// Sound-manager floats (g_soundMgr +0x48B0..+0x4958): the ambient slot types' volume/rate tuning.
#define SM_AMB(off) (*(float *)((char *)&g_soundMgr + (off)))

// FUNCTION: 0x00147800 AssignAmbientSlot
// Hands a traffic car to a free ambient slot. Randomises the slot's flags and rate and, by the car's type (+0x173 of
// the driver), picks its tuning and bank sounds: every type drives by with one of "cartar01".."cartar05", and buses,
// lorries and trains get a second sound. `m_114 = 0` must stay in front of the store to m_12c.
void AssignAmbientSlot(CAmbientSlot *slot, CB3TrafficVehicle *driver, int carId, int racer)
{
    struct Raw
    {
        int m_00; char pad04[0xCC - 0x04]; CSound *soundCC; CSound *soundD0; char padD4[0xE8 - 0xD4];
        float m_e8, m_ec, m_f0; char padF4[0x100 - 0xF4]; float m_100, m_104, m_108, m_10c;
        int m_110; int m_114; char pad118[0x120 - 0x118]; int m_120; char m_124; char pad125[2];
        bool m_127; unsigned char m_128, m_129; bool m_12a, m_12b; char m_12c;
    };
    Raw *r = (Raw *)slot;
    CgsID a, b;
    char name[16];
    r->m_110 = carId;
    r->m_124 = 1;
    r->m_00 = (int)driver;
    r->m_120 = *((signed char *)driver + 0x173);
    ((CAmbientVoice *)&slot->m_voice)->Reset(r->m_120, racer);
    sprintf(name, "cartar0%i", rand() % 5 + 1);
    r->m_114 = 0;
    r->m_12c = (char)racer;
    unsigned rate = g_trafficSoundRandom.Int() % 10;
    r->m_127 = false;
    r->m_128 = (unsigned char)rate;
    if ((g_trafficSoundRandom.Int() & 1) == 0)
        r->m_114 |= 0x20;
    if (g_trafficSoundRandom.Int() % 100 < 60)
        r->m_114 |= 0x10;
    r->m_114 |= 8;
    r->m_12b = false;
    r->m_12a = false;
    r->m_ec = (float)(unsigned)g_trafficSoundRandom.Int() * g_breakerRandScale;
    r->m_ec = r->m_ec * SM_AMB(0x4950) * 2.0f + (1.0f - SM_AMB(0x4950));
    r->m_f0 = (float)(unsigned)g_trafficSoundRandom.Int() * g_breakerRandScale + 0.5f;
    r->m_f0 = r->m_f0 * SM_AMB(0x4948);
    switch (r->m_120) {
    case 5:
        r->m_100 = SM_AMB(0x48C0);
        r->m_104 = SM_AMB(0x48B0);
        r->m_10c = SM_AMB(0x48D4);
        r->m_108 = SM_AMB(0x48D0);
        a = CgsIDFromString("buseng01");
        r->soundD0 = g_soundMgr.m_banks.FindSound(&a, 0);
        b = CgsIDFromString(name);
        r->soundCC = g_soundMgr.m_banks.FindSound(&b, 0);
        r->m_e8 = SM_AMB(0x4958);
        return;
    case 2:
    case 3:
        r->m_100 = SM_AMB(0x48C8);
        r->m_104 = SM_AMB(0x48B8);
        r->soundD0 = 0;
        a = CgsIDFromString(name);
        r->soundCC = g_soundMgr.m_banks.FindSound(&a, 0);
        r->m_e8 = SM_AMB(0x48BC);
        return;
    case 4:
        r->m_100 = SM_AMB(0x48C4);
        r->m_104 = SM_AMB(0x48B4);
        r->m_10c = SM_AMB(0x48DC);
        r->m_108 = SM_AMB(0x48D8);
        a = CgsIDFromString("trkeng01");
        r->soundD0 = g_soundMgr.m_banks.FindSound(&a, 0);
        b = CgsIDFromString(name);
        r->soundCC = g_soundMgr.m_banks.FindSound(&b, 0);
        r->m_e8 = SM_AMB(0x4958);
        return;
    case 1:
        r->m_100 = SM_AMB(0x48CC);
        r->m_104 = SM_AMB(0x48BC);
        r->soundD0 = 0;
        a = CgsIDFromString(name);
        r->soundCC = g_soundMgr.m_banks.FindSound(&a, 0);
        r->m_e8 = SM_AMB(0x48BC);
        return;
    case 11:
        r->m_114 &= ~8;
        r->m_100 = SM_AMB(0x48C4);
        r->m_104 = SM_AMB(0x48B4);
        r->soundD0 = 0;
        a = CgsIDFromString(name);
        r->soundCC = g_soundMgr.m_banks.FindSound(&a, 0);
        r->m_e8 = 0.0f;
        return;
    case 7:
        r->m_100 = 1.0f;
        r->m_104 = g_ambSqueakBaseVolume;
        r->m_10c = g_ambRailsVolume;
        r->m_108 = 1.0f;
        r->soundD0 = g_soundMgr.m_banks.FindSound(&kTrainSound, 0);
        r->soundCC = g_soundMgr.m_banks.FindSound(&kTrainSqueakSound, 0);
        r->m_129 = (unsigned char)(g_trafficSoundRandom.Int() % g_ambSqueakGap);
        r->m_114 &= ~7;
        if (g_activeAmbientSlots % 3 == 0)
            r->m_114 |= 7;
        g_activeAmbientSlots++;
        r->m_e8 = 0.0f;
        return;
    case 8:
    case 9:
        r->m_100 = SM_AMB(0x48CC);
        r->m_104 = 0.0f;
        r->soundD0 = 0;
        a = CgsIDFromString(name);
        r->soundCC = g_soundMgr.m_banks.FindSound(&a, 0);
        r->m_e8 = 0.0f;
        return;
    case 6:
    case 10:
        slot->Retire();
        return;
    }
}

// FUNCTION: 0x00147ce0
// Frees the slot. The voice must be dropped through the CSlotVoice pointer: through `this` it is loaded too early.
void CAmbientSlot::Retire()
{
    struct Raw { char pad00[0x44]; int m_44; char pad48[0xC0 - 0x48]; CSfxVoice *voiceA, *voiceB, *voiceC; char pad_cc[0x110 - 0xCC]; int m_110; char pad114[0x120 - 0x114]; int m_120; char m_124; char pad125[0x12C - 0x125]; char m_12c; };
    Raw *r = (Raw *)this;
    ReleaseVoice(r->voiceA);
    ReleaseVoice(r->voiceB);
    ReleaseVoice(r->voiceC);
    if (r->m_120 == 7)
        g_activeAmbientSlots--;
    r->m_12c = -1;
    r->m_110 = -1;
    r->m_124 = 0;
    m_isUsed = 0;
    DropSlotVoice((CSlotVoice *)&m_voice);
}

// Must stay a wrapper without vectors: called straight from UpdateVoice, AmbientSlotUpdate and FindSound get other registers.
static __forceinline void AmbSlotUpdateCall(void *voice, float param, const CVec4 *matCol30, const CVec4 *vel, void *pos,
                                            void *owner90, int arg)
{
    AmbientSlotUpdate(voice, param, matCol30, vel, pos, owner90, arg);
}
// FUNCTION: 0x00147df0
void CAmbientSlot::UpdateVoice(float param)
{
    struct Mat { char pad00[0x20]; CVec4 c20; CVec4 c30; };
    struct Car { char pad00[0xB0]; CVec4 velocity; char pad_c0[0x204 - 0xC0]; Mat * mat; };
    struct Raw { char * owner; char pad04[0xAC]; char pad_b0[0x4C]; int arg; char pad100[0x12C - 0x100]; signed char carIndex; };
    // The nested scopes and the reuse of `speed` must stay: they decide the order of the copies.
    {
        Raw *r = (Raw *)this;
        Car *car = (Car *)g_slotCars[r->carIndex].car;
        CVec4 b;
        Mat *mat = car->mat;
        {
            float speed = g_k38994C * car->velocity.w;
            CVec4 a = mat->c30;
            if (1.0f > speed)
                b = mat->c20;
            else
                b = car->velocity;
            {
                speed = param;
                AmbSlotUpdateCall((char *)this + 0x10, speed, &a, &b, (char *)this + 0xB0, r->owner + 0x90, r->arg);
            }
        }
    }
}

// FUNCTION: 0x00147ea0
// Starts the slot's first looped voice (+0xC0). Must be CONV_STACK_ASM: CONV_STACK takes the address of `slot`,
// which keeps a store of the parameters' constructor that the game does not have.
void __stdcall AmbientSlotStartA(CAmbientSlot *slot)
{
    struct Raw { char pad00[0xC0]; CVoice *voiceA; CVoice *voiceB; char pad_c8[4]; CSound *soundA; CSound *soundB; char pad_d4[0x110 - 0xD4]; int m_110; char pad114[4]; int idA; int idB; };
    CONV_STACK_ASM(slot);
    Raw *r = (Raw *)slot;
    CSound *sound = r->soundA;
    CSoundParams params;
    params.m_sound = sound;
    params.m_looped = true;
    params.m_priority = 8;
    if (g_crashSceneActive)
        params.m_maxDistance = g_k3A2808;
    params.m_voice = r->m_110 * 100 % 0xFD2;
    CVoice *v = g_soundMgr.m_player.Play(&params);
    r->voiceA = v;
    if (v)
        r->idA = v->m_id;
}

// FUNCTION: 0x00147f90
// Starts the slot's second looped voice (+0xC4). CONV_STACK_ASM for the same reason as in AmbientSlotStartA.
void __stdcall AmbientSlotStartB(CAmbientSlot *slot)
{
    struct Raw { char pad00[0xC0]; CVoice *voiceA; CVoice *voiceB; char pad_c8[4]; CSound *soundA; CSound *soundB; char pad_d4[0x110 - 0xD4]; int m_110; char pad114[4]; int idA; int idB; };
    CONV_STACK_ASM(slot);
    Raw *r = (Raw *)slot;
    CSound *sound = r->soundB;
    CSoundParams params;
    params.m_sound = sound;
    params.m_priority = 8;
    params.m_looped = true;
    if (g_crashSceneActive)
        params.m_maxDistance = g_k3A2808;
    params.m_voice = r->m_110 * 100 % 0xF6E;
    CVoice *v = g_soundMgr.m_player.Play(&params);
    r->voiceB = v;
    if (v)
        r->idB = v->m_id;
}

// FUNCTION: 0x00148080
// Starts the horn of an ambient slot (kinds 1-3 the high horn, 4-5 the low one). NextHornSoundId and FindSound must be
// called in each arm of the switch.
void __stdcall AmbientSlotStartHorn(CAmbientSlot *slot)
{
    struct Raw { char pad00[0xB0]; CVec3f pos; char padbc[0xC8 - 0xBC]; CVoice *voice; char padcc[0xD4 - 0xCC]; CSound *sound; float m_d8; char paddc[0xE8 - 0xDC]; float m_e8; char padec[0x114 - 0xEC]; unsigned char flags; char pad115[0x120 - 0x115]; int kind; };
    CONV_STACK_ASM(slot);    // not CONV_STACK, as in AmbientSlotStartA
    Raw *r = (Raw *)slot;
    if (!(r->flags & 8))
        return;
    if (r->m_e8 == 0.0f)
        return;
    if (*(int *)&g_soundMgr.m_pad47A0[0x1D4] >= 2)
        return;
    CgsID id;
    switch (r->kind) {
    case 4:
    case 5:
        id = NextHornSoundId(false, (CHornState *)&g_soundMgr.m_pad47A0[0x100]);
        r->sound = g_soundMgr.m_banks.FindSound(&id, 0);
        break;
    case 1:
    case 2:
    case 3:
        id = NextHornSoundId(true, (CHornState *)&g_soundMgr.m_pad47A0[0x100]);
        r->sound = g_soundMgr.m_banks.FindSound(&id, 0);
        break;
    default:
        return;
    }
    CgsSoundParams params;
    params.m_maxDistance = *(float *)&g_soundMgr.m_pad47A0[0x1AC];
    params.m_sound = r->sound;
    params.m_volume = 0.0f;
    params.m_x = r->pos.x;
    params.m_y = r->pos.y;
    params.m_z = r->pos.z;
    params.m_looped = true;
    params.m_priority = 9;
    r->m_d8 = 0.0f;
    r->voice = g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x001481a0
// Doppler-shifts the horn (voice at +0xC8): the pitch follows the closing speed between the listener
// (its velocity) and the owner (+0x00, velocity +0x90 scaled by its speed), along the line from the
// listener to the slot; volume is the slot's +0xE8 times `level`. Only for slots with flag 8 (+0x114)
// that have a sound.
void CAmbientSlot::UpdateParamsC(float level)
{
    struct Owner { char pad00[0x90]; CVec4 m_vel; char padA0[0xC4 - 0xA0]; float m_speed; };
    struct Raw { Owner *owner; char pad04[0xAC]; CVec4 pos; char padC0[8]; CVoice *voice; char padCC[8]; CSound *sound; char padD4[0xE8 - 0xD8]; float volume; float rate; float soundSpeed; char padF4[0x114 - 0xF4]; unsigned char flags; };
    Raw *r = (Raw *)this;
    if (r->flags & 8) {
        CSoundParams params;
        const CVec4 &pos = r->pos;
        params.m_x = pos.x;
        params.m_y = pos.y;
        params.m_z = pos.z;
        params.m_maxDistance = *(float *)&g_soundMgr.m_pad47A0[0x1AC];
        if (r->sound) {
            Owner *owner = r->owner;
            float speed = owner->m_speed;
            CListenerRef *listener = ((CListenerSet *)((char *)&g_soundMgr + 0x520))->Find(&r->pos.x);
            CVec3f t = *(const CVec3f *)((char *)listener->m_data + 0x30);
            CVec4 lp;
            lp.x = t.x;
            lp.y = t.y;
            lp.z = t.z;
            t = *(const CVec3f *)((char *)listener->m_data + 0x3C);
            CVec4 lv;
            lv.x = t.x;
            lv.y = t.y;
            lv.z = t.z;
            CVec4 dir;
            dir.v = _mm_sub_ps(pos.v, lp.v);
            dir.Normalise();
            CVec4 rel;
            rel.v = _mm_sub_ps(lv.v, _mm_mul_ps(owner->m_vel.v, _mm_load1_ps(&speed)));
            float closing = dir.Dot(rel);
            params.m_frequency = (float)r->sound->m_data->m_sampleRate * (r->soundSpeed / (r->soundSpeed - closing)) * r->rate;
            params.m_vx = t.x;
            params.m_vy = t.y;
            params.m_vz = t.z;
            params.m_volume = r->volume * level;
            r->voice->SetParams(&params);
        }
    }
}

// FUNCTION: 0x00148400
// Gives the slot's first looped voice (+0xC0) its position, volume and pitch.
void CAmbientSlot::UpdateParams(float rateMul, float volMul)
{
    struct Raw { char pad00[0xB0]; CVec3f pos; char padbc[4]; CVoice *voice; char padc4[8]; CSound *sound; char padd0[0xF4 - 0xD0]; float volume; char padf8[0x100 - 0xF8]; float rate; };
    Raw *r = (Raw *)this;
    if (!r->sound)
        return;
    CSoundParams params;
    params.m_x = r->pos.x;
    params.m_y = r->pos.y;
    params.m_z = r->pos.z;
    params.m_volume = r->volume * volMul;
    params.m_frequency = (float)r->sound->m_data->m_sampleRate * r->rate * rateMul;
    if (g_crashSceneActive)
        params.m_maxDistance = g_k3A2808;
    r->voice->SetParams(&params);
}

// FUNCTION: 0x00148520
// Plays `sound` as a looped 3D voice at the car's position with the listener's velocity;
// without a sound it only reserves a voice slot.
void __stdcall AmbientPlayAt(CSound *sound, const CAmbientSlot *car, float volume, float maxDistance,
                             float minDistance, float rate, CVoice **out)
{
    struct SlotPos { char pad[0xB0]; CVec3f pos; };
    struct ListenerVel { char pad[0x3C]; CVec3f vel; };
    CONV_STACK(car); CONV_STACK(volume); CONV_STACK(maxDistance); CONV_STACK(minDistance);
    CONV_STACK(rate); CONV_STACK(out);
    CONV_ALIGN16_OBJ();
    if (!sound) {
        *out = (CVoice *)((CVoiceSlotPool *)&g_soundMgr.m_player)->Alloc();
        return;
    }
    CSoundParams params;
    CONV_EXPOSE(params);
    const CVec3f &pos = ((const SlotPos *)car)->pos;
    CListenerRef *listener = ((CListenerSet *)((char *)&g_soundMgr + 0x520))->Find(&pos.x);
    CVec3f vel = ((const ListenerVel *)listener->m_data)->vel;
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
    params.m_frequency = (float)sound->m_data->m_sampleRate * rate;
    params.m_looped = true;
    params.m_priority = 8;
    if (g_crashSceneActive)
        params.m_maxDistance = maxDistance * 10.0f;
    *out = g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x001486d0
// Re-applies the slot's position, the listener's velocity, volume and pitch to a playing squeak/rails
// voice.
void CAmbientSlot::UpdateRailVoice(CSound *sound, float volume, float rate, CVoice *voice)
{
    struct SlotPos { char pad[0xB0]; CVec3f pos; };
    struct ListenerVel { char pad[0x3C]; CVec3f vel; };
    CONV_ALIGN16_OBJ();
    CSoundParams params;
    const CVec3f &pos = ((const SlotPos *)this)->pos;
    params.m_x = pos.x;
    params.m_y = pos.y;
    params.m_z = pos.z;
    CListenerRef *listener = ((CListenerSet *)((char *)&g_soundMgr + 0x520))->Find(&pos.x);
    CVec3f vel = ((const ListenerVel *)listener->m_data)->vel;
    params.m_vx = vel.x;
    params.m_vy = vel.y;
    params.m_vz = vel.z;
    params.m_volume = volume;
    params.m_sound = sound;
    params.m_frequency = (float)sound->m_data->m_sampleRate * rate;
    if (g_game.IsCrashMode())
        params.m_maxDistance = g_k3A2808;
    voice->SetParams(&params);
}

// FUNCTION: 0x00148820
// Re-applies position, volume and pitch to the slot's second looped voice (+0xC4): the volume follows
// `level`, the pitch follows the owner's speed (+0xC4, clamped to 0..1).
void CAmbientSlot::UpdateParamsB(float level)
{
    struct Owner { char pad00[0xC4]; float speed; };
    struct Raw { Owner *owner; char pad04[0xAC]; CVec3f pos; char padbc[8]; CVoice *voice; char padc8[8]; CSound *sound; char padd0[0xF8 - 0xD4]; float volume; char padfc[0x108 - 0xFC]; float rate; };
    Raw *r = (Raw *)this;
    CSoundParams params;
    params.m_x = r->pos.x;
    params.m_y = r->pos.y;
    params.m_z = r->pos.z;
    float t = ClampF(r->owner->speed * g_k3A69C4, 0.0f, 1.0f);
    params.m_volume = r->volume * level;
    if (params.m_volume < g_k3A69B4)
        params.m_volume = g_k3A69B4;
    params.m_frequency = r->rate * t;
    if (params.m_frequency < 0.5f)
        params.m_frequency = 0.5f;
    params.m_frequency = (float)r->sound->m_data->m_sampleRate * params.m_frequency;
    if (g_game.IsCrashMode())
        params.m_maxDistance = g_k3A2808;
    r->voice->SetParams(&params);
}


// FUNCTION: 0x001489b0
// Doppler/distance response of an ambient slot's traffic car: derives the closing speed (+0xFC)
// between the listener car and the traffic car along their line, then feeds the slot's curve (+0x50):
// *pitchOut = EvalPitch(closing speed, distance), *gainOut = Eval(|distance|, |speed in mph|).
// `dist` must be read back from m_dc after the speed.
void CAmbientSlot::UpdateDoppler(float *pitchOut, float *gainOut, float curveGain)
{
    struct Driver { char pad00[0x90]; CVec4 m_at; CVec4 m_pos; char pad0b0[0xBC - 0xB0]; float m_bc; char pad0c0[4]; float m_speed; char pad0c8[0x177 - 0xC8]; unsigned char m_index; };
    struct Car { char pad00[0xB0]; CVec4 m_velocity; char pad0c0[0x204 - 0xC0]; char *m_204; };
    struct Raw
    {
        Driver *m_driver;
        char    pad04[0x4C];
        CSoundCurve m_curve;            // +0x50
        char    pad7c[0xDC - 0x7C];
        float   m_dc;                   // +0xDC distance to the car
        char    padE0[0xF4 - 0xE0];
        float   m_f4;                   // +0xF4
        float   m_f8;                   // +0xF8
        float   m_fc;                   // +0xFC closing speed
        char    pad100[4];
        float   m_104;                  // +0x104
        char    pad108[4];
        float   m_10c;                  // +0x10C
        char    pad110[0x12C - 0x110];
        signed char m_slot;             // +0x12C
    };
    Raw *r = (Raw *)this;
    unsigned index = r->m_driver->m_index;
    CSlotCar *car = g_slotCars[r->m_slot].car;
    ClampF(r->m_driver->m_speed * 0.025f, 0.0f, 1.0f);
    float k = ClampF(r->m_driver->m_speed * 0.025f, 0.0f, 1.0f);
    r->m_f4 = r->m_104 * k;
    r->m_f8 = r->m_10c * k;
    r->m_dc = g_trafficRacerDist[r->m_slot][index];
    Driver *drv = r->m_driver;
    float spd = drv->m_speed;
    float dist = r->m_dc;
    CVec4 pos = *(CVec4 *)(((Car *)car)->m_204 + 0x30);
    CVec4 dir;
    dir.v = _mm_div_ps(_mm_sub_ps(pos.v, drv->m_pos.v), _mm_load1_ps(&dist));
    CVec4 velocity;
    velocity.v = _mm_mul_ps(drv->m_at.v, _mm_load1_ps(&spd));
    float closing = car->velocity.Dot(dir) - velocity.Dot(dir);
    r->m_fc = closing;
    float d = r->m_dc;
    float mph = *(float *)((char *)g_slotCars[r->m_slot].car + 0xBC) * 2.2369363f;
    CSoundCurve *curve = &r->m_curve;
    curve->m_level = curveGain;
    *pitchOut = curve->EvalPitch(closing, d);
    *gainOut = curve->Eval(Abs(d), Abs(mph));
}

// Tuning constants of VehicleSlotEngineStep (.data at 0x003EC308..0x003EC324).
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
extern int g_esmId1;                    // 0x003EC2E4
extern int g_esmId2;                    // 0x003EC2E8
extern bool g_esmRegistered;            // 0x004A1DCD
extern float g_esmAirSatTime;           // 0x003EC2FC
extern float g_esmAirSatScalar;         // 0x003EC300
extern float g_esmLandModTime;          // 0x003EC304
extern float g_esmOffroadPeriod;        // 0x003EC30C
extern float g_offroadSaturationTime, g_offroadMaxAmplitude, g_offroadStartSpeed, g_offroadEndSpeed, g_offroadLerpTime,
             g_offroadPeriodMin, g_offroadPeriodMax;

// The racer-pool player car pointer (0x0073C610) and the CRT rand it feeds the front-end rev display with.
struct CCarEntity;
const char *g_menuBankPath = "sound\\generic.awd";       // 0x003EC270
const char *g_trafficCfgPath = "../export/ValueDB/Sound/Traffic.cfg"; // 0x003EC274
const char *g_trafficGroup = "Sound/Traffic";            // 0x003EC278
const char *g_trafficGroupLarge = "Sound/CrashingTraffic/Skids/Large"; // 0x003EC27C
const char *g_trafficGroupSmall = "Sound/CrashingTraffic/Skids/Small"; // 0x003EC280
const char *g_boostCfgPath = "../export/ValueDB/Sound/Boost.cfg"; // 0x003EC284
const char *g_boostGroup = "Sound/Boost";                // 0x003EC288
const char *g_pitchCurveGroup = "Sound/Doppler";         // 0x003EC28C
int g_trafficInit290 = -1;                               // 0x003EC290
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
int g_esmId1 = -1;                                       // 0x003EC2E4
int g_esmId2 = -1;                                       // 0x003EC2E8
float g_voiceJitterAmp = 250.0f;                         // 0x003EC2EC
float g_voiceJitterPeriod = 1.2f;                        // 0x003EC2F0
float g_voiceJitterBase = 0.5f;                          // 0x003EC2F4
float g_3EC2F8 = 0.5f;                                   // 0x003EC2F8 (nothing reads it)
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
float g_pitchCurveSpeed[4];                              // 0x0047A054
int g_activeAmbientSlots = 0;                            // 0x004A1DC8
bool g_ambTuningRegistered = false;                      // 0x004A1DCC
bool g_esmRegistered = false;                            // 0x004A1DCD
