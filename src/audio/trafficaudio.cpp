// The sounds of one traffic car that drives by the player (CAmbientSlot): engine, horn, the squeaks and rails of a train. Its
// whoosh is in ambientvoice.cpp, the sixteen slots together in ambientslots.cpp, crashed cars that slide in wreckloops.cpp.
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
#include "game/gameobj.h"

// ---- The noise of the wrecks ----
#include <stdio.h>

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

// Tuning tables of CSoundCurve::EvalPitch (soundcurve.cpp).
extern float g_pitchCurveGainA[4];      // 0x0047A034
extern float g_pitchCurveGainB[4];      // 0x0047A044
extern float g_dopplerPointDistances[4];      // 0x0047A054 distances, not speeds: 50, 2.5, -2.5 and -50



// The slot must stay the first parameter: the order of the parameters decides the caller's registers.
void AssignAmbientSlot(CAmbientSlot *slot, CB3TrafficVehicle *driver, int carId, int racer);
CgsID NextHornSoundId(bool high, CAmbientSlots *state);

int g_activeTrains = 0;                            // 0x004A1DC8
bool g_ambTuningRegistered = false;                      // 0x004A1DCC
// The tuning of the train and its rails, registered by CAmbientSlot::InitTuning. 0x3EC294-0x3EC2D0 stand in the game's order: the
// compiler lays them out as defined.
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
    c->m_nearGain = kPoint35;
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
