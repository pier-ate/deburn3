// audio_r398. Part of audio_014.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "audio/audio014.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/soundmgr.h"
#include "audio/sound3d.h"
#include "camera/enginedsp.h"
#include "audio/ambientaudio.h"
#include "audio/trackaudio.h"             // ClampedDot
#include "audio/listener.h"

// The file's own constants, in the game's order (row 398 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krSkidMaxRpm = 1360.0f;                                     // its reader is AmbientLoop's skid (0x142E70, audio_014)
// enginesoundcfg.h's curve record shares its name with audio014.h's CSoundCurve: rename it here.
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

// FUNCTION: 0x00143190
float CSoundCurve::Eval(float a, float b)
{
    float x = a > m_0c ? 0.0f : 1.0f - a / m_0c;
    float p1 = x;
    for (int i = 0; i < m_24; i++)
        p1 = p1 * p1;
    float p2 = x;
    for (int i = 0; i < m_28; i++)
        p2 = p2 * p2;
    float t = b / m_10;
    float hi = m_08;
    hi = hi * p2;
    hi = hi * m_20;
    hi = hi * t;
    float mid = m_18 * x;
    float u = 1.0f - t;
    mid = mid * u;
    float lo = m_1c * p1;
    lo = lo * t;
    return hi + mid + lo;
}

// Tuning tables of CSoundCurve::EvalPitch (0x0047A034, 0x0047A044, 0x0047A054; unnamed, next to g_boostInVolume).
extern float g_pitchCurveGainA[4];      // 0x0047A034
extern float g_pitchCurveGainB[4];      // 0x0047A044
extern float g_pitchCurveSpeed[4];      // 0x0047A054 (descending thresholds)

// FUNCTION: 0x001432A0
// Pitch-side response: blends the A/B gain pairs of the two table segments that bracket |b|.
float CSoundCurve::EvalPitch(float a, float b)
{
    float x = a < 0.0f ? -b : b;
    float t = a / m_14;
    float s = (krSkidMaxRpm - a) * 0.000735294132f;
    if (x >= g_pitchCurveSpeed[0])
    {
        float v = (m_08 * m_00 + m_04 * t) * 0.5f;
        return ClampF(v * g_pitchCurveGainA[0] + g_pitchCurveGainB[0] * s, g_k3A7ED8, 2.0f);
    }
    if (g_pitchCurveSpeed[3] >= x)
    {
        float v = (m_08 * m_00 + m_04 * t) * 0.5f;
        return ClampF(v * g_pitchCurveGainA[3] + g_pitchCurveGainB[3] * s, g_k3A7ED8, 2.0f);
    }
    int k, i;
    for (int j = 1; j < 4; j++) {
        if (x >= g_pitchCurveSpeed[j]) {
            k = j - 1;
            i = j;
            break;
        }
    }
    float d = g_pitchCurveSpeed[k] - g_pitchCurveSpeed[i];
    float f = (d - (x - g_pitchCurveSpeed[i])) / d;
    float v = (m_08 * m_00 + m_04 * t) * 0.5f;
    float r = (v * g_pitchCurveGainA[k] + g_pitchCurveGainB[k] * s) * (1.0f - f)
            + (v * g_pitchCurveGainA[i] + g_pitchCurveGainB[i] * s) * f;
    return ClampF(r, g_k3A7ED8, 2.0f);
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

// CValueRegistry::RegisterFloat / the int variant as the game's compiler inlined them into Init
// (as RegisterFloatInline in vehicleaudio.cpp): no range, count 0, flags 0.
static __forceinline void RegisterTuningInline(char *tag, const char *name, const char *group, void *var, const char *cfg, int type)
{
    CValueDB *db = g_valueDB;
    CValueRegistry *r = &db->m_registry;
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
    e->type  = (unsigned char)type;
    e->var   = var;
    e->count = 0;
    if (type == VALUE_INT) {
        *(int *)&e->min = 0;            // the int variant clears the range as integers
        *(int *)&e->max = 0;
    } else {
        e->min = 0.0f;
        e->max = 0.0f;
    }
    r->Apply(e);
    if (r->IsFileEnabled(cfg) == true) {
        r->Notify(e);
    } else {
        e->type = VALUE_FREE;
        r->m_count--;
    }
}

#define TUNE_F(name, group, field) RegisterTuningInline(tag, name, group, &v->field, g_trafficCfgPath, VALUE_FLOAT)
#define TUNE_I(name, group, field) RegisterTuningInline(tag, name, group, &v->field, g_trafficCfgPath, VALUE_INT)
#define TUNE_BF(name, field) RegisterTuningInline(tag, name, g_boostGroup, &v->field, g_boostCfgPath, VALUE_FLOAT)
#define TUNE_BI(name, field) RegisterTuningInline(tag, name, g_boostGroup, &v->field, g_boostCfgPath, VALUE_INT)
#define TUNE_OUT(name, group, field) \
    g_valueDB->m_registry.RegisterFloat(name, group, &v->field, g_trafficCfgPath, 0.0f, 0.0f, 0, 0)

// FUNCTION: 0x001434e0 ?Init@CAudioGame1A90@@QAEXXZ (i3a 6 -> 0 without a source change: the harness links the real registry
// (valuedb.cpp) and a native g_valueDB, which LTCG cannot see through. Before that, f2a 6 (docs/research/batches/f2a.md): the db load is anchored to the lea/spill stream (always right after `mov [esp+0x40],eax`), whatever the stores do: an extra int store before the Small group, after crashSmall[5] or after the horn ints leaves it there (82 = the extra row), 0.8 moved from crashSmall[5] to [4] moves the XMM4 store in front of the GROUP load instead (16); g_valueDB defined in a non-/GL object (harness .nogl.cpp) = 6, same code as unescaped; escaped in the driver 135 and no other function of the TU changes. vehicleaudio's twin 0x13B480 needs the g_valueDB escape to MATCH while this function's first two blocks need it unescaped: one rule for the global does not fit both TUs. f1a 6 -> 6 (docs/research/batches/f1a.md): the residue is a scheduler choice no source form reaches: the load is always right after `mov [esp+0x40],eax`, the 0x8C store is what sits one row late; only a harness probe matched the block (g_valueDB address-taken in the driver + the db read as a local after crashSmall[5]: exact block, but then the first two blocks need their loads above the stores, and the game never takes g_valueDB's address: 992 memory operands, 0 immediates), so not kept; no effect (6): helper parameter order (32 orders; cfg before group 412), registry/db as a parameter first/last, two-level helper as the real RegisterFloat -> Register, AssignV/pointer-returning store helpers on crashSmall[5] (6/8), chained 0.6f stores, object order, function position in the TU, /G5 and /GB (same code; /G7 2209); int default stores moved earlier 12-14, group order 31-182. w8a 6 -> 6, nothing moved the load without moving a store: 900 s permuter (1031 variants, restart-orig 0.5) 6; AssignRef(crashSmall[5]) + each other block store 8-50; crashSmall[5] (plain or AssignRef) moved after each later store of the block 14-30; the first horn registration with `db` read by the caller as a local (explicit load position after each store, plain or AssignRef) 6/8: the position of the local does not matter; `&AssignRef(v->crashSmall[k], c)` as the registration's variable pointer (store folded into the call) 41/900+; w7b 22 -> 6:AssignRef (core/assign.h, esc631/633) on the m_0c/m_08 id stores pulls them before the first push, as in the game (22 -> 6); left: `mov edi,[g_valueDB]` of the first horn registration sits one store earlier than the game's (before `movss [esi+0x8c]`, game after); tried w7b: AssignRef on every single store of the crash/horn default block (crashSmall[5] 8, crashLarge[0] 8 = edi right but a store lands 4 rows early; none below 6), 15 pairs (best 8-10), source order crashSmall[5] before [4] (20), 400 s permuter (6). w6b 3480 -> 24: the old draft lacked the game's default-value stores (boost block +0x40..+0x6C, crash arrays +0x78..+0xA4, horns +0xA8..+0xCC) and registered +0x40..+0x74 against Sound/Traffic instead of Sound/Boost (cfg 0x3EC284, group 0x3EC288); with them `this` is ESI (copied from EAX) as in the game, the stack arrival was register pressure, not a convention heuristic. Also: IsFileEnabled(cfg) with the cfg param (spilled), one shared `char tag[16]` (a per-expansion local gave two alternating buffers and frame 0x5c vs 0x4c), int registrations clear min/max as ints, the loop as an index loop (IV base +8 as the game; the pointer walk gave +0), 8 ascending 1.0f stores. Left (24): `lea edi,[loops]` before `lea ebp,[slots]` (game: slots first), the m_0c/m_08 immediate stores after the first push/arg set-up (game: before), `mov edi,[g_valueDB]` after `movss [this+0x8c]` (game: before); tried: m_08 before m_0c, stores after the 1.0f block (24 both), slot pointer local (24))
// Resets the sixteen ambient slots and loops, then registers the Sound/Traffic.cfg tuning values (volumes,
// pitches, crash skids, horns) and the pitch curve tables with the ValueDB (this=EAX).
void CAudioGame1A90::Init()
{
    SAudioTuningView *v = (SAudioTuningView *)this;
    char tag[16];
    for (int i = 0; i < 16; i++) {
        v->slots[i].InitTuning();
        SAmbientLoopInit *loop = &v->loops[i];
        loop->m04 = 0;
        loop->m00 = 0;
        loop->m08 = 0;
        loop->m0c = 0;
        loop->m10 = 0;
        loop->m14 = 0;
        loop->voice = 0;
        loop->m44 = 0;
        loop->m1c = 0;
        loop->m20 = 1.0f;
        loop->m24 = 0.0f;
        loop->m30 = 1.0f;
        loop->m34 = 1.0f;
    }
    AssignRef(v->m_0c, 0x2B9D6F8);
    AssignRef(v->m_08, 0xFD462907);
    v->busVolume = 1.0f;
    v->lorryVolume = 1.0f;
    v->vanVolume = 1.0f;
    v->carVolume = 1.0f;
    v->busPitch = 1.0f;
    v->lorryPitch = 1.0f;
    v->vanPitch = 1.0f;
    v->carPitch = 1.0f;

    TUNE_F("Bus volume", g_trafficGroup, busVolume);
    TUNE_F("Lorry volume", g_trafficGroup, lorryVolume);
    TUNE_F("Van volume", g_trafficGroup, vanVolume);
    TUNE_F("Car volume", g_trafficGroup, carVolume);
    TUNE_F("Bus Pitch", g_trafficGroup, busPitch);
    TUNE_F("Lorry Pitch", g_trafficGroup, lorryPitch);
    TUNE_F("Van Pitch", g_trafficGroup, vanPitch);
    TUNE_F("Car Pitch", g_trafficGroup, carPitch);
    TUNE_F("Bus Engine Pitch", g_trafficGroup, busEnginePitch);
    TUNE_F("Bus Engine Volume", g_trafficGroup, busEngineVolume);
    TUNE_F("Lorry Engine Pitch", g_trafficGroup, lorryEnginePitch);
    TUNE_F("Lorry Engine Volume", g_trafficGroup, lorryEngineVolume);
    // The pass-by sound of the boost (Sound/Boost.cfg): defaults, then the registrations.
    v->minSpeed = 40.0f;
    v->maxSpeed = 200.0f;
    v->minPitch = 0.3f;
    v->maxPitch = 1.0f;
    v->sampleMidpoint = 0.25f;
    v->carLength = 4.5f;
    v->dampTime = 120;
    v->minVolume = 0.0f;
    v->maxVolume = 0.75f;
    v->planeWidth = 18.0f;
    v->centrePitch = 1.0f;
    v->edgePitch = 0.9f;
    TUNE_BF("Min Speed", minSpeed);
    TUNE_BF("Max Speed", maxSpeed);
    TUNE_BF("Min Pitch", minPitch);
    TUNE_BF("Max Pitch", maxPitch);
    TUNE_BF("Sample Midpoint", sampleMidpoint);
    TUNE_BF("Car Length", carLength);
    TUNE_BI("DampTime", dampTime);
    TUNE_BF("Min Volume", minVolume);
    TUNE_BF("Max Volume", maxVolume);
    TUNE_BF("Plane Width", planeWidth);
    TUNE_BF("Centre Pitch", centrePitch);
    TUNE_BF("Edge Pitch", edgePitch);
    TUNE_BF("Little Pass Scalar", littlePassScalar);
    TUNE_BF("Big Pass Scalar", bigPassScalar);

    v->crashSmall[0] = 2.0f;
    v->crashSmall[1] = 20.0f;
    v->crashSmall[2] = 0.0f;
    v->crashSmall[3] = 0.6f;
    v->crashSmall[4] = 0.6f;
    v->crashSmall[5] = 0.8f;
    v->crashLarge[0] = 2.0f;
    v->crashLarge[1] = 20.0f;
    v->crashLarge[2] = 0.0f;
    v->crashLarge[3] = 0.6f;
    v->crashLarge[4] = 0.4f;
    v->crashLarge[5] = 0.7f;
    v->hornSpeedOfSound = 850.0f;
    v->hornMaxDistance = 150.0f;
    v->carHornVolume = 1.0f;
    v->truckHornVolume = 1.0f;
    v->hornPitchVariance = 0.2f;
    v->hornMinOnTime = 4;
    v->hornMinOffTime = 4;
    v->hornMaxOnTime = 5;
    v->hornMaxOffTime = 5;
    TUNE_I("Horn Min On Time", g_trafficGroup, hornMinOnTime);
    TUNE_I("Horn Min Off Time", g_trafficGroup, hornMinOffTime);
    TUNE_I("Horn Max On Time", g_trafficGroup, hornMaxOnTime);
    TUNE_I("Horn Max Off Time", g_trafficGroup, hornMaxOffTime);
    TUNE_F("Horn Speed of Sound", g_trafficGroup, hornSpeedOfSound);
    TUNE_F("Horn Max Distance", g_trafficGroup, hornMaxDistance);
    TUNE_F("Horn Pitch Variance", g_trafficGroup, hornPitchVariance);
    TUNE_F("Truck Horn Volume", g_trafficGroup, truckHornVolume);
    TUNE_F("Car Horn Volume", g_trafficGroup, carHornVolume);
    TUNE_F("Horn Linear Scalar", g_trafficGroup, hornLinearScalar);
    TUNE_F("Large Crashing Traffic Min Speed", g_trafficGroupLarge, crashLarge[0]);
    TUNE_F("Large Crashing Traffic Max Speed", g_trafficGroupLarge, crashLarge[1]);
    TUNE_F("Large Crashing Traffic Min Vol", g_trafficGroupLarge, crashLarge[2]);
    TUNE_F("Large Crashing Traffic Max Vol", g_trafficGroupLarge, crashLarge[3]);
    TUNE_F("Large Crashing Traffic Min Pitch", g_trafficGroupLarge, crashLarge[4]);
    TUNE_F("Large Crashing Traffic Max Pitch", g_trafficGroupLarge, crashLarge[5]);
    TUNE_F("Small Crashing Traffic Min Speed", g_trafficGroupSmall, crashSmall[0]);
    TUNE_OUT("Small Crashing Traffic Max Speed", g_trafficGroupSmall, crashSmall[1]);
    TUNE_OUT("Small Crashing Traffic Min Vol", g_trafficGroupSmall, crashSmall[2]);
    TUNE_OUT("Small Crashing Traffic Max Vol", g_trafficGroupSmall, crashSmall[3]);
    TUNE_OUT("Small Crashing Traffic Min Pitch", g_trafficGroupSmall, crashSmall[4]);
    TUNE_OUT("Small Crashing Traffic Max Pitch", g_trafficGroupSmall, crashSmall[5]);

    // The pitch curve of CSoundCurve::EvalPitch: speed thresholds and two gain sets.
    g_pitchCurveSpeed[0] = 50.0f;
    g_pitchCurveSpeed[1] = 2.5f;
    g_pitchCurveSpeed[2] = -2.5f;
    g_pitchCurveSpeed[3] = -50.0f;
    g_pitchCurveGainA[0] = 0.0f;
    g_pitchCurveGainA[1] = 0.0f;
    g_pitchCurveGainA[2] = 0.0f;
    g_pitchCurveGainA[3] = 0.0f;
    g_pitchCurveGainB[0] = 0.95f;
    g_pitchCurveGainB[1] = 1.0f;
    g_pitchCurveGainB[2] = 1.1f;
    g_pitchCurveGainB[3] = 1.05f;
    g_valueDB->m_registry.RegisterFloat("Point Distances", g_pitchCurveGroup, g_pitchCurveSpeed, g_trafficCfgPath, 0.0f, 0.0f, 4, 0);
    g_valueDB->m_registry.RegisterFloat("Point Scalar", g_pitchCurveGroup, g_pitchCurveGainA, g_trafficCfgPath, 0.0f, 0.0f, 4, 0);
    g_valueDB->m_registry.RegisterFloat("Base Pitch", g_pitchCurveGroup, g_pitchCurveGainB, g_trafficCfgPath, 0.0f, 0.0f, 4, 0);
    if (g_trafficInit290 == -1)
        g_trafficInit290 = 0;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const float g_k39C514 = 1360.0f;                  // 0x0039C514   // q6x: until rdataconst.h read krSkidMaxRpm
extern const char *g_trafficCfgPath;
extern const char *g_trafficGroup;
extern const char *g_trafficGroupLarge;
extern const char *g_trafficGroupSmall;
extern const char *g_boostCfgPath;
extern const char *g_boostGroup;
extern const char *g_pitchCurveGroup;
extern int g_trafficInit290;
extern float g_pitchCurveGainA[4];
extern float g_pitchCurveGainB[4];
extern float g_pitchCurveSpeed[4];
