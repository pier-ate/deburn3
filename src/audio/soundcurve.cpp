// How loud and how high a sound is by its distance and speed (CSoundCurve), and the tuning values of the traffic,
// horn, crash and boost sounds (CAmbientSlotsPlace::Init).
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
extern const float g_k39C514 = 1360.0f;                                 // 0x0039C514 stands for the speed of sound in EvalPitch
#define krDopplerSoundSpeed g_k39C514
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
#define g_aiNearCarIds IN_OBJECT(g_world, 0x3aff8, unsigned char (*)[][25])  // 0x006499F8 (ai/aiavoidance.h)
#define g_aiNearCarCount IN_OBJECT(g_world, 0x3b136, unsigned char (*)[])  // 0x00649B36
#include "game/gameobj.h"
#include <stdio.h>

// FUNCTION: 0x00143190
// The volume at `distance` when the racer drives at `speed`: a part for a standing racer and two for a fast one, and each fades
// with the distance in its own way. The unit of `speed` differs: miles per hour for the sounds of the traffic (0x1489B0), metres
// per second for an engine (0x149DB0). The steps must stay statements of their own.
float CSoundCurve::Eval(float distance, float speed)
{
    float nearness = distance > m_maxDistance ? 0.0f : 1.0f - distance / m_maxDistance;
    float midFade = nearness;
    for (int i = 0; i < m_midSquarings; i++)
        midFade = midFade * midFade;
    float nearFade = nearness;
    for (int i = 0; i < m_nearSquarings; i++)
        nearFade = nearFade * nearFade;
    float fast = speed / m_maxSpeed;
    float nearPart = m_level;
    nearPart = nearPart * nearFade;
    nearPart = nearPart * m_nearGain;
    nearPart = nearPart * fast;
    float idlePart = m_idleGain * nearness;
    float slow = 1.0f - fast;
    idlePart = idlePart * slow;
    float midPart = m_midGain * midFade;
    midPart = midPart * fast;
    return nearPart + idlePart + midPart;
}

// Tuning tables of CSoundCurve::EvalPitch, filled by Init below.
float CB3SoundDoppler::garPointScalar[4];                              // 0x0047A034
float CB3SoundDoppler::garBasePitch[4];                              // 0x0047A044
float CB3SoundDoppler::garPointDistances[4];                              // 0x0047A054 distances, not speeds: 50, 2.5, -2.5 and -50

// FUNCTION: 0x001432A0
// The pitch of something that passes (the Doppler effect): `speed` is that at which it goes away (below 0: it comes nearer).
// Blends the A/B gain pairs of the two entries of CB3SoundDoppler::garPointDistances around the distance, which counts as
// negative while it comes nearer: higher before it passes, lower after. Gains A take the pitch by speed and level, gains B
// that by the speed of sound; Init sets all of A to 0.
float CSoundCurve::EvalPitch(float speed, float distance)
{
    float signedDistance = speed < 0.0f ? -distance : distance;
    float speedPart = speed / m_pitchMaxSpeed;
    float shift = (krDopplerSoundSpeed - speed) * 0.000735294132f;       // 1 / 1360
    if (signedDistance >= CB3SoundDoppler::garPointDistances[0])
    {
        float drive = (m_level * m_pitchBase + m_pitchSpeedScale * speedPart) * 0.5f;
        return ClampF(drive * CB3SoundDoppler::garPointScalar[0] + CB3SoundDoppler::garBasePitch[0] * shift, kHundredth, 2.0f);
    }
    if (CB3SoundDoppler::garPointDistances[3] >= signedDistance)
    {
        float drive = (m_level * m_pitchBase + m_pitchSpeedScale * speedPart) * 0.5f;
        return ClampF(drive * CB3SoundDoppler::garPointScalar[3] + CB3SoundDoppler::garBasePitch[3] * shift, kHundredth, 2.0f);
    }
    int farther, nearer;                // the points above and below signedDistance
    for (int i = 1; i < 4; i++) {
        if (signedDistance >= CB3SoundDoppler::garPointDistances[i]) {
            farther = i - 1;
            nearer = i;
            break;
        }
    }
    float span = CB3SoundDoppler::garPointDistances[farther] - CB3SoundDoppler::garPointDistances[nearer];
    float share = (span - (signedDistance - CB3SoundDoppler::garPointDistances[nearer])) / span;
    float drive = (m_level * m_pitchBase + m_pitchSpeedScale * speedPart) * 0.5f;
    float pitch = (drive * CB3SoundDoppler::garPointScalar[farther] + CB3SoundDoppler::garBasePitch[farther] * shift) * (1.0f - share)
                + (drive * CB3SoundDoppler::garPointScalar[nearer] + CB3SoundDoppler::garBasePitch[nearer] * shift) * share;
    return ClampF(pitch, kHundredth, 2.0f);
}

// ---- CAmbientSlotsPlace::Init (0x1434E0): the traffic/ambient sound tuning, registered with the ValueDB. ----
// ValueDB group and cfg path strings of Sound/Traffic.cfg (.data pointers, never written by the game).
// 0x3EC274-0x3EC290 stand in the game's order: the compiler lays them out as defined.
const char *g_trafficCfgPath = "../export/ValueDB/Sound/Traffic.cfg"; // 0x003EC274
const char *g_trafficGroup = "Sound/Traffic";            // 0x003EC278
const char *g_trafficGroupLarge = "Sound/CrashingTraffic/Skids/Large"; // 0x003EC27C
const char *g_trafficGroupSmall = "Sound/CrashingTraffic/Skids/Small"; // 0x003EC280
const char *g_boostCfgPath = "../export/ValueDB/Sound/Boost.cfg"; // 0x003EC284
const char *g_boostGroup = "Sound/Boost";                // 0x003EC288
const char *g_pitchCurveGroup = "Sound/Doppler";         // 0x003EC28C group of the pitch curve tables
int g_trafficSoundMonitorId = -1;                               // 0x003EC290 (-1 until Init has run)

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

// `field` is a member of CAmbientSlots without its m_.
#define TUNE_F(name, group, field) RegisterTuningInline(tag, name, group, &v->m_##field, g_trafficCfgPath, VALUE_FLOAT)
#define TUNE_I(name, group, field) RegisterTuningInline(tag, name, group, &v->m_##field, g_trafficCfgPath, VALUE_INT)
#define TUNE_BF(name, field) RegisterTuningInline(tag, name, g_boostGroup, &v->m_##field, g_boostCfgPath, VALUE_FLOAT)
#define TUNE_BI(name, field) RegisterTuningInline(tag, name, g_boostGroup, &v->m_##field, g_boostCfgPath, VALUE_INT)
#define TUNE_OUT(name, group, field) \
    g_valueDB->m_registry.RegisterFloat(name, group, &v->m_##field, g_trafficCfgPath, 0.0f, 0.0f, 0, 0)

// FUNCTION: 0x001434e0 ?Init@CAmbientSlotsPlace@@QAEXXZ
// Resets the sixteen ambient slots and loops, then registers the Sound/Traffic.cfg tuning values (volumes,
// pitches, crash skids, horns), those of the whoosh (Sound/Boost.cfg) and the pitch curve tables with the ValueDB. The
// order of the default values, the AssignRef stores and the one `tag` buffer for all registrations must stay.
void CAmbientSlotsPlace::Init()
{
    CAmbientSlots *v = (CAmbientSlots *)this;
    char tag[16];
    for (int i = 0; i < 16; i++) {
        v->m_slots[i].InitTuning();
        CB3SoundCrashedTraffic *loop = &v->m_loops[i];
        loop->m_framesLeft = 0;
        loop->m_owner = 0;
        loop->m_skidBank = 0;
        loop->m_skidSmall1 = 0;
        loop->m_skidSmall2 = 0;
        loop->m_skidLarge = 0;
        loop->m_voice = 0;
        loop->m_genericBank = 0;
        loop->m_voiceId = 0;
        loop->m_wheelFade = 1.0f;
        loop->m_skidPitchOffset = 0.0f;
        loop->m_skidPitch = 1.0f;
        loop->m_skidLevel = 1.0f;
    }
    AssignRef(v->m_randB, 0x2B9D6F8);
    AssignRef(v->m_randA, 0xFD462907);
    v->m_busVolume = 1.0f;
    v->m_lorryVolume = 1.0f;
    v->m_vanVolume = 1.0f;
    v->m_carVolume = 1.0f;
    v->m_busPitch = 1.0f;
    v->m_lorryPitch = 1.0f;
    v->m_vanPitch = 1.0f;
    v->m_carPitch = 1.0f;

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
    v->m_minSpeed = 40.0f;
    v->m_maxSpeed = 200.0f;
    v->m_minPitch = 0.3f;
    v->m_maxPitch = 1.0f;
    v->m_sampleMidpoint = 0.25f;
    v->m_carLength = 4.5f;
    v->m_dampTime = 120;
    v->m_minVolume = 0.0f;
    v->m_maxVolume = 0.75f;
    v->m_planeWidth = 18.0f;
    v->m_centrePitch = 1.0f;
    v->m_edgePitch = 0.9f;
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

    v->m_crashSmall.minSpeed = 2.0f;
    v->m_crashSmall.maxSpeed = 20.0f;
    v->m_crashSmall.minVolume = 0.0f;
    v->m_crashSmall.maxVolume = 0.6f;
    v->m_crashSmall.minPitch = 0.6f;
    v->m_crashSmall.maxPitch = 0.8f;
    v->m_crashLarge.minSpeed = 2.0f;
    v->m_crashLarge.maxSpeed = 20.0f;
    v->m_crashLarge.minVolume = 0.0f;
    v->m_crashLarge.maxVolume = 0.6f;
    v->m_crashLarge.minPitch = 0.4f;
    v->m_crashLarge.maxPitch = 0.7f;
    v->m_hornSpeedOfSound = 850.0f;
    v->m_hornMaxDistance = 150.0f;
    v->m_carHornVolume = 1.0f;
    v->m_truckHornVolume = 1.0f;
    v->m_hornPitchVariance = 0.2f;
    v->m_hornMinOnTime = 4;
    v->m_hornMinOffTime = 4;
    v->m_hornMaxOnTime = 5;
    v->m_hornMaxOffTime = 5;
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
    TUNE_F("Large Crashing Traffic Min Speed", g_trafficGroupLarge, crashLarge.minSpeed);
    TUNE_F("Large Crashing Traffic Max Speed", g_trafficGroupLarge, crashLarge.maxSpeed);
    TUNE_F("Large Crashing Traffic Min Vol", g_trafficGroupLarge, crashLarge.minVolume);
    TUNE_F("Large Crashing Traffic Max Vol", g_trafficGroupLarge, crashLarge.maxVolume);
    TUNE_F("Large Crashing Traffic Min Pitch", g_trafficGroupLarge, crashLarge.minPitch);
    TUNE_F("Large Crashing Traffic Max Pitch", g_trafficGroupLarge, crashLarge.maxPitch);
    TUNE_F("Small Crashing Traffic Min Speed", g_trafficGroupSmall, crashSmall.minSpeed);
    TUNE_OUT("Small Crashing Traffic Max Speed", g_trafficGroupSmall, crashSmall.maxSpeed);
    TUNE_OUT("Small Crashing Traffic Min Vol", g_trafficGroupSmall, crashSmall.minVolume);
    TUNE_OUT("Small Crashing Traffic Max Vol", g_trafficGroupSmall, crashSmall.maxVolume);
    TUNE_OUT("Small Crashing Traffic Min Pitch", g_trafficGroupSmall, crashSmall.minPitch);
    TUNE_OUT("Small Crashing Traffic Max Pitch", g_trafficGroupSmall, crashSmall.maxPitch);

    // The pitch curve of CSoundCurve::EvalPitch: the distances and two gain sets.
    CB3SoundDoppler::garPointDistances[0] = 50.0f;
    CB3SoundDoppler::garPointDistances[1] = 2.5f;
    CB3SoundDoppler::garPointDistances[2] = -2.5f;
    CB3SoundDoppler::garPointDistances[3] = -50.0f;
    CB3SoundDoppler::garPointScalar[0] = 0.0f;
    CB3SoundDoppler::garPointScalar[1] = 0.0f;
    CB3SoundDoppler::garPointScalar[2] = 0.0f;
    CB3SoundDoppler::garPointScalar[3] = 0.0f;
    CB3SoundDoppler::garBasePitch[0] = 0.95f;
    CB3SoundDoppler::garBasePitch[1] = 1.0f;
    CB3SoundDoppler::garBasePitch[2] = 1.1f;
    CB3SoundDoppler::garBasePitch[3] = 1.05f;
    g_valueDB->m_registry.RegisterFloat("Point Distances", g_pitchCurveGroup, CB3SoundDoppler::garPointDistances, g_trafficCfgPath, 0.0f, 0.0f, 4, 0);
    g_valueDB->m_registry.RegisterFloat("Point Scalar", g_pitchCurveGroup, CB3SoundDoppler::garPointScalar, g_trafficCfgPath, 0.0f, 0.0f, 4, 0);
    g_valueDB->m_registry.RegisterFloat("Base Pitch", g_pitchCurveGroup, CB3SoundDoppler::garBasePitch, g_trafficCfgPath, 0.0f, 0.0f, 4, 0);
    if (g_trafficSoundMonitorId == -1)
        g_trafficSoundMonitorId = 0;
}

// ==== data this file owns (values and order from the XBE) ====
extern const char *g_trafficCfgPath;
extern const char *g_trafficGroup;
extern const char *g_trafficGroupLarge;
extern const char *g_trafficGroupSmall;
extern const char *g_boostCfgPath;
extern const char *g_boostGroup;
extern const char *g_pitchCurveGroup;
extern int g_trafficSoundMonitorId;
