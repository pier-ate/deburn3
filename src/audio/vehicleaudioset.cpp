// The sounds of all racers' cars together (CVehicleAudioSet): the tuning values of the road noise by surface, and the update of
// every car's sounds. That it is a file of its own shows in the order of its texts (0x3AD4CC-0x3AD6A8, behind vehicleaudio.cpp's).
#include "core/consts/barrier.h"
#include "core/consts/randomfloat.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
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

extern int g_playerCarSoundMonitorId;                // 0x003EC07C (vehicleaudio.cpp)
extern int g_aiCarSoundMonitorId;                    // 0x003EC068 (vehicleaudiomgr.cpp)
// The initialised globals 0x3EC08C-0x3EC0DC stand in the game's order: the compiler lays them out as defined.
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

#define REG_ROW_OUT(name, cv, sf, gi, fld) \
    g_valueDB->m_registry.RegisterFloat(name, g_soundSurfaceGroup[gi], &m_curves[cv].fld[sf], g_soundSurfaceCfg, 0.0f, 0.0f, 0, 0)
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
