// The skid sounds of a racer's car: three layers of samples for the wheels of each side (CSkidLayers), with their tuning values.
// That it is a file of its own shows in the order of its texts (0x3AD6CC-0x3AE104, behind vehicleaudioset.cpp's).
// All code reads this file's copy of the header's pi (0x0039BF24): its name for the other files.
#define krPi g_k39BF24
extern const float g_k39BF24;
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

bool g_skidTuned = false;                                       // 0x004A1DC6
// ValueDB cfg and groups of the skid-layer tuning (Sound/Skids.cfg). The pointers are reloaded for every registration, as in
// CVehicleAudioSet::Init. The initialised globals 0x3EC0E0-0x3EC220 stand in the game's order: the compiler lays them out as defined.
const char *g_skidCfg = "../export/ValueDB/Sound/Skids.cfg";    // 0x003EC0E0
const char *g_skidGroup[7] = { "Sound/Skids", "Sound/Skids/Sample1", "Sound/Skids/Sample1/Variant1",
                               "Sound/Skids/Sample2", "Sound/Skids/Sample2/Variant1",
                               "Sound/Skids/Sample3", "Sound/Skids/Sample3/Variant1" };    // 0x003EC0E4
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
#define SKID_OUT(name, gi, var) \
    g_valueDB->m_registry.RegisterFloat(name, g_skidGroup[gi], var, g_skidCfg, 0.0f, 0.0f, 0, 0)

// The surface byte of a wheel record (+0xB0). Must be an 8-bit bitfield, as in the game.
struct CEngineWheelSurface {
    unsigned char pad00[0xB0];
    unsigned short kind : 8;            // +0xB0 surface kind
};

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
