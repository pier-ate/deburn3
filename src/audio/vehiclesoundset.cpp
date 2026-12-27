// The engine sounds that are mixed from several recordings by curves over the engine's speed and load
// (CVehicleSoundSet, CVehicleSoundBank), and how the listener's place and speed change them.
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
const float krSoundSetSilence = 0.0f;
const CgsID kFallbackSound = 0xBF2D5701878A8000ui64;  // "TURBINE", 0x0039C8E8
const float krJitterPeriod    = 0.9f;
const float krJitterLow       = 0.0f;
const float krJitterHigh      = 0.1f;
const float krJitterFull      = 1.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants402(float r) { return r * krSoundSetSilence + r * krJitterLow + r * krJitterFull; }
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
#include <stdio.h>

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

// ---- CAudioGame1A90::Init (0x1434E0): the traffic/ambient sound tuning, registered with the ValueDB. ----
// ValueDB group and cfg path strings of Sound/Traffic.cfg (.data pointers, never written by the game).
extern const char *g_trafficCfgPath;        // 0x003EC274 "../export/ValueDB/Sound/Traffic.cfg"
#define TUNE_OUT(name, group, field) \
    g_valueDB->m_registry.RegisterFloat(name, group, &v->field, g_trafficCfgPath, 0.0f, 0.0f, 0, 0)
extern bool g_ambTuningRegistered;      // 0x004A1DCC

// The response curve's default tuning; CAmbientSlot::Reset 0x146DD0 has the same.
// TODO(header): a CSoundCurve member of include/audio/trafficaudio.h.
static inline void SoundCurveSetDefaults(CSoundCurve *c)
{
    c->m_pitchBase = 0.5f;
    if (g_crashSceneActive)
        c->m_maxDistance = g_k3A2808;            // 500.0f; must be the named constant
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

// FUNCTION: 0x00148c10 ?Init@CWaveBank@@QAEXXZ
void CWaveBank::Init()
{
    m_inUse = 0;
    m_cfg = 0;
    m_bank = 0;
    m_loadState = 0;
    m_isHighDetail = false;
    m_5f[0] = 0;
    m_5f[1] = 0;
    m_3c = 0;
    for (int i = 0; i < 7; i++)
        m_prevParams[i] = 0.0f;
    if (g_esmId1 == -1)
        g_esmId1 = 0;
    if (g_esmId2 == -1)
        g_esmId2 = 0;
    if (g_esmRegistered)
        return;
    g_valueDB->m_registry.RegisterFloat("Rpm Modulation Max Amplitude", g_esmGroup, &g_voiceJitterAmp, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Oscillator period", g_esmGroup, &g_voiceJitterPeriod, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Total Modulation Time (seconds)", g_esmGroup, &g_voiceJitterBase, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Time Till Full Air Saturation", g_esmGroup, &g_esmAirSatTime, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Full Air Saturation Scalar", g_esmGroup, &g_esmAirSatScalar, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Time to modulate on landing", g_esmGroup, &g_esmLandModTime, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Time Till Full Offroad Saturation", g_esmGroup, &g_offroadSaturationTime, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Offroad Oscillator period", g_esmGroup, &g_esmOffroadPeriod, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Offroad Max Amplitude", g_esmGroup, &g_offroadMaxAmplitude, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Offroad Modulation Start Speed (percent of top)", g_esmGroup, &g_offroadStartSpeed, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Offroad Modulation End Speed (percent of top)", g_esmGroup, &g_offroadEndSpeed, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Offroad Modulation Period Min", g_esmGroup, &g_offroadPeriodMin, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Offroad Modulation Period Max", g_esmGroup, &g_offroadPeriodMax, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Offroad Lerp time", g_esmGroup, &g_offroadLerpTime, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_esmRegistered = true;
}
#define g_racerModelTable IN_OBJECT(g_world, 0x12b7a8, char *(*)[])  // 0x0073A1A8 per racer slot: the car model view (+0x50 the loaded model data)
extern CRandom g_rand4A1BE0;            // 0x004A1BE0
void GetVehicleModelPath(CgsID id, bool high, char *out);
// LoadSet reads the offroad tuning CWaveBank::Init registers (g_offroadLerpTime 0x3EC31C, g_slotStepPeriodMin/Max
// 0x3EC320/0x3EC324).

// FUNCTION: 0x00148ee0
// State +0x38: 0 picks the model's sound entry (+0x16E0, or +0x16DC for the alternate set +0x5E), 2 opens
// "<model path>wd" through the bank list (retried until it loads), 4/5 loaded: resets the playback state and
// draws two random rates. Returns true once loaded.
bool CVehicleSoundSet::LoadSet(char kind, CgsID id, int c)
{
    char *s = (char *)this;
    char base[256];
    char name[256];
    switch (*(int *)(s + 0x38)) {
    case 0:
        if (*(bool *)(s + 0x5E))
            *(int *)(s + 0x34) = *(int *)(*(char **)(g_racerModelTable[c] + 0x50) + 0x16DC);
        else
            *(int *)(s + 0x34) = *(int *)(*(char **)(g_racerModelTable[c] + 0x50) + 0x16E0);
        *(int *)(s + 0x38) = 2;
    // fall through
    case 2:
        GetVehicleModelPath(id, *(bool *)(s + 0x5E), base);
        sprintf(name, "%swd", base);
        m_bank = (CBankHandle *)g_soundMgr.m_banks.Load(name, 0, 0x800);
        if (!m_bank)
            break;
        *(int *)(s + 0x38) = 3;
    // fall through
    case 3:
        *(int *)(s + 0x38) = 4;
    // fall through
    case 4:
    case 5:
        *(float *)(s + 0x44) = 0.0f;
        *(float *)(s + 0x48) = 0.0f;
        *(float *)(s + 0x4C) = 0.0f;
        *(float *)(s + 0x40) = 0.0f;
        *(float *)(s + 0x58) = g_offroadLerpTime;
        float r = (float)g_rand4A1BE0.Int() * g_breakerRandScale;
        *(float *)(s + 0x50) = r * (g_offroadPeriodMax - g_offroadPeriodMin) + g_offroadPeriodMin + 0.001f;
        r = (float)g_rand4A1BE0.Int() * g_breakerRandScale;
        *(float *)(s + 0x54) = r * (g_offroadPeriodMax - g_offroadPeriodMin) + g_offroadPeriodMin + 0.001f;
        s[0x5C] = 0;
        s[0x61] = 0;
        break;
    }
    *(CgsID *)(s + 0x28) = id;
    int st = *(int *)(s + 0x38);
    return st == 4 || st == 5;
}

// FUNCTION: 0x001490e0
void GetVehicleModelPath(CgsID id, bool high, char *out)
{
    char path[0x80];
    int index = g_vehicleList.IndexOf(id);
    g_vehicleList.GetVehiclePath(path, g_vehicleList.ids[index]);
    const char *suffix = high ? g_modelSuffixHigh : g_modelSuffixLow;
    sprintf(out, "%s%s", path, suffix);
}

// FUNCTION: 0x00149150
// Jitters the engine voice while the car is in the air: re-rolls the level when the car's counter
// moves past the stored one, then adds a sine wobble scaled by the level to *acc and decays it.
void AccumulateVoiceJitter(CVoiceJitter *state, float *acc, CRacer *racer)
{
    struct Car { char pad000[0x14A4]; int m_airborne; char pad14A8[0x14C8 - 0x14A8]; int m_counter; };
    struct Racer { char pad000[0x11EE]; unsigned char m_flag; char pad11EF[0x19BC - 0x11EF]; signed char m_slot; };
    Racer *r = (Racer *)racer;
    Car *car = (Car *)g_slotCars[r->m_slot].car;
    if (car->m_airborne) {
        if (car->m_counter > (signed char)state->m_carCounter) {
            float rnd = (float)(unsigned)g_rand4A1BE0.Int() * g_breakerRandScale;
            state->m_level = g_voiceJitterBase - rnd * (g_voiceJitterBase * 0.5f);
        }
    }
    if (state->m_level > 0.0f && !car->m_airborne) {
        float ratio;
        if (g_voiceJitterBase >= state->m_level)
            ratio = state->m_level / g_voiceJitterBase;
        else
            ratio = 1.0f;
        float wobble = Sin((float)(unsigned)g_frameCount / g_voiceJitterPeriod);
        float amp = g_voiceJitterAmp * ratio;
        *acc = *acc + amp * wobble;
        state->m_level = state->m_level - g_frameTime;
    }
    state->m_carCounter = (unsigned char)car->m_counter;
    state->m_racerFlag = r->m_flag;
}

// The jitter record's tail and the car fields read by VehicleSlotEngineStep (TODO(merge): CVoiceJitter, CCarEntity).
struct CVoiceJitterTail
{
    char  pad00[0x4C];
    float m_level;                      // +0x4C (clamped to 2.0, grows while two or more wheels count)
    float m_period;                     // +0x50 current sine period
    float m_prevPeriod;                 // +0x54 the previous one (blended out)
    float m_blend;                      // +0x58 time left blending
};
struct CCarWheelRec { unsigned char m_type; char pad01[0xBF]; };
struct CCarStepView
{
    char         pad000[0xBC];
    float        m_speed;               // +0xBC
    char         pad0C0[0x8D0 - 0xC0];
    CCarWheelRec m_wheels[1];           // +0x8D0 (0xC0 each)
    char         pad990[0x1169 - 0x990];
    signed char  m_numWheels;           // +0x1169
    char         pad116A[0x13D4 - 0x116A];
    float        m_limit;               // +0x13D4
};

// FUNCTION: 0x00149270
// Shakes the engine speed while two or more wheels are off the road, with a sine wave whose level grows with time
// and speed. Must stay: `wob = sinCur` first in the else arm, and the local `gw`.
void VehicleSlotEngineStep(CEngineAudioParams *params, CVoiceJitter *slot, CEngineAudioSource *src)
{
    struct W { unsigned short type : 8; unsigned short hi : 8; char pad02[0xBE]; };
    CVoiceJitterTail *st = (CVoiceJitterTail *)slot;
    CCarStepView *car = (CCarStepView *)g_slotCars[src->m_player].car;
    float frame = (float)(unsigned)g_frameCount;
    int count = 0;
    for (int i = 0; i < car->m_numWheels; i++) {
        switch (((W *)car->m_wheels)[i].type) {
        case 1: case 2: case 3: case 6: case 7: case 8: case 9: case 10: case 11: case 12:
        case 13: case 17: case 19: case 20:
            break;
        default:
            count++;
            break;
        }
    }
    if (count >= 2) {
        st->m_blend = st->m_blend - g_frameTime;
        st->m_level = st->m_level + g_frameTime;
    } else {
        st->m_blend = g_offroadLerpTime;
        st->m_level = 0.0f;
    }
    float lo = car->m_limit * g_offroadStartSpeed;
    float hi = car->m_limit * g_offroadEndSpeed;
    float mph = car->m_speed * g_k38994C;
    float c = ClampF(mph, lo, hi);
    float range = hi - lo;
    float t = 0.0f;
    if (!IsNearZero(range))
        t = c / range;
    float level = MinF(g_offroadSaturationTime, st->m_level);
    st->m_level = level;
    float w = level / g_offroadSaturationTime * t;
    float sinPrev = Sin(frame / st->m_prevPeriod);
    float sinCur = Sin(frame / st->m_period);
    float wob;
    if (st->m_blend > 0.0f) {
        wob = (1.0f - st->m_blend / g_offroadLerpTime) * (sinCur - sinPrev) + sinPrev;
    } else {
        wob = sinCur;
        st->m_prevPeriod = st->m_period;
        st->m_blend = g_offroadLerpTime;
        float rnd = (float)(unsigned)g_rand4A1BE0.Int() * g_breakerRandScale;
        st->m_period = rnd * (g_offroadPeriodMax - g_offroadPeriodMin) + g_offroadPeriodMin;
    }
    float gw = g_offroadMaxAmplitude * w;
    params->rpm = gw * wob + params->rpm;
}

// FUNCTION: 0x00149510
// Loads the set, then takes what each entry needs: kind 0 a stream slot (its channels muted), kind 2 the
// shared voice; sets the engine-sound tuning defaults. Plays through the slot's Stop. The three values after
// SoundCurveSetDefaults must be set through `r`, not through the curve's pointer.
bool CVehicleSoundBank::LoadSet(char kind, CgsID id, int c)
{
    struct Set { char pad00[0x3C]; unsigned char *entries; unsigned char count; };
    struct Stream { char pad00[0x18]; void *h; char pad1c[8]; void *h2; char pad28[4]; unsigned char n; unsigned char n2; };
    struct Raw { char pad00[8]; float f08, f0c, f10, f14, f18, f1c, f20; char pad24[0x34 - 0x24]; Set *set; int state; char pad3c[0x68 - 0x3C]; Stream *streams[4]; char pad78[0x98 - 0x78]; CPoolVoice *voice; CSoundCurve curve; };
    Raw *r = (Raw *)this;
    if (!Load(kind, id, c))
        return false;
    if (r->state != 5) {
        for (unsigned i = 0; i < r->set->count; i++) {
            switch (r->set->entries[i * 16 + 0xD] & 0xF) {
            case 0: {
                Stream *s = (Stream *)((CVoiceSlotPool *)&g_soundMgr.m_player)->AllocStream();
                r->streams[i] = s;
                void *h = s->h;
                unsigned char n = s->n;
                for (int j = 0; j < n; j++)
                    RwVoiceSetChannelLevel(h, j, 0.0f);
                s = r->streams[i];
                h = s->h2;
                n = s->n2;
                for (int j = 0; j < n; j++)
                    RwVoiceSetChannelLevel(h, j, 0.0f);
                break;
            }
            case 2:
                r->voice = ((CVoiceSlotPool *)&g_soundMgr.m_player)->Alloc();
                r->streams[i] = 0;
            case 1:
                r->streams[i] = 0;
                break;
            }
        }
        r->state = 5;
    }
    Stop();
    SoundCurveSetDefaults(&r->curve);
    r->curve.m_idleGain = krJitterPeriod;
    r->curve.m_midGain = 0.0f;
    r->curve.m_nearGain = krJitterHigh;
    r->f08 = 0.0f;
    r->f0c = 0.0f;
    r->f10 = 0.0f;
    r->f14 = 0.0f;
    r->f18 = 0.0f;
    r->f1c = 0.0f;
    r->f20 = 0.0f;
    return true;
}
struct SCarRevView                      // the fields of g_playerCar the front-end rev display reads
{
    char  pad0[0x146C];
    float steer;                        // +0x146C
    char  pad1470[0x1488 - 0x1470];
    float speed;                        // +0x1488
};

// FUNCTION: 0x00149730
// Per-frame engine sound of the wave-dictionary bank (the player's own car): the slot version
// (0x14A0D0) plus the front-end rev display (the car's revs follow a randomised ramp) and the
// listener Doppler response, driving each curve group by its kind (0 emitter, 1 DSP filter, 2 3D voice).
// src = the engine audio source (the racer); `layer` scales the emitters. `rise` must be set in two statements, and
// `steer` read last.
void CVehicleSoundBank::Update(CEngineAudioSource *src, float volume, float load, float layer)
{
    struct Raw
    {
        char                pad00[0x08];
        CEngineAudioParams  prev;               // +0x08
        char                pad24[0x34 - 0x24];
        CEngineSoundCfg    *cfg;                // +0x34
        char                pad38[0x48 - 0x38];
        float               m_48;               // +0x48 front-end rev display clock
        char                pad4C[0x5F - 0x4C];
        bool                started;            // +0x5F
        bool                m_60;               // +0x60
        char                pad61[0x68 - 0x61];
        CSound3D           *voiceA[4];          // +0x68
        char                pad78[0x98 - 0x78];
        CSound3D           *voiceB;             // +0x98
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
    if (g_game.pausedBy != -1) {
        r->m_48 += 0.016f;
        float speed = ((const SCarRevView *)g_playerCar)->speed;
        float rise = speed;
        rise *= 10.0;
        float fall = (float)(speed * 1.5384615384615383 + 0.10000000149011612);   // the game's own doubles: 20/13, one bit low, and (double)0.1f
        float steer = ((const SCarRevView *)g_playerCar)->steer;
        if ((double)r->m_48 > rand() % 1000 * 0.0025f + 0.75)
            r->m_48 = rand() % 1000 * 0.00025f;
        float y;
        if (0.25f > r->m_48) {
            params.rpm = 1000.0f;
            y = 0.25f;
        } else if (g_k39B2B0 > r->m_48) {
            params.rpm = steer + (r->m_48 - 0.25f) * rise;
            y = 1.0f;
        } else {
            params.rpm = (float)(speed - (r->m_48 - 0.35) * fall);
            y = 0.0f;
        }
        params.throttle[0] = y;
    }
    LimitParamChange(&r->prev, &params, r->cfg->limits);
    AccumulateVoiceJitter((CVoiceJitter *)this, &params.rpm, (CRacer *)src);
    VehicleSlotEngineStep(&params, (CVoiceJitter *)this, src);
    float out[12][CURVE_OUTPUTS];
    ((CEngineSoundEval *)0)->EvaluateCurves(r->cfg, &params.rpm, out);
    float gain, pitch;
    int dspCount = 0;
    EngineListenerResponse(src, &gain, &pitch, (CVehicleSoundSlot *)this);
    for (unsigned i = 0; i < r->cfg->numGroups; i++) {
        switch (((unsigned char *)r->cfg->groups)[i * 0x10 + 0xD] & 0xF) {
        case 0:
            ((const SBalance *)out[i])->PlaceEmitter((SVoice *)r->voiceA[i], (const CEngineEmitterPlayer *)src, gain * volume * layer, pitch);
            break;
        case 1:
            UpdateEngineDsp((const SDspSettings *)out[i], dspCount);
            dspCount++;
            break;
        case 2:
            ((CEngineVoice *)src)->Update3D(out[i], r->voiceB, volume);
            break;
        }
    }
    r->prev = params;
}

// FUNCTION: 0x00149a10
// Releases the set, then stops the stream and voice of every entry and unloads the bank.
void CVehicleSoundBank::Unload()
{
    struct Entry { char pad00[0xD]; unsigned char type; char pad0e[2]; };
    struct Set { char pad00[0x3C]; Entry *entries; unsigned char count; };
    struct Raw { char pad00[0x30]; void *bank; Set *set; void *m_38; char pad3c[0x68 - 0x3C]; void *streams[4]; char pad78[0x98 - 0x78]; CSfxVoice *voice; };
    struct Stream { char pad[0x14]; void *h; char pad18[8]; void *h2; char pad24[10]; unsigned char type; char pad2f[2]; unsigned char flags; };
    Raw *r = (Raw *)this;
    Stop();
    for (unsigned i = 0; i < r->set->count; i++) {
        switch (r->set->entries[i].type & 0xF) {
        case 0:
            if (Stream *s = (Stream *)r->streams[i]) {
                RwSoundStopHandle(s->h, 0);
                RwSoundDetachHandle(s->h, 0);
                if (s->h2) {
                    RwSoundStopHandle(s->h2, 0);
                    RwSoundDetachHandle(s->h2, 0);
                }
                s->type = 0;
                s->flags = 0;
                r->streams[i] = 0;
            }
            break;
        case 2:
            if (CSfxVoice *v = r->voice) {
                RwSoundStop(v->sound, 0);
                RwSoundSetCallback(v->sound, 0);
                v->active = false;
                v->level = 0.0f;
                v->flags = 0;
                r->voice = 0;
            }
            break;
        }
    }
    if (r->bank) {
        g_soundMgr.m_banks.Unload(r->bank);
        r->bank = 0;
    }
    r->set = 0;
    r->m_38 = 0;
}

// FUNCTION: 0x00149b30
// Starts every entry of the set: kind 0 plays its sound on the entry's stream channel, kind 1 sets the
// DSP filter of the entry's player, kind 2 plays the (fallback) sound on the shared voice.
// `filters` must be passed on, though StartChannel does not use it: the game counts it.
void CVehicleSoundBank::Start()
{
    struct Entry { CgsID id; char pad08[5]; unsigned char type; char pad0e[2]; };
    struct Set { char pad00[0x3C]; Entry *entries; unsigned char count; };
    struct Raw { char pad00[0x30]; void *bank; Set *set; char pad38[0x68 - 0x38]; CPlayerChannel *streams[4]; char pad78[0x98 - 0x78]; CVoice *voice; };
    Raw *r = (Raw *)this;
    CSoundParams params;
    int filters = 0;
    params.m_looped = true;
    params.m_priority = 4;
    for (unsigned i = 0; i < r->set->count; i++) {
        CEngineDsp &dsp = g_engineDsp;  // must be a reference, declared in the loop
        switch (r->set->entries[i].type & 0xF) {
        case 2:
            params.m_sound = FindBankSound(r->bank, &r->set->entries[i].id, 0);
            if (!params.m_sound)
                params.m_sound = g_soundMgr.m_banks.FindSound(&kFallbackSound, 0);
            StartVoice(r->voice, &params);
            break;
        case 1:
            filters++;
            *(int *)&dsp.m_filters[i] = r->set->entries[i].type >> 4;
            break;
        case 0:
            params.m_sound = FindBankSound(r->bank, &r->set->entries[i].id, 0);
            StartChannel(r->streams[i], &params, filters);
            break;
        }
    }
    *((bool *)this + 0x5F) = true;
}

// FUNCTION: 0x00149cc0
void CVehicleSoundBank::Stop()
{
    struct Entry { char pad00[0xD]; unsigned char type; char pad0e[2]; };
    struct Set { char pad00[0x3C]; Entry *entries; unsigned char count; };
    struct Raw { char pad00[0x34]; Set *set; char pad38[0x5F - 0x38]; bool m_5f; char pad60[0x68 - 0x60]; void *streams[4]; char pad78[0x98 - 0x78]; CSfxVoice *voice; };
    Raw *r = (Raw *)this;
    for (unsigned i = 0; i < r->set->count; i++) {
        switch (r->set->entries[i].type & 0xF) {
        case 0:
            if (void *s = r->streams[i])
                StopStreamVoice(s);
            break;
        case 2:
            if (CSfxVoice *v = r->voice) {
                RwSoundStop(v->sound, 0);
                RwSoundSetCallback(v->sound, 0);
                v->active = false;
                v->level = 0.0f;
                v->flags &= 1;
            }
            break;
        }
    }
    r->m_5f = false;
}

// FUNCTION: 0x00149db0
// Doppler/distance response of a vehicle sound slot (see trafficaudio.h). The listener control at the
// manager's first listener slot gives the listener's position (+0x30), velocity (+0x3C) and facing
// (+0x54); the pitch side uses |relative velocity| x cos(angle), the gain side the slot's curve at +0x9C.
void __stdcall EngineListenerResponse(CEngineAudioSource *src, float *gainOut, float *pitchOut, CVehicleSoundSlot *slot)
{
    struct SrcView { char pad00[0x30]; CVec4 m_vel; CVec4 m_pos; char pad50[0x64 - 0x50]; float m_speed; };
    struct ListenerView { char pad00[0x30]; CVec3f m_pos; CVec3f m_vel; char pad48[0x54 - 0x48]; CVec3f m_dir; };
    struct SlotView { char pad00[0x9C]; CSoundCurve m_curve; };
#define SRC ((const SrcView *)src)
    CB3SoundListener *ctl = *(CB3SoundListener **)&g_soundMgr.m_banks.m_pad[0x3C];   // TODO(header): CListenerSet m_listeners[0] at g_soundMgr+0x520
    if (!ctl->m_0c) {
        *gainOut = 1.0f;
        *pitchOut = 1.0f;
        return;
    }
    const ListenerView *l = (const ListenerView *)ctl->m_listener;
    CVec3f lp = l->m_pos;
    CVec4 listenerPos;
    listenerPos.x = lp.x;
    listenerPos.y = lp.y;
    listenerPos.z = lp.z;
    CVec3f ld3 = l->m_dir;
    CVec4 listenerDir;
    listenerDir.x = ld3.x;
    listenerDir.y = ld3.y;
    listenerDir.z = ld3.z;
    CVec3f lv = l->m_vel;
    CVec4 listenerVel;
    listenerVel.x = lv.x;
    listenerVel.y = lv.y;
    listenerVel.z = lv.z;
    CVec4 d;
    d.v = _mm_sub_ps(SRC->m_pos.v, listenerPos.v);
    float dist = d.Length();
    d.NormaliseFast();
    float cosAngle = ClampedDotR(d, listenerDir);
    float along = (float)fabs(dist * cosAngle);
    CVec4 rel = SRC->m_vel * SRC->m_speed;
    rel.v = _mm_sub_ps(rel.v, listenerVel.v);
    float relSpeed = rel.Length();
    float speed = SRC->m_speed;                 // read again after the length (the game loads m_speed twice)
    CSoundCurve *curve = &((SlotView *)slot)->m_curve;
    curve->m_level = 1.0f;
    *pitchOut = curve->EvalPitch(relSpeed * cosAngle, along);
    *gainOut = curve->Eval(Abs(along), Abs(speed));
#undef SRC
}
extern const float g_k3A2808;
extern const char *g_trafficCfgPath;
extern const char *g_esmCfgPath;
extern const char *g_esmGroup;
extern int g_esmId1;
extern int g_esmId2;
extern float g_esmAirSatTime;
extern float g_esmAirSatScalar;
extern float g_esmLandModTime;
extern float g_offroadSaturationTime;
extern float g_esmOffroadPeriod;
extern float g_offroadMaxAmplitude;
extern float g_offroadStartSpeed;
extern float g_offroadEndSpeed;
extern float g_offroadLerpTime;
extern float g_offroadPeriodMin;
extern float g_offroadPeriodMax;
extern bool g_ambTuningRegistered;
extern bool g_esmRegistered;
