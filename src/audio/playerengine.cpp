// The sounds of a player's car (CVehicleAudio): set-up and release, the tuning values of the car model, and
// the four voices of the road under its front wheels.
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
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/screen.h"
#include "core/inobject.h"
#include <string.h>
#include "core/rdataconst.h"
#include "core/rdataconst.h"
#include "core/conv.h"
#include "audio/vehicleaudiomgr.h"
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
// The road noise of each surface: "TAR", "GVL" (gravel), "WOOD", "METAL" or "SNOW".
extern const CgsID g_roadNoiseSoundIds[39] = {              // 0x0039BBF8
    0x0000000000000000ui64, SOUND_TAR, SOUND_TAR, SOUND_TAR,
    SOUND_GVL, SOUND_GVL, SOUND_WOOD, SOUND_WOOD,
    SOUND_TAR, SOUND_WOOD, SOUND_METAL, SOUND_SNOW,
    SOUND_TAR, SOUND_TAR, SOUND_GVL, SOUND_GVL,
    SOUND_GVL, SOUND_TAR, SOUND_GVL, SOUND_SNOW,
    SOUND_WOOD, 0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64,
};
const CgsID kGearSound = 0x711E55A786FFF9C0ui64;  // "GEAR______", the gear change, 0x0039BD30
const float krEngineMixFrontLeft  = 1.0f;
const float krEngineMixFrontRight = 1.0f;
const float krEngineMixCentre     = 0.0f;
const float krEngineMixSub        = 0.0f;
const float krEngineMixRearLeft   = 0.708f;
const float krEngineMixRearRight  = 0.708f;
const float krGearVolumeScale     = 1.2f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants388(float r) { return r * krEngineMixFrontLeft + r * krEngineMixFrontRight + r * krEngineMixCentre + r * krEngineMixSub + r * krEngineMixRearLeft + r * krEngineMixRearRight; }

// The file's own data. Must stand in front of the code: that puts its texts where the game has them.
const char *g_engineMiscCfg = "../export/ValueDB/Sound/Misc.cfg"; // 0x003EC06C (this copy of the two names is not read)
const char *g_engineMiscGroup = "Sound/Misc";       // 0x003EC070
float g_roadNoiseStepForward = 5.5f;                   // 0x003EC074
float g_roadNoiseStepSide = 5.5f;                     // 0x003EC078

// Takes a free sound set: the wave-dictionary bank first, then the five slots (inlined at 0x135F40).
static __forceinline CVehicleSoundSet *AllocSoundSet()
{
    CVehicleSoundPool *pool = VehicleSoundPool();
    for (unsigned i = 0; i < 1; i++) {
        if (!(&pool->m_bank)[i].m_inUse) {
            (&pool->m_bank)[i].m_inUse = true;
            return &(&pool->m_bank)[i];
        }
    }
    for (unsigned i = 0; i < 5; i++) {
        if (!pool->m_slots[i].m_inUse) {
            pool->m_slots[i].m_inUse = true;
            return &pool->m_slots[i];
        }
    }
    return 0;
}
extern bool g_surroundTuned;
extern bool g_boostVolumesRegistered;
extern bool g_skidTuned;

// FUNCTION: 0x00135f40
// Sets the player car's sounds up: the recordings of its engine, the turbo's dump valve and the gear change. Called again in
// every frame until the recordings are in. With surround sound the gear change is made 1.2 times as loud, but in every other
// call, not once: how loud it ends up (1 at most) depends on how long the loading takes. Probably a mistake of the game.
bool CVehicleAudio::Init(CgsID id, int racerSlot)
{
    // Must stay: the surround test negated with the reset arm first, the bank in a local for FindBankSound, a short counter
    bool ok = InitCommon(id, racerSlot);
    if (!(g_soundMgr.m_surround && !m_gearVolumeRaised)) {
        m_gearVolumeRaised = false;
    } else {
        m_cfg->m_gearVolume *= krGearVolumeScale;
        if (m_cfg->m_gearVolume > 1.0f)
            m_cfg->m_gearVolume = 1.0f;
        m_gearVolumeRaised = true;
    }
    if (ok) {
        if (!m_slot)
            m_slot = (CVehicleSoundSlot *)AllocSoundSet();
        char kind = m_kind;
        ok = m_slot->LoadSet(kind, id, racerSlot);
        if (ok) {
            ok = m_decel.Init(m_slot->m_bank->m_name);
            CBankHandle *bank = m_slot->m_bank;
            m_gearSound = FindBankSound(bank, &kGearSound, 0);
            if (!m_gearSound)
                m_gearSound = g_soundMgr.m_banks.FindSound(&kGearSound, 0);
        }
    }
    m_prevGear = 0;
    m_gearVoice = 0;
    for (short i = 0; i < 4; i++) {
        m_surfaceRows[i] = 0;
        CSfxVoice *voice = (CSfxVoice *)m_voices[i];
        if (voice) {
            RwSoundPlay(voice->sound, 0);
            RwSoundSetWave(voice->sound, 0);
            voice->active = false;
            voice->startDelay = 0.0f;
            voice->flags = voice->flags & 1;
            m_voices[i] = 0;
        }
    }
    return ok;
}

// FUNCTION: 0x00136120
// Per-frame update of the player car's sounds: tyres, boost and horn, the road, the gear changes and the dump valve.
void CVehicleAudio::Update(int a)
{
    CRacer *racer = (CRacer *)a;
    UpdateCommon(racer);
    UpdateRoadNoise(racer);
    UpdateGearSound(racer);
    m_decel.Update(racer, (const CEngineDecelCfg *)m_cfg);
}

// Unloads the deceleration bank and forgets its sound (inlined in Stop 0x136160).
static __forceinline void ReleaseDecel(CEngineDecel *decel)
{
    if (decel->m_bank)
        g_soundMgr.m_banks.Unload(decel->m_bank);
    decel->m_bank = 0;
    decel->m_sound = 0;
}

// FUNCTION: 0x00136160
// Stops the car's voices and releases the deceleration bank, the layers and the sound slot. ReleaseDecel must stay
// a helper that takes a pointer.
void CVehicleAudio::Stop()
{
    for (int i = 0; i < 4; i++) {
        CSfxVoice *voice = (CSfxVoice *)m_voices[i];
        m_surfaceRows[i] = 0;
        if (voice) {
            RwSoundPlay(voice->sound, 0);
            RwSoundSetWave(voice->sound, 0);
            voice->active = false;
            voice->startDelay = 0.0f;
            voice->flags &= 1;
            m_voices[i] = 0;
        }
    }
    ReleaseDecel(&m_decel);
    this->Release();
    m_layers.Stop();
    if (m_slot) {
        m_slot->Unload();
        if (m_slot)
            m_slot->m_inUse = false;
        m_slot = 0;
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
extern const char *g_soundSurfaceCfg;
extern const char *g_soundSurfaceGroup[10];
#define REG_ROW_OUT(name, cv, sf, gi, fld) \
    g_valueDB->m_registry.RegisterFloat(name, g_soundSurfaceGroup[gi], &m_curves[cv].fld[sf], g_soundSurfaceCfg, 0.0f, 0.0f, 0, 0)
extern const char *g_skidCfg;
extern const char *g_skidGroup[7];
#define SKID_OUT(name, gi, var) \
    g_valueDB->m_registry.RegisterFloat(name, g_skidGroup[gi], var, g_skidCfg, 0.0f, 0.0f, 0, 0)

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
        g_valueDB->m_registry.RegisterFloat("Car Volume", "VehicleAudio", &m_cfg->m_volume, m_cfgPath, 0.0f, 0.0f, 0, 0);
        RegisterIntValue(&m_cfg->m_decel.m_offsetRange, "Wave Attack Offset", "VehicleAudio/Turbo", m_cfgPath);
        g_valueDB->m_registry.RegisterFloat("Rpm to Turbo Falloff Lag", "VehicleAudio/Turbo", &m_cfg->m_decel.m_maxFallStep, m_cfgPath, 0.0f, 0.0f, 0, 0);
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
extern int g_numVehicleCfgs;

// FUNCTION: 0x00136460
// Drops the ValueDB registrations of the car's tuning block and frees the block.
void CVehicleAudio::Release()
{
    if (m_registered) {
        UnregisterValue(&m_cfg->m_volume);
        UnregisterValue(m_cfg);
        UnregisterValue(&m_cfg->m_decel.m_maxFallStep);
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

// The surface byte of a wheel record (+0xB0). Must be an 8-bit bitfield, as in the game.
struct CEngineWheelSurface {
    unsigned char pad00[0xB0];
    unsigned short kind : 8;            // +0xB0 surface kind
};

// Surfaces whose road noise doesn't change with the slip of the wheels: all that sound like tarmac, and cobbles, which sound like
// wood (g_roadNoiseSoundIds). Must stay a function of its own, not a switch in the caller.
static __forceinline bool EngineSurfaceNoSlip(int kind)
{
    switch (kind) {
    case SURFACE_ROAD_TARMAC: case SURFACE_ROAD_CONCRETE: case SURFACE_ROAD_CHEVRONS: case SURFACE_ROAD_COBBLES:
    case SURFACE_ROAD_PAVING: case SURFACE_OFFLINE_TARMAC: case SURFACE_OFFLINE_CONCRETE: case SURFACE_OFFLINE_PAVEMENT:
        return true;
    }
    return false;
}

// The surface under a wheel, SURFACE_NONE while the wheel is off the ground (+0xB3 clear).
static __forceinline int EngineWheelKind(const unsigned char *wheel)
{
    int kind = ((const CEngineWheelSurface *)wheel)->kind;
    if (wheel[0xB3] == 0)
        kind = SURFACE_NONE;
    return kind;
}
// Volume and pitch of a surface's response curve at a speed.
static __forceinline void EvalRoadNoiseCurves(const CRoadNoiseCurves *c, int row, float speed, float &vol, float &pitch)
{
    float t = ClampF((speed - c->m_lo[row]) / (c->m_hi[row] - c->m_lo[row]), 0.0f, 1.0f);
    vol = (c->m_volHi[row] - c->m_volLo[row]) * t + c->m_volLo[row];
    pitch = (c->m_pitchHi[row] - c->m_pitchLo[row]) * t + c->m_pitchLo[row];
}

// FUNCTION: 0x00136610
// The noise of the road under the two front wheels, not the engine: each wheel has two voices, one of tarmac and one of
// the surface that it is on. Their volume and pitch follow the car's speed by the curves of the surface; on loose ground a
// slipping wheel is louder and a little lower. Silent while the wheel is in the air. The order of the declarations and of
// the statements in the loop must stay.
void CVehicleAudio::UpdateRoadNoise(CRacer *racer)
{
    const CRacer *r = racer;
    float volScale = 1.0f;
    float pitchScale = 1.0f;
    CCarEntity *car = g_slotCars[r->progress.slot].car;
    if (car->m_usedRamp)
        g_trackAudio.StartHeartbeat();
    const unsigned char *wheels[2];
    wheels[0] = (const unsigned char *)&car->m_wheels[0];
    wheels[1] = (const unsigned char *)&car->m_wheels[1];
    float stepSide = g_roadNoiseStepSide;
    float stepForward = g_roadNoiseStepForward;
    CVec4 pos[2];
    pos[0] = Vec4Sub(Vec4Sub(*(const CVec4 *)wheels[0], r->Left() * stepSide), r->At() * stepForward);
    pos[1] = Vec4Sub(Vec4Add(*(const CVec4 *)wheels[1], r->Left() * stepSide), r->At() * stepForward);
    CSoundParams params;
    float speed = car->m_speed;
    g_trackAudio.m_playerSpeed = speed;
    // Voices 0 and 1 the tarmac under the right and the left front wheel, 2 and 3 the surfaces. A mistake of the game: m_slip
    // starts with the two wheels of the left side (the front and the last one), not with the two front wheels. Probably another:
    // volScale and pitchScale are not put back to 1, so the voices after one on loose ground keep its factors.
    for (int i = 0; i < 4; i++) {
        int wheel = i & 1;
        int surface = EngineWheelKind(wheels[wheel]);
        // A wheel that slips on loose ground is louder and lower.
        // Must be `i & 1` here, not `wheel`: the game reads the pointer again.
        if (!EngineSurfaceNoSlip(((const CEngineWheelSurface *)wheels[i & 1])->kind)) {
            float cur = m_smooth[wheel];
            float change = m_layers.m_slip[wheel] - cur;
            float step;
            if (change < -0.4f)
                step = -0.4f;
            else if (change > 0.15f)
                step = 0.15f;
            else
                step = change;
            m_smooth[wheel] = step + cur;
            float slip = MinF(Abs(m_layers.m_slip[wheel]), 8.0f) * 0.125f;
            volScale = slip * 4.0f + 1.0f;
            float pitchDrop = slip * (0.85f - 1.0f);
            pitchScale = pitchDrop + 1.0f;
        } else {
            m_smooth[wheel] = 0.0f;
        }
        // Volume and pitch for the car's speed.
        int row = g_soundMgr.m_vehicleAudio.m_set.m_row[surface];
        float vol, pitch;
        if (i <= 1)
            EvalRoadNoiseCurves(&g_soundMgr.m_vehicleAudio.m_set.m_curves[0], row, speed, vol, pitch);
        else
            EvalRoadNoiseCurves(&g_soundMgr.m_vehicleAudio.m_set.m_curves[1], row, speed, vol, pitch);
        if (i == 0 || i == 3)           // the first and the last voice sound a little higher
            pitch += 0.24f;
        // Another surface, or none: the old sound fades out.
        if (row != *(int *)&m_voices[i + 4] || surface == 0) {
            CVoice *old = m_voices[i];
            if (old) {
                old->flags37 |= VOICEF_RELEASE;
                old->m_fadeB = 0.5f;
                old->m_fadeA = 0.5f;
                m_voices[i] = 0;
            }
            if (surface == 0)
                continue;
        }
        // Start the sound, or give the one that plays its new values.
        params.m_volume = vol * volScale;
        float pitchMul = pitch * pitchScale;
        *(int *)&m_voices[i + 4] = row;
        const CVec4 *wheelPos = &pos[wheel];
        params.m_x = wheelPos->x;
        params.m_y = wheelPos->y;
        params.m_z = wheelPos->z;
        // Must be two FindBankSound calls each time, not one with a `?:`.
        if (!m_voices[i]) {
            if (i <= 1)
                params.m_sound = FindBankSound(g_soundMgr.m_engineBank, &g_roadNoiseSoundIds[1], 1);
            else
                params.m_sound = FindBankSound(g_soundMgr.m_engineBank, &g_roadNoiseSoundIds[surface], 1);
            if (params.m_sound) {
                params.m_looped = true;
                params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * pitchMul;
                params.m_group = 0;
                m_voices[i] = g_soundMgr.m_player.Play(&params);
            }
        } else {
            if (i <= 1)
                params.m_sound = FindBankSound(g_soundMgr.m_engineBank, &g_roadNoiseSoundIds[1], 1);
            else
                params.m_sound = FindBankSound(g_soundMgr.m_engineBank, &g_roadNoiseSoundIds[surface], 1);
            if (params.m_sound) {
                params.m_looped = true;
                params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * pitchMul;
                sprintf(g_roadNoiseDebug.m_name[i], "[%s]", params.m_sound->m_data->m_name);
            }
            m_voices[i]->SetParams(&params);
            g_roadNoiseDebug.m_freq[i] = params.m_frequency;
            g_roadNoiseDebug.m_volume[i] = params.m_volume;
        }
    }
}
// ==== end datadefs ====

// ==== data this file owns (values and order from the XBE) ====
CRoadNoiseDebug g_roadNoiseDebug;                    // 0x00479DA0
