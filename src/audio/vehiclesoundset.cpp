// The engine sounds that are mixed from several recordings by curves over the engine's speed and throttle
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
#include "core/rdataconst.h"
#include "audio/trafficaudio.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/soundmgr.h"
#include "audio/sound3d.h"
#include "camera/enginedsp.h"
#include "audio/carscrape.h"
#include "audio/trackaudio.h"             // ClampedDot
#include "audio/listener.h"
#include "vehicle/surfacetypes.h"

// The file's own constants, in the game's order.
const float krSoundSetSilence = 0.0f;
const CgsID kFallbackSound = 0xBF2D5701878A8000ui64;  // "TURBINE", 0x0039C8E8
const float krPlayerEngineIdleGain    = 0.9f;
const float krJitterLow       = 0.0f;
const float krPlayerEngineNearGain      = 0.1f;
const float krJitterFull      = 1.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants402(float r) { return r * krSoundSetSilence + r * krJitterLow + r * krJitterFull; }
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
#define g_aiNearCarIds IN_OBJECT(g_world, 0x3aff8, unsigned char (*)[][25])  // 0x006499F8 (ai/aiavoidance.h)
#define g_aiNearCarCount IN_OBJECT(g_world, 0x3b136, unsigned char (*)[])  // 0x00649B36
#include "game/gameobj.h"
#include <stdio.h>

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

// Of the traffic's sounds (soundcurve.cpp); not used in this file.
extern const char *g_trafficCfgPath;        // 0x003EC274 "../export/ValueDB/Sound/Traffic.cfg"
extern bool g_ambTuningRegistered;      // 0x004A1DCC

// The response curve's default tuning (CSoundCurve, audio/trafficaudio.h); CAmbientSlot::Reset 0x146DD0 has the same.
static inline void SoundCurveSetDefaults(CSoundCurve *c)
{
    c->m_pitchBase = 0.5f;
    if (g_crashSceneActive)
        c->m_maxDistance = k500;                 // 500.0f; must be the named constant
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

// Tuning constants of ShakeEngineOffRoad: the shake of the engine note off the road (.data at 0x003EC308..0x003EC324).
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

// FUNCTION: 0x00148c10 ?Init@CWaveBank@@QAEXXZ
// Empties a set of a car's engine sounds (CWaveBank is another view of CVehicleSoundSet); the first call registers the tuning values.
void CWaveBank::Init()
{
    m_inUse = 0;
    m_cfg = 0;
    m_bank = 0;
    m_loadState = 0;
    m_isHighDetail = false;
    m_started = false;
    m_updateStopped = false;
    m_3c = 0;
    for (int i = 0; i < 7; i++)
        m_prevParams[i] = 0.0f;
    if (g_esmMonitorId1 == -1)
        g_esmMonitorId1 = 0;
    if (g_esmMonitorId2 == -1)
        g_esmMonitorId2 = 0;
    if (g_esmRegistered)
        return;
    g_valueDB->m_registry.RegisterFloat("Rpm Modulation Max Amplitude", g_esmGroup, &g_rpmModulationAmplitude, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Oscillator period", g_esmGroup, &g_rpmModulationPeriod, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Total Modulation Time (seconds)", g_esmGroup, &g_rpmModulationTime, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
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
extern CRandom g_soundRandom;            // 0x004A1BE0
void GetVehicleModelPath(CgsID id, bool high, char *out);
// LoadSet reads the offroad tuning CWaveBank::Init registers (g_offroadLerpTime 0x3EC31C, g_offroadPeriodMin/Max
// 0x3EC320/0x3EC324).

// FUNCTION: 0x00148ee0
// Takes the settings of the car's engine sound from its model, then opens "<model path>wd" through the bank list (tried
// again until it loads). A loaded set gets its playback state reset and two random periods for the shake off the road.
// Returns true once loaded.
bool CVehicleSoundSet::LoadSet(char kind, CgsID id, int racerSlot)     // `kind` is not used
{
    struct SLoadedModel { char pad00[0x16DC]; CEngineSoundCfg *cfg[2]; };      // of render/carmeshdraw.h
    struct SRacerModel { char pad00[0x50]; SLoadedModel *model; };
    char base[256];
    char name[256];
    switch (m_loadState) {
    case SOUND_SET_FREE:
        if (m_isHighDetail)
            m_cfg = ((SRacerModel *)g_racerModelTable[racerSlot])->model->cfg[0];
        else
            m_cfg = ((SRacerModel *)g_racerModelTable[racerSlot])->model->cfg[1];
        m_loadState = SOUND_SET_LOADING;
    // fall through
    case SOUND_SET_LOADING:
        GetVehicleModelPath(id, m_isHighDetail, base);
        sprintf(name, "%swd", base);
        m_bank = (CBankHandle *)g_soundMgr.m_banks.Load(name, 0, 0x800);
        if (!m_bank)
            break;
        m_loadState = SOUND_SET_BANK_IN;
    // fall through
    case SOUND_SET_BANK_IN:
        m_loadState = SOUND_SET_LOADED;
    // fall through
    case SOUND_SET_LOADED:
    case SOUND_SET_READY:
        m_44 = 0.0f;
        m_revClock = 0.0f;
        m_offroadTime = 0.0f;
        m_shiftShakeTime = 0.0f;
        m_offroadBlend = g_offroadLerpTime;
        float r = (float)g_soundRandom.Int() * g_breakerRandScale;
        m_offroadPeriod = r * (g_offroadPeriodMax - g_offroadPeriodMin) + g_offroadPeriodMin + 0.001f;
        r = (float)g_soundRandom.Int() * g_breakerRandScale;
        m_offroadPrevPeriod = r * (g_offroadPeriodMax - g_offroadPeriodMin) + g_offroadPeriodMin + 0.001f;
        m_gear = 0;
        m_boosting = 0;
        break;
    }
    m_id = id;
    int st = m_loadState;
    return st == SOUND_SET_LOADED || st == SOUND_SET_READY;
}

// FUNCTION: 0x001490e0
// The path of a car's model file without its last letters: the car's folder and the suffix of the detailed or the simple model.
void GetVehicleModelPath(CgsID id, bool high, char *out)
{
    char path[0x80];
    int index = g_vehicleList.IndexOf(id);
    g_vehicleList.GetVehiclePath(path, g_vehicleList.ids[index]);
    const char *suffix = high ? g_modelSuffixHigh : g_modelSuffixLow;
    sprintf(out, "%s%s", path, suffix);
}

// FUNCTION: 0x00149150
// Lets the engine note shake after a change to a higher gear: the change (while the engine is off the wheels) picks a
// random time, over which a sine wobble added to *acc dies away.
void ShakeEngineAfterShift(CVoiceJitter *state, float *acc, CRacer *racer)
{
    CVehicleSoundSet *set = (CVehicleSoundSet *)state;
    CRacer *r = racer;
    CCarEntity *car = g_slotCars[r->progress.slot].car;
    if (car->m_gearbox.m_shifting) {
        if (car->m_gearbox.m_gear > (signed char)set->m_gear) {
            float rnd = (float)(unsigned)g_soundRandom.Int() * g_breakerRandScale;
            set->m_shiftShakeTime = g_rpmModulationTime - rnd * (g_rpmModulationTime * 0.5f);
        }
    }
    if (set->m_shiftShakeTime > 0.0f && !car->m_gearbox.m_shifting) {
        float ratio;
        if (g_rpmModulationTime >= set->m_shiftShakeTime)
            ratio = set->m_shiftShakeTime / g_rpmModulationTime;
        else
            ratio = 1.0f;
        float wobble = Sin((float)(unsigned)g_frameCount / g_rpmModulationPeriod);
        float amp = g_rpmModulationAmplitude * ratio;
        *acc = *acc + amp * wobble;
        set->m_shiftShakeTime = set->m_shiftShakeTime - g_frameTime;
    }
    set->m_gear = (unsigned char)car->m_gearbox.m_gear;
    set->m_boosting = r->progress.boostBar.m_boosting;
}

// FUNCTION: 0x00149270
// Shakes the engine speed while two or more wheels are off the road, with a sine wave whose level grows with time
// and speed. The surfaces in the first cases count as road, all others (dirt, gravel, grass, sand ..) not. The share of the speed
// divides the speed itself by the range, not its distance from `lo`: with the tuning of the game it runs from 0.6 to 1.6 and not
// from 0 to 1. Must stay: `wob = sinCur` first in the else arm, and the local `gw`.
void ShakeEngineOffRoad(CEngineAudioParams *params, CVoiceJitter *slot, CEngineAudioSource *src)
{
    struct W { unsigned short type : 8; unsigned short hi : 8; };     // CWheelRec::m_surface
    CVehicleSoundSet *st = (CVehicleSoundSet *)slot;
    CCarEntity *car = g_slotCars[src->m_slot].car;
    float frame = (float)(unsigned)g_frameCount;
    int count = 0;
    for (int i = 0; i < car->m_numWheels; i++) {
        switch (((W *)&car->m_wheels[i].m_surface)->type) {
        case SURFACE_ROAD_TARMAC: case SURFACE_ROAD_CONCRETE: case SURFACE_ROAD_CHEVRONS: case SURFACE_ROAD_COBBLES:
        case SURFACE_ROAD_SNOWY_COBBLES: case SURFACE_ROAD_PAVING: case SURFACE_ROAD_RUMBLE_STRIP: case SURFACE_ROAD_METAL_GRILLE:
        case SURFACE_ROAD_SNOW: case SURFACE_OFFLINE_TARMAC: case SURFACE_OFFLINE_CONCRETE: case SURFACE_OFFLINE_PAVEMENT:
        case SURFACE_OFFLINE_SNOW: case SURFACE_OFFLINE_RUMBLE_STRIP:
            break;
        default:
            count++;
            break;
        }
    }
    if (count >= 2) {
        st->m_offroadBlend = st->m_offroadBlend - g_frameTime;
        st->m_offroadTime = st->m_offroadTime + g_frameTime;
    } else {
        st->m_offroadBlend = g_offroadLerpTime;
        st->m_offroadTime = 0.0f;
    }
    float lo = car->m_maxSpeedInBoost * g_offroadStartSpeed;
    float hi = car->m_maxSpeedInBoost * g_offroadEndSpeed;
    float mph = car->m_speed * kMpsToMph;
    float c = ClampF(mph, lo, hi);
    float range = hi - lo;
    float t = 0.0f;
    if (!IsNearZero(range))
        t = c / range;
    float level = MinF(g_offroadSaturationTime, st->m_offroadTime);
    st->m_offroadTime = level;
    float w = level / g_offroadSaturationTime * t;
    float sinPrev = Sin(frame / st->m_offroadPrevPeriod);
    float sinCur = Sin(frame / st->m_offroadPeriod);
    float wob;
    if (st->m_offroadBlend > 0.0f) {
        wob = (1.0f - st->m_offroadBlend / g_offroadLerpTime) * (sinCur - sinPrev) + sinPrev;
    } else {
        wob = sinCur;
        st->m_offroadPrevPeriod = st->m_offroadPeriod;
        st->m_offroadBlend = g_offroadLerpTime;
        float rnd = (float)(unsigned)g_soundRandom.Int() * g_breakerRandScale;
        st->m_offroadPeriod = rnd * (g_offroadPeriodMax - g_offroadPeriodMin) + g_offroadPeriodMin;
    }
    float gw = g_offroadMaxAmplitude * w;
    params->rpm = gw * wob + params->rpm;
}

// FUNCTION: 0x00149510
// Loads the set, then takes what each entry needs: LAYER_CHANNEL a channel (its levels at 0), LAYER_VOICE the
// one voice; then nothing plays, and the curve for a listener away from the car gets its values. The three values after
// SoundCurveSetDefaults must be set through `r`, not through the curve's pointer.
bool CVehicleSoundBank::LoadSet(char kind, CgsID id, int racerSlot)
{
    struct Raw { char pad00[0x9C]; CSoundCurve curve; };
    Raw *r = (Raw *)this;
    if (!Load(kind, id, racerSlot))
        return false;
    if (m_loadState != SOUND_SET_READY) {
        for (unsigned i = 0; i < m_cfg->numGroups; i++) {
            switch (m_cfg->groups[i].kind & 0xF) {
            case LAYER_CHANNEL: {
                CPlayerChannel *s = (CPlayerChannel *)((CVoiceSlotPool *)&g_soundMgr.m_player)->AllocStream();
                m_channels[i] = s;
                void *h = (void *)s->levelsA;
                unsigned char n = s->extraA;
                for (int j = 0; j < n; j++)
                    RwMixLevelsSet(h, j, 0.0f);
                s = m_channels[i];
                h = (void *)s->levelsB;
                n = s->extraB;
                for (int j = 0; j < n; j++)
                    RwMixLevelsSet(h, j, 0.0f);
                break;
            }
            case LAYER_VOICE:
                m_voice = (CSfxVoice *)((CVoiceSlotPool *)&g_soundMgr.m_player)->Alloc();
                m_channels[i] = 0;
            case LAYER_FILTER:
                m_channels[i] = 0;
                break;
            }
        }
        m_loadState = SOUND_SET_READY;
    }
    Stop();
    SoundCurveSetDefaults(&r->curve);
    r->curve.m_idleGain = krPlayerEngineIdleGain;
    r->curve.m_midGain = 0.0f;
    r->curve.m_nearGain = krPlayerEngineNearGain;
    m_prevParams[0] = 0.0f;
    m_prevParams[1] = 0.0f;
    m_prevParams[2] = 0.0f;
    m_prevParams[3] = 0.0f;
    m_prevParams[4] = 0.0f;
    m_prevParams[5] = 0.0f;
    m_prevParams[6] = 0.0f;
    return true;
}

// FUNCTION: 0x00149730
// Per-frame engine sound of the wave-dictionary bank (the player's own car): the slot version
// (0x14A0D0) plus revving at a standstill while the game is paused (made-up revs at random times; it probably never runs,
// as UpdateGameAudio 0x13EF40 returns before the cars then) and the listener Doppler response, driving each
// curve group by its kind (ELayerKind).
// src = the engine audio source (the racer); `layer` scales the volume of the channels. `rise` must be set in two statements, and
// `startRpm` read last.
void CVehicleSoundBank::Update(CEngineAudioSource *src, float volume, float turboLevel, float layer)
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
    if (g_game.pausedBy != -1) {
        m_revClock += 0.016f;
        float topRpm = g_playerCar->m_gearbox.m_currentMaxRpm;
        float rise = topRpm;
        rise *= 10.0;
        float fall = (float)(topRpm * 1.5384615384615383 + 0.10000000149011612);   // the game's own doubles: 20/13, one bit low, and (double)0.1f
        float startRpm = g_playerCar->m_gearbox.m_idle;
        if ((double)m_revClock > rand() % 1000 * 0.0025f + 0.75)
            m_revClock = rand() % 1000 * 0.00025f;
        float y;
        if (0.25f > m_revClock) {
            params.rpm = 1000.0f;
            y = 0.25f;
        } else if (kPoint35 > m_revClock) {
            params.rpm = startRpm + (m_revClock - 0.25f) * rise;
            y = 1.0f;
        } else {
            params.rpm = (float)(topRpm - (m_revClock - 0.35) * fall);
            y = 0.0f;
        }
        params.throttle[0] = y;
    }
    LimitParamChange((CEngineAudioParams *)m_prevParams, &params, m_cfg->limits);
    ShakeEngineAfterShift((CVoiceJitter *)this, &params.rpm, (CRacer *)src);
    ShakeEngineOffRoad(&params, (CVoiceJitter *)this, src);
    float out[12][CURVE_OUTPUTS];
    ((CEngineSoundEval *)0)->EvaluateCurves(m_cfg, &params.rpm, out);
    float gain, pitch;
    int dspCount = 0;
    EngineListenerResponse(src, &gain, &pitch, this);
    for (unsigned i = 0; i < m_cfg->numGroups; i++) {
        switch (m_cfg->groups[i].kind & 0xF) {
        case LAYER_CHANNEL:
            ((const SEngineVoiceLevels *)out[i])->PlaceEmitter(m_channels[i], (const CEngineEmitterPlayer *)src, gain * volume * layer, pitch);
            break;
        case LAYER_FILTER:
            UpdateEngineDsp((const SDspSettings *)out[i], dspCount);
            dspCount++;
            break;
        case LAYER_VOICE:
            ((CEngineVoice *)src)->Update3D(out[i], (CSound3D *)m_voice, volume);
            break;
        }
    }
    *(CEngineAudioParams *)m_prevParams = params;
}

// FUNCTION: 0x00149a10
// Gives the set back: stops and frees the channel and the voice of every entry and unloads the bank.
void CVehicleSoundBank::Unload()
{
    Stop();
    for (unsigned i = 0; i < m_cfg->numGroups; i++) {
        switch (m_cfg->groups[i].kind & 0xF) {
        case LAYER_CHANNEL:
            if (CPlayerChannel *s = m_channels[i]) {
                RwVoicePlay(s->handleA, 0);
                RwVoiceSetWave(s->handleA, 0);
                if (s->handleB) {
                    RwVoicePlay(s->handleB, 0);
                    RwVoiceSetWave(s->handleB, 0);
                }
                s->state = 0;
                s->flags = 0;
                m_channels[i] = 0;
            }
            break;
        case LAYER_VOICE:
            if (CSfxVoice *v = m_voice) {
                RwSoundPlay(v->sound, 0);
                RwSoundSetWave(v->sound, 0);
                v->active = false;
                v->startDelay = 0.0f;
                v->flags = 0;
                m_voice = 0;
            }
            break;
        }
    }
    if (m_bank) {
        g_soundMgr.m_banks.Unload(m_bank);
        m_bank = 0;
    }
    m_cfg = 0;
    m_loadState = SOUND_SET_FREE;
}

// FUNCTION: 0x00149b30
// Starts every entry of the set: LAYER_CHANNEL plays its sound on the entry's channel, LAYER_FILTER sets the mode of a
// filter, LAYER_VOICE plays its sound (or the fallback) on the one voice. The filter is chosen by the entry's number here
// but by the count of filters in Update, so the filters are probably the first entries.
// `filters` must be passed on, though StartChannel does not use it: the game counts it.
void CVehicleSoundBank::Start()
{
    CSoundParams params;
    int filters = 0;
    params.m_looped = true;
    params.m_group = 4;
    for (unsigned i = 0; i < m_cfg->numGroups; i++) {
        CEngineDsp &dsp = g_engineDsp;  // must be a reference, declared in the loop
        switch (m_cfg->groups[i].kind & 0xF) {
        case LAYER_VOICE:
            params.m_sound = FindBankSound(m_bank, &m_cfg->groups[i].id, 0);
            if (!params.m_sound)
                params.m_sound = g_soundMgr.m_banks.FindSound(&kFallbackSound, 0);
            StartVoice((CVoice *)m_voice, &params);
            break;
        case LAYER_FILTER:
            filters++;
            dsp.m_filters[i].m_filter.m_mode = m_cfg->groups[i].kind >> 4;
            break;
        case LAYER_CHANNEL:
            params.m_sound = FindBankSound(m_bank, &m_cfg->groups[i].id, 0);
            StartChannel(m_channels[i], &params, filters);
            break;
        }
    }
    m_started = true;
}

// FUNCTION: 0x00149cc0
// Silences the channels and the voice of the set, but keeps them.
void CVehicleSoundBank::Stop()
{
    for (unsigned i = 0; i < m_cfg->numGroups; i++) {
        switch (m_cfg->groups[i].kind & 0xF) {
        case LAYER_CHANNEL:
            if (void *s = m_channels[i])
                StopStreamVoice(s);
            break;
        case LAYER_VOICE:
            if (CSfxVoice *v = m_voice) {
                RwSoundPlay(v->sound, 0);
                RwSoundSetWave(v->sound, 0);
                v->active = false;
                v->startDelay = 0.0f;
                v->flags &= 1;
            }
            break;
        }
    }
    m_started = false;
}

// FUNCTION: 0x00149db0
// Doppler/distance response of the player's own car (see trafficaudio.h). The listener control at the
// manager's first listener slot gives the listener's position (+0x30), velocity (+0x3C) and facing
// (+0x54); the pitch side uses |relative velocity| x cos(angle), the gain side the bank's curve.
void __stdcall EngineListenerResponse(CEngineAudioSource *src, float *gainOut, float *pitchOut, CVehicleSoundBank *bank)
{
    struct SrcView { char pad00[0x30]; CVec4 m_at; CVec4 m_pos; char pad50[0x64 - 0x50]; float m_speed; };
#define SRC ((const SrcView *)src)
    CB3SoundListener *ctl = (CB3SoundListener *)g_soundMgr.m_listeners.m_listeners[0];
    if (!ctl->m_followsCamera) {
        *gainOut = 1.0f;
        *pitchOut = 1.0f;
        return;
    }
    const CListenerData *l = ctl->m_listener;
    CVec3f lp = l->m_pos;
    CVec4 listenerPos;
    listenerPos.x = lp.x;
    listenerPos.y = lp.y;
    listenerPos.z = lp.z;
    CVec3f ld3 = l->m_at;
    CVec4 listenerDir;
    listenerDir.x = ld3.x;
    listenerDir.y = ld3.y;
    listenerDir.z = ld3.z;
    CVec3f lv = l->m_velocity;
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
    CVec4 rel = SRC->m_at * SRC->m_speed;
    rel.v = _mm_sub_ps(rel.v, listenerVel.v);
    float relSpeed = rel.Length();
    float speed = SRC->m_speed;                 // read again after the length (the game loads m_speed twice)
    CSoundCurve *curve = (CSoundCurve *)bank->m_curve;
    curve->m_level = 1.0f;
    *pitchOut = curve->EvalPitch(relSpeed * cosAngle, along);
    *gainOut = curve->Eval(Abs(along), Abs(speed));
#undef SRC
}
extern const float g_k3A2808;
extern const char *g_trafficCfgPath;
extern const char *g_esmCfgPath;
extern const char *g_esmGroup;
extern int g_esmMonitorId1;
extern int g_esmMonitorId2;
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
