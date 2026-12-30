// Track (world) audio: crash, scrape and prop sounds, the crash streams and the loops that run while a car crashes.
// The object is g_trackAudio (0x0040F270, audio/trackaudio.h). A cue has a window of two strengths of the hit (min and max)
// with a volume and a pitch at each end: weaker hits than min are silent, and the harder the hit, the more the sound goes
// towards the second volume and pitch. A counter keeps the cue from starting again too soon.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "physics/cardamage.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/inobject.h"
#include "core/rdataconst.h"
#include "audio/trackaudio.h"
#include "audio/audiogame.h"
#include "audio/soundmgr.h"
#include "audio/sfxplayer.h"
#include "core/conv.h"
#include <string.h>
#include <stdio.h>
#include "cg1/cgsid.h"
#include "world/entitymgr.h"
#include "game/racers.h"
#include "game/b3game.h"
#include "core/matrix.h"
#include "core/maths.h"
#include "cg1/audioengine.h"
#include "app/feloadtask.h"

#include "core/valuedb.h"

#include "core/random.h"                 // CRandom::Int (0x14F690's in-line steps on the pair at +0x520)
#include "audio/carscrape.h"
#include "race/playerflow.h"
#include "vehicle/looseobjects.h"       // CCollidingBody

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
const float krCueMinImpulse     = 3.0f;
const float krSoundRange40      = 40.0f;
const CgsID kAirRamSound = 0x4ED677740EA40000ui64;  // "AIRRAM", 0x0039CB28
const CgsID kCrashHornSound = 0xA3A389300F680000ui64;  // generic bank: +0x84C, "P1HORN", 0x0039CB30
const CgsID kRadiatorSteamSound = 0xB929D7BEAFAEFA00ui64;  // 0x0039CB38
const CgsID kAtmosSound = 0x506B883E31600000ui64;  // crash bank -> +0x848, "ATMOS", 0x0039CB40
const CgsID kCreakSound = 0x5BBD7A38F6600000ui64;  // crash bank -> +0x844, "CREAK", 0x0039CB48
const CgsID kCarFireSound = 0x6BF0BC91E1000000ui64;  // crash bank -> +0x858, "FIRE", 0x0039CB50
const CgsID kKerbBounceSound = 0x8ACA4A6DD9FD3040ui64;  // 0x0039CB58
const CgsID kHeartSound = 0x76F072305A000000ui64;  // crash bank -> +0x85C, "HEART", 0x0039CB60
const CgsID kImpactWorldSound = 0x7DFA26669FBC1200ui64;  // 0x0039CB68
const CgsID kImpactFatalSound = 0x7DFA266635D86140ui64;  // 0x0039CB70
const CgsID kImpactNudgeSound = 0x7DFA266669AA26C0ui64;  // 0x0039CB78
const CgsID kGlassDebrisSound = 0x72231F8981A32F40ui64;  // crash bank, looped -> +0x854, the falling glass, 0x0039CB80
const CgsID kGlassFrontSound = 0x72231F8BBB3BDC00ui64;  // 0x0039CB88
const CgsID kGlassSidesSound = 0x72231F97E86ADBC0ui64;  // 0x0039CB90
const CgsID kGlassWindscreenSound = 0x72231F9BBA8081C0ui64;  // 0x0039CB98
const CgsID kLoudExplosionSound = 0x684B27D360000000ui64;  // the louder and the quieter cue are the same sound; the game has the id twice, 0x0039CBA0
const CgsID kQuietExplosionSound = 0x684B27D360000000ui64;  // 0x0039CBA8
const CgsID kLargeDeformSound = 0x5950A10FD8618A40ui64;  // 0x0039CBB0
const CgsID kSmallDeformSound = 0x5950A10FD8889A40ui64;  // 0x0039CBB8
const CgsID kLargeRemoveSound = 0x5950A10FD86F3640ui64;  // 0x0039CBC0
const CgsID kSmallRemoveSound = 0x5950A10FD8964640ui64;  // 0x0039CBC8
const CgsID kLargeBodyPartSound = 0x5950A10FD86D9380ui64;  // 0x0039CBD0
const CgsID kSmallBodyPartSound = 0x5950A10FD894A380ui64;  // 0x0039CBD8
const CgsID kLooseWheelSound = 0x5950A10FDA1B4380ui64;  // 0x0039CBE0
extern const CgsID kCarAlarm = 0x5950493B04D7AF00ui64;  // "CARALARMLP", 0x0039CBE8 (read by 0x151EC0 in caralarms.cpp)
const float krTrackHalf         = 0.5f;
const float krVolumeStep        = 0.01f;
const float krAlarmMinSpeed        = 15.0f;
const float krTrackThree        = 3.0f;
extern const float g_k39CC00    = 0.85f;                 // 0x0039CC00 (the copy all code reads)
#define krCrashEventVolumeShare g_k39CC00
const float krSoundRange50      = 50.0f;
const float krCarAlarmVolume    = 0.55f;
// In a crash event the track's sounds carry about three times as far, but are a little quieter.
static __forceinline float CrashEventVolume(float volume) { return volume * krCrashEventVolumeShare; }
static const CgsID kCratePayloadSounds[17] = {
    SOUND_WOODENBOXH13, SOUND_WOODENBOXH13,
    0x0000000000000000ui64, SOUND_WOODENBOXH13,
    SOUND_WOODENBOXH13, SOUND_WOODENBOXH13,
    SOUND_WOODENBOXH13, SOUND_METALBOXHT13,
    SOUND_WOODENBOXH13, SOUND_MTLBARRIER13,
    SOUND_CONTAINERH, SOUND_CONTAINERH,
    SOUND_CONTAINERH, SOUND_WOODENBOXH13,
    SOUND_WOODENBOXH13, SOUND_WOODENBOXH13,
    SOUND_WOODENBOXH13,
};   // 0x0039CC10
static const CgsID kBarrelPayloadSounds[17] = {
    SOUND_OILDRUMHIT, SOUND_OILDRUMHIT,
    0x0000000000000000ui64, SOUND_METALBOXHT13,
    SOUND_OILDRUMHIT, SOUND_OILDRUMHIT,
    0x0000000000000000ui64, SOUND_OILDRUMHIT,
    SOUND_OILDRUMHIT, SOUND_OILDRUMHIT,
    SOUND_OILDRUMHIT, SOUND_OILDRUMHIT,
    SOUND_OILDRUMHIT, SOUND_OILDRUMHIT,
    SOUND_OILDRUMHIT, SOUND_OILDRUMHIT,
    SOUND_OILDRUMHIT,
};   // 0x0039CC98
static const CgsID kBoatPayloadSounds[17] = {
    SOUND_BOATPAYHIT, SOUND_BOATPAYHIT,
    SOUND_BOATPAYHIT, 0x0000000000000000ui64,
    0x0000000000000000ui64, SOUND_BOATPAYHIT,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, SOUND_BOATPAYHIT,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64,
};   // 0x0039CD20
static const CgsID kLogPayloadSounds[17] = {
    0x0000000000000000ui64, 0x0000000000000000ui64,
    SOUND_WOODLOGHIT, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    SOUND_WOODLOGHIT, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64,
};   // 0x0039CDA8
static const CgsID kHayBalePayloadSounds[17] = {
    0x0000000000000000ui64, 0x0000000000000000ui64,
    SOUND_HAYBALEHIT, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    SOUND_HAYBALEHIT, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64,
};   // 0x0039CE30
static const CgsID kHayDrumPayloadSounds[17] = {
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64,
};   // 0x0039CEB8
static const CgsID kCableDrumPayloadSounds[17] = {
    SOUND_BARRIERHIT13, SOUND_CABLEDRUMH,
    0x0000000000000000ui64, SOUND_CABLEDRUMH,
    SOUND_CABLEDRUMH, 0x0000000000000000ui64,
    0x0000000000000000ui64, SOUND_CABLEDRUMH,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    SOUND_CABLEDRUMH, SOUND_CABLEDRUMH,
    SOUND_CABLEDRUMH, SOUND_WOODENBOXH13,
    SOUND_WOODENBOXH13, SOUND_WOODENBOXH13,
    SOUND_CABLEDRUMH,
};   // 0x0039CF40
static const CgsID kContainerPayloadSounds[17] = {
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, SOUND_CONTAINERH,
    SOUND_CONTAINERH, SOUND_CONTAINERH,
    0x0000000000000000ui64, SOUND_CONTAINERH,
    SOUND_METALBOXHT13, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, SOUND_OILDRUMHIT,
    SOUND_OILDRUMHIT, SOUND_OILDRUMHIT,
    SOUND_CONTAINERH,
};   // 0x0039CFC8
const float krCrashStreamFront  = 0.71f;
const float krCrashStreamRear   = 0.6f;
const float krCrashStreamCentre = 0.0f;
const float krCrashStreamSub    = 0.35f;
const float krPropMixFrontLeft  = 0.63f;
const float krPropMixFrontRight = 0.63f;
const float krPropMixCentre     = 0.31f;
const float krPropMixSub        = 0.5f;
const float krPropMixRearLeft   = 0.42f;
extern const float g_k39D074    = 0.42f;                 // 0x0039D074 (the copy all code reads)
#define krPropMixRearRight g_k39D074
const float krNearMixFrontLeft  = 0.8f;
const float krNearMixFrontRight = 0.8f;
const float krNearMixCentre     = 1.0f;
const float krNearMixSub        = 0.7f;
const float krNearMixRearLeft   = 1.0f;
const float krNearMixRearRight  = 1.0f;
const float krFullMixLevel      = 1.0f;

const float krFullMixFrontLeft = krFullMixLevel;                        // 0x005A87F8 1 six levels of a mix that nothing reads
const float krFullMixFrontRight = krFullMixLevel;                       // 0x005A8828 1
const float krTrackDefaultMixMidInPixels = krFullMixLevel;              // 0x005A8810 1
const float krFullMixLow = krFullMixLevel;                              // 0x005A87EC 1
const float krOpenMixRearLeft = krFullMixLevel;                         // 0x005A87E4 1
const float krFullMixRightRear = krFullMixLevel;                        // 0x005A880C 1

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants405(float r) { return r * krTrackHalf + r * krTrackThree + r * krCarAlarmVolume; }

// The file's own values. They stay in front of the code: that puts their strings where the game has them.
const char *g_soundCrashCfg = "../export/ValueDB/Sound/Crash.cfg"; // 0x003EC328 (nothing reads it)
const char *g_payloadSoundCfg = "../export/ValueDB/Sound/Payload.cfg"; // 0x003EC32C
// Groups of crash sound tunables; nothing reads these 22, the code names its groups itself.
const char *g_soundCrashGroups[22] = {                   // 0x003EC330
    "Sound", "Sound/Scrape/Low", "Sound/Scrape/High", "Sound/Scrape", "Sound/Crash", "Sound/Component/Glass",
    "Sound/Component/Large/Deform", "Sound/Component/Small/Deform", "Sound/Component/Large/Remove", "Sound/Component/Small/Remove",
    "Sound/World/Nudge", "Sound/Traffic/World", "Sound/Car/Nudge", "Sound/World/Crash", "Sound/Car/Crash",
    "Sound/Prop/BodyPart/Large", "Sound/Prop/BodyPart/Small", "Sound/Prop/BodyPart/Wheel",
    "Sound/Particulate Glass/", "Sound/Kerb/", "Sound/Crash Extra/", "Sound/Explosion/",
};
const char *g_propConeGroup = "Sound/Prop/Cone/";   // 0x003EC388
const char *g_propCardBoxGroup = "Sound/Prop/Card Box/"; // 0x003EC38C
const char *g_propMetalBoxGroup = "Sound/Prop/Metal Box/"; // 0x003EC390
const char *g_propWoodBoxGroup = "Sound/Prop/Woodbox/"; // 0x003EC394
const char *g_propSignpostGroup = "Sound/Prop/Signpost/"; // 0x003EC398
const char *g_propBarrierGroup = "Sound/Prop/Barrier/"; // 0x003EC39C
const char *g_propMetalBarrierGroup = "Sound/Prop/Metal Barrier/"; // 0x003EC3A0
const char *g_payloadBarrelGroup = "Sound/Prop/Barrel/";     // 0x003EC3A4
const char *g_payloadCrateGroup = "Sound/Prop/Crate/";      // 0x003EC3A8
const char *g_payloadBoatGroup = "Sound/Prop/Boat/";       // 0x003EC3AC
const char *g_payloadHayBaleGroup = "Sound/Prop/Hay Bale/";   // 0x003EC3B0
const char *g_payloadHayDrumGroup = "Sound/Prop/Hay Drum/";   // 0x003EC3B4
const char *g_payloadCableDrumGroup = "Sound/Prop/Cable Drum/"; // 0x003EC3B8
const char *g_payloadContainerGroup = "Sound/Prop/Container/";  // 0x003EC3BC
const char *g_payloadLogGroup = "Sound/Prop/Log/";        // 0x003EC3C0
const char *g_soundCrashStreamGroup = "Sound/Crash Stream/"; // 0x003EC3C4 (nothing reads it)
const char *g_crash3StreamName = "crash3.rws";        // 0x003EC3C8
float g_crashSoundTuning[14] = {                         // 0x003EC3CC (nothing reads them)
    1.0f, 7.0f, 15.0f, 0.8f, 7.0f, 35.0f, 2.0f, 0.01f, 0.99f, 0.01f, 15.0f, 0.01f, 0.3f, 0.5f,
};
unsigned int g_hornOdds = 12;                         // 0x003EC404 the horn sticks in one crash of 12
float g_hornLoopVolume = 0.48f;                             // 0x003EC408 volume of the horn that sticks after a crash
float g_radiatorSteamVolume = 0.4f;                              // 0x003EC40C volume of the radiator's steam
float g_carFireVolume = 0.8f;                              // 0x003EC410 volume of the burning car
float g_trackAudioConeCos = 0.17364818f;                 // 0x003EC414
float g_crashStreamScale = 0.7f;                              // 0x003EC418
float g_crashStreamScaleStart = 2.0f;                              // 0x003EC41C
float g_audio3EC420 = 1.0f;                              // 0x003EC420 (nothing reads it)
float g_sfxGainCScale = 0.3f;                            // 0x003EC424
int g_audio3EC428 = 1;                                   // 0x003EC428 (nothing reads it)
int g_crashSoundMonitorId = -1;                                  // 0x003EC42C

// FUNCTION: 0x0014a6a0
// Virtual slot 4 of the sound manager (vtable 0x3AD174).
void CSoundMgr::DisableEffects()
{
    m_effectsOn = false;
}

extern float g_breakerRandScale;        // 0x0054F46C (fx/fxtypes.h)

extern float g_breakerRandScale;        // 0x0054F46C (fx/fxtypes.h)

// FUNCTION: 0x0014a6b0
// A random factor around 1: 1 +- amount.
// Must step the generator through an `int *`: the callers then read params.m_sound again after the call, as in the game.
float CTrackAudio::Jitter(float amount)
{
    int *seed = &m_randA;
    seed[0] = (seed[0] << 16) + (seed[0] >> 16);
    seed[0] += seed[1];
    seed[1] += seed[0];
    // The game reads 0x54F46C here (the scale of CRandom::Float, from hudboostbar.cpp), not this file's krRandomIntToUnit.
    return (float)(unsigned)seed[0] * g_breakerRandScale * amount * 2.0f + 1.0f - amount;
}

// The CSoundParams of a loop that CTrackAudio keeps as plain bytes, and a voice slot under the type of audio/sfxplayer.h.
#define LOOP_PARAMS(bytes) ((CSoundParams *)(bytes))
#define SFX_VOICE(slot) (*(CSfxVoice **)&(slot))

extern int g_crashSoundMonitorId;               // 0x003EC42C set to 0 when still -1; nothing else reads it
extern const char *g_payloadBarrelGroup;   // 0x3EC3A4 (.data pointer to the value group name)
extern const char *g_payloadCrateGroup;   // 0x3EC3A8 (.data pointer to the value group name)
extern const char *g_payloadBoatGroup;   // 0x3EC3AC (.data pointer to the value group name)
extern const char *g_payloadHayBaleGroup;   // 0x3EC3B0 (.data pointer to the value group name)
extern const char *g_payloadHayDrumGroup;   // 0x3EC3B4 (.data pointer to the value group name)
extern const char *g_payloadCableDrumGroup;   // 0x3EC3B8 (.data pointer to the value group name)
extern const char *g_payloadContainerGroup;   // 0x3EC3BC (.data pointer to the value group name)
extern const char *g_payloadLogGroup;   // 0x3EC3C0 (.data pointer to the value group name)
extern const char *g_payloadSoundCfg;         // 0x003EC32C (.data pointer to the path of Sound/Payload.cfg)
extern float g_crashStreamScale;             // 0x003EC418 factor on the volume of the crash streams
extern float g_crashStreamScaleStart;             // 0x003EC41C (.data float 2.0) what LoadTuningDefaults sets it to

// FUNCTION: 0x0014a710
// Loads the track-audio block's tuning defaults (the strengths, volumes and pitches of the cues) and registers
// the Max/Min Impulse and Volume values of the eight kinds of load a truck can carry with the value database.
// The order of the stores must stay: it decides which register holds each constant.
void CTrackAudioPlace::LoadTuningDefaults()
{
    CTrackAudio *t = (CTrackAudio *)this;
    t->m_glassSidesMax = 0.4f;
    t->m_glassWindscreenMax = 0.6f;
    t->m_glassFrontMax = 0.015f;
    t->m_glassFrontMin = 0.01f;
    t->m_glassWindscreenMin = 0.04f;
    t->m_glassFrontMaxVolume = 0.8f;
    t->m_glassFrontMinVolume = 0.5f;
    t->m_glassWindscreenMaxVolume = 1.0f;
    t->m_glassWindscreenMinVolume = 0.8f;
    t->m_glassSidesMaxVolume = 1.0f;
    t->m_glassSidesMinVolume = 0.8f;
    t->m_glassSidesMin = 0.02f;
    t->m_glassFrontMaxPitch = 1.2f;
    t->m_glassFrontMinPitch = 0.8f;
    t->m_glassWindscreenMinPitch = 0.8f;
    t->m_glassWindscreenMaxPitch = 1.3f;
    t->m_largeDeform.min = 0.035f;
    t->m_largeDeform.max = 0.4f;
    t->m_glassSidesMaxPitch = 1.2f;
    t->m_glassSidesMinPitch = 0.8f;
    t->m_largeDeform.minPitch = 0.7f;
    t->m_largeDeform.maxPitch = 1.2f;
    t->m_largeDeform.minVolume = 0.8f;
    t->m_largeDeform.maxVolume = 1.0f;

    t->m_largeRemove.min = 99.0f;
    t->m_largeRemove.max = 1e+02f;
    t->m_largeRemove.minVolume = 0.12f;
    t->m_largeRemove.maxVolume = 0.12f;
    t->m_largeRemove.minPitch = 0.8f;
    t->m_largeRemove.maxPitch = 1.2f;

    t->m_smallDeform.min = 0.05f;
    t->m_smallDeform.max = 0.3f;
    t->m_smallDeform.minVolume = 0.6f;
    t->m_smallDeform.minPitch = 0.8f;
    t->m_smallDeform.maxPitch = 1.2f;
    t->m_smallDeform.maxVolume = 1.0f;

    t->m_smallRemove.min = 99.0f;
    t->m_smallRemove.max = 1e+02f;
    t->m_smallRemove.minPitch = 0.8f;
    t->m_smallRemove.maxPitch = 1.2f;
    t->m_smallRemove.minVolume = 0.5f;
    t->m_smallRemove.maxVolume = 0.5f;

    t->m_worldNudge.min = 6.0f;
    t->m_worldNudge.max = 22.0f;
    t->m_worldNudge.minPitch = 0.8f;
    t->m_worldNudge.maxPitch = 1.1f;
    t->m_worldNudge.minVolume = 0.2f;
    t->m_worldNudge.maxVolume = 0.6f;

    t->m_worldCrash.min = 2.0f;
    t->m_worldCrash.max = 1e+01f;
    t->m_worldCrash.minPitch = 0.9f;
    t->m_worldCrash.maxPitch = 1.3f;
    t->m_worldCrash.minVolume = 0.8f;
    t->m_worldCrash.maxVolume = 1.0f;

    t->m_carNudge.min = 7e+02f;
    t->m_carNudge.max = 4e+03f;
    t->m_carNudge.minVolume = 0.25f;
    t->m_carNudge.maxPitch = 1.1f;
    t->m_carNudge.minPitch = 0.7f;
    t->m_carNudge.maxVolume = 0.8f;

    t->m_carCrash.min = 1e+02f;
    t->m_carCrash.max = 5e+03f;
    t->m_carCrash.maxPitch = 1.05f;
    t->m_carCrash.minVolume = 0.3f;
    t->m_carCrash.minPitch = 0.75f;
    t->m_carCrash.maxVolume = 1.0f;
    t->m_crashCopyPitchA = 0.67f;
    t->m_crashCopyPitchB = krCarAlarmVolume;

    t->m_largeBodyPart.min = 8e+02f;
    t->m_largeBodyPart.max = 1.5e+03f;
    t->m_largeBodyPart.maxPitch = 1.1f;
    t->m_largeBodyPart.minVolume = 0.2f;
    t->m_largeBodyPart.minPitch = 0.8f;
    t->m_largeBodyPart.maxVolume = 1.0f;
    t->m_largeBodyPart.worldVolume = 0.7f;
    t->m_largeBodyPart.objectVolume = 0.5f;

    t->m_smallBodyPart.min = 8e+02f;
    t->m_smallBodyPart.max = 5e+03f;
    t->m_smallBodyPart.maxPitch = 1.1f;
    t->m_smallBodyPart.minVolume = 0.2f;
    t->m_smallBodyPart.minPitch = 0.8f;
    t->m_smallBodyPart.maxVolume = 1.0f;
    t->m_smallBodyPart.worldVolume = 0.7f;
    t->m_smallBodyPart.objectVolume = 0.5f;

    t->m_looseWheel.min = 1e+03f;
    t->m_looseWheel.max = 2.5e+03f;
    t->m_looseWheel.minVolume = 0.7f;
    t->m_looseWheel.maxVolume = 1.0f;
    t->m_looseWheel.minPitch = 0.8f;
    t->m_looseWheel.maxPitch = 1.2f;
    t->m_looseWheel.worldVolume = 1.0f;
    t->m_looseWheel.objectVolume = 1.0f;

    // The ids are stored in halves, the low one first.
#define SET_PROP_SOUND(prop, low, high, volume) \
    t->m_propSounds[prop].minImpulse = 5e+02f; \
    t->m_propSounds[prop].maxImpulse = 1e+03f; \
    t->m_propSounds[prop].minVolume = 0.0f; \
    t->m_propSounds[prop].maxVolume = volume; \
    ((unsigned *)&t->m_propSounds[prop].id)[0] = low; \
    ((unsigned *)&t->m_propSounds[prop].id)[1] = high;
    SET_PROP_SOUND(PROPSOUND_CONE, 0x65F9FEE6u, 0xBEADD709u, 0.75f)
    SET_PROP_SOUND(PROPSOUND_WOOD_BOX, 0xACFD55A6u, 0xCFC16BCBu, 1.0f)
    SET_PROP_SOUND(PROPSOUND_METAL_BOX, 0x385610A6u, 0x941C524Fu, 0.0f)
    SET_PROP_SOUND(PROPSOUND_BARRIER, 0x54C18AA6u, 0x537E9066u, 1.0f)
    SET_PROP_SOUND(PROPSOUND_METAL_BARRIER, 0x4DB8A626u, 0x9643AE7Du, 1.0f)
    SET_PROP_SOUND(PROPSOUND_SIGNPOST, 0xB177D0A6u, 0xB7923A54u, 1.0f)
    SET_PROP_SOUND(PROPSOUND_CARD_BOX, 0xEDE1FA6u, 0x595059AFu, 0.75f)
#undef SET_PROP_SOUND

    t->m_glassDebrisMaxVolume = 0.38f;
    t->m_glassDebrisFadeIn = 0.0035f;
    t->m_glassDebrisDecay = 0.7f;
    t->m_glassDebrisFadeOut = 0.04f;
    t->m_unusedCueWindow.min = 15.0f;
    t->m_unusedCueWindow.max = 8e+01f;
    t->m_unusedCueWindow.minVolume = 0.5f;
    t->m_unusedCueWindow.maxVolume = 0.75f;
    t->m_unusedCueWindow.minPitch = 0.9f;
    t->m_unusedCueWindow.maxPitch = 1.1f;
    t->m_trafficWorldHit.min = 5e+03f;
    t->m_trafficWorldHit.max = 1e+04f;
    t->m_trafficWorldHit.minPitch = 0.7f;
    t->m_trafficWorldHit.maxPitch = 1.2f;
    t->m_trafficWorldHit.minVolume = 0.8f;
    t->m_trafficWorldHit.maxVolume = 1.0f;
    t->m_propVolumeSpread = 0.25f;
    t->m_bankLoading = false;
    t->m_airRamMinVolume = 1.0f;
    t->m_airRamMaxVolume = 1.0f;
    t->m_594 = 5e+02f;
    g_crashStreamScale = g_crashStreamScaleStart;
#define REGISTER_PAYLOAD(group, payload) \
    g_valueDB->m_registry.RegisterFloat("Max Impulse", group, &t->m_payloads[payload].maxImpulse, g_payloadSoundCfg, 0.0f, 0.0f, 0, 0); \
    g_valueDB->m_registry.RegisterFloat("Min Impulse", group, &t->m_payloads[payload].minImpulse, g_payloadSoundCfg, 0.0f, 0.0f, 0, 0); \
    g_valueDB->m_registry.RegisterFloat("Max Volume", group, &t->m_payloads[payload].maxVolume, g_payloadSoundCfg, 0.0f, 0.0f, 0, 0); \
    g_valueDB->m_registry.RegisterFloat("Min Volume", group, &t->m_payloads[payload].minVolume, g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    REGISTER_PAYLOAD(g_payloadBarrelGroup, PAYLOAD_BARREL)
    REGISTER_PAYLOAD(g_payloadCrateGroup, PAYLOAD_CRATE)
    REGISTER_PAYLOAD(g_payloadBoatGroup, PAYLOAD_BOAT)
    REGISTER_PAYLOAD(g_payloadHayBaleGroup, PAYLOAD_HAY_BALE)
    REGISTER_PAYLOAD(g_payloadHayDrumGroup, PAYLOAD_HAY_DRUM)
    REGISTER_PAYLOAD(g_payloadCableDrumGroup, PAYLOAD_CABLE_DRUM)
    REGISTER_PAYLOAD(g_payloadContainerGroup, PAYLOAD_CONTAINER)
    REGISTER_PAYLOAD(g_payloadLogGroup, PAYLOAD_LOG)
#undef REGISTER_PAYLOAD
}

// FUNCTION: 0x0014b3d0
// Sets the track audio block to its start-up state: clears the voices and flags, loads the default
// strengths and volumes of the cue windows and the tuning of the two layers of the scraping loops.
// The order of the 0x528-0x574 stores must stay: it decides which registers hold the constants.
void CTrackAudioPlace::Init()
{
    CTrackAudio *t = (CTrackAudio *)this;
    t->m_7c8 = t->m_7c4 = 0.0f;
    t->m_unusedCooldown = 0;
    t->m_glassCooldown = 0;
    t->m_carHitCooldown = 0;
    t->m_glassFrontCooldown = 0;
    t->m_glassSidesCooldown = 0;
    t->m_glassWindscreenCooldown = 0;
    t->m_largePartCooldown = 0;
    t->m_smallPartCooldown = 0;
    t->m_largeBodyPartCooldown = 0;
    t->m_smallBodyPartCooldown = 0;
    for (int k = 0; k < 8; k++)         // must stay a byte loop: two int stores share a register with the zeros around them
        t->m_propCooldown[k] = 0;
    for (int i = 0; i < 6; ++i) {
        t->m_loops[i].m_sounds[1] = t->m_loops[i].m_sounds[0] = 0;
    }
    t->m_loopPitchEndSpeed[1] = 55.0f;
    t->m_loopPitchStartSpeed[1] = 2.5f;
    t->m_loopPitchMax[1] = 1.2f;
    t->m_loopPitchMin[1] = 1.0f;
    t->m_loopGainEndSpeed[1] = 15.0f;
    t->m_loopGainStartSpeed[1] = 5.5f;
    t->m_loopGainMax[1] = 0.2f;
    t->m_loopGainMin[1] = 0.0f;
    t->m_loopNormalGain[1] = 1.0f;
    t->m_loopCrashGain[1] = 1.0f;
    t->m_loopPitchEndSpeed[0] = 50.0f;
    t->m_loopPitchStartSpeed[0] = 2.0f;
    t->m_loopPitchMax[0] = 0.9f;
    t->m_loopPitchMin[0] = 0.6f;
    t->m_loopGainEndSpeed[0] = 20.0f;
    t->m_loopGainStartSpeed[0] = 4.0f;
    t->m_loopGainMax[0] = 0.5f;
    t->m_loopGainMin[0] = 0.0f;
    t->m_loopNormalGain[0] = 0.9f;
    t->m_loopCrashGain[0] = 1.0f;
    t->m_crashStreamVolume = 1.0f;
    t->m_crashModeStreamVolume = 0.85f;
    t->m_crash3StreamVolume = g_sfxGainCScale;
    t->m_crashStream = 0;
    t->m_crashStreamStarted = false;
    t->m_crash3Stream = 0;
    t->m_crash3StreamPending = false;
    t->m_8e3 = false;
    t->m_heartbeatVoice = 0;
    LoadTuningDefaults();
    t->m_tuningRegistered = false;
    t->m_musicOn = false;
    t->m_prepareState = LOADSTEP_BEGIN;
    if (-1 == g_crashSoundMonitorId) {
        g_crashSoundMonitorId = 0;
    }
}
#define g_crashSceneActive IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80
extern const char *g_propConeGroup;    // 0x003EC388 "Sound/Prop/Cone/"
extern const char *g_propCardBoxGroup;    // 0x003EC38C "Sound/Prop/Card Box/"
extern const char *g_propMetalBoxGroup;    // 0x003EC390 "Sound/Prop/Metal Box/"
extern const char *g_propWoodBoxGroup;    // 0x003EC394 "Sound/Prop/Woodbox/"
extern const char *g_propSignpostGroup;    // 0x003EC398 "Sound/Prop/Signpost/"
extern const char *g_propBarrierGroup;    // 0x003EC39C "Sound/Prop/Barrier/"
extern const char *g_propMetalBarrierGroup;    // 0x003EC3A0 "Sound/Prop/Metal Barrier/"
extern const char *g_crash3StreamName;   // 0x003EC3C8 "crash3.rws"
extern const CgsID kCrashHornSound;       // 0x0039CB30 (generic bank: +0x84C, a car's horn)
extern const CgsID kCreakSound;       // 0x0039CB48 (crash bank -> +0x844)
extern const CgsID kAtmosSound;       // 0x0039CB40 (crash bank -> +0x848)
extern const CgsID kCarFireSound;       // 0x0039CB50 (crash bank -> +0x858)
extern const CgsID kHeartSound;       // 0x0039CB60 (crash bank -> +0x85C)
extern const CgsID kGlassDebrisSound;        // 0x0039CB80 (crash bank, looped -> +0x854, the falling glass)

// CVoiceList::CountOpening 0x1CC110, expanded inline in 0x14B600.
static __forceinline int TrkCountOpening(CVoiceList *list)
{
    int n = 0;
    for (CVoiceNode *v = list->m_head; v; v = v->m_next) {
        if (v->m_state == STREAMVOICE_OPENING)
            n++;
    }
    return n;
}

// The inlined voice stop of 0x14B600 (same shape as StopGlassDebris).
static __forceinline void TrkStopSfxVoice(CSfxVoice *v)
{
    if (v) {
        RwSoundPlay(v->sound, 0);
        RwSoundSetWave(v->sound, 0);
        v->active = false;
        v->startDelay = 0.0f;
        v->flags &= 1;
    }
}

// FUNCTION: 0x0014b600 Prepare
// Gets the world's sounds ready for an event (g_trackAudio, called until it returns true): the bank of crash sounds, how loud
// each kind of prop is on this track, the first crash stream, and in crash events crash3.rws.
bool CTrackAudioPlace::Prepare()
{
    CONV_STACK_THIS();
    CTrackAudio *t = (CTrackAudio *)this;
    switch (t->m_prepareState) {
    case LOADSTEP_BEGIN:
    case LOADSTEP_READY:
    case LOADSTEP_RELEASED: {
        // The bank of crash sounds: crash events have their own.
        if (!t->m_bank) {
            if (!t->m_bankLoading) {
                if (g_game.IsCrashMode()) {
                    strcpy(t->m_bankPath, "sound\\crashmod.awd");
                } else {
                    char path[0x100];
                    MakeSoundPath("g_crsh04", "sound\\", ".awd", path, SOUNDVARIANT_RANDOM);
                    strcpy(t->m_bankPath, path);
                }
            }
            t->m_bank = g_soundMgr.m_banks.Load(t->m_bankPath, 1, 0x2000);
            if (!t->m_bank) {
                t->m_bankLoading = true;
                return false;
            }
            t->m_bankLoading = false;
        }
        // How loud each kind of prop is on this track, from its own file.
        if (t->m_tuningRegistered) {
#define TRK_UNREG(prop) \
            UnregisterValue(&t->m_propSounds[prop].maxImpulse); UnregisterValue(&t->m_propSounds[prop].minImpulse); \
            UnregisterValue(&t->m_propSounds[prop].maxVolume); UnregisterValue(&t->m_propSounds[prop].minVolume);
            TRK_UNREG(PROPSOUND_CONE)
            TRK_UNREG(PROPSOUND_WOOD_BOX)
            TRK_UNREG(PROPSOUND_METAL_BOX)
            TRK_UNREG(PROPSOUND_BARRIER)
            TRK_UNREG(PROPSOUND_METAL_BARRIER)
            TRK_UNREG(PROPSOUND_SIGNPOST)
            TRK_UNREG(PROPSOUND_CARD_BOX)
#undef TRK_UNREG
            t->m_tuningRegistered = false;
        }
        char track[0x10];
        CgsIDToTrimmedString(*(const CgsID *)&g_raceState.trackIdLo, track);
        char *cfg = t->m_tuningPath;
        sprintf(cfg, "../export/ValueDB/Sound/Tracks/%s.cfg", track);
#define TRK_REG_GROUP(grp, prop) \
        g_valueDB->m_registry.RegisterFloat("Max Impulse", grp, &t->m_propSounds[prop].maxImpulse, cfg, 0.0f, 0.0f, 0, 0); \
        g_valueDB->m_registry.RegisterFloat("Min Impulse", grp, &t->m_propSounds[prop].minImpulse, cfg, 0.0f, 0.0f, 0, 0); \
        g_valueDB->m_registry.RegisterFloat("Max Volume", grp, &t->m_propSounds[prop].maxVolume, cfg, 0.0f, 0.0f, 0, 0); \
        g_valueDB->m_registry.RegisterFloat("Min Volume", grp, &t->m_propSounds[prop].minVolume, cfg, 0.0f, 0.0f, 0, 0);
        TRK_REG_GROUP(g_propConeGroup, PROPSOUND_CONE)
        TRK_REG_GROUP(g_propCardBoxGroup, PROPSOUND_CARD_BOX)
        TRK_REG_GROUP(g_propMetalBoxGroup, PROPSOUND_METAL_BOX)
        TRK_REG_GROUP(g_propWoodBoxGroup, PROPSOUND_WOOD_BOX)
        TRK_REG_GROUP(g_propSignpostGroup, PROPSOUND_SIGNPOST)
        TRK_REG_GROUP(g_propBarrierGroup, PROPSOUND_BARRIER)
        TRK_REG_GROUP(g_propMetalBarrierGroup, PROPSOUND_METAL_BARRIER)
#undef TRK_REG_GROUP
        t->m_tuningRegistered = true;
        t->SelectTrackIndex();
        // Nothing has sounded yet: the pauses between two cues are over.
        int *seed = &((CTrackAudio *)this)->m_randA;
        seed[1] = 0x02B9D6F8;
        seed[0] = (int)0xFD462907;
        // The game seeds the same pair twice. Must go through two pointers: the compiler drops the first pair otherwise.
        int *seed2 = &t->m_randA;
        seed2[1] = 0x00024B04;
        seed2[0] = (int)0xFFFDB4FB;
        t->m_unusedCooldown = 0;
        t->m_7c4 = 0.0f;
        t->m_glassCooldown = 0;
        t->m_7c8 = 0.0f;
        t->m_carHitCooldown = 0;
        t->m_glassFrontCooldown = 0;
        t->m_glassSidesCooldown = 0;
        t->m_glassWindscreenCooldown = 0;
        t->m_largePartCooldown = 0;
        t->m_smallPartCooldown = 0;
        t->m_largeBodyPartCooldown = 0;
        t->m_smallBodyPartCooldown = 0;
        t->m_crashCopyCooldown = 0;
        t->m_payloadCooldown = 0;
        for (int k = 0; k < 8; k++)
            t->m_propCooldown[k] = 0;
        // Find the sounds, and stop the voices and loops of the last event.
        t->m_hornSound = g_soundMgr.m_banks.FindSound(&kCrashHornSound, 0);
        t->m_creakSound = FindBankSound(t->m_bank, &kCreakSound, 0);
        t->m_atmosSound = FindBankSound(t->m_bank, &kAtmosSound, 0);
        t->m_carFireSound = FindBankSound(t->m_bank, &kCarFireSound, 0);
        t->m_heartSound = FindBankSound(t->m_bank, &kHeartSound, 0);
        TrkStopSfxVoice(SFX_VOICE(t->m_hornVoice));
        TrkStopSfxVoice(SFX_VOICE(t->m_radiatorSteamVoice));
        TrkStopSfxVoice(SFX_VOICE(t->m_unusedVoiceB));
        TrkStopSfxVoice(SFX_VOICE(t->m_unusedVoiceA));
        CVoice *airRam = t->m_airRamVoice;
        if (airRam && airRam->m_id == t->m_airRamVoiceId && airRam->IsPlaying())
            t->m_airRamVoice->Stop();
        TrkStopSfxVoice(SFX_VOICE(t->m_carFireVoice));
        TrkStopSfxVoice(SFX_VOICE(t->m_heartbeatVoice));
        t->m_airRamVoice = 0;
        t->m_hornVoice = 0;
        t->m_radiatorSteamVoice = 0;
        t->m_unusedVoiceB = 0;
        t->m_unusedVoiceA = 0;
        t->m_carFireVoice = 0;
        t->m_heartbeatVoice = 0;
        t->m_loopStarted = false;
        t->m_8d7 = false;
        for (int i = 0; i < 6; i++)
            ((CB3SoundScrape *)&t->m_loops[i])->Reset();
        t->m_glassDebrisSound = FindBankSound(t->m_bank, &kGlassDebrisSound, 1);
        TrkStopSfxVoice(SFX_VOICE(t->m_glassDebrisVoice));
        t->m_glassDebrisVoice = 0;
        // Name the recording for the first crash; there is none with two players on the screen, nor while a crash event is
        // in its opening flight (g_crashSceneActive).
        if (!g_crashSceneActive) {
            if (g_raceState.numLocal == 1) {
                CStreamVoice *s = t->m_crashStream;
                if (!s)
                    t->m_crashStream = ((CFeVoicePool *)&g_soundMgr.m_voicePool)->Acquire(0);
                else
                    s->Close();
                sprintf(t->m_crashStreamPath, "tracks\\crash%d.rws", t->m_crashStreamCount++ % 20 + 1);
                t->m_crashStreamFading = false;
                t->m_holdCrashStream = false;
            }
        } else {
            t->m_crashStream = 0;
        }
        unsigned char n = t->m_crashStreamCount;
        t->m_crashStreamStarted = false;
        t->m_crashStreamOpen = false;
        t->m_crash3StreamPending = false;
        t->m_8e3 = false;
        t->m_musicOn = false;
        t->m_clockNotNormal = false;
        t->m_crashStreamCount = n + 1;
        t->m_loadTime = g_worldTime;
        t->m_898 = 0.0f;
        t->m_heartbeatTime = 0.0f;
        t->m_heartbeatStarted = false;
        t->m_alarmTick = 0;
        t->m_numAlarms = 0;
        for (int i = 0; i < kMaxCarAlarms; i++) {
            t->m_alarmVoices[i] = 0;
            t->m_alarmCars[i] = 0;
        }
        t->m_prepareState = TRACKAUDIO_CRASH_STREAM;
    }
        // fall through
    case TRACKAUDIO_CRASH_STREAM:
        break;
    case TRACKAUDIO_OPEN_CRASH_STREAM:
        goto wait_stream;
    default:
        return true;
    }
    {
        CStageBase *cur = g_game.current;
        CB3StageLogic *mode = cur ? cur->mode : 0;
        if (!mode || !(mode->GetOfflineGameModeType() == OFFLINETYPE_CRASH || mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_TURNS ||
                       mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_COMPETITIVE || mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_COOPERATIVE)) {
            t->m_prepareState = LOADSTEP_READY;
            return true;
        }
        // A crash event, offline or online: a stream for crash3.rws.
        CStreamVoice *s = t->m_crash3Stream;
        if (s) {
            if (s->state != STREAMVOICE_STOPPING && s->state != STREAMVOICE_ENDED) {
                s->state = STREAMVOICE_STOPPING;
                RwStreamSetState(s->handle, RWSTREAM_STOP);
            }
            s->m_wasPlaying = 0;
            t->m_crash3Stream->Close();
        } else {
            t->m_crash3Stream = ((CFeVoicePool *)&g_soundMgr.m_voicePool)->Acquire(0);
        }
        t->GetTrackSoundDir(t->m_crash3StreamPath);
        strcat(t->m_crash3StreamPath, g_crash3StreamName);
        t->m_prepareState = TRACKAUDIO_OPEN_CRASH_STREAM;
    }
    // One stream opens at a time.
wait_stream:
    if (t->m_crash3Stream->state != STREAMVOICE_OPENING &&
        TrkCountOpening((CVoiceList *)&g_soundMgr.m_voicePool) != 0)
        return false;
    if (!((CFeStreamVoice *)t->m_crash3Stream)->Open(t->m_crash3StreamPath, 0, 4, 0))
        return false;
    t->m_crash3StreamPending = true;
    t->m_prepareState = LOADSTEP_READY;
    return true;
}

// FUNCTION: 0x0014c4e0
// Sets m_trackIndex, the track's place in the tables of the payload sounds, from the race's track id; the "_v1" and "_v2" of a
// track share one. us_, eu_ and AS_ are the regions. The tables have all c tracks first (0-9), then the m and p ones (10-16).
void CTrackAudio::SelectTrackIndex()
{
    CgsID trackId = *(CgsID *)&g_raceState.trackIdLo;
    if (trackId == CgsIDFromString("us_c1_v1") || trackId == CgsIDFromString("us_c1_v2")) {
        m_trackIndex = 0;
        return;
    }
    if (trackId == CgsIDFromString("us_c2_v1") || trackId == CgsIDFromString("us_c2_v2")) {
        m_trackIndex = 1;
        return;
    }
    if (trackId == CgsIDFromString("us_c3_v1") || trackId == CgsIDFromString("us_c3_v2")) {
        m_trackIndex = 2;
        return;
    }
    if (trackId == CgsIDFromString("us_m1_v1") || trackId == CgsIDFromString("us_m1_v2")) {
        m_trackIndex = 10;
        return;
    }
    if (trackId == CgsIDFromString("us_m2_v1") || trackId == CgsIDFromString("us_m2_v2")) {
        m_trackIndex = 11;
        return;
    }
    if (trackId == CgsIDFromString("us_p1_v1") || trackId == CgsIDFromString("us_p1_v2")) {
        m_trackIndex = 12;
        return;
    }
    if (trackId == CgsIDFromString("eu_c1_v1") || trackId == CgsIDFromString("eu_c1_v2")) {
        m_trackIndex = 3;
        return;
    }
    if (trackId == CgsIDFromString("eu_c2_v1") || trackId == CgsIDFromString("eu_c2_v2")) {
        m_trackIndex = 4;
        return;
    }
    if (trackId == CgsIDFromString("eu_c3_v1") || trackId == CgsIDFromString("eu_c3_v2")) {
        m_trackIndex = 5;
        return;
    }
    if (trackId == CgsIDFromString("eu_c4_v1") || trackId == CgsIDFromString("eu_c4_v2")) {
        m_trackIndex = 6;
        return;
    }
    if (trackId == CgsIDFromString("eu_m1_v1") || trackId == CgsIDFromString("eu_m1_v2")) {
        m_trackIndex = 13;
        return;
    }
    if (trackId == CgsIDFromString("eu_m2_v1") || trackId == CgsIDFromString("eu_m2_v2")) {
        m_trackIndex = 14;
        return;
    }
    if (trackId == CgsIDFromString("eu_p1_v1") || trackId == CgsIDFromString("eu_p1_v2")) {
        m_trackIndex = 15;
        return;
    }
    if (trackId == CgsIDFromString("AS_c1_v1") || trackId == CgsIDFromString("AS_c1_v2")) {
        m_trackIndex = 7;
        return;
    }
    if (trackId == CgsIDFromString("AS_c2_v1") || trackId == CgsIDFromString("AS_c2_v2")) {
        m_trackIndex = 8;
        return;
    }
    if (trackId == CgsIDFromString("AS_c3_v1") || trackId == CgsIDFromString("AS_c3_v2")) {
        m_trackIndex = 9;
        return;
    }
    if (trackId == CgsIDFromString("AS_m1_v1") || trackId == CgsIDFromString("AS_m1_v2")) {
        m_trackIndex = 16;
        return;
    }
}
#define g_clockState IN_OBJECT(g_world, 0x18, int *)  // 0x0060EA18 (+0x18 of the entity manager; 1 = running)

#define g_clockState IN_OBJECT(g_world, 0x18, int *)  // 0x0060EA18 (+0x18 of the entity manager; 1 = running)

// The listener matrix of a camera: the quaternion's rotation with the camera position as the
// translation row (ToMatrix leaves that row unset).
static inline CMatrix MakeListenerMatrix(const CQuat &q, const CVec4 &pos)
{
    // Must be assigned whole, then the translation row: a copy row by row loads all three rows before storing them.
    CMatrix m;
    m = q.ToMatrix();
    m.row[3] = pos;
    return m;
}

// A timer that counts down to zero.
static inline void Tick(unsigned char &t)
{
    if (t)
        t = t - 1;
}

// Must stay a wrapper: called straight from Update, CLayeredLoop::Start (0x152330) gets other registers.
static __forceinline void TrackLoopUpdate(CLayeredLoop *loop, bool active)
{
    loop->Update(active);
}

// FUNCTION: 0x0014c880
// Per-frame race audio update: ticks the retrigger counters, refreshes each local player's listener matrix, runs
// the alarm and loop sounds, and works out whether the crash streams and the scraping loops are active. They are while a
// local player is crashing (the byte at racer +0x18FA), except in a Road Rage (type 3) once the car is wrecked for good:
// carHealth is used up, and the falling glass, the steam and the fire stop as well.
void CTrackAudio::Update()
{
    CStageBase *currentLink = g_game.current;
    bool active = false;
    bool roadRage = false;
    bool carWrecked = false;
    Tick(m_unusedCooldown);
    Tick(m_glassCooldown);
    Tick(m_carHitCooldown);
    Tick(m_worldHitCooldown);
    Tick(m_trafficHitCooldown);
    Tick(m_payloadCooldown);
    Tick(m_glassFrontCooldown);
    Tick(m_glassSidesCooldown);
    Tick(m_glassWindscreenCooldown);
    Tick(m_largePartCooldown);
    Tick(m_smallPartCooldown);
    Tick(m_largeBodyPartCooldown);
    Tick(m_smallBodyPartCooldown);
    Tick(m_crashCopyCooldown);
    Tick(m_looseWheelCooldown);
    Tick(m_propCooldown[0]);
    Tick(m_propCooldown[1]);
    Tick(m_propCooldown[2]);
    Tick(m_propCooldown[3]);
    Tick(m_propCooldown[4]);
    Tick(m_propCooldown[5]);
    Tick(m_propCooldown[6]);
    Tick(m_propCooldown[7]);
    if (currentLink) {
        CB3StageLogic *mode = g_game.current->mode;
        if (mode && mode->GetOfflineGameModeType() == OFFLINETYPE_ROAD_RAGE)
            roadRage = true;
    }
    for (int playerIdx = 0; playerIdx < g_raceState.numLocal; playerIdx++) {
        CRacer &racer = g_raceState.racerPool[playerIdx];
        if (racer.progress.crashing)
            active = true;
        if (roadRage && racer.progress.carHealth <= 0.0f) {
            active = false;
            carWrecked = true;
        }
        const CQuatPos &cameraPose = *(const CQuatPos *)g_playerFlows[playerIdx].m_pose.m_orientation;     // and its m_position
        m_listenerMatrix[playerIdx] = MakeListenerMatrix(cameraPose.rot, cameraPose.pos);
    }
    m_clockNotNormal = g_clockState != CLOCKSTATE_NORMAL;
    UpdateHornLoop();
    if (carWrecked) {
        ReleaseVoice(SFX_VOICE(m_glassDebrisVoice));
        ReleaseVoice(SFX_VOICE(m_radiatorSteamVoice));
        ReleaseVoice(SFX_VOICE(m_carFireVoice));
    } else {
        UpdateGlassDebris();
        UpdateRadiatorSteam();
        UpdateFireLoop();
    }
    PlayKerbBounces();
    UpdateCarAlarms();
    if (active) {
        if (g_raceState.numLocal == 1) {
            CVoice *voice = m_airRamVoice;
            if (voice && voice->m_id == m_airRamVoiceId && voice->IsPlaying()) {
                CSoundParams params;
                const CVec3f *carPos = (const CVec3f *)&g_raceState.racerPool[0].matrix[12];    // the position
                params.m_x = carPos->x;
                params.m_y = carPos->y;
                params.m_z = carPos->z;
                m_airRamVoice->SetParams(&params);
            } else {
                m_airRamVoice = 0;
            }
        }
    } else if (m_loopStarted) {
        m_loopStarted = false;
        m_hornSkipped = false;
    }
    for (int loopIdx = 0; loopIdx < 6; loopIdx++)
        TrackLoopUpdate(&m_loops[loopIdx], active);
    if (!active) {
        if (m_crashStreamPlaying)
            m_crashStreamPlaying = false;
    } else if (m_holdCrashStream) {
        active = false;
    }
    UpdateCrashStreams(active);
}

// Stops a crash stream: marks it stopping, releases it to the voice pool and forgets it.
static __forceinline void ReleaseStream(CStreamVoice *&slot)
{
    CStreamVoice *s = slot;
    if (s) {
        if (s->state != STREAMVOICE_STOPPING && s->state != STREAMVOICE_ENDED) {
            s->state = STREAMVOICE_STOPPING;
            RwStreamSetState(s->handle, RWSTREAM_STOP);
        }
        s->m_wasPlaying = 0;
        slot->Close();
        g_soundMgr.m_voicePool.Release(slot);
        slot = 0;
    }
}

// FUNCTION: 0x0014cdf0
// Releases the two crash streams.
void CTrackAudio::ReleaseCrashStreams()
{
    ReleaseStream(m_crashStream);
    ReleaseStream(m_crash3Stream);
}

// FUNCTION: 0x0014cec0
// Releases the track audio object g_trackAudio: fades the six layered loops out and forgets
// their voices (flags |= 4, fade times 0.1 s), unloads the bank of crash sounds, stops the car alarm voices.
// The two voices must be written out separately: a helper with a `CVoice *&` changes the order of the loads.
void CTrackAudioPlace::Release()
{
    CTrackAudio *track = (CTrackAudio *) this;
    {
        int layer = 0;
        while (layer < 6) {
            CVoice *voice = track->m_loops[layer].m_voices[0];
            if (voice) {
                voice->flags37 |= VOICEF_RELEASE;
                voice->m_fadeA = voice->m_fadeB = kTenth;
                track->m_loops[layer].m_voices[0] = 0;
            }
            voice = track->m_loops[layer].m_voices[1];
            if (voice) {
                voice->flags37 |= VOICEF_RELEASE;
                voice->m_fadeA = voice->m_fadeB = kTenth;
                track->m_loops[layer].m_voices[1] = 0;
            }
            track->m_loops[layer].m_sounds[0] = 0;
            track->m_loops[layer].m_sounds[1] = 0;
            layer++;
        }
    }
    if (track->m_bank) {
        g_soundMgr.m_banks.Unload(track->m_bank);
        track->m_bank = 0;
    }
    for (unsigned long slot = 0; slot < kMaxCarAlarms; ++slot) {
        CSfxVoice *alarm = (CSfxVoice *) track->m_alarmVoices[slot];
        if (alarm) {
            RwSoundPlay(alarm->sound, 0);
            RwSoundSetWave(alarm->sound, 0);
            alarm->active = false;
            alarm->startDelay = 0.0f;
            alarm->flags &= 1;
        }
        track->m_alarmVoices[slot] = 0;
        track->m_alarmCars[slot] = 0;
    }
    track->ReleaseCrashStreams();
    track->m_prepareState = LOADSTEP_RELEASED;
}

// Must stay a wrapper without an aligned object: StartCrashStream gets its `this` in another place otherwise.
static __forceinline void CallStartCrashStream(CTrackAudio *ta, const CVec4 *pos)
{
    ta->StartCrashStream(pos);
}

// Refreshes the scraping loop of a racer slot (position, the car's speed, volume, life). Nothing calls it.
static __forceinline void SetTrackLoop(CTrackAudio *ta, int slot, const CVec4 *pos, float speed, float volume)
{
    CLayeredLoop *loop = &ta->m_loops[slot];
    int life = loop->m_life;
    loop->m_value = speed;
    loop->m_volume = volume;
    *(int *)loop->pad34 = 0;
    *(CVec4 *)loop = *pos;
    if (life < 25)
        loop->m_life = life + 2;
    loop->m_trigger = true;
}

// FUNCTION: 0x0014d0f0
// The sounds of a racer's car that touches the world. A player's car keeps its scraping loop alive; then the cue of a
// crashed or a driving car. While the player crashes, the first touch also starts the crash stream, in a crash event only above
// 15 m/s; there a car that has used the ramp starts the heartbeat first, and makes no other sound in the first second of it.
// `strength` is the impulse of the hit; the cues get it as a change of speed, divided by the mass: a driving player's car ten
// times that, any other car half of it.
void CCarEntity::PlayWorldContact(CTrackAudio *audio, float strength)
{
    CONV_STACK(audio);
    CVec4 carPos = m_matrix->row[3];
    if (m_racer->progress.kind == RACERKIND_PLAYER) {
        CLayeredLoop *loop = &audio->m_loops[m_racer->progress.slot];
        int life = loop->m_life;
        // ONLY-MATCHING: volatile makes the compiler copy m_speed as a float, as the game does, not as an int.
        volatile float *value = &loop->m_value;
        value[0] = m_speed;
        loop->m_volume = 1.0f;
        *(int *)loop->pad34 = 0;
        *(CVec4 *)loop = carPos;
        if (life < 25)
            loop->m_life = life + 2;
        loop->m_trigger = true;
    }
    if (m_crashed) {
        if (m_racer->progress.kind == RACERKIND_PLAYER && audio->m_crashStreamOpen && !audio->m_crashStreamPlaying) {
            bool play = true;
            if (g_game.IsCrashMode()) {
                if (m_usedRamp) {
                    audio->StartHeartbeat();
                    if (g_worldTime - audio->m_heartbeatTime < 1.0f)
                        return;
                }
                play = m_touching && audio->m_playerSpeed > krAlarmMinSpeed;       // 15 m/s
            }
            if (play)
                CallStartCrashStream(audio, &carPos);
        }
        if (m_racer->progress.kind == RACERKIND_PLAYER)
            audio->PlayWorldCrash(&carPos, strength / m_mass, 0);
        else
            audio->PlayWorldCrash(&carPos, strength / m_mass * 0.5f, 0);
    } else {
        if (m_racer->progress.kind == RACERKIND_PLAYER)
            audio->PlayWorldNudge(&carPos, strength / m_mass * 10.0f);
        else
            audio->PlayWorldNudge(&carPos, strength / m_mass * 0.5f);
    }
}
extern float g_trackAudioConeCos;       // 0x003EC414 the listener cone of crash events: 80 degrees to each side
#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0

extern float g_trackAudioConeCos;       // 0x003EC414 the listener cone of crash events: 80 degrees to each side
#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0

// FUNCTION: 0x0014d2c0
// A traffic car hits the world: plays one of two impact sounds at the car, louder and at another pitch the harder the hit
// (car+0x194, in the window m_trafficWorldHit). The next one can come 20 to 39 frames later. In a crash event only what
// lies in front of a player's camera sounds, quieter but heard from farther away.
void CTrackAudio::PlayTrafficWorldHit(CCarEntity *car)
{
    if (m_clockNotNormal)
        return;
    if (m_trafficHitCooldown)
        return;
    float strength = car->m_hitStrength;
    if (m_trafficWorldHit.min > strength)
        return;
    CVec4 carPos = car->m_matrix->row[3];
    int *rng = &m_randA;
    rng[0] = (rng[0] << 16) + (rng[0] >> 16);
    rng[0] += rng[1];
    rng[1] += rng[0];
    unsigned retriggerRoll = (unsigned)rng[0] % 20;
    float blend = (strength - m_trafficWorldHit.min) / (m_trafficWorldHit.max - m_trafficWorldHit.min);
    m_trafficHitCooldown = (unsigned char)(retriggerRoll + 20);
    blend = ClampF(blend, 0.0f, 1.0f);
    float freqScale = (m_trafficWorldHit.maxPitch - m_trafficWorldHit.minPitch) * blend + m_trafficWorldHit.minPitch;
    CgsSoundParams params;
    params.m_x = carPos.x;
    params.m_y = carPos.y;
    params.m_z = carPos.z;
    params.m_pitch = 1.0f;
    params.m_volume = (m_trafficWorldHit.maxVolume - m_trafficWorldHit.minVolume) * blend + m_trafficWorldHit.minVolume;
    rng[0] = (rng[0] << 16) + (rng[0] >> 16);
    rng[0] += rng[1];
    rng[1] += rng[0];
    // Must be two calls, not one with a ?: argument.
    if ((unsigned)rng[0] % 10 < 5)
        params.m_sound = FindBankSound(m_bank, &kImpactWorldSound, 1);
    else
        params.m_sound = FindBankSound(m_bank, &kImpactNudgeSound, 1);
    float jit = Jitter(kTenth) * freqScale;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * jit;
    params.m_group = 3;
    if (g_game.IsCrashMode()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || IsInListenerCone(i, &carPos, g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 120.0f;
        params.m_volume = CrashEventVolume(params.m_volume);
    } else {
        params.m_maxDistance = krSoundRange40;
    }
    CVoice *voice = g_soundMgr.m_player.Play(&params);
    if (voice) {
        unsigned char full = 0xFF;
        voice->m_rwSound->m_priorityWeight = full;
        voice->m_rwSound->m_priority = full;
    }
}

// FUNCTION: 0x0014d580
// Breaks glass at the car: at random the sound of the windscreen or that of the side windows, each at its loudest (the
// windscreen's largest strength is above that of the sides too). Nothing sets m_glassCooldown: only the sounds' own hold them back.
void CTrackAudio::PlayGlassSideOrWindscreen(CCarEntity *car)
{
    if (m_glassCooldown == 0) {
        m_randA = (m_randA << 16) + (m_randA >> 16);
        m_randA += m_randB;
        m_randB += m_randA;
        if ((unsigned)m_randA % 10 < 5)
            PlayGlassWindscreen(&car->m_matrix->row[3], *(void **)&m_glassWindscreenMax, false);
        else
            PlayGlassSides(&car->m_matrix->row[3], *(void **)&m_glassWindscreenMax, false);
    }
}

#define g_player1Crashing IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA (the first racer's byte; stride 0x27E0)


#define g_player1Crashing IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA (the first racer's byte; stride 0x27E0)

// FUNCTION: 0x0014d5f0 ?PlayGlassFront@CTrackAudio@@QAEXPBUCVec4@@M_N@Z
// Breaking glass (sound 0x72231F8BBB3BDC00 "GLASSFRONT") at worldPos, only while a local player is crashing. `strength` lies in
// the window of the m_glassFront.. members. Unlike its twins 0x14D8A0/0x14DB50 it cannot be forced. The glass of an explosion
// belongs to another group of sounds (1) than that of a hit (3): g_streamGroupDefs has their volumes.
void CTrackAudio::PlayGlassFront(const CVec4 *worldPos, float strength, bool fromExplosion)
{
    if (m_clockNotNormal)
        return;
    bool anyCrashing = false;
    for (int i = 0; i < g_numLocalRacers; i++)
        anyCrashing = anyCrashing || (&g_player1Crashing)[i * 0x27E0];
    if (!anyCrashing)
        return;
    if (m_glassFrontCooldown)
        return;
    CSoundParams params;
    m_glassFrontCooldown = 30;
    CVec3f pos;
    pos.x = worldPos->x;
    pos.y = worldPos->y;
    pos.z = worldPos->z;
    params.m_pos = pos;
    float blend = (strength - m_glassFrontMin) / (m_glassFrontMax - m_glassFrontMin);
    blend = ClampF(blend, 0.0f, 1.0f);
    float volume = (m_glassFrontMaxVolume - m_glassFrontMinVolume) * blend + m_glassFrontMinVolume;
    float freqScale = (m_glassFrontMaxPitch - m_glassFrontMinPitch) * blend + m_glassFrontMinPitch;
    if (g_game.IsCrashMode()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || IsInListenerCone(i, worldPos, g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 45.0f;
        volume = CrashEventVolume(volume);
    } else {
        params.m_maxDistance = 15.0f;
    }
    params.m_volume = volume;
    params.m_pitch = 1.0f;
    params.m_sound = FindBankSound(m_bank, &kGlassFrontSound, 1);
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * freqScale;
    params.m_group = fromExplosion ? 1 : 3;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014d8a0
// The side windows break (sound 0x72231F97E86ADBC0 "GLASSSIDES", the m_glassSides.. members, cooldown 30 frames); twin of
// 0x14DB50. Only while a local player is crashing; `force` plays it in spite of the cooldown. `strengthBits` holds the bits of
// a float: the strength of the hit. In a crash event quieter but farther, and only when a player's camera faces pos.
void CTrackAudio::PlayGlassSides(const CVec4 *pos, void *strengthBits, bool force)
{
    float strength = *(float *)&strengthBits;
    if (m_clockNotNormal)
        return;
    bool anyCrashing = false;
    for (int i = 0; i < g_numLocalRacers; i++)
        anyCrashing = anyCrashing || (&g_player1Crashing)[i * 0x27E0];
    if (!anyCrashing)
        return;
    if (m_glassSidesCooldown && !force)
        return;
    CSoundParams params;
    m_glassSidesCooldown = 30;
    CVec3f p;
    p.x = pos->x;
    p.y = pos->y;
    p.z = pos->z;
    params.m_pos = p;
    float frac = (strength - m_glassSidesMin) / (m_glassSidesMax - m_glassSidesMin);
    frac = ClampF(frac, 0.0f, 1.0f);
    float volume = (m_glassSidesMaxVolume - m_glassSidesMinVolume) * frac + m_glassSidesMinVolume;
    float freqScale = (m_glassSidesMaxPitch - m_glassSidesMinPitch) * frac + m_glassSidesMinPitch;
    if (g_game.IsCrashMode()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || IsInListenerCone(i, pos, g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 45.0f;
        volume = CrashEventVolume(volume);
    } else {
        params.m_maxDistance = 15.0f;
    }
    params.m_volume = volume;
    params.m_pitch = 1.0f;
    params.m_sound = FindBankSound(m_bank, &kGlassSidesSound, 1);
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * freqScale;
    params.m_group = 3;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014db50
// The windscreen breaks at `pos` (sound 0x72231F9BBA8081C0 "GLASSWINDS"), only while a local player is crashing. `strengthBits`
// holds the bits of a float, the strength of the hit: volume and pitch follow it in the window of the m_glassWindscreen..
// members. In a crash event it is quieter but reaches farther, and only plays when a player's camera faces pos.
void CTrackAudio::PlayGlassWindscreen(const CVec4 *pos, void *strengthBits, bool forced)
{
    float strength = *(float *)&strengthBits;
    if (m_clockNotNormal)
        return;
    bool anyCrashing = false;
    for (int racer = 0; racer < g_numLocalRacers; racer++)
        anyCrashing = anyCrashing || (&g_player1Crashing)[racer * 0x27E0];
    if (!anyCrashing)
        return;
    if (m_glassWindscreenCooldown && !forced)
        return;
    CSoundParams params;
    m_glassWindscreenCooldown = 30;      // cooldown
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    float share = (strength - m_glassWindscreenMin) / (m_glassWindscreenMax - m_glassWindscreenMin);
    share = ClampF(share, 0.0f, 1.0f);
    float freqScale = (m_glassWindscreenMaxPitch - m_glassWindscreenMinPitch) * share + m_glassWindscreenMinPitch;
    float volume = (m_glassWindscreenMaxVolume - m_glassWindscreenMinVolume) * share + m_glassWindscreenMinVolume;
    if (g_game.IsCrashMode()) {
        bool inListenerCone = false;
        for (int racer = 0; racer < g_numLocalRacers; racer++)
            inListenerCone = inListenerCone || IsInListenerCone(racer, pos, g_trackAudioConeCos);
        if (!inListenerCone)
            return;
        params.m_maxDistance = 45.0f;
        volume = CrashEventVolume(volume);
    } else {
        params.m_maxDistance = 15.0f;
    }
    params.m_volume = volume;
    params.m_pitch = 1.0f;
    params.m_sound = FindBankSound(m_bank, &kGlassWindscreenSound, 1);
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * freqScale;
    params.m_group = 3;
    g_soundMgr.m_player.Play(&params);
}


static __forceinline float ImpactVolume(float impulse, const SImpactWindow &w)
{
    float frac = (impulse - w.minImpulse) / (w.maxImpulse - w.minImpulse);
    frac = ClampF(frac, 0.0f, 1.0f);
    return (w.maxVolume - w.minVolume) * frac + w.minVolume;
}
static __forceinline bool ListenerFaces(CTrackAudio *audio, int racer, const CVec4 *pos, float cosLimit)
{
    return audio->IsInListenerCone(racer, pos, cosLimit);
}

// FUNCTION: 0x0014ddf0
// Starts the impact sound of what a truck carries: the 64-bit id in the piece's record picks the sound table (indexed by
// the track, +0x8C1, set by SelectTrackIndex) and the impulse window (+0x730..+0x7AC: barrel, crate, boat, hay bale, ..)
// that gives the volume. Plays at the piece, jittered pitch; in a crash event only where a player's camera faces
// the piece, farther and quieter. For an unknown id the sound to look for is never set.
void CTrackAudio::PlayPayloadHit(CCarEntity *car, float impulse)
{
    CONV_STACK_ASM(car);
    // `car` is the loose piece, not a car.
    const SCarPayloadPart *rec = ((CLooseBodyPart *)car)->m_ownerCar->m_damage->payload->parts + ((CLooseBodyPart *)car)->m_partIndex;
    unsigned __int64 key = *(const unsigned __int64 *)rec;
    if (krCueMinImpulse > impulse || m_payloadCooldown)     // 3
        return;
    CgsID id;
    CSoundParams params;
    m_payloadCooldown = 4;
    CVec4 *pos = &car->m_matrix->row[3];
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    switch (key) {
    case SOUND_BOAT:
        id = kBoatPayloadSounds[m_trackIndex];
        params.m_volume = ImpactVolume(impulse, m_payloads[PAYLOAD_BOAT]);
        break;
    case SOUND_BARREL:
        id = kBarrelPayloadSounds[m_trackIndex];
        params.m_volume = ImpactVolume(impulse, m_payloads[PAYLOAD_BARREL]);
        break;
    case SOUND_CBLDRUM:
        id = kCableDrumPayloadSounds[m_trackIndex];
        params.m_volume = ImpactVolume(impulse, m_payloads[PAYLOAD_CABLE_DRUM]);
        break;
    case SOUND_CONTAINER:
        id = kContainerPayloadSounds[m_trackIndex];
        params.m_volume = ImpactVolume(impulse, m_payloads[PAYLOAD_CONTAINER]);
        break;
    case SOUND_CRATE1M:
        id = kCratePayloadSounds[m_trackIndex];
        params.m_volume = ImpactVolume(impulse, m_payloads[PAYLOAD_CRATE]);
        break;
    case SOUND_LOG:
        id = kLogPayloadSounds[m_trackIndex];
        if (m_payloads[PAYLOAD_LOG].minImpulse >= impulse)
            return;
        params.m_volume = ImpactVolume(impulse, m_payloads[PAYLOAD_LOG]);
        break;
    case SOUND_HAYBAIL2:
        id = kHayDrumPayloadSounds[m_trackIndex];
        params.m_volume = ImpactVolume(impulse, m_payloads[PAYLOAD_HAY_DRUM]);
        break;
    case SOUND_HAYBAIL1:
        id = kHayBalePayloadSounds[m_trackIndex];
        params.m_volume = ImpactVolume(impulse, m_payloads[PAYLOAD_HAY_BALE]);
        break;
    }
    params.m_pitch = 1.0f;
    params.m_sound = g_soundMgr.m_banks.FindSound(&id, 1);
    if (!params.m_sound)
        return;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
    params.m_frequency *= Jitter(kTenth);
    params.m_group = 3;
    if (g_game.IsCrashMode()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || ListenerFaces(this, i, &car->m_matrix->row[3], g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 1.5e+02f;
        params.m_volume = CrashEventVolume(params.m_volume);
    } else {
        params.m_maxDistance = 5e+01f;
    }
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014e510
// The sound of a prop that is hit with the impulse `impulse` (idx is an EPropSound; its record at +0x190 comes from
// LoadTuningDefaults and the track's file): the harder, the louder, less a random share, with fixed mix levels. Half as loud
// when a loose prop hits the world.
void CTrackAudio::PlayPropHit(int idx, const CVec4 *pos, bool hitWorld, float impulse)
{
    CONV_STACK_THIS();
    CSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    float minImpulse = m_propSounds[idx].minImpulse, maxImpulse = m_propSounds[idx].maxImpulse;
    float minVolume = m_propSounds[idx].minVolume, maxVolume = m_propSounds[idx].maxVolume;
    CgsID id = m_propSounds[idx].id;
    if (minImpulse > impulse) {
        return;
    }
    if (m_propCooldown[idx]) {
        return;
    }
    m_propCooldown[idx] = 4;
    float frac = (impulse - minImpulse) / (maxImpulse - minImpulse);
    frac = ClampF(frac, 0.0f, 1.0f);
    // Must be LerpF: the same written out in one expression gives another order.
    float level = LerpF(minVolume, maxVolume, frac);
    m_randA = (m_randA << 16) + (m_randA >> 16);
    m_randA += m_randB;
    m_randB += m_randA;
    // Kept as a local: it decides the order of the multiplications.
    float r = (float)(unsigned) m_randA * g_breakerRandScale;
    params.m_volume = (level - r * m_propVolumeSpread * level);
    if (hitWorld) {
        params.m_volume *= 0.5f;
    }
    params.m_pitch = 1.0f;
    params.m_sound = g_soundMgr.m_banks.FindSound(&id, 1);
    if (params.m_sound) {
        params.m_frequency = (float)(unsigned) params.m_sound->m_data->m_sampleRate;
        params.m_frequency = params.m_frequency * Jitter(0.1f);
        params.m_group = 3;
        params.m_maxDistance = krSoundRange50;
        CVoice *voice = g_soundMgr.m_player.Play(&params);
        if (voice) {
            voice->SetMixLevels(krNearMixFrontLeft, krNearMixFrontRight, krNearMixCentre, krNearMixSub, krNearMixRearLeft, krNearMixRearRight, 0);
        }
    }
}

// FUNCTION: 0x0014e780
// A loose part of a car hits something, the world (hitWorld) or a car or a prop: the sound of a large (0, 1, 4, 5) or a small
// part (2, 3, 6). As ECarPartType these are the doors, the bonnet and the boot, and the bumpers; but `part` is the part's
// number in the car's model (CLooseBodyPart::m_partIndex), not its type. Most models have their parts in the order of the types;
// in 18 of the 107 on the disc some part gets the wrong sound. Probably a mistake of the game; the same in PlayPartRemove.
// Must stay a chain of tests: a switch gives a jump table.
void CTrackAudio::PlayBodyPartHit(char hitWorld, int part, const CVec4 *pos, float impulse)
{
    CONV_STACK_THIS();
    CONV_STACK(pos);
    if (part == 0) {
        PlayLargeBodyPartHit(pos, impulse, hitWorld);
        return;
    }
    if (part == 1) {
        PlayLargeBodyPartHit(pos, impulse, hitWorld);
        return;
    }
    if (part == 2) {
        PlaySmallBodyPartHit(pos, impulse, hitWorld);
        return;
    }
    if (part == 3) {
        PlaySmallBodyPartHit(pos, impulse, hitWorld);
        return;
    }
    if (part == 4) {
        PlayLargeBodyPartHit(pos, impulse, hitWorld);
        return;
    }
    if (part == 5) {
        PlayLargeBodyPartHit(pos, impulse, hitWorld);
        return;
    }
    if (part == 6) {
        PlaySmallBodyPartHit(pos, impulse, hitWorld);
    }
}

// The car and layer fields read by 0x14E7D0 (TODO(merge): game/racers.h's CRacer).
struct CCueCarLoop
{
    char  pad000[0xBC];
    float m_speed;                         // +0xBC
    char  pad0C0[0x210 - 0xC0];
    char  m_crashed;                        // +0x210 selects the start routine
    char  pad211[0x13F4 - 0x211];
    struct { char pad[0x19BC]; signed char m_slot; } *m_racer;   // +0x13F4 -> slot index at +0x19BC
};

// FUNCTION: 0x0014e7d0
// Two cars touch, or a prop (m_a) and a car. Each local player's car in the pair keeps its scraping loop alive at the place of
// the contact, 2.5 times as loud when the other side is a racer too (the second of two players' cars 6.25 times), and makes
// the sound of a nudge, or of a crash once it has crashed. Two traffic cars always make the crash sound; any other pair without
// a local player's car makes none.
void CTrackAudio::PlayCarHit(const CVec4 *pos, const CCollidingPair *pair, float impulse)
{
    float volume = 1.0f;
    if (pair->m_a->m_type == HITKIND_PLAYER_CAR) {
        CCueCarLoop *car = (CCueCarLoop *)pair->m_a->m_car;
        int slot = car->m_racer->m_slot;
        signed char otherType = pair->m_b->m_type;
        float speed = car->m_speed;
        if (otherType == HITKIND_AI_CAR || otherType == HITKIND_NETWORK_CAR || otherType == HITKIND_PLAYER_CAR)
            volume *= 2.5f;
        CLayeredLoop *loop = &m_loops[slot];
        loop->m_value = speed;
        *(int *)loop->pad34 = 0;
        loop->m_volume = volume;
        *(CVec4 *)loop = *pos;
        if (loop->m_life < 25)
            loop->m_life = loop->m_life + 2;
        loop->m_trigger = true;
        if (car->m_crashed)
            PlayCarCrash(pos, impulse);
        else
            PlayCarNudge(pos, impulse);
    }
    if (pair->m_b->m_type == HITKIND_PLAYER_CAR) {
        CCueCarLoop *car = (CCueCarLoop *)pair->m_b->m_car;
        int slot = car->m_racer->m_slot;
        signed char otherType = pair->m_a->m_type;
        float speed = car->m_speed;
        if (otherType == HITKIND_AI_CAR || otherType == HITKIND_NETWORK_CAR || otherType == HITKIND_PLAYER_CAR)
            volume *= 2.5f;
        else if (otherType == HITKIND_NETWORK_CAR || otherType == HITKIND_PLAYER_CAR) {
            volume *= 2.5f;
        }
        CLayeredLoop *loop = &m_loops[slot];
        loop->m_value = speed;
        *(int *)loop->pad34 = 0;
        loop->m_volume = volume;
        *(CVec4 *)loop = *pos;
        if (loop->m_life < 25)
            loop->m_life += 2;
        loop->m_trigger = true;
        if (car->m_crashed)
            PlayCarCrash(pos, impulse);
        else
            PlayCarNudge(pos, impulse);
    }
    signed char typeA = pair->m_a->m_type;
    if (typeA == HITKIND_TRAFFIC || typeA == HITKIND_WRECK) {
        signed char typeB = pair->m_b->m_type;
        if (typeB == HITKIND_TRAFFIC || typeB == HITKIND_WRECK)
            PlayCarCrash(pos, impulse);
    }
}

// CallBodyPartHit and CallPropHit must stay wrappers without an aligned object: called straight from DealWithObjectObjectCollision, which has a
// CVec4 of its own, the functions below them get other registers.
static __forceinline void CallBodyPartHit(CTrackAudio *ta, char hitWorld, int part, const CVec4 *pos, float impulse)
{
    ta->PlayBodyPartHit(hitWorld, part, pos, impulse);
}

static __forceinline void CallPropHit(CTrackAudio *ta, int idx, const CVec4 *pos, float impulse)
{
    ta->PlayPropHit(idx, pos, 0, impulse);
}

// FUNCTION: 0x0014e960
// Starts the sound of two objects that touch, by their types. An AI racer's car that hits a prop makes none; neither does a
// pair whose first side is a loose part.
void CTrackAudio::DealWithObjectObjectCollision(const CCollidingPair *pair)
{
    signed char typeA = pair->m_a->m_type;
    CVec4 pos;
    pos = pair->m_pos;
    switch (typeA) {
    case HITKIND_AI_CAR: case HITKIND_NETWORK_CAR: case HITKIND_PLAYER_CAR: case HITKIND_TRAFFIC: case HITKIND_WRECK:
        switch (pair->m_b->m_type) {
        case HITKIND_AI_CAR: case HITKIND_NETWORK_CAR: case HITKIND_PLAYER_CAR: case HITKIND_TRAFFIC: case HITKIND_WRECK:
            PlayCarHit(&pos, pair, pair->m_impulse);
            return;
        case HITKIND_PROP: case HITKIND_LOOSE_PROP:
            if (typeA != HITKIND_AI_CAR) {
                const CCrashObj *prop = pair->m_b->m_car->Prop();
                if (prop->m_prop)
                    CallPropHit(this, g_propKinds[prop->PropType()], &pos, pair->m_impulse);
            }
            return;
        case HITKIND_LOOSE_PART: {
            const CLooseBodyPart *carB = pair->m_b->m_car->Part();
            if (carB->m_partKind == LOOSEPART_WHEEL)
                PlayWheelHit(false, &carB->m_matrix->row[3], carB->m_hitStrength);
            else
                CallBodyPartHit(this, 0, carB->m_partIndex, &carB->m_matrix->row[3], carB->m_hitStrength);
            return;
        }
        }
        break;
    case HITKIND_PROP: case HITKIND_LOOSE_PROP:
        switch (pair->m_b->m_type) {
        case HITKIND_AI_CAR: case HITKIND_NETWORK_CAR: case HITKIND_PLAYER_CAR: case HITKIND_TRAFFIC: case HITKIND_WRECK:
            PlayCarHit(&pos, pair, pair->m_impulse);
            return;
        case HITKIND_PROP: case HITKIND_LOOSE_PROP:
            if (pair->m_b->m_type != HITKIND_AI_CAR) {
                const CCrashObj *prop = pair->m_b->m_car->Prop();
                if (prop->m_prop)
                    CallPropHit(this, g_propKinds[prop->PropType()], &pos, pair->m_impulse);
            }
            return;
        case HITKIND_LOOSE_PART: {
            const CLooseBodyPart *carB = pair->m_b->m_car->Part();
            if (carB->m_partKind == LOOSEPART_WHEEL)
                PlayWheelHit(false, &carB->m_matrix->row[3], carB->m_hitStrength);
            else
                CallBodyPartHit(this, 0, carB->m_partIndex, &carB->m_matrix->row[3], carB->m_hitStrength);
            return;
        }
        }
        break;
    }
}


// FUNCTION: 0x0014eac0
// A car's bonnet is bent: the sound of a large part, and of breaking glass when the hit is hard enough.
void CTrackAudio::PlayBodyDeform(const CVec4 *pos, float strength)
{
    if (m_bank) {
        if (strength > m_glassFrontMin)
            PlayGlassFront(pos, strength, 0);
        PlayLargePartDeform(pos, strength);
    }
}

// FUNCTION: 0x0014eb00 ?PlayLargePartDeform@CTrackAudio@@QAEXPBUCVec4@@M@Z
// A large part of a car's body is bent at `pos` (cue at +0x5E0): volume and pitch follow the strength of the hit. In a crash
// event the sound is quieter but reaches farther.
// Here and in the functions below, the `rateScale` / `jitter` local must stay: it decides the order of the multiplications.
void CTrackAudio::PlayLargePartDeform(const CVec4 *pos, float strength)
{
    if (m_clockNotNormal || m_largeDeform.min > strength || m_largePartCooldown)
        return;
    float progress = (strength - m_largeDeform.min) / (m_largeDeform.max - m_largeDeform.min);
    m_largePartCooldown = 4;
    progress = ClampF(progress, 0.0f, 1.0f);
    float pitch = (m_largeDeform.maxPitch - m_largeDeform.minPitch) * progress + m_largeDeform.minPitch;
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_volume = (m_largeDeform.maxVolume - m_largeDeform.minVolume) * progress + m_largeDeform.minVolume;
    params.m_pitch = 1.0f;
    params.m_sound = FindBankSound(m_bank, &kLargeDeformSound, 1);
    float rateScale = Jitter(kTenth) * pitch;
    params.m_frequency = rateScale * (float)params.m_sound->m_data->m_sampleRate;
    params.m_group = 3;
    if (g_game.IsCrashMode()) {
        params.m_maxDistance = 105.0f;
        params.m_volume = CrashEventVolume(params.m_volume);
    } else {
        params.m_maxDistance = 35.0f;
    }
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014ecb0
// The same for a small part of the body (cue m_smallDeform). In a crash event it only plays when a player's camera faces the
// position, quieter but farther.
void CTrackAudio::PlaySmallPartDeform(const CVec4 *pos, float strength)
{
    if (m_clockNotNormal || m_smallDeform.min > strength || m_smallPartCooldown)
        return;
    float windowFrac = (strength - m_smallDeform.min) / (m_smallDeform.max - m_smallDeform.min);
    m_smallPartCooldown = 7;
    windowFrac = ClampF(windowFrac, 0.0f, 1.0f);
    float pitch = (m_smallDeform.maxPitch - m_smallDeform.minPitch) * windowFrac + m_smallDeform.minPitch;
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_volume = (m_smallDeform.maxVolume - m_smallDeform.minVolume) * windowFrac + m_smallDeform.minVolume;
    params.m_pitch = 1.0f;
    params.m_sound = FindBankSound(m_bank, &kSmallDeformSound, 1);
    float rateScale = Jitter(kTenth) * pitch;
    params.m_frequency = rateScale * (float)params.m_sound->m_data->m_sampleRate;
    params.m_group = 3;
    if (g_game.IsCrashMode()) {
        bool listenerFacing = false;
        for (int racer = 0; racer < g_numLocalRacers; racer++) {
            listenerFacing = listenerFacing || IsInListenerCone(racer, pos, g_trackAudioConeCos);
        }
        if (!listenerFacing)
            return;
        params.m_maxDistance = 105.0f;
        params.m_volume = CrashEventVolume(params.m_volume);
    } else {
        params.m_maxDistance = 35.0f;
    }
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014eea0
// A car that is still driving knocks against the world at `pos`: volume and pitch follow the strength of the hit (in the
// window 0x6A0..0x6A4). The next one can come 20 to 39 frames later (counter 0x8C8). Twice as loud in slow motion
// (m_clockNotNormal). In a crash event it only plays when a player's camera faces `pos`, quieter but farther.
void CTrackAudio::PlayWorldNudge(const CVec4 *pos, float strength)
{
    if (m_worldNudge.min > strength)
        return;
    if (m_worldHitCooldown)
        return;
    m_randA = (m_randA << 16) + (m_randA >> 16);
    m_randA += m_randB;
    m_randB += m_randA;
    unsigned retriggerDelay = (unsigned)m_randA % 20;
    float windowFrac = (strength - m_worldNudge.min) / (m_worldNudge.max - m_worldNudge.min);
    m_worldHitCooldown = (unsigned char)(retriggerDelay + 20);
    windowFrac = ClampF(windowFrac, 0.0f, 1.0f);
    float volume = (m_worldNudge.maxVolume - m_worldNudge.minVolume) * windowFrac + m_worldNudge.minVolume;
    float pitch = (m_worldNudge.maxPitch - m_worldNudge.minPitch) * windowFrac + m_worldNudge.minPitch;
    CSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_pitch = 1.0f;
    if (m_clockNotNormal)
        volume = volume * 2.0f;
    params.m_volume = volume;
    params.m_sound = FindBankSound(m_bank, &kImpactWorldSound, 1);
    float rateScale = Jitter(kTenth) * pitch;
    params.m_frequency = rateScale * (float)params.m_sound->m_data->m_sampleRate;
    params.m_group = 3;
    if (g_game.IsCrashMode()) {
        bool heard = false;
        for (int viewIndex = 0; viewIndex < g_numLocalRacers; viewIndex++)
            heard = heard || IsInListenerCone(viewIndex, pos, g_trackAudioConeCos);
        if (!heard)
            return;
        params.m_maxDistance = 150.0f;
        params.m_volume = CrashEventVolume(params.m_volume);
    } else {
        params.m_maxDistance = krSoundRange50;
    }
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014f130 ?PlayWorldCrash@CTrackAudio@@QAEXPBUCVec4@@M_N@Z
// A crashed car hits the world (cue m_worldCrash, at most every 20 frames). The first hit stops the heartbeat. Twice as loud
// in slow motion (m_clockNotNormal). In a crash event it only plays when a player's camera faces `pos`, quieter but farther.
// `fromExplosion` puts it into another group of sounds (1, not 2).
void CTrackAudio::PlayWorldCrash(const CVec4 *pos, float strength, bool fromExplosion)
{
    if (m_worldCrash.min > strength)
        return;
    if (m_worldHitCooldown)
        return;
    if (m_heartbeatStarted) {
        CVoice *oldVoice = m_heartbeatVoice;
        if (oldVoice) {
            oldVoice->Stop();
            m_heartbeatVoice = 0;
        }
    }
    float frac = (strength - m_worldCrash.min) / (m_worldCrash.max - m_worldCrash.min);
    m_worldHitCooldown = 20;
    frac = ClampF(frac, 0.0f, 1.0f);
    float volume = (m_worldCrash.maxVolume - m_worldCrash.minVolume) * frac + m_worldCrash.minVolume;
    float freqScale = (m_worldCrash.maxPitch - m_worldCrash.minPitch) * frac + m_worldCrash.minPitch;
    CSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_pitch = 1.0f;
    if (m_clockNotNormal)
        volume = volume * 2.0f;
    params.m_volume = volume;
    params.m_sound = FindBankSound(m_bank, &kImpactFatalSound, 1);
    float jitteredScale = Jitter(kTenth) * freqScale;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * jitteredScale;
    params.m_group = fromExplosion ? 1 : 2;
    if (g_game.IsCrashMode()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || IsInListenerCone(i, pos, g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 150.0f;
        params.m_volume = CrashEventVolume(params.m_volume);
    } else {
        params.m_maxDistance = krSoundRange50;
    }
    CVoice *voice = g_soundMgr.m_player.Play(&params);
    if (voice)
        voice->SetMixLevels(krPropMixFrontLeft, krPropMixFrontRight, krPropMixCentre, krPropMixSub, krPropMixRearLeft, krPropMixRearRight, 1);
}

// FUNCTION: 0x0014f3e0
// A local player's car that is still driving knocks against another car or a prop (cue m_carNudge). Volume and pitch follow
// the strength of the hit; the next one can come 20 to 39 frames later. Twice as loud in slow motion (m_clockNotNormal). In a
// crash event it only plays where a player's camera faces `pos`, quieter but farther.
void CTrackAudio::PlayCarNudge(const CVec4 *pos, float strength)
{
    if (m_carNudge.min > strength)
        return;
    if (m_carHitCooldown)
        return;
    m_randA = (m_randA << 16) + (m_randA >> 16);
    m_randA += m_randB;
    m_randB += m_randA;
    unsigned randomDelay = (unsigned)m_randA % 20;
    float share = (strength - m_carNudge.min) / (m_carNudge.max - m_carNudge.min);
    m_carHitCooldown = (unsigned char)(randomDelay + 20);
    share = ClampF(share, 0.0f, 1.0f);
    float volume = (m_carNudge.maxVolume - m_carNudge.minVolume) * share + m_carNudge.minVolume;
    float freqScale = (m_carNudge.maxPitch - m_carNudge.minPitch) * share + m_carNudge.minPitch;
    CSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_pitch = 1.0f;
    if (m_clockNotNormal)
        volume = volume * 2.0f;
    params.m_volume = volume;
    params.m_sound = FindBankSound(m_bank, &kImpactNudgeSound, 1);
    float jittered = Jitter(kTenth) * freqScale;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * jittered;
    if (g_game.IsCrashMode()) {
        bool listenerFacesPos = false;
        for (int racer = 0; racer < g_numLocalRacers; racer++)
            listenerFacesPos = listenerFacesPos || IsInListenerCone(racer, pos, g_trackAudioConeCos);
        if (!listenerFacesPos)
            return;
        params.m_maxDistance = 120.0f;
        params.m_volume = CrashEventVolume(params.m_volume);
    } else {
        params.m_maxDistance = krSoundRange40;
    }
    params.m_group = 12;
    CVoice *voice = g_soundMgr.m_player.Play(&params);
    if (voice)
        voice->SetMixLevels(krPropMixFrontLeft, krPropMixFrontRight, krPropMixCentre, krPropMixSub, krPropMixRearLeft, krPropMixRearRight, 1);
}

// FUNCTION: 0x0014f690
// A local player's crashed car hits a car or a prop, or two traffic cars hit each other, wrecks or not (cue m_carCrash, at
// most every 20 frames): volume and pitch follow the strength of the hit; twice as loud in slow motion
// (m_clockNotNormal); in a crash event it plays only where a player's camera faces pos (farther, quieter). It also starts the
// crash stream if that is open. Unless m_crashCopyCooldown runs, two copies follow at lower pitches (m_crashCopyPitchA and
// ..B), jittered by up to a fifth. They were meant to be moved in x and z by a random
// distance of up to 2 m, but the game divides the random number by 2^32 twice: each one is moved by -2 m from the last.
// Their offsets must stay one operation per statement, with the generator written out.
void CTrackAudio::PlayCarCrash(const CVec4 *pos, float impulse)
{
    if (m_carCrash.min > impulse)
        return;
    if (m_carHitCooldown)
        return;
    if (m_crashStreamOpen && !m_crashStreamPlaying)
        CallStartCrashStream(this, pos);
    float frac = (impulse - m_carCrash.min) / (m_carCrash.max - m_carCrash.min);
    m_carHitCooldown = 20;
    frac = ClampF(frac, 0.0f, 1.0f);
    float volume = (m_carCrash.maxVolume - m_carCrash.minVolume) * frac + m_carCrash.minVolume;
    float freqScale = (m_carCrash.maxPitch - m_carCrash.minPitch) * frac + m_carCrash.minPitch;
    CSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_pitch = 1.0f;
    if (m_clockNotNormal)
        volume = volume * 2.0f;
    params.m_volume = volume;
    params.m_sound = FindBankSound(m_bank, &kImpactFatalSound, 1);
    float jit = Jitter(kTenth) * freqScale;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * jit;
    params.m_group = 3;
    if (g_game.IsCrashMode()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || IsInListenerCone(i, pos, g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 150.0f;
        params.m_volume = CrashEventVolume(params.m_volume);
    } else {
        params.m_maxDistance = krSoundRange50;
    }
    CVoice *voice = g_soundMgr.m_player.Play(&params);
    if (voice) {
        voice->SetMixLevels(krPropMixFrontLeft, krPropMixFrontRight, krPropMixCentre, krPropMixSub, krPropMixRearLeft, krPropMixRearRight, 1);
        voice->m_rwSound->m_priorityWeight = 0xFF;
        voice->m_rwSound->m_priority = 0xFF;
    }
    if (m_crashCopyCooldown)
        return;
    m_crashCopyCooldown = 0xFF;
    float vol = params.m_volume;
    {
        float r = (float)((CRandom *)&m_randA)->Int() * g_breakerRandScale;
        float d = r * krRandomIntToUnit;
        d *= 4.0f;
        d -= 2.0f;
        params.m_x += d;
        r = (float)((CRandom *)&m_randA)->Int() * g_breakerRandScale;
        d = r * krRandomIntToUnit;
        d *= 4.0f;
        d -= 2.0f;
        params.m_z += d;
        params.m_sound = FindBankSound(m_bank, &kImpactFatalSound, 1);
        params.m_volume = Jitter(kFifth) * vol;
        params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * Jitter(kFifth) * m_crashCopyPitchA;
        voice = g_soundMgr.m_player.Play(&params);
        if (voice) {
            voice->SetMixLevels(krPropMixFrontLeft, krPropMixFrontRight, krPropMixCentre, krPropMixSub, krPropMixRearLeft, krPropMixRearRight, 1);
            voice->m_rwSound->m_priorityWeight = 0xFF;
            voice->m_rwSound->m_priority = 0xFF;
        }
    }
    {
        float r = (float)((CRandom *)&m_randA)->Int() * g_breakerRandScale;
        float d = r * krRandomIntToUnit;
        d *= 4.0f;
        d -= 2.0f;
        params.m_x += d;
        r = (float)((CRandom *)&m_randA)->Int() * g_breakerRandScale;
        d = r * krRandomIntToUnit;
        d *= 4.0f;
        d -= 2.0f;
        params.m_z += d;
        params.m_sound = FindBankSound(m_bank, &kImpactFatalSound, 1);
        params.m_volume = Jitter(kFifth) * vol;
        params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * Jitter(kFifth) * m_crashCopyPitchB;
        voice = g_soundMgr.m_player.Play(&params);
        if (voice) {
            voice->SetMixLevels(krPropMixFrontLeft, krPropMixFrontRight, krPropMixCentre, krPropMixSub, krPropMixRearLeft, krPropMixRearRight, 1);
            voice->m_rwSound->m_priorityWeight = 0xFF;
            voice->m_rwSound->m_priority = 0xFF;
        }
    }
}

// FUNCTION: 0x0014fc30
// A part breaks off a car: the sound of a large (0, 1, 4, 5) or a small part (2, 3, 6), by the part's number instead of its type,
// as in PlayBodyPartHit. The only caller (DetachPart) passes the strength 100, the top of both windows: always the same loudness.
// The gotos must stay: they put each handler after the last test that reaches it, as in the game.
void CTrackAudio::PlayPartRemove(int part, const CVec4 *pos, float strength)
{
    CONV_STACK(pos);
    if (part == 0) goto handlerA;
    if (part == 1) goto handlerA;
    if (part == 2) goto handlerB;
    if (part == 3) goto handlerB;
    if (part == 4) goto handlerA;
    if (part == 5) {
    handlerA:
        PlayLargePartRemove(pos, strength);
        return;
    }
    if (part == 6) {
    handlerB:
        PlaySmallPartRemove(pos, strength);
    }
}

// FUNCTION: 0x0014fc80
// Like PlaySmallPartDeform, for a large part that breaks off (cue at +0x610), or a loose one of a local player's car that swings
// against its stop (wreckparts.cpp). The cone flag must stay inside the block of the crash events.
void CTrackAudio::PlayLargePartRemove(const CVec4 *pos, float strength)
{
    if (m_clockNotNormal || m_largeRemove.min > strength || m_largePartCooldown)
        return;
    float share = (strength - m_largeRemove.min) / (m_largeRemove.max - m_largeRemove.min);
    m_largePartCooldown = 4;
    share = ClampF(share, 0.0f, 1.0f);
    float pitch = (m_largeRemove.maxPitch - m_largeRemove.minPitch) * share + m_largeRemove.minPitch;
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_volume = (m_largeRemove.maxVolume - m_largeRemove.minVolume) * share + m_largeRemove.minVolume;
    params.m_pitch = 1.0f;
    params.m_sound = FindBankSound(m_bank, &kLargeRemoveSound, 1);
    float rateScale = Jitter(kTenth) * pitch;
    params.m_frequency = rateScale * (float)params.m_sound->m_data->m_sampleRate;
    if (g_game.IsCrashMode()) {
        bool inCone = false;
        for (int racer = 0; racer < g_numLocalRacers; racer++) {
            inCone = inCone || IsInListenerCone(racer, pos, g_trackAudioConeCos);
        }
        if (!inCone)
            return;
        params.m_maxDistance = 120.0f;
        params.m_volume = CrashEventVolume(params.m_volume);
    } else {
        params.m_maxDistance = krSoundRange40;
    }
    params.m_group = 3;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014fe60
// Like PlaySmallPartDeform, for a small part that breaks off (cue at +0x628). The cone flag must stay inside the block of
// the crash events.
void CTrackAudio::PlaySmallPartRemove(const CVec4 *pos, float strength)
{
    if (m_clockNotNormal || m_smallRemove.min > strength || m_smallPartCooldown)
        return;
    float share = (strength - m_smallRemove.min) / (m_smallRemove.max - m_smallRemove.min);
    m_smallPartCooldown = 7;
    share = ClampF(share, 0.0f, 1.0f);
    float pitch = (m_smallRemove.maxPitch - m_smallRemove.minPitch) * share + m_smallRemove.minPitch;
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_volume = (m_smallRemove.maxVolume - m_smallRemove.minVolume) * share + m_smallRemove.minVolume;
    params.m_pitch = 1.0f;
    params.m_sound = FindBankSound(m_bank, &kSmallRemoveSound, 1);
    float rateScale = Jitter(kTenth) * pitch;
    params.m_frequency = rateScale * (float)params.m_sound->m_data->m_sampleRate;
    if (g_game.IsCrashMode()) {
        bool inCone = false;
        for (int racer = 0; racer < g_numLocalRacers; racer++) {
            inCone = inCone || IsInListenerCone(racer, pos, g_trackAudioConeCos);
        }
        if (!inCone)
            return;
        params.m_maxDistance = 120.0f;
        params.m_volume = CrashEventVolume(params.m_volume);
    } else {
        params.m_maxDistance = krSoundRange40;
    }
    params.m_group = 3;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x00150040
// A large loose part hits something at `pos` (cue m_largeBodyPart, like 0x150480): volume and pitch follow the strength of
// the hit; a hit on the world (hitWorld) is louder than one on a car or a prop. In a crash event it only plays when a player's
// camera faces the position, quieter but farther.
void CTrackAudio::PlayLargeBodyPartHit(const CVec4 *pos, float strength, char hitWorld)
{
    if (m_clockNotNormal)
        return;
    if (m_largeBodyPart.min > strength)
        return;
    if (m_largeBodyPartCooldown)
        return;
    float frac = (strength - m_largeBodyPart.min) / (m_largeBodyPart.max - m_largeBodyPart.min);
    m_largeBodyPartCooldown = 15;
    frac = ClampF(frac, 0.0f, 1.0f);
    float level = (m_largeBodyPart.maxVolume - m_largeBodyPart.minVolume) * frac + m_largeBodyPart.minVolume;
    float volume;
    if (hitWorld)
        volume = m_largeBodyPart.worldVolume * level;
    else
        volume = m_largeBodyPart.objectVolume * level;
    float pitch = (m_largeBodyPart.maxPitch - m_largeBodyPart.minPitch) * frac + m_largeBodyPart.minPitch;
    if (kTenth > pitch)
        return;
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_volume = volume;
    params.m_pitch = 1.0f;
    params.m_sound = FindBankSound(m_bank, &kLargeBodyPartSound, 1);
    float jitter = Jitter(kTenth) * pitch;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * jitter;
    if (g_game.IsCrashMode()) {
        bool listenerFacesPos = false;
        for (int racer = 0; racer < g_numLocalRacers; racer++)
            listenerFacesPos = listenerFacesPos || IsInListenerCone(racer, pos, g_trackAudioConeCos);
        if (!listenerFacesPos)
            return;
        params.m_maxDistance = 120.0f;
        params.m_volume = CrashEventVolume(params.m_volume);
    } else {
        params.m_maxDistance = krSoundRange40;
    }
    params.m_group = 3;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x00150260
// The same for a small loose part (cue at +0x660; twin of 0x150040): at most every 10 frames (+0x8CF).
void CTrackAudio::PlaySmallBodyPartHit(const CVec4 *pos, float strength, char hitWorld)
{
    if (m_clockNotNormal)
        return;
    if (m_smallBodyPart.min > strength)
        return;
    if (m_smallBodyPartCooldown)
        return;
    float frac = (strength - m_smallBodyPart.min) / (m_smallBodyPart.max - m_smallBodyPart.min);
    m_smallBodyPartCooldown = 10;
    frac = ClampF(frac, 0.0f, 1.0f);
    float level = (m_smallBodyPart.maxVolume - m_smallBodyPart.minVolume) * frac + m_smallBodyPart.minVolume;
    float volume;
    if (hitWorld)
        volume = m_smallBodyPart.worldVolume * level;
    else
        volume = m_smallBodyPart.objectVolume * level;
    float pitch = (m_smallBodyPart.maxPitch - m_smallBodyPart.minPitch) * frac + m_smallBodyPart.minPitch;
    if (kTenth > pitch)
        return;
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_volume = volume;
    params.m_pitch = 1.0f;
    params.m_sound = FindBankSound(m_bank, &kSmallBodyPartSound, 1);
    float jitter = Jitter(kTenth) * pitch;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * jitter;
    if (g_game.IsCrashMode()) {
        bool inCone = false;
        for (int racer = 0; racer < g_numLocalRacers; racer++)
            inCone = inCone || IsInListenerCone(racer, pos, g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 120.0f;
        params.m_volume = CrashEventVolume(params.m_volume);
    } else {
        params.m_maxDistance = krSoundRange40;
    }
    params.m_group = 3;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x00150480
// A wheel that came off hits something: volume and pitch follow the strength of the hit in the window m_looseWheel.
// The volume must stay a multiplication in each arm, not `(hitWorld ? a : b) * level`.
void CTrackAudio::PlayWheelHit(bool hitWorld, const CVec4 *pos, float strength)
{
    if (m_clockNotNormal)
        return;
    if (m_looseWheel.min > strength)
        return;
    if (m_looseWheelCooldown)
        return;
    float progress = (strength - m_looseWheel.min) / (m_looseWheel.max - m_looseWheel.min);
    m_looseWheelCooldown = 5;
    progress = ClampF(progress, 0.0f, 1.0f);
    float level = (m_looseWheel.maxVolume - m_looseWheel.minVolume) * progress + m_looseWheel.minVolume;
    float volume;
    if (hitWorld)
        volume = m_looseWheel.worldVolume * level;
    else
        volume = m_looseWheel.objectVolume * level;
    float pitch = (m_looseWheel.maxPitch - m_looseWheel.minPitch) * progress + m_looseWheel.minPitch;
    if (!(kTenth > pitch)) {
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_volume = volume;
    params.m_pitch = 1.0f;
    params.m_sound = FindBankSound(m_bank, &kLooseWheelSound, 1);
    float jitter = Jitter(kTenth) * pitch;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * jitter;
    if (!m_clockNotNormal) {
        params.m_group = 3;
        g_soundMgr.m_player.Play(&params);
    }
    }
}

// FUNCTION: 0x00150620
// Stops the loop of the falling glass (voice at +0x864).
void CTrackAudio::StopGlassDebris()
{
    CSfxVoice *voice = (CSfxVoice *)m_glassDebrisVoice;
    if (voice) {
        RwSoundPlay(voice->sound, 0);
        RwSoundSetWave(voice->sound, 0);
        voice->active = false;
        voice->startDelay = 0.0f;
        voice->flags &= 1;
        m_glassDebrisVoice = 0;
    }
}

// A CSoundParams block that leaves its defaults to a later `= CSoundParams()` (one shared frame slot).
struct CSoundParamsSlot : CSoundParams
{
    CSoundParamsSlot() : CSoundParams(NoInit()) {}
};

// FUNCTION: 0x00150670
// The explicit constructor calls on one object must stay: two locals take twice the stack, `= CSoundParams()` copies.
// The glass that rains down from a local player's car while it flies through the air in a crash. As long as the car touches
// nothing and no wheel is on the ground, the loop (+0x864) rises to its largest volume (+0x7D8) in about 110 frames and then
// loses three tenths of it in every frame; when the car lands, the loop fades out within ten frames. It stops when no local
// player is crashing.
void CTrackAudio::UpdateGlassDebris()
{
    float fadedLevel;
    int i;
    CSoundParamsSlot params;
    if (m_clockNotNormal) {
        return;
    }
    {
        int crashingCount = 0;
        for (i = 0; i < g_raceState.numLocal; i++) {
            CRacer *racer = &g_raceState.racerPool[i];
            if (!racer->progress.crashing) {
                continue;
            }
            crashingCount++;
            bool inAir = true;
            if (racer->progress.car->m_touching) {
                inAir = false;
            }
            if (racer->progress.car->m_wheels[0].m_onGround) {
                inAir = false;
            }
            if (racer->progress.car->m_wheels[1].m_onGround) {
                inAir = false;
            }
            if (racer->progress.car->m_wheels[2].m_onGround) {
                inAir = false;
            }
            if (racer->progress.car->m_wheels[3].m_onGround) {
                inAir = false;
            }
            if (!m_glassDebrisVoice && inAir) {
                m_glassDebrisVolume = 0.0f;
                params.CSoundParams::CSoundParams();
                params.m_x = racer->Position().x;
                params.m_y = racer->Position().y;
                params.m_z = racer->Position().z;
                params.m_looped = true;
                params.m_volume = 0.0f;
                params.m_sound = m_glassDebrisSound;
                params.m_frequency = params.m_sound->m_data->m_sampleRate;
                params.m_group = 3;
                CVoice *voice = g_soundMgr.m_player.Play(&params);
                m_glassDebrisVoice = voice;
                if (!voice)
                    return;
                m_glassDebrisPeaked = false;
                m_glassDebrisVoiceId = voice->m_id;
                m_glassDebrisRacer = i;
            } else if (m_glassDebrisVoice && m_glassDebrisRacer == i) {
                if (inAir) {
                    float level;
                    if (!m_glassDebrisPeaked) {
                        level = m_glassDebrisFadeIn + m_glassDebrisVolume;
                    } else {
                        level = m_glassDebrisDecay * m_glassDebrisVolume;
                    }
                    m_glassDebrisVolume = level;
                    if (level > m_glassDebrisMaxVolume) {
                        m_glassDebrisPeaked = true;
                        m_glassDebrisVolume = m_glassDebrisMaxVolume;
                    }
                } else {
                    m_glassDebrisVolume = fadedLevel = m_glassDebrisVolume - m_glassDebrisFadeOut;
                    m_glassDebrisPeaked = false;
                    if (0.0f > fadedLevel) {
                        StopGlassDebris();
                        continue;
                    }
                }
                params.CSoundParams::CSoundParams();
                params.m_x = racer->Position().x;
                params.m_y = racer->Position().y;
                params.m_z = racer->Position().z;
                params.m_volume = m_glassDebrisVolume;
                m_glassDebrisVoice->SetParams(&params);
            }
        }
        if (!crashingCount) {
            CSfxVoice *voice = (CSfxVoice *)m_glassDebrisVoice;
            if (voice) {
                RwSoundPlay(voice->sound, 0);
                RwSoundSetWave(voice->sound, 0);
                voice->active = false;
                voice->startDelay = 0.0f;
                voice->flags &= 1;
                m_glassDebrisVoice = 0;
            }
        }
    }
}

// FUNCTION: 0x001509f0
// Starts a looped voice at `pos` (the sound's own sample rate as its frequency), but not in slow motion.
void CTrackAudio::StartLoop(const CVec3f *pos, CSound *sound, float volume, CSoundParams *params,
                              CVoice **voiceOut, float *startTimeOut)
{
    CONV_STACK_THIS();
    CONV_STACK(params);
    CSoundParams *voiceParams = params;
    if (!m_clockNotNormal) {
        voiceParams->CSoundParams::CSoundParams();
        voiceParams->m_pos = *pos;
        voiceParams->m_volume = volume;
        voiceParams->m_looped = true;
        voiceParams->m_sound = sound;
        params->m_frequency = (float) sound->m_data->m_sampleRate;
        *startTimeOut = g_worldTime;
        params->m_group = 3;
        *voiceOut = g_soundMgr.m_player.Play(params);
    }
}

// FUNCTION: 0x00150af0
// Moves a voice to `pos` and fades it out over `duration` seconds from `start`; stops it and clears its slot at the end.
void CSoundParams::UpdateFade(const CVec3f *pos, CVoice **slot, float start, float duration, float volume)
{
    CONV_STACK(slot);
    float level = (1.0f - (g_worldTime - start) / duration) * volume;
    m_volume = level;
    if (level <= 0.0f) {
        CSfxVoice *voice = (CSfxVoice *)*slot;
        RwSoundPlay(voice->sound, 0);
        RwSoundSetWave(voice->sound, 0);
        voice->active = false;
        voice->startDelay = 0.0f;
        voice->flags &= 1;
        *slot = 0;
        return;
    }
    m_pos = *pos;
    (*slot)->SetParams(this);
}


// The game calls CVec4::Length (0x13C10) out of line here. Must stay `inline` and noinline: the callers' registers depend on it.
inline __declspec(noinline) float LengthOf(const CVec4 &v) { return v.Length(); }

// FUNCTION: 0x00150b90
// Plays the kerb sound at every wheel of the local racers' cars that hit a kerb, unless m_clockNotNormal is set.
void CTrackAudio::PlayKerbBounces()
{
    if (m_clockNotNormal)
        return;
    for (int racerIndex = 0; racerIndex < g_raceState.numLocal; racerIndex++) {
        CRacer *racer = &g_raceState.racerPool[racerIndex];
        for (int wheel = 0; wheel < 4; wheel++) {
            if (!racer->progress.car->m_wheels[wheel].m_bump)
                continue;
            const CVec4 *wheelPos = &racer->progress.car->m_wheels[wheel].m_pos;
            CSoundParams params;
            params.m_x = wheelPos->x;
            params.m_y = wheelPos->y;
            params.m_z = wheelPos->z;
            params.m_looped = false;
            params.m_volume = 1.0f;
            params.m_sound = FindBankSound(m_bank, &kKerbBounceSound, 1);
            params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
            params.m_group = 5;
            g_soundMgr.m_player.Play(&params);
        }
    }
}

// FUNCTION: 0x00150d40
// Starts the prepared recording of a crash (one player only) when the crash is within 50 m of the camera. In a crash event
// the camera must also face it; otherwise it must not be the camera of the end of the race.
// The callers go through the CallStartCrashStream wrapper.
void CTrackAudio::StartCrashStream(const CVec4 *soundPos)
{
    if (g_raceState.numLocal > 1)
        return;
    if (g_game.IsCrashMode()) {
        if (!IsInListenerCone(0, soundPos, 0.8660254f))
            return;
    } else {
        CState *state = g_playerFlows[0].m_current;
        CgsID stateId = 0;              // 0 when there is no state (both halves in registers)
        if (state)
            stateId = state->m_id;
        if (stateId == CAMSTATE_OUTRO)      // "S_PCOUTRO___"
            return;
    }
    CVec4 offset = Vec4Sub(*soundPos, m_listenerMatrix[0].row[3]);
    if (LengthOf(offset) < 50.0f) {
        m_crashStream->SetMixLevels(-1, krCrashStreamFront, krCrashStreamRear, krCrashStreamCentre, krCrashStreamSub);
        CStreamVoice *crashStream = m_crashStream;
        if (crashStream->state != STREAMVOICE_PLAYING) {
            RwaStreamSetLooped(crashStream->handle, 0);
            RwStreamSetState(crashStream->handle, RWSTREAM_PLAY);
            crashStream->state = STREAMVOICE_PLAYING;
            crashStream->ApplyVolume();
        }
        crashStream->m_paused = 0;
        m_crashStream->m_streamGroup = 3;
        m_crashStream->flags18D |= VOICEF_NO_SLOWDOWN;
        m_holdCrashStream = false;
        m_crashStreamPlaying = true;
        m_crashStreamStarted = true;
        m_crashStreamLevel = 2.0f;
    }
}

// FUNCTION: 0x00150e80 UpdateCrashStreams
// Keeps the two crash streams (one player only). crash3.rws starts as soon as it is open. The recording of a crash has two
// levels: one for normal speed and one for slow motion; in a crash event it dies away once the car is slower than 15 m/s. When
// the crash is over it fades out in half a second. Then the next recording is chosen and opened: one of the 20 common
// ones, every fifth time one of the track's own (not on a point-to-point track or one with an M as its name's fourth letter).
// The state test near the end must read `state` once for OPENING and again for ENDED and CLOSED.
void CTrackAudio::UpdateCrashStreams(bool active)
{
    CONV_STACK_THIS();
    CONV_STACK(active);
    if (g_numLocalRacers > 1)
        return;
    if (m_crash3StreamPending) {
        CStreamVoice *s = m_crash3Stream;
        if (s) {
            if (STREAMVOICE_PLAYING != s->state) {
                RwaStreamSetLooped(s->handle, true);
                RwStreamSetState(s->handle, RWSTREAM_PLAY);
                s->state = STREAMVOICE_PLAYING;
                s->ApplyVolume();
            }
            s->m_paused = 0;
            ((CChannelLevels *)m_crash3Stream)->m_level[0] = m_crash3StreamVolume;
            m_crash3Stream->m_streamGroup = 2;
            m_crash3StreamPending = 0;
        }
    } else if (m_crash3Stream) {
        ((CChannelLevels *)m_crash3Stream)->m_level[0] = m_crash3StreamVolume;
    }
    if (!m_crashStream) {
        return;
    }
    // While somebody crashes: the level for normal speed or the one for slow motion.
    if (active) {
        if (!g_game.IsCrashMode()) {
            if (g_clockState != CLOCKSTATE_NORMAL) {
                ((CChannelLevels *)m_crashStream)->m_level[0] = 0.0f;
                // g_crashStreamScale starts as 0.7, but LoadTuningDefaults sets it to g_crashStreamScaleStart = 2.0.
                ((CChannelLevels *)m_crashStream)->m_level[1] = m_crashStreamVolume * g_crashStreamScale;
                m_clockNotNormal = 1;
            } else {
                ((CChannelLevels *)m_crashStream)->m_level[0] = m_crashStreamVolume * g_crashStreamScale;
                ((CChannelLevels *)m_crashStream)->m_level[1] = 0.0f;
                m_clockNotNormal = 0;
            }
        } else {
            if (m_playerSpeed > 15.0f) {
                m_crashStreamLevel = 1.0f;
            } else {
                if (m_crashStreamLevel > 0.0f) {
                    m_crashStreamLevel -= krVolumeStep;
                }
                if (m_crashStreamLevel <= 0.0f && m_crashStreamStarted) {
                    m_crashStreamLevel = 0.0f;
                    (m_crashStream)->Close();
                    m_crashStreamPlaying = 0;
                    m_crashStreamStarted = 0;
                }
            }
            ((CChannelLevels *)m_crashStream)->m_level[0] = m_crashModeStreamVolume * ClampF(m_crashStreamLevel, 0.0f, 1.0f);
            ((CChannelLevels *)m_crashStream)->m_level[1] = 0.0f;
        }
    // Afterwards: fade out in half a second.
    } else if (m_crashStream->state == STREAMVOICE_PLAYING) {
        if (!m_crashStreamFading) {
            float now = g_worldTime;
            m_fadeOutStart = now;
            m_fadeOutEnd = now + 0.5f;
            m_fadeOutChannel = g_clockState != CLOCKSTATE_NORMAL;
            m_crashStreamFading = 1;
        } else if (g_worldTime > m_fadeOutEnd) {
            m_crashStream->Close();
            m_crashStreamFading = 0;
            m_crashStreamStarted = 0;
        } else {
            float left = (m_fadeOutEnd - g_worldTime) * 2.0f;
            ((CChannelLevels *)m_crashStream)->SetLevel(m_fadeOutChannel, left * (m_crashStreamVolume * g_crashStreamScale));
        }
    }
    // Open the recording for the next crash, or choose it as soon as this one plays.
    CStreamVoice *s = m_crashStream;
    int state = s->state;
    if (state == STREAMVOICE_OPENING || m_crashStream->state == STREAMVOICE_ENDED || m_crashStream->state == STREAMVOICE_CLOSED) {
        if (!m_crashStreamOpen) {
            if (state == STREAMVOICE_OPENING || ((CVoiceList *) & g_soundMgr.m_voicePool)->CountOpening() == 0) {
                m_crashStreamOpen = ((CFeStreamVoice *) s)->Open(m_crashStreamPath, 0, 4, 0);
            }
        }
    } else if (state == STREAMVOICE_PLAYING) {
        if (m_crashStreamOpen) {
            if (m_crashRestartCount++ % 5 == 0 && !g_raceState.pointToPoint && !g_raceState.trackNameHasM) {
                char name[20];
                int n = m_trackStreamCount++ % 2 + 1;
                GetTrackSoundDir(m_crashStreamPath);
                sprintf(name, "crash%d.rws", n);
                strcat(m_crashStreamPath, name);
                m_crashStreamOpen = 0;
                return;
            }
            sprintf(m_crashStreamPath, "tracks\\crash%d.rws", m_crashStreamCount++ % 20 + 1);
            m_crashStreamOpen = 0;
        }
    }
}

// FUNCTION: 0x001512c0
// Starts the looped heartbeat (volume 0.7, group 2), once per event: a local player's car has used a ramp (m_usedRamp).
// PlayWorldCrash stops it. The voice is used before the test for 0, so without a free voice the game would crash here.
void CTrackAudio::StartHeartbeat()
{
    CONV_STACK_THIS();
    CSoundParams params;
    if (!m_heartbeatStarted) {
        m_heartbeatTime = g_worldTime;
        params.m_sound = m_heartSound;
        params.m_volume = 0.7f;
        params.m_looped = true;
        params.m_group = 2;
        CVoice *loopVoice = g_soundMgr.m_player.Play(&params);
        m_heartbeatVoice = loopVoice;
        loopVoice->m_rwSound->m_priority = 0xFF;
        if (m_heartbeatVoice)
            m_heartbeatVoice->flags37 |= VOICEF_NO_SLOWDOWN;
    }
    m_heartbeatStarted = true;
}

// FUNCTION: 0x001513e0
// The track's sound directory, "tracks", the first two characters of the track id's text, then
// characters 3-4 and "_v1", each part ended by a backslash: "us_c1_v2" gives "tracks\us\c1_v1\" (always _v1).
void CTrackAudio::GetTrackSoundDir(char *buf)
{
    char name[16];
    CgsID id = *(const CgsID *)&g_raceState.trackIdLo;
    strcpy(buf, "tracks\\");
    CgsIDToString(id, name);
    strncat(buf, name, 2);
    strcat(buf, "\\");
    strncat(buf, name + 3, 2);
    strcat(buf, "_");
    strncat(buf, "v1", 2);
    strcat(buf, "\\");
}

// CVec4::NormaliseFast (0xFF030) as the game inlines it here (vec4.h declares it out of line).
static inline float NormaliseFastInline(CVec4 &vec)
{
    __m128 a = vec.v;
    __m128 sq = _mm_mul_ps(a, a);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    len = _mm_rsqrt_ss(len);
    len = _mm_shuffle_ps(len, len, 0);
    vec.v = _mm_mul_ps(a, len);
    float r;
    _mm_store_ss(&r, len);
    return r;
}

// FUNCTION: 0x00151490
// A car gets the kick of FireAirRamWithDirection (sound "AIRRAM"), only for a local player's car while one is crashing: the volume
// goes from +0x89C to +0x8A0 with the strength of the kick (half in slow motion), the pitch is randomised. With one local
// racer the voice is kept (+0x874, its id at +0x8AC), and none starts while there is one; otherwise it is only started.
void CTrackAudio::PlayAirRam(const CVec3f *pos, float strength, bool isLocal)
{
    CONV_STACK_THIS();
    if (!isLocal)
        return;
    CSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    CSound *sound = FindBankSound(m_bank, &kAirRamSound, 1);
    params.m_sound = sound;
    float volumeMin = m_airRamMinVolume;
    params.m_volume = (m_airRamMaxVolume - volumeMin) * strength + volumeMin;
    bool anyCrashing = false;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacer *racer = &g_raceState.racerPool[i];
        anyCrashing = anyCrashing || racer->progress.crashing;
    }
    if (!anyCrashing)
        return;
    if (m_clockNotNormal)
        params.m_volume = params.m_volume * 0.5f;
    // Jitter(kTenth) inlined (0x14A6B0).
    m_randA = (m_randA << 16) + (m_randA >> 16);
    m_randA += m_randB;
    m_randB += m_randA;
    float jitter = (float)(unsigned)m_randA * g_breakerRandScale * kTenth * 2.0f + 1.0f - kTenth;
    params.m_frequency = (float)sound->m_data->m_sampleRate * (jitter * 1.5f);
    if (g_raceState.numLocal == 1) {
        if (m_airRamVoice)
            return;
        params.m_group = 3;
        CVoice *voice = g_soundMgr.m_player.Play(&params);
        m_airRamVoice = voice;
        m_loopStarted = true;
        if (voice)
            m_airRamVoiceId = voice->m_id;
    } else {
        params.m_group = 3;
        CVoice *voice = g_soundMgr.m_player.Play(&params);
        m_airRamVoice = voice;
        if (voice) {
            voice->SetParams(&params);
            m_airRamVoice = 0;
        }
    }
}
#define g_engineDuckTime IN_OBJECT(g_vehicleAudioMgr, 0xc, float *)  // 0x0040E12C (g_soundMgr+0x2E1C: until this time the engines are quieter, so that the explosion is heard)
// Only for the linker, which drops the array: the compiler must see that this global's address is taken.
__declspec(selectany) void *volatile g_linkEscapeEngineDuck[] = { &g_engineDuckTime };

// FUNCTION: 0x001516c0
// An explosion at pos, if a local player's camera faces it: twice as loud while a local player is crashing (then the engines
// are quieter for 0.75 s), and on a second voice too, at 0.5, when surround is off. Breaking glass (only while a local player is
// crashing) and the sound of a hard hit against the world come with it.
void CTrackAudio::PlayExplosion(const CVec4 *pos)
{
    CONV_STACK_THIS();
    bool anyCrashing = false;
    bool listenerFacing = false;
    for (int player = 0; player < g_raceState.numLocal; player++)
        listenerFacing = listenerFacing || IsInListenerCone(player, pos, g_trackAudioConeCos);
    if (!listenerFacing)
        return;
    CSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_pitch = 1.0f;
    for (int player = 0; player < g_raceState.numLocal; player++)
        if (anyCrashing || *((bool *)&g_player1Crashing + player * 0x27E0))
            anyCrashing = true;
    CSound *sound;
    float volume;
    if (anyCrashing) {
        g_engineDuckTime = g_worldTime + 0.75f;
        sound = FindBankSound(m_bank, &kLoudExplosionSound, 1);
        volume = 1.0f;
    } else {
        sound = FindBankSound(m_bank, &kQuietExplosionSound, 1);
        volume = 0.5f;
    }
    params.m_volume = volume;
    params.m_maxDistance = 450.0f;
    params.m_sound = sound;
    params.m_minDistance = kHundred;
    params.m_frequency = (float)sound->m_data->m_sampleRate;
    params.m_group = 2;
    CVoice *voice = g_soundMgr.m_player.Play(&params);
    if (voice) {
        voice->flags37 |= VOICEF_NO_SLOWDOWN;
        voice->SetParams(&params);
    }
    if (!g_soundMgr.m_surround) {
        voice = g_soundMgr.m_player.Play(&params);
        if (voice) {
            params.m_volume = 0.5f;
            voice->flags37 |= VOICEF_NO_SLOWDOWN;
            voice->SetParams(&params);
        }
    }
    PlayGlassFront(pos, 100000.0f, 1);
    PlayWorldCrash(pos, 100000.0f, 1);
}

// FUNCTION: 0x001518f0
// True when `pos` lies inside the cone of listener `idx` (the listeners are 0x40 bytes apart at
// +0x270: a direction at +0x00 and a position at +0x10).
// Must stay noinline, with ClampedDotR (not ClampedDot) and `? 1 : 0`.
__declspec(noinline) bool CTrackAudio::IsInListenerCone(int idx, const CVec4 *pos, float cosLimit)
{
    const CVec4 &listenerPos = m_listenerMatrix[idx].row[3];
    CVec4 dir;
    dir.v = m_listenerMatrix[idx].row[2].v;
    CVec4 d = Vec4Sub(*pos, listenerPos);
    NormaliseFastInline(d);
    return ClampedDotR(dir, d) > cosLimit ? 1 : 0;
}

extern unsigned int g_hornOdds;                       // 0x003EC404
extern float g_hornLoopVolume;             // 0x003EC408 (volume of the stuck horn)

// FUNCTION: 0x00151990
// The horn that sticks after a crash (voice +0x868): when a local player crashes, one crash in g_hornOdds starts it, at a
// constant volume. It moves with the car and stops when no local player is crashing any more. A crash that got none sets
// m_hornSkipped, and Update clears that only after a crash in which the horn, the steam, the fire or the air ram has sounded:
// until then the following crashes get no horn either.
void CTrackAudio::UpdateHornLoop()
{
    if (m_hornSkipped)
        return;
    int crashingCount = 0;
    for (int racerIndex = 0; racerIndex < g_raceState.numLocal; racerIndex++) {
        CRacer *racer = &g_raceState.racerPool[racerIndex];
        const CVec4 *racerPos = &racer->Position();
        CVec3f pos;
        pos.x = racerPos->x;
        pos.y = racerPos->y;
        pos.z = racerPos->z;
        bool crashing = racer->progress.crashing;
        if (crashing)
            crashingCount++;
        if (!m_hornVoice) {
            if (crashing) {
                m_randA = (m_randA << 16) + (m_randA >> 16);
                m_randA += m_randB;
                m_randB += m_randA;
                if ((unsigned)m_randA % g_hornOdds == 0) {
                    float startTime;
                    StartLoop(&pos, m_hornSound, g_hornLoopVolume, LOOP_PARAMS(m_hornParams),
                                &m_hornVoice, &startTime);
                    m_hornRacer = (signed char)racerIndex;
                    m_loopStarted = true;
                } else {
                    m_hornSkipped = true;
                }
            }
        } else if (crashing && m_hornRacer == racerIndex) {
            CVec4 vel;
            vel = racer->progress.car->Velocity();
            LOOP_PARAMS(m_hornParams)->m_vx = vel.x;
            LOOP_PARAMS(m_hornParams)->m_vy = vel.y;
            LOOP_PARAMS(m_hornParams)->m_vz = vel.z;
            (LOOP_PARAMS(m_hornParams))->UpdateFade(&pos, &m_hornVoice, g_worldTime, 1.0f, g_hornLoopVolume);
        }
    }
    if (!crashingCount)
        ReleaseVoice(SFX_VOICE(m_hornVoice));
}

int g_forceRadiatorSteam = 0;                             // 0x004A1DD0
extern float g_radiatorSteamVolume;             // 0x003EC40C (volume of the steam)

// FUNCTION: 0x00151b70
// The hiss of steam from a crashing local player's car (voice +0x860): while one of the car's first four damage points is
// steaming (or g_forceRadiatorSteam is set) the loop plays and moves with the car. Only the last racer decides whether it stops:
// with two players on the screen the first one's loop starts and stops in every frame unless the second one's car steams too.
// Probably a mistake of the game; the fire below has it too. The place of `active = 0` among the position reads must stay.
void CTrackAudio::UpdateRadiatorSteam()
{
    int active;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacer *racer = &g_raceState.racerPool[i];
        const CVec4 &p = racer->Position();
        CVec3f pos;
        pos.x = p.x;
        pos.y = p.y;
        active = 0;
        pos.z = p.z;
        if (racer->progress.car &&
            (((racer->progress.car->m_damage->pointMask & 0x0F) && racer->progress.crashing) || g_forceRadiatorSteam)) {
            active = 1;
            if (!m_radiatorSteamVoice) {
                float startTime;
                CSound *sound = m_radiatorSteamSound = FindBankSound(m_bank, &kRadiatorSteamSound, 1);
                StartLoop(&pos, sound, g_radiatorSteamVolume, LOOP_PARAMS(m_steamParams),
                            &m_radiatorSteamVoice, &startTime);
                m_radiatorSteamRacer = (signed char)i;
                m_loopStarted = active;
            } else if (m_radiatorSteamRacer == i) {
                CVec4 vel;
                vel = racer->progress.car->Velocity();
                LOOP_PARAMS(m_steamParams)->m_vx = vel.x;
                LOOP_PARAMS(m_steamParams)->m_vy = vel.y;
                LOOP_PARAMS(m_steamParams)->m_vz = vel.z;
                (LOOP_PARAMS(m_steamParams))->UpdateFade(&pos, &m_radiatorSteamVoice, g_worldTime, 1.0f, g_radiatorSteamVolume);
            }
        }
    }
    if (!active) {
        if (SFX_VOICE(m_radiatorSteamVoice)) {
            // Must be read again through a reference: the voice then gets a register of its own.
            CSfxVoice *&slot = SFX_VOICE(m_radiatorSteamVoice);
            CSfxVoice *v = slot;
            RwSoundPlay(v->sound, 0);
            RwSoundSetWave(v->sound, 0);
            v->active = false;
            v->startDelay = 0.0f;
            v->flags &= 1;
            SFX_VOICE(m_radiatorSteamVoice) = 0;
        }
    }
}

extern float g_carFireVolume;             // 0x003EC410 (volume of the fire)

// FUNCTION: 0x00151d30
// The same for the fire of a crashing local player's car (voice +0x878), when one of the other four damage points burns. It
// stops when the last racer of the loop does not want it (`active` is cleared per racer).
void CTrackAudio::UpdateFireLoop()
{
    int active;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacer *racer = &g_raceState.racerPool[i];
        const CVec4 &p = racer->Position();
        CVec3f pos;
        pos.x = p.x;
        active = 0;
        pos.y = p.y;
        pos.z = p.z;
        if ((racer->progress.car->m_damage->pointMask & 0xF0) && racer->progress.crashing) {
            active = 1;
            if (!m_carFireVoice) {
                float startTime;
                StartLoop(&pos, m_carFireSound, g_carFireVolume, LOOP_PARAMS(m_fireParams),
                            &m_carFireVoice, &startTime);
                m_carFireRacer = (signed char)i;
                m_loopStarted = active;
            } else if (m_carFireRacer == i) {
                CVec4 vel;
                vel = racer->progress.car->Velocity();
                LOOP_PARAMS(m_fireParams)->m_vx = vel.x;
                LOOP_PARAMS(m_fireParams)->m_vy = vel.y;
                LOOP_PARAMS(m_fireParams)->m_vz = vel.z;
                (LOOP_PARAMS(m_fireParams))->UpdateFade(&pos, &m_carFireVoice, g_worldTime, 1.0f, g_carFireVolume);
            }
        }
    }
    if (!active) {
        if (SFX_VOICE(m_carFireVoice)) {
            // Must be read again through a reference: the voice then gets a register of its own.
            CSfxVoice *&slot = SFX_VOICE(m_carFireVoice);
            CSfxVoice *voice = slot;
            RwSoundPlay(voice->sound, 0);
            RwSoundSetWave(voice->sound, 0);
            voice->active = false;
            voice->startDelay = 0.0f;
            voice->flags &= 1;
            SFX_VOICE(m_carFireVoice) = 0;
        }
    }
}
