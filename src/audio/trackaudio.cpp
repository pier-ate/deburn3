// Track (world) audio: crash, scrape and prop sounds, the crash streams and the loops that run while a car crashes.
// The object is g_trackAudio (0x0040F270, audio/trackaudio.h). A cue has a window of two values (a time or an impulse) with
// a volume and a pitch at each end, and a counter that keeps it from starting again too soon.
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
#include "debug/entitymgr.h"
#include "game/racers.h"
#include "game/raceobj.h"
#include "core/matrix.h"
#include "core/maths.h"
#include "cg1/audioengine.h"
#include "app/feloadtask.h"

#include "core/valuedb.h"

#include "core/random.h"                 // CRandom::Int (0x14F690's in-line steps on the pair at +0x520)
#include "audio/ambientaudio.h"
#include "race/playerflow.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
const float krCueRepeatTime     = 3.0f;
const float krSoundRange40      = 40.0f;
const CgsID kAirRamSound = 0x4ED677740EA40000ui64;  // the car alarm started at a place, 0x0039CB28
const CgsID kCrashHornSound = 0xA3A389300F680000ui64;  // generic bank: +0x84C, the second car alarm, 0x0039CB30
const CgsID kRadiatorSteamSound = 0xB929D7BEAFAEFA00ui64;  // 0x0039CB38
const CgsID kAtmosSound = 0x506B883E31600000ui64;  // track bank -> +0x848, 0x0039CB40
const CgsID kCreakSound = 0x5BBD7A38F6600000ui64;  // track bank -> +0x844, 0x0039CB48
const CgsID kCarFireSound = 0x6BF0BC91E1000000ui64;  // track bank -> +0x858, "FIRE", 0x0039CB50
const CgsID kKerbBounceSound = 0x8ACA4A6DD9FD3040ui64;  // 0x0039CB58
const CgsID kHeartSound = 0x76F072305A000000ui64;  // track bank -> +0x85C, 0x0039CB60
const CgsID kImpactWorldSound = 0x7DFA26669FBC1200ui64;  // 0x0039CB68
const CgsID kImpactFatalSound = 0x7DFA266635D86140ui64;  // 0x0039CB70
const CgsID kImpactNudgeSound = 0x7DFA266669AA26C0ui64;  // 0x0039CB78
const CgsID kGlassDebrisSound = 0x72231F8981A32F40ui64;  // track bank, looped -> +0x854, the scrape loop, 0x0039CB80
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
const float krAlarmRange        = 15.0f;
const float krTrackThree        = 3.0f;
extern const float g_k39CC00    = 0.85f;                 // 0x0039CC00 (the copy all code reads)
#define krPropVolumeShare g_k39CC00
const float krSoundRange50      = 50.0f;
const float krCarAlarmVolume    = 0.55f;
static const CgsID kCratePayloadSounds[17] = {
    0xCFC16BCBACFD55A6ui64, 0xCFC16BCBACFD55A6ui64,
    0x0000000000000000ui64, 0xCFC16BCBACFD55A6ui64,
    0xCFC16BCBACFD55A6ui64, 0xCFC16BCBACFD55A6ui64,
    0xCFC16BCBACFD55A6ui64, 0x941C524F385610A6ui64,
    0xCFC16BCBACFD55A6ui64, 0x9643AE7D4DB8A626ui64,
    0x5B568999817AD900ui64, 0x5B568999817AD900ui64,
    0x5B568999817AD900ui64, 0xCFC16BCBACFD55A6ui64,
    0xCFC16BCBACFD55A6ui64, 0xCFC16BCBACFD55A6ui64,
    0xCFC16BCBACFD55A6ui64,
};   // 0x0039CC10
static const CgsID kBarrelPayloadSounds[17] = {
    0xA04E303B8D1D0A00ui64, 0xA04E303B8D1D0A00ui64,
    0x0000000000000000ui64, 0x941C524F385610A6ui64,
    0xA04E303B8D1D0A00ui64, 0xA04E303B8D1D0A00ui64,
    0x0000000000000000ui64, 0xA04E303B8D1D0A00ui64,
    0xA04E303B8D1D0A00ui64, 0xA04E303B8D1D0A00ui64,
    0xA04E303B8D1D0A00ui64, 0xA04E303B8D1D0A00ui64,
    0xA04E303B8D1D0A00ui64, 0xA04E303B8D1D0A00ui64,
    0xA04E303B8D1D0A00ui64, 0xA04E303B8D1D0A00ui64,
    0xA04E303B8D1D0A00ui64,
};   // 0x0039CC98
static const CgsID kBoatPayloadSounds[17] = {
    0x557852A3504B0A00ui64, 0x557852A3504B0A00ui64,
    0x557852A3504B0A00ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x557852A3504B0A00ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x557852A3504B0A00ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64,
};   // 0x0039CD20
static const CgsID kLogPayloadSounds[17] = {
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0xCFC16CD7C5E60A00ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0xCFC16CD7C5E60A00ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64,
};   // 0x0039CDA8
static const CgsID kHayBalePayloadSounds[17] = {
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x767167278D650A00ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x767167278D650A00ui64, 0x0000000000000000ui64,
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
    0x537E906654C18AA6ui64, 0x5941A311061CF700ui64,
    0x0000000000000000ui64, 0x5941A311061CF700ui64,
    0x5941A311061CF700ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x5941A311061CF700ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x5941A311061CF700ui64, 0x5941A311061CF700ui64,
    0x5941A311061CF700ui64, 0xCFC16BCBACFD55A6ui64,
    0xCFC16BCBACFD55A6ui64, 0xCFC16BCBACFD55A6ui64,
    0x5941A311061CF700ui64,
};   // 0x0039CF40
static const CgsID kContainerPayloadSounds[17] = {
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x5B568999817AD900ui64,
    0x5B568999817AD900ui64, 0x5B568999817AD900ui64,
    0x0000000000000000ui64, 0x5B568999817AD900ui64,
    0x941C524F385610A6ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0xA04E303B8D1D0A00ui64,
    0xA04E303B8D1D0A00ui64, 0xA04E303B8D1D0A00ui64,
    0x5B568999817AD900ui64,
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
unsigned int g_hornOdds = 12;                         // 0x003EC404
float g_hornLoopVolume = 0.48f;                             // 0x003EC408
float g_radiatorSteamVolume = 0.4f;                              // 0x003EC40C volume of the alarm loop
float g_carFireVolume = 0.8f;                              // 0x003EC410 volume of the track loops
float g_trackAudioConeCos = 0.17364818f;                 // 0x003EC414
float g_crashStreamScale = 0.7f;                              // 0x003EC418
float g_crashStreamScaleStart = 2.0f;                              // 0x003EC41C
float g_audio3EC420 = 1.0f;                              // 0x003EC420 (nothing reads it)
float g_sfxGainCScale = 0.3f;                            // 0x003EC424
int g_audio3EC428 = 1;                                   // 0x003EC428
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
// A random factor around 1: 1 +- amount (the generator is the alarm picker's).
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

extern int g_crashSoundMonitorId;               // 0x003EC42C (data, placeholder name): reset to 0 when still -1
extern const char *g_payloadBarrelGroup;   // 0x3EC3A4 (.data pointer to the value group name)
extern const char *g_payloadCrateGroup;   // 0x3EC3A8 (.data pointer to the value group name)
extern const char *g_payloadBoatGroup;   // 0x3EC3AC (.data pointer to the value group name)
extern const char *g_payloadHayBaleGroup;   // 0x3EC3B0 (.data pointer to the value group name)
extern const char *g_payloadHayDrumGroup;   // 0x3EC3B4 (.data pointer to the value group name)
extern const char *g_payloadCableDrumGroup;   // 0x3EC3B8 (.data pointer to the value group name)
extern const char *g_payloadContainerGroup;   // 0x3EC3BC (.data pointer to the value group name)
extern const char *g_payloadLogGroup;   // 0x3EC3C0 (.data pointer to the value group name)
extern const char *g_payloadSoundCfg;         // 0x003EC32C (.data pointer to the Sound/Tracks cfg path format)
extern float g_crashStreamScale;             // 0x003EC418 (.data float, placeholder name)
extern float g_crashStreamScaleStart;             // 0x003EC41C (.data float 2.0, placeholder name)

// FUNCTION: 0x0014a710
// Loads the track-audio block's tuning defaults (cue distances, volumes, pitch windows) and registers
// the Max/Min Impulse and Volume values of eight kinds of prop with the value database.
// The order of the stores must stay: it decides which register holds each constant.
void CAudioGame1150::LoadTuningDefaults()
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
    t->m_largeBodyPart.flaggedVolume = 0.7f;
    t->m_largeBodyPart.plainVolume = 0.5f;

    t->m_smallBodyPart.min = 8e+02f;
    t->m_smallBodyPart.max = 5e+03f;
    t->m_smallBodyPart.maxPitch = 1.1f;
    t->m_smallBodyPart.minVolume = 0.2f;
    t->m_smallBodyPart.minPitch = 0.8f;
    t->m_smallBodyPart.maxVolume = 1.0f;
    t->m_smallBodyPart.flaggedVolume = 0.7f;
    t->m_smallBodyPart.plainVolume = 0.5f;

    t->m_looseWheel.min = 1e+03f;
    t->m_looseWheel.max = 2.5e+03f;
    t->m_looseWheel.minVolume = 0.7f;
    t->m_looseWheel.maxVolume = 1.0f;
    t->m_looseWheel.minPitch = 0.8f;
    t->m_looseWheel.maxPitch = 1.2f;
    t->m_looseWheel.flaggedVolume = 1.0f;
    t->m_looseWheel.plainVolume = 1.0f;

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
    t->m_718.min = 15.0f;
    t->m_718.max = 8e+01f;
    t->m_718.minVolume = 0.5f;
    t->m_718.maxVolume = 0.75f;
    t->m_718.minPitch = 0.9f;
    t->m_718.maxPitch = 1.1f;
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
// distances/volumes of the cue windows and the replay listener gain.
// The order of the 0x528-0x574 stores must stay: it decides which registers hold the constants.
void CAudioGame1150::Init()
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
    t->m_loopFadeInEnd[1] = 55.0f;
    t->m_loopFadeInStart[1] = 2.5f;
    t->m_loopPitchMax[1] = 1.2f;
    t->m_loopPitchMin[1] = 1.0f;
    t->m_loopBendEnd[1] = 15.0f;
    t->m_loopBendStart[1] = 5.5f;
    t->m_loopGainMax[1] = 0.2f;
    t->m_loopGainMin[1] = 0.0f;
    t->m_loopFadeOutGain[1] = 1.0f;
    t->m_loopFadeInGain[1] = 1.0f;
    t->m_loopFadeInEnd[0] = 50.0f;
    t->m_loopFadeInStart[0] = 2.0f;
    t->m_loopPitchMax[0] = 0.9f;
    t->m_loopPitchMin[0] = 0.6f;
    t->m_loopBendEnd[0] = 20.0f;
    t->m_loopBendStart[0] = 4.0f;
    t->m_loopGainMax[0] = 0.5f;
    t->m_loopGainMin[0] = 0.0f;
    t->m_loopFadeOutGain[0] = 0.9f;
    t->m_loopFadeInGain[0] = 1.0f;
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
    t->m_93e = false;
    t->m_prepareState = 1;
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
extern const CgsID kCrashHornSound;       // 0x0039CB30 (generic bank: +0x84C, the second car alarm)
extern const CgsID kCreakSound;       // 0x0039CB48 (track bank -> +0x844)
extern const CgsID kAtmosSound;       // 0x0039CB40 (track bank -> +0x848)
extern const CgsID kCarFireSound;       // 0x0039CB50 (track bank -> +0x858)
extern const CgsID kHeartSound;       // 0x0039CB60 (track bank -> +0x85C)
extern const CgsID kGlassDebrisSound;        // 0x0039CB80 (track bank, looped -> +0x854, the scrape loop)

// The game-mode rules object's type queries, slots 36/37 (the same view as sfxplayer.cpp's).
class CTrkModeTypes
{
public:
    virtual void Construct(); virtual void Prepare(); virtual void Update(); virtual void UpdateCameras();
    virtual void Release(); virtual void Destruct(); virtual void StartLoadingTrack(); virtual void OnQuit();
    virtual void HasStageFinished(); virtual void StartReplay(); virtual void GetHUDType(); virtual void GetRacePositionType();
    virtual void GetResultsPageType(); virtual void GetTitleType(); virtual void GetAIMode(); virtual void GetCheckpointMarkerFlags();
    virtual void GetScoreModeFlags(); virtual void GetResultsPageString(); virtual void OnCrashStart(); virtual void OnPreCrashReset();
    virtual void OnPostCrashReset(); virtual void OnNonFatalCollision(); virtual void OnPropHit(); virtual void OnTakedown();
    virtual void OnBoostStart(); virtual void OnRaceCarCollision(); virtual void OnRaceCarStartNewLap(); virtual void OnWorldPrepared();
    virtual void UpdateLoading(); virtual void OnPlayerCarDeath(); virtual void OnNetworkCarDeath(); virtual void OnRaceCarFinished();
    virtual void OnGameOwnerChanged(); virtual void ClearUpCrash(); virtual void PlayerCarShouldResetAtFrontOfPack(); virtual void CarsBecomeFragileAfterBeingSlammed();
    virtual int  GetType();             // slot 36 (+0x90)
    virtual int  GetSubType();          // slot 37 (+0x94)
};

// CVoiceList::CountKind1 0x1CC110, expanded inline in 0x14B600.
static __forceinline int TrkCountKind1(CVoiceList *list)
{
    int n = 0;
    for (CVoiceNode *v = list->m_head; v; v = v->m_next) {
        if (v->m_kind == 1)
            n++;
    }
    return n;
}

// The inlined voice stop of 0x14B600 (same shape as StopGlassDebris).
static __forceinline void TrkStopSfxVoice(CSfxVoice *v)
{
    if (v) {
        RwSoundStop(v->sound, 0);
        RwSoundSetCallback(v->sound, 0);
        v->active = false;
        v->level = 0.0f;
        v->flags &= 1;
    }
}

// FUNCTION: 0x0014b600 Prepare
// The track audio load step (g_trackAudio, polled until it returns true). State (+0x00) 1/0x17/0x18 loads
// the prop bank into +0x880 ("sound\crashmod.awd" in a replay, else MakeSoundPath("g_crsh04")), registers the
// prop impulse/volume values from "Sound/Tracks/<track>.cfg", finds the track sounds, resets the voices,
// the six loops and the crash stream (+0x884, "tracks\crash%d.rws"); state 2 opens the road-rage/crash-mode
// stream (+0x888) for mode type 6 or sub-type 3..5; state 3 waits for it. Other states return true.
bool CAudioGame1150::Prepare()
{
    CONV_STACK_THIS();
    CTrackAudio *t = (CTrackAudio *)this;
    switch (t->m_prepareState) {
    case 1:
    case 0x17:
    case 0x18: {
        if (!t->m_bank) {
            if (!t->m_bankLoading) {
                if (g_game.IsCrashMode()) {
                    strcpy(t->m_bankPath, "sound\\crashmod.awd");
                } else {
                    char path[0x100];
                    MakeSoundPath("g_crsh04", "sound\\", ".awd", path, 2);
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
        int *seed = (int *)((char *)this + 0x520);     // &m_randA, see below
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
        t->m_hornSound = g_soundMgr.m_banks.FindSound(&kCrashHornSound, 0);
        t->m_creakSound = FindBankSound(t->m_bank, &kCreakSound, 0);
        t->m_atmosSound = FindBankSound(t->m_bank, &kAtmosSound, 0);
        t->m_carFireSound = FindBankSound(t->m_bank, &kCarFireSound, 0);
        t->m_heartSound = FindBankSound(t->m_bank, &kHeartSound, 0);
        TrkStopSfxVoice(SFX_VOICE(t->m_hornVoice));
        TrkStopSfxVoice(SFX_VOICE(t->m_radiatorSteamVoice));
        TrkStopSfxVoice(SFX_VOICE(t->m_870));
        TrkStopSfxVoice(SFX_VOICE(t->m_86c));
        CVoice *airRam = t->m_airRamVoice;
        if (airRam && airRam->m_id == t->m_airRamVoiceId && airRam->IsPlaying())
            t->m_airRamVoice->Stop();
        TrkStopSfxVoice(SFX_VOICE(t->m_carFireVoice));
        TrkStopSfxVoice(SFX_VOICE(t->m_heartbeatVoice));
        t->m_airRamVoice = 0;
        t->m_hornVoice = 0;
        t->m_radiatorSteamVoice = 0;
        t->m_870 = 0;
        t->m_86c = 0;
        t->m_carFireVoice = 0;
        t->m_heartbeatVoice = 0;
        t->m_loopStarted = false;
        t->m_8d7 = false;
        for (int i = 0; i < 6; i++)
            ((CAmbientAudio *)&t->m_loops[i])->Reset();
        t->m_glassDebrisSound = FindBankSound(t->m_bank, &kGlassDebrisSound, 1);
        TrkStopSfxVoice(SFX_VOICE(t->m_glassDebrisVoice));
        t->m_glassDebrisVoice = 0;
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
        t->m_93e = false;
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
        t->m_prepareState = 2;
    }
        // fall through
    case 2:
        break;
    case 3:
        goto wait_stream;
    default:
        return true;
    }
    {
        CLink *cur = g_game.current;
        CTrkModeTypes *mode = cur ? (CTrkModeTypes *)cur->mode : 0;
        if (!mode || !(mode->GetType() == 6 || mode->GetSubType() == 3 || mode->GetSubType() == 4 ||
                       mode->GetSubType() == 5)) {
            t->m_prepareState = 0x17;
            return true;
        }
        CStreamVoice *s = t->m_crash3Stream;
        if (s) {
            if (s->state != 5 && s->state != 4) {
                s->state = 5;
                RwStreamSetState(s->handle, 1);
            }
            s->m_wasPlaying = 0;
            t->m_crash3Stream->Close();
        } else {
            t->m_crash3Stream = ((CFeVoicePool *)&g_soundMgr.m_voicePool)->Acquire(0);
        }
        t->GetTrackSoundDir(t->m_crash3StreamPath);
        strcat(t->m_crash3StreamPath, g_crash3StreamName);
        t->m_prepareState = 3;
    }
wait_stream:
    if (t->m_crash3Stream->state != 1 &&
        TrkCountKind1((CVoiceList *)&g_soundMgr.m_voicePool) != 0)
        return false;
    if (!((CFeStreamVoice *)t->m_crash3Stream)->Open(t->m_crash3StreamPath, 0, 4, 0))
        return false;
    t->m_crash3StreamPending = true;
    t->m_prepareState = 0x17;
    return true;
}

// FUNCTION: 0x0014c4e0
// Selects the track's audio set index (stored at +0x8C1) from the current race's track id: each track
// has a "_v1" and a "_v2" variant name (us_, eu_ and AS_ regions; c = circuit, m = marathon, p = point-to-point).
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

// The game-mode rules object's slot 36 (+0x90) returns an int (as in src/game/gameobj.cpp).
struct CModeSlot36
{
#define S4(n) virtual void V##n##a(); virtual void V##n##b(); virtual void V##n##c(); virtual void V##n##d();
    S4(0) S4(1) S4(2) S4(3) S4(4) S4(5) S4(6) S4(7) S4(8)
#undef S4
    virtual int GetOfflineGameModeType();
};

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
// the alarm and loop sounds, and works out whether the crash streams and track loops are active. They are while the
// byte at racer +0x18FA is set (g_hudHidden: crash, Impact Time, replay), except in mode type 3 with no boost left.
void CTrackAudio::Update()
{
    CLink *currentLink = g_game.current;
    bool active = false;
    bool boostModeActive = false;
    bool boostEmpty = false;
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
        CModeSlot36 *mode = (CModeSlot36 *)g_game.current->mode;
        if (mode && mode->GetOfflineGameModeType() == 3)
            boostModeActive = true;
    }
    for (int playerIdx = 0; playerIdx < g_raceState.numLocal; playerIdx++) {
        CRacer &racer = g_raceState.racerPool[playerIdx];
        if (racer.progress.crashing)
            active = true;
        if (boostModeActive && racer.progress.carHealth <= 0.0f) {
            active = false;
            boostEmpty = true;
        }
        const CQuat &cameraQuat = *(const CQuat *)g_playerFlows[playerIdx].m_pose.m_orientation;
        m_listenerMatrix[playerIdx] = MakeListenerMatrix(cameraQuat, *(const CVec4 *)(&cameraQuat + 1));   // the pose's m_position; must be read so
    }
    m_clockNotNormal = g_clockState != 1;
    UpdateHornLoop();
    if (boostEmpty) {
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
        if (s->state != 5 && s->state != 4) {
            s->state = 5;
            RwStreamSetState(s->handle, 1);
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
// their voices (flags |= 4, fade times 0.1), unloads the per-track bank, stops the car alarm voices.
// The two voices must be written out separately: a helper with a `CVoice *&` changes the order of the loads.
void CAudioGame1150::Release()
{
    CTrackAudio *track = (CTrackAudio *) this;
    {
        int layer = 0;
        while (layer < 6) {
            CVoice *voice = track->m_loops[layer].m_voices[0];
            if (voice) {
                voice->flags37 |= 4;
                voice->m_fadeA = voice->m_fadeB = kTenth;
                track->m_loops[layer].m_voices[0] = 0;
            }
            voice = track->m_loops[layer].m_voices[1];
            if (voice) {
                voice->flags37 |= 4;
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
            RwSoundStop(alarm->sound, 0);
            RwSoundSetCallback(alarm->sound, 0);
            alarm->active = false;
            alarm->level = 0.0f;
            alarm->flags &= 1;
        }
        track->m_alarmVoices[slot] = 0;
        track->m_alarmCars[slot] = 0;
    }
    track->ReleaseCrashStreams();
    track->m_prepareState = 0x18;
}

// Must stay a wrapper without an aligned object: StartCrashStream gets its `this` in another place otherwise.
static __forceinline void CallStartCrashStream(CTrackAudio *ta, const CVec4 *pos)
{
    ta->StartCrashStream(pos);
}

// Refreshes the layered loop of a racer slot (position, level, volume, life).
static __forceinline void SetTrackLoop(CTrackAudio *ta, int slot, const CVec4 *pos, float level, float scale)
{
    CLayeredLoop *loop = &ta->m_loops[slot];
    int life = loop->m_life;
    loop->m_value = level;
    loop->m_volume = scale;
    *(int *)loop->pad34 = 0;
    *(CVec4 *)loop = *pos;
    if (life < 25)
        loop->m_life = life + 2;
    loop->m_trigger = true;
}

// FUNCTION: 0x0014d0f0
// Feeds a car that scrapes along something into the track audio: keeps a player's layered loop alive, then starts the
// impact cues for its state. The other cars' cues get half the strength or less.
void CTrackCar::PlayWorldContact(CTrackAudio *audio, float dt)
{
    CONV_STACK(audio);
    CVec4 carPos = m_matrix->row[3];
    if (m_racer->m_kind == 0) {
        CLayeredLoop *loop = &audio->m_loops[m_racer->m_slot];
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
        if (m_racer->m_kind == 0 && audio->m_crashStreamOpen && !audio->m_crashStreamPlaying) {
            bool play = true;
            if (g_game.IsCrashMode()) {
                if (m_usedRamp) {
                    audio->StartHeartbeat();
                    if (g_worldTime - audio->m_heartbeatTime < 1.0f)
                        return;
                }
                play = m_touching && audio->m_playerSpeed > krAlarmRange;
            }
            if (play)
                CallStartCrashStream(audio, &carPos);
        }
        if (m_racer->m_kind == 0)
            audio->PlayWorldCrash(&carPos, dt / m_mass, 0);
        else
            audio->PlayWorldCrash(&carPos, dt / m_mass * 0.5f, 0);
    } else {
        if (m_racer->m_kind == 0)
            audio->PlayWorldNudge(&carPos, dt / m_mass * 10.0f);
        else
            audio->PlayWorldNudge(&carPos, dt / m_mass * 0.5f);
    }
}
extern float g_trackAudioConeCos;       // 0x003EC414 (data, placeholder name): the replay listener cone
#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0

extern float g_trackAudioConeCos;       // 0x003EC414 (data, placeholder name): the replay listener cone
#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0

// FUNCTION: 0x0014d2c0
// Plays one of two crash-cue variants (picked by the additive generator) at the car once its window
// (m_trafficWorldHit) has opened (car+0x194 is how hard the hit was). m_trafficHitCooldown gets a
// random delay of 20..39 frames; the voice gets the highest priority.
void CTrackAudio::PlayTrafficWorldHit(CCarEntity *car)
{
    if (m_clockNotNormal)
        return;
    if (m_trafficHitCooldown)
        return;
    float cueTime = ((CCollidingBody *)car)->m_hitStrength;
    if (m_trafficWorldHit.min > cueTime)
        return;
    CVec4 carPos = car->m_matrix->row[3];
    int *rng = &m_randA;
    rng[0] = (rng[0] << 16) + (rng[0] >> 16);
    rng[0] += rng[1];
    rng[1] += rng[0];
    unsigned retriggerRoll = (unsigned)rng[0] % 20;
    float blend = (cueTime - m_trafficWorldHit.min) / (m_trafficWorldHit.max - m_trafficWorldHit.min);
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
    params.m_priority = 3;
    if (g_game.IsCrashMode()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || IsInListenerCone(i, &carPos, g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 120.0f;
        params.m_volume = params.m_volume * krPropVolumeShare;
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
// Plays one of two scrape cues at the car, picked by the additive generator.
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

#define g_hudHidden IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA (the first racer's byte; stride 0x27E0)


#define g_hudHidden IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA (the first racer's byte; stride 0x27E0)

// FUNCTION: 0x0014d5f0 ?PlayGlassFront@CTrackAudio@@QAEXPBUCVec4@@M_N@Z
// Plays the third HUD-hidden cue (window and cooldown in the m_glassFront.. members, sound 0x72231F8BBB3BDC00) at
// worldPos; cueTime places it in the window. Unlike its twins 0x14D8A0/0x14DB50 it has no re-trigger
// flag: lowPriority picks the priority.
void CTrackAudio::PlayGlassFront(const CVec4 *worldPos, float cueTime, bool lowPriority)
{
    if (m_clockNotNormal)
        return;
    bool hidden = false;
    for (int i = 0; i < g_numLocalRacers; i++)
        hidden = hidden || (&g_hudHidden)[i * 0x27E0];
    if (!hidden)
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
    float blend = (cueTime - m_glassFrontMin) / (m_glassFrontMax - m_glassFrontMin);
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
        volume = volume * krPropVolumeShare;
    } else {
        params.m_maxDistance = 15.0f;
    }
    params.m_volume = volume;
    params.m_pitch = 1.0f;
    params.m_sound = FindBankSound(m_bank, &kGlassFrontSound, 1);
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * freqScale;
    params.m_priority = lowPriority ? 1 : 3;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014d8a0
// Plays the HUD-hidden one-shot cue (the m_glassSides.. members, cooldown 30 frames, sound 0x72231F97E86ADBC0), twin of 0x14DB50.
// Only while some local racer's HUD is hidden; `force` overrides an already active cue. The time arrives as a float's bits in `timeBits`.
void CTrackAudio::PlayGlassSides(const CVec4 *pos, void *timeBits, bool force)
{
    float time = *(float *)&timeBits;
    if (m_clockNotNormal)
        return;
    bool hidden = false;
    for (int i = 0; i < g_numLocalRacers; i++)
        hidden = hidden || (&g_hudHidden)[i * 0x27E0];
    if (!hidden)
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
    float frac = (time - m_glassSidesMin) / (m_glassSidesMax - m_glassSidesMin);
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
        volume = volume * krPropVolumeShare;
    } else {
        params.m_maxDistance = 15.0f;
    }
    params.m_volume = volume;
    params.m_pitch = 1.0f;
    params.m_sound = FindBankSound(m_bank, &kGlassSidesSound, 1);
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * freqScale;
    params.m_priority = 3;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014db50
// Starts the one-shot HUD-hidden cue sound at `pos` (sound 0x72231F9BBA8081C0): needs a local racer with the HUD
// hidden; `timeBits` carries the time as a float's bits. Fades volume and pitch along the window in the m_glassWindscreen.. members;
// in a replay it is quieter but reaches farther, and only plays when a local racer's listener faces pos.
void CTrackAudio::PlayGlassWindscreen(const CVec4 *pos, void *timeBits, bool forced)
{
    float time = *(float *)&timeBits;
    if (m_clockNotNormal)
        return;
    bool anyHudHidden = false;
    for (int racer = 0; racer < g_numLocalRacers; racer++)
        anyHudHidden = anyHudHidden || (&g_hudHidden)[racer * 0x27E0];
    if (!anyHudHidden)
        return;
    if (m_glassWindscreenCooldown && !forced)
        return;
    CSoundParams params;
    m_glassWindscreenCooldown = 30;      // cooldown
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    float fade = (time - m_glassWindscreenMin) / (m_glassWindscreenMax - m_glassWindscreenMin);
    fade = ClampF(fade, 0.0f, 1.0f);
    float freqScale = (m_glassWindscreenMaxPitch - m_glassWindscreenMinPitch) * fade + m_glassWindscreenMinPitch;
    float volume = (m_glassWindscreenMaxVolume - m_glassWindscreenMinVolume) * fade + m_glassWindscreenMinVolume;
    if (g_game.IsCrashMode()) {
        bool inListenerCone = false;
        for (int racer = 0; racer < g_numLocalRacers; racer++)
            inListenerCone = inListenerCone || IsInListenerCone(racer, pos, g_trackAudioConeCos);
        if (!inListenerCone)
            return;
        params.m_maxDistance = 45.0f;
        volume = volume * krPropVolumeShare;
    } else {
        params.m_maxDistance = 15.0f;
    }
    params.m_volume = volume;
    params.m_pitch = 1.0f;
    params.m_sound = FindBankSound(m_bank, &kGlassWindscreenSound, 1);
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * freqScale;
    params.m_priority = 3;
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
// Starts the impact sound of what a truck carries: the 64-bit id in the car's record picks the sound table (indexed by
// the track, +0x8C1, set by SelectTrackIndex) and the impulse window (+0x730..+0x7AC: barrel, crate, boat, hay bale, ..)
// that gives the volume. Plays at the car, jittered pitch; in a replay only where a local racer's listener faces
// the car, farther and quieter. An unknown id keeps the constructor's volume (-1).
void CTrackAudio::PlayPayloadHit(CCarEntity *car, float t)
{
    CONV_STACK_ASM(car);
    const SCarPayloadPart *rec = ((CCollidingBody *)car)->m_ownerCar->m_damage->payload->parts + ((CCollidingBody *)car)->m_partIndex;
    unsigned __int64 key = *(const unsigned __int64 *)rec;
    if (krCueRepeatTime > t || m_payloadCooldown)
        return;
    CgsID id;
    CSoundParams params;
    m_payloadCooldown = 4;
    CVec4 *pos = &car->m_matrix->row[3];
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    switch (key) {
    case 0x55784E69E8000000ui64:
        id = kBoatPayloadSounds[m_trackIndex];
        params.m_volume = ImpactVolume(t, m_payloads[PAYLOAD_BOAT]);
        break;
    case 0x537E8FD3B1000000ui64:
        id = kBarrelPayloadSounds[m_trackIndex];
        params.m_volume = ImpactVolume(t, m_payloads[PAYLOAD_BARREL]);
        break;
    case 0x5970064FC9FA8000ui64:
        id = kCableDrumPayloadSounds[m_trackIndex];
        params.m_volume = ImpactVolume(t, m_payloads[PAYLOAD_CABLE_DRUM]);
        break;
    case 0x5B568999817A5C00ui64:
        id = kContainerPayloadSounds[m_trackIndex];
        params.m_volume = ImpactVolume(t, m_payloads[PAYLOAD_CONTAINER]);
        break;
    case 0x5BBA30EB90C68000ui64:
        id = kCratePayloadSounds[m_trackIndex];
        params.m_volume = ImpactVolume(t, m_payloads[PAYLOAD_CRATE]);
        break;
    case 0x8FB24F74B8000000ui64:
        id = kLogPayloadSounds[m_trackIndex];
        if (m_payloads[PAYLOAD_LOG].minImpulse >= t)
            return;
        params.m_volume = ImpactVolume(t, m_payloads[PAYLOAD_LOG]);
        break;
    case 0x76716724D9535000ui64:
        id = kHayDrumPayloadSounds[m_trackIndex];
        params.m_volume = ImpactVolume(t, m_payloads[PAYLOAD_HAY_DRUM]);
        break;
    case 0x76716724D92C4000ui64:
        id = kHayBalePayloadSounds[m_trackIndex];
        params.m_volume = ImpactVolume(t, m_payloads[PAYLOAD_HAY_BALE]);
        break;
    }
    params.m_pitch = 1.0f;
    params.m_sound = g_soundMgr.m_banks.FindSound(&id, 1);
    if (!params.m_sound)
        return;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
    params.m_frequency *= Jitter(kTenth);
    params.m_priority = 3;
    if (g_game.IsCrashMode()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || ListenerFaces(this, i, &car->m_matrix->row[3], g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 1.5e+02f;
        params.m_volume = params.m_volume * krPropVolumeShare;
    } else {
        params.m_maxDistance = 5e+01f;
    }
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014e510
// Starts a prop's impact sound (idx picks one of the records of LoadTuningDefaults at +0x190) once its window has opened:
// ramps the level along the window, takes a random share off it and plays it with fixed mix levels.
void CTrackAudio::PlayPropHit(int idx, const CVec4 *pos, bool one, float f)
{
    CONV_STACK_THIS();
    CSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    float start = m_propSounds[idx].minImpulse, end = m_propSounds[idx].maxImpulse;
    float a = m_propSounds[idx].minVolume, b = m_propSounds[idx].maxVolume;
    CgsID id = m_propSounds[idx].id;
    if (start > f) {
        return;
    }
    if (m_propCooldown[idx]) {
        return;
    }
    m_propCooldown[idx] = 4;
    float frac = (f - start) / (end - start);
    frac = ClampF(frac, 0.0f, 1.0f);
    // Must be LerpF: `(b - a) * frac + a` in one expression gives another order.
    float level = LerpF(a, b, frac);
    m_randA = (m_randA << 16) + (m_randA >> 16);
    m_randA += m_randB;
    m_randB += m_randA;
    // Kept as a local: it decides the order of the multiplications.
    float r = (float)(unsigned) m_randA * g_breakerRandScale;
    params.m_volume = (level - r * m_propVolumeSpread * level);
    if (one) {
        params.m_volume *= 0.5f;
    }
    params.m_pitch = 1.0f;
    params.m_sound = g_soundMgr.m_banks.FindSound(&id, 1);
    if (params.m_sound) {
        params.m_frequency = (float)(unsigned) params.m_sound->m_data->m_sampleRate;
        params.m_frequency = params.m_frequency * Jitter(0.1f);
        params.m_priority = 3;
        params.m_maxDistance = krSoundRange50;
        CVoice *voice = g_soundMgr.m_player.Play(&params);
        if (voice) {
            voice->SetMixLevels(krNearMixFrontLeft, krNearMixFrontRight, krNearMixCentre, krNearMixSub, krNearMixRearLeft, krNearMixRearRight, 0);
        }
    }
}

// FUNCTION: 0x0014e780
// Dispatches on the kind of the part (0,1,4,5 one handler; 2,3,6 the other). Must stay a chain of tests: a switch gives a jump table.
void CTrackAudio::PlayBodyPartHit(char flag, int type, const CVec4 *pos, float t)
{
    CONV_STACK_THIS();
    CONV_STACK(pos);
    if (type == 0) {
        PlayLargeBodyPartHit(pos, t, flag);
        return;
    }
    if (type == 1) {
        PlayLargeBodyPartHit(pos, t, flag);
        return;
    }
    if (type == 2) {
        PlaySmallBodyPartHit(pos, t, flag);
        return;
    }
    if (type == 3) {
        PlaySmallBodyPartHit(pos, t, flag);
        return;
    }
    if (type == 4) {
        PlayLargeBodyPartHit(pos, t, flag);
        return;
    }
    if (type == 5) {
        PlayLargeBodyPartHit(pos, t, flag);
        return;
    }
    if (type == 6) {
        PlaySmallBodyPartHit(pos, t, flag);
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
// Starts the layered loop of each car of type 2 in the pair, at the place of the contact, 2.5 times as loud
// when the other side is of type 0/1/2; then the plain start for a pair of types 3/4.
void CTrackAudio::PlayCarHit(const CVec4 *pos, const CCollidingPair *pair, float t)
{
    float scale = 1.0f;
    if (pair->m_a->m_type == 2) {
        CCueCarLoop *car = (CCueCarLoop *)pair->m_a->m_car;
        int slot = car->m_racer->m_slot;
        signed char otherType = pair->m_b->m_type;
        float level = car->m_speed;
        if (otherType == 0 || otherType == 1 || otherType == 2)
            scale *= 2.5f;
        CLayeredLoop *loop = &m_loops[slot];
        loop->m_value = level;
        *(int *)loop->pad34 = 0;
        loop->m_volume = scale;
        *(CVec4 *)loop = *pos;
        if (loop->m_life < 25)
            loop->m_life = loop->m_life + 2;
        loop->m_trigger = true;
        if (car->m_crashed)
            PlayCarCrash(pos, t);
        else
            PlayCarNudge(pos, t);
    }
    if (pair->m_b->m_type == 2) {
        CCueCarLoop *car = (CCueCarLoop *)pair->m_b->m_car;
        int slot = car->m_racer->m_slot;
        signed char otherType = pair->m_a->m_type;
        float level = car->m_speed;
        if (otherType == 0 || otherType == 1 || otherType == 2)
            scale *= 2.5f;
        else if (otherType == 1 || otherType == 2) {
            scale *= 2.5f;
        }
        CLayeredLoop *loop = &m_loops[slot];
        loop->m_value = level;
        *(int *)loop->pad34 = 0;
        loop->m_volume = scale;
        *(CVec4 *)loop = *pos;
        if (loop->m_life < 25)
            loop->m_life += 2;
        loop->m_trigger = true;
        if (car->m_crashed)
            PlayCarCrash(pos, t);
        else
            PlayCarNudge(pos, t);
    }
    signed char typeA = pair->m_a->m_type;
    if (typeA == 3 || typeA == 4) {
        signed char typeB = pair->m_b->m_type;
        if (typeB == 3 || typeB == 4)
            PlayCarCrash(pos, t);
    }
}

// CallBodyPartHit and CallPropHit must stay wrappers without an aligned object: called straight from DealWithObjectObjectCollision, which has a
// CVec4 of its own, the functions below them get other registers.
static __forceinline void CallBodyPartHit(CTrackAudio *ta, char flag, int type, const CVec4 *pos, float t)
{
    ta->PlayBodyPartHit(flag, type, pos, t);
}

static __forceinline void CallPropHit(CTrackAudio *ta, int idx, const CVec4 *pos, float t)
{
    ta->PlayPropHit(idx, pos, 0, t);
}

// FUNCTION: 0x0014e960
// Starts the sound of two objects that touch, by their types (0-4 a car, 5-6 a prop, 7 a loose part of a car).
void CTrackAudio::DealWithObjectObjectCollision(const CCollidingPair *pair)
{
    signed char typeA = pair->m_a->m_type;
    CVec4 pos;
    pos = pair->m_pos;
    switch (typeA) {
    case 0: case 1: case 2: case 3: case 4:
        switch (pair->m_b->m_type) {
        case 0: case 1: case 2: case 3: case 4:
            PlayCarHit(&pos, pair, pair->m_t);
            return;
        case 5: case 6:
            if (typeA != 0) {
                CCollidingBody *carB = pair->m_b->m_car;
                if (carB->m_prop)
                    CallPropHit(this, g_propKinds[carB->m_prop[2]], &pos, pair->m_t);
            }
            return;
        case 7: {
            CCollidingBody *carB = pair->m_b->m_car;
            if (!carB->m_partKind)
                PlayWheelHit(false, &carB->m_matrix->row[3], carB->m_hitStrength);
            else
                CallBodyPartHit(this, 0, carB->m_partIndex, &carB->m_matrix->row[3], carB->m_hitStrength);
            return;
        }
        }
        break;
    case 5: case 6:
        switch (pair->m_b->m_type) {
        case 0: case 1: case 2: case 3: case 4:
            PlayCarHit(&pos, pair, pair->m_t);
            return;
        case 5: case 6:
            if (pair->m_b->m_type != 0) {
                CCollidingBody *carB = pair->m_b->m_car;
                if (carB->m_prop)
                    CallPropHit(this, g_propKinds[carB->m_prop[2]], &pos, pair->m_t);
            }
            return;
        case 7: {
            CCollidingBody *carB = pair->m_b->m_car;
            if (!carB->m_partKind)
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
void CTrackAudio::PlayBodyDeform(const CVec4 *pos, float t)
{
    if (m_bank) {
        if (t > m_glassFrontMin)
            PlayGlassFront(pos, t, 0);
        PlayLargePartDeform(pos, t);
    }
}

// FUNCTION: 0x0014eb00 ?PlayLargePartDeform@CTrackAudio@@QAEXPBUCVec4@@M@Z
// Plays the cue whose time window is at +0x5E0 once, at position `pos`: volume and pitch fade
// across the window as `time` advances; in a replay it is quieter but reaches farther.
// Here and in the functions below, the `rateScale` / `jitter` local must stay: it decides the order of the multiplications.
void CTrackAudio::PlayLargePartDeform(const CVec4 *pos, float time)
{
    if (m_clockNotNormal || m_largeDeform.min > time || m_largePartCooldown)
        return;
    float progress = (time - m_largeDeform.min) / (m_largeDeform.max - m_largeDeform.min);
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
    params.m_priority = 3;
    if (g_game.IsCrashMode()) {
        params.m_maxDistance = 105.0f;
        params.m_volume = params.m_volume * krPropVolumeShare;
    } else {
        params.m_maxDistance = 35.0f;
    }
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014ecb0
// Starts the one-shot track sound (the pitch-shifted cue) at `pos` when its time window
// (m_smallDeform) has opened: volume and pitch are interpolated across the window. In a replay
// it only plays when a local racer's listener faces the position, quieter but farther.
void CTrackAudio::PlaySmallPartDeform(const CVec4 *pos, float time)
{
    if (m_clockNotNormal || m_smallDeform.min > time || m_smallPartCooldown)
        return;
    float windowFrac = (time - m_smallDeform.min) / (m_smallDeform.max - m_smallDeform.min);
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
    params.m_priority = 3;
    if (g_game.IsCrashMode()) {
        bool listenerFacing = false;
        for (int racer = 0; racer < g_numLocalRacers; racer++) {
            listenerFacing = listenerFacing || IsInListenerCone(racer, pos, g_trackAudioConeCos);
        }
        if (!listenerFacing)
            return;
        params.m_maxDistance = 105.0f;
        params.m_volume = params.m_volume * krPropVolumeShare;
    } else {
        params.m_maxDistance = 35.0f;
    }
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014eea0
// Starts the one-shot track cue at `pos` once its time window (0x6A0..0x6A4) has opened and the retrigger
// counter (0x8C8) is clear; the volume/pitch are interpolated across the window and the next retrigger
// delay (20..39) is drawn from the random generator. In replays it only plays if a local view sees `pos`.
void CTrackAudio::PlayWorldNudge(const CVec4 *pos, float time)
{
    if (m_worldNudge.min > time)
        return;
    if (m_worldHitCooldown)
        return;
    m_randA = (m_randA << 16) + (m_randA >> 16);
    m_randA += m_randB;
    m_randB += m_randA;
    unsigned retriggerDelay = (unsigned)m_randA % 20;
    float windowFrac = (time - m_worldNudge.min) / (m_worldNudge.max - m_worldNudge.min);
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
    params.m_priority = 3;
    if (g_game.IsCrashMode()) {
        bool visible = false;
        for (int viewIndex = 0; viewIndex < g_numLocalRacers; viewIndex++)
            visible = visible || IsInListenerCone(viewIndex, pos, g_trackAudioConeCos);
        if (!visible)
            return;
        params.m_maxDistance = 150.0f;
        params.m_volume = params.m_volume * krPropVolumeShare;
    } else {
        params.m_maxDistance = krSoundRange50;
    }
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014f130 ?PlayWorldCrash@CTrackAudio@@QAEXPBUCVec4@@M_N@Z
// Starts the one-shot cue of the window m_worldCrash (m_worldHitCooldown = 20) and drops m_heartbeatVoice when
// m_heartbeatStarted is set; twice as loud when m_clockNotNormal is set, farther but quieter in a replay. `lowPriority` picks the priority.
void CTrackAudio::PlayWorldCrash(const CVec4 *pos, float time, bool lowPriority)
{
    if (m_worldCrash.min > time)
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
    float frac = (time - m_worldCrash.min) / (m_worldCrash.max - m_worldCrash.min);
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
    params.m_priority = lowPriority ? 1 : 2;
    if (g_game.IsCrashMode()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || IsInListenerCone(i, pos, g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 150.0f;
        params.m_volume = params.m_volume * krPropVolumeShare;
    } else {
        params.m_maxDistance = krSoundRange50;
    }
    CVoice *voice = g_soundMgr.m_player.Play(&params);
    if (voice)
        voice->SetMixLevels(krPropMixFrontLeft, krPropMixFrontRight, krPropMixCentre, krPropMixSub, krPropMixRearLeft, krPropMixRearRight, 1);
}

// FUNCTION: 0x0014f3e0
// Starts the one-shot cue sound of the window m_carNudge once `time` has reached it (m_carHitCooldown
// is then set to 20 + a random 0..19). Volume and pitch are faded along the window, volume is doubled
// when m_clockNotNormal is set. In a replay it only plays where a local racer's listener faces `pos`, quieter but farther.
void CTrackAudio::PlayCarNudge(const CVec4 *pos, float time)
{
    if (m_carNudge.min > time)
        return;
    if (m_carHitCooldown)
        return;
    m_randA = (m_randA << 16) + (m_randA >> 16);
    m_randA += m_randB;
    m_randB += m_randA;
    unsigned randomDelay = (unsigned)m_randA % 20;
    float fade = (time - m_carNudge.min) / (m_carNudge.max - m_carNudge.min);
    m_carHitCooldown = (unsigned char)(randomDelay + 20);
    fade = ClampF(fade, 0.0f, 1.0f);
    float volume = (m_carNudge.maxVolume - m_carNudge.minVolume) * fade + m_carNudge.minVolume;
    float freqScale = (m_carNudge.maxPitch - m_carNudge.minPitch) * fade + m_carNudge.minPitch;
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
        params.m_volume = params.m_volume * krPropVolumeShare;
    } else {
        params.m_maxDistance = krSoundRange40;
    }
    params.m_priority = 12;
    CVoice *voice = g_soundMgr.m_player.Play(&params);
    if (voice)
        voice->SetMixLevels(krPropMixFrontLeft, krPropMixFrontRight, krPropMixCentre, krPropMixSub, krPropMixRearLeft, krPropMixRearRight, 1);
}

// FUNCTION: 0x0014f690
// Starts the one-shot cue of the window m_carCrash (m_carHitCooldown = 20), fading volume and pitch along
// the window; louder when m_clockNotNormal is set; in a replay it plays only where a local racer's listener faces pos
// (farther, quieter). Unless m_crashCopyCooldown runs, two jittered copies follow (m_crashCopyPitchA and ..B),
// each moved in x and z by up to 2 m. Their offsets must stay one operation per statement, with the generator written out.
void CTrackAudio::PlayCarCrash(const CVec4 *pos, float t)
{
    if (m_carCrash.min > t)
        return;
    if (m_carHitCooldown)
        return;
    if (m_crashStreamOpen && !m_crashStreamPlaying)
        CallStartCrashStream(this, pos);
    float frac = (t - m_carCrash.min) / (m_carCrash.max - m_carCrash.min);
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
    params.m_priority = 3;
    if (g_game.IsCrashMode()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || IsInListenerCone(i, pos, g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 150.0f;
        params.m_volume = params.m_volume * krPropVolumeShare;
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
// Dispatches on the crash kind: 0/1/4/5 take one handler, 2/3/6 the other. The gotos must stay: they put each
// handler after the last test that reaches it, as in the game.
void CTrackAudio::PlayPartRemove(int type, const CVec4 *pos, float t)
{
    CONV_STACK(pos);
    if (type == 0) goto handlerA;
    if (type == 1) goto handlerA;
    if (type == 2) goto handlerB;
    if (type == 3) goto handlerB;
    if (type == 4) goto handlerA;
    if (type == 5) {
    handlerA:
        PlayLargePartRemove(pos, t);
        return;
    }
    if (type == 6) {
    handlerB:
        PlaySmallPartRemove(pos, t);
    }
}

// FUNCTION: 0x0014fc80
// Like PlaySmallPartDeform for the cue whose time window is at +0x610: fades its volume and pitch across the window
// and starts the one-shot sound. The cone flag must stay inside the replay block.
void CTrackAudio::PlayLargePartRemove(const CVec4 *pos, float time)
{
    if (m_clockNotNormal || m_largeRemove.min > time || m_largePartCooldown)
        return;
    float fade = (time - m_largeRemove.min) / (m_largeRemove.max - m_largeRemove.min);
    m_largePartCooldown = 4;
    fade = ClampF(fade, 0.0f, 1.0f);
    float pitch = (m_largeRemove.maxPitch - m_largeRemove.minPitch) * fade + m_largeRemove.minPitch;
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_volume = (m_largeRemove.maxVolume - m_largeRemove.minVolume) * fade + m_largeRemove.minVolume;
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
        params.m_volume = params.m_volume * krPropVolumeShare;
    } else {
        params.m_maxDistance = krSoundRange40;
    }
    params.m_priority = 3;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014fe60
// Like PlaySmallPartDeform for the cue whose time window is at +0x628: fades its volume and pitch across the window
// and starts the one-shot sound. The cone flag must stay inside the replay block.
void CTrackAudio::PlaySmallPartRemove(const CVec4 *pos, float time)
{
    if (m_clockNotNormal || m_smallRemove.min > time || m_smallPartCooldown)
        return;
    float fade = (time - m_smallRemove.min) / (m_smallRemove.max - m_smallRemove.min);
    m_smallPartCooldown = 7;
    fade = ClampF(fade, 0.0f, 1.0f);
    float pitch = (m_smallRemove.maxPitch - m_smallRemove.minPitch) * fade + m_smallRemove.minPitch;
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_volume = (m_smallRemove.maxVolume - m_smallRemove.minVolume) * fade + m_smallRemove.minVolume;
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
        params.m_volume = params.m_volume * krPropVolumeShare;
    } else {
        params.m_maxDistance = krSoundRange40;
    }
    params.m_priority = 3;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x00150040
// Starts the one-shot fade sound of the cue window m_largeBodyPart (like 0x150480): once its start time has come
// ramps the volume and pitch along the window, and plays it at `pos`. In a replay it only plays when a local
// racer's listener faces the position, quieter but farther.
void CTrackAudio::PlayLargeBodyPartHit(const CVec4 *pos, float time, char useAltVolume)
{
    if (m_clockNotNormal)
        return;
    if (m_largeBodyPart.min > time)
        return;
    if (m_largeBodyPartCooldown)
        return;
    float frac = (time - m_largeBodyPart.min) / (m_largeBodyPart.max - m_largeBodyPart.min);
    m_largeBodyPartCooldown = 15;
    frac = ClampF(frac, 0.0f, 1.0f);
    float level = (m_largeBodyPart.maxVolume - m_largeBodyPart.minVolume) * frac + m_largeBodyPart.minVolume;
    float volume;
    if (useAltVolume)
        volume = m_largeBodyPart.flaggedVolume * level;
    else
        volume = m_largeBodyPart.plainVolume * level;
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
        params.m_volume = params.m_volume * krPropVolumeShare;
    } else {
        params.m_maxDistance = krSoundRange40;
    }
    params.m_priority = 3;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x00150260
// Starts the one-shot fade sound of the cue window at +0x660 (twin of 0x150040, state byte +0x8CF = 10):
// once its start time has come, ramps volume and pitch along the window and plays it at `pos`.
// In a replay it only plays when a local racer's listener faces the position, quieter but farther.
void CTrackAudio::PlaySmallBodyPartHit(const CVec4 *pos, float time, char useAltVolume)
{
    if (m_clockNotNormal)
        return;
    if (m_smallBodyPart.min > time)
        return;
    if (m_smallBodyPartCooldown)
        return;
    float frac = (time - m_smallBodyPart.min) / (m_smallBodyPart.max - m_smallBodyPart.min);
    m_smallBodyPartCooldown = 10;
    frac = ClampF(frac, 0.0f, 1.0f);
    float level = (m_smallBodyPart.maxVolume - m_smallBodyPart.minVolume) * frac + m_smallBodyPart.minVolume;
    float volume;
    if (useAltVolume)
        volume = m_smallBodyPart.flaggedVolume * level;
    else
        volume = m_smallBodyPart.plainVolume * level;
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
        params.m_volume = params.m_volume * krPropVolumeShare;
    } else {
        params.m_maxDistance = krSoundRange40;
    }
    params.m_priority = 3;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x00150480
// Starts the one-shot fade-in voice: once the fade time has come, ramps volume and pitch along the
// window m_looseWheel. The volume must stay a multiplication in each arm, not `(flag ? a : b) * level`.
void CTrackAudio::PlayWheelHit(bool useVolumeA, const CVec4 *pos, float time)
{
    if (m_clockNotNormal)
        return;
    if (m_looseWheel.min > time)
        return;
    if (m_looseWheelCooldown)
        return;
    float progress = (time - m_looseWheel.min) / (m_looseWheel.max - m_looseWheel.min);
    m_looseWheelCooldown = 5;
    progress = ClampF(progress, 0.0f, 1.0f);
    float level = (m_looseWheel.maxVolume - m_looseWheel.minVolume) * progress + m_looseWheel.minVolume;
    float volume;
    if (useVolumeA)
        volume = m_looseWheel.flaggedVolume * level;
    else
        volume = m_looseWheel.plainVolume * level;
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
        params.m_priority = 3;
        g_soundMgr.m_player.Play(&params);
    }
    }
}

// FUNCTION: 0x00150620
// Stops the voice at +0x864 and forgets it.
void CTrackAudio::StopGlassDebris()
{
    CSfxVoice *voice = (CSfxVoice *)m_glassDebrisVoice;
    if (voice) {
        RwSoundStop(voice->sound, 0);
        RwSoundSetCallback(voice->sound, 0);
        voice->active = false;
        voice->level = 0.0f;
        voice->flags &= 1;
        m_glassDebrisVoice = 0;
    }
}

// The racer fields read by 0x151D30 (TODO(merge): game/racers.h's CRacer).
struct CRacerCarInfo
{
    char          pad00[0xB0];
    CVec4         m_vel;                // +0xB0
    char          padC0[0x212 - 0xC0];
    bool          m_touching;           // +0x212
    char          pad213[0x820 - 0x213];
    struct                              // 0xC0 bytes; not where the other headers let the car's wheels begin (+0x870)
    {
        CVec3f    m_pos;                // +0x00
        char      pad0C[0xB2 - 0x0C];
        bool      m_hitKerb;            // +0xB2
        bool      m_touching;           // +0xB3
        char      padB4[0xC0 - 0xB4];
    }             m_wheels[4];          // +0x820
    char          padB20[0xCC4 - 0xB20];
    struct { char pad[0x1016]; unsigned char m_pointMask; } *m_car;     // +0xCC4 an SCarDamage
};
struct CRacerTrack
{
    char           pad00[0x40];
    CVec3f         m_pos;               // +0x40
    char           pad4C[0x18FA - 0x4C];
    bool           m_crashing;              // +0x18FA his HUD is hidden (crash, Impact Time, replay): g_hudHidden
    char           pad18FB[0x2440 - 0x18FB];
    CRacerCarInfo *m_info;              // +0x2440
};

// A CSoundParams block that leaves its defaults to a later `= CSoundParams()` (one shared frame slot).
struct CSoundParamsSlot : CSoundParams
{
    CSoundParamsSlot() : CSoundParams(NoInit()) {}
};

// FUNCTION: 0x00150670
// The explicit constructor calls on one object must stay: two locals take twice the stack, `= CSoundParams()` copies.
// Rumble/scrape loop of the local racers' cars: while a flagged racer's
// car record shows no active emitter the loop voice (+0x864) is started, ramped up to its ceiling
// (+0x7D8) and then follows the car; otherwise it ramps down and is stopped. Stops it when no local
// racer is flagged.
void CTrackAudio::UpdateGlassDebris()
{
    float level_0;
    int i;
    CSoundParamsSlot params;
    if (m_clockNotNormal) {
        return;
    }
    {
        int flagged = 0;
        for (i = 0; i < g_raceState.numLocal; i++) {
            CRacerTrack *racer = (CRacerTrack *) & g_raceState.racerPool[i];
            if (!racer->m_crashing) {
                continue;
            }
            flagged++;
            bool quiet = true;
            if (racer->m_info->m_touching) {
                quiet = false;
            }
            if (racer->m_info->m_wheels[0].m_touching) {
                quiet = false;
            }
            if (racer->m_info->m_wheels[1].m_touching) {
                quiet = false;
            }
            if (racer->m_info->m_wheels[2].m_touching) {
                quiet = false;
            }
            if (racer->m_info->m_wheels[3].m_touching) {
                quiet = false;
            }
            if (!m_glassDebrisVoice && quiet) {
                m_glassDebrisVolume = 0.0f;
                params.CSoundParams::CSoundParams();
                params.m_x = racer->m_pos.x;
                params.m_y = racer->m_pos.y;
                params.m_z = racer->m_pos.z;
                params.m_looped = true;
                params.m_volume = 0.0f;
                params.m_sound = m_glassDebrisSound;
                params.m_frequency = params.m_sound->m_data->m_sampleRate;
                params.m_priority = 3;
                CVoice *voice = g_soundMgr.m_player.Play(&params);
                m_glassDebrisVoice = voice;
                if (!voice)
                    return;
                m_glassDebrisPeaked = false;
                m_glassDebrisVoiceId = voice->m_id;
                m_glassDebrisRacer = i;
            } else if (m_glassDebrisVoice && m_glassDebrisRacer == i) {
                if (quiet) {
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
                    m_glassDebrisVolume = level_0 = m_glassDebrisVolume - m_glassDebrisFadeOut;
                    m_glassDebrisPeaked = false;
                    if (0.0f > level_0) {
                        StopGlassDebris();
                        continue;
                    }
                }
                params.CSoundParams::CSoundParams();
                params.m_x = racer->m_pos.x;
                params.m_y = racer->m_pos.y;
                params.m_z = racer->m_pos.z;
                params.m_volume = m_glassDebrisVolume;
                m_glassDebrisVoice->SetParams(&params);
            }
        }
        if (!flagged) {
            CSfxVoice *voice = (CSfxVoice *)m_glassDebrisVoice;
            if (voice) {
                RwSoundStop(voice->sound, 0);
                RwSoundSetCallback(voice->sound, 0);
                voice->active = false;
                voice->level = 0.0f;
                voice->flags &= 1;
                m_glassDebrisVoice = 0;
            }
        }
    }
}

// FUNCTION: 0x001509f0
// Starts a looped voice at `pos` (the sound's own sample rate as its frequency) unless disabled.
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
        params->m_priority = 3;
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
        RwSoundStop(voice->sound, 0);
        RwSoundSetCallback(voice->sound, 0);
        voice->active = false;
        voice->level = 0.0f;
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
        CRacerTrack *racer = (CRacerTrack *)&g_raceState.racerPool[racerIndex];
        for (int wheel = 0; wheel < 4; wheel++) {
            if (!racer->m_info->m_wheels[wheel].m_hitKerb)
                continue;
            const CVec3f *wheelPos = &racer->m_info->m_wheels[wheel].m_pos;
            CSoundParams params;
            params.m_x = wheelPos->x;
            params.m_y = wheelPos->y;
            params.m_z = wheelPos->z;
            params.m_looped = false;
            params.m_volume = 1.0f;
            params.m_sound = FindBankSound(m_bank, &kKerbBounceSound, 1);
            params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
            params.m_priority = 5;
            g_soundMgr.m_player.Play(&params);
        }
    }
}

// FUNCTION: 0x00150d40
// Single-player only: when the sound position is within 50 m of listener 0 (and, in replays, inside the
// listener's cone; otherwise the camera does not show the end of the race), fades out the crash stream and sets the crash flags.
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
        if (stateId == 0xBA38E7C8878337FFui64)      // "S_PCOUTRO___"
            return;
    }
    CVec4 offset = Vec4Sub(*soundPos, m_listenerMatrix[0].row[3]);
    if (LengthOf(offset) < 50.0f) {
        m_crashStream->SetMixLevels(-1, krCrashStreamFront, krCrashStreamRear, krCrashStreamCentre, krCrashStreamSub);
        CStreamVoice *crashStream = m_crashStream;
        if (crashStream->state != 6) {
            RwaStreamSetLooped(crashStream->handle, 0);
            RwStreamSetState(crashStream->handle, 2);
            crashStream->state = 6;
            crashStream->ApplyVolume();
        }
        crashStream->m_paused = 0;
        m_crashStream->m_streamGroup = 3;
        m_crashStream->flags18D |= 0x10;
        m_holdCrashStream = false;
        m_crashStreamPlaying = true;
        m_crashStreamStarted = true;
        m_crashStreamLevel = 2.0f;
    }
}

// FUNCTION: 0x00150e80 UpdateCrashStreams
// Fades and (re)starts the two crash streams: keeps the replay/crash stream levels in step with the clock, restarts
// the stream file when it stops. The state test near the end must read `state` once for 1 and again for 4 and 0.
void CTrackAudio::UpdateCrashStreams(bool active)
{
    CONV_STACK_THIS();
    CONV_STACK(active);
    if (g_numLocalRacers > 1)
        return;
    if (m_crash3StreamPending) {
        CStreamVoice *s = m_crash3Stream;
        if (s) {
            if (6 != s->state) {
                RwaStreamSetLooped(s->handle, true);
                RwStreamSetState(s->handle, 2);
                s->state = 6;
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
    if (active) {
        if (!g_game.IsCrashMode()) {
            if (g_clockState != 1) {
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
    } else if (m_crashStream->state == 6) {
        if (!m_crashStreamFading) {
            float now = g_worldTime;
            m_fadeOutStart = now;
            m_fadeOutEnd = now + 0.5f;
            m_fadeOutChannel = g_clockState != 1;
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
    CStreamVoice *s = m_crashStream;
    int state = s->state;
    if (state == 1 || m_crashStream->state == 4 || m_crashStream->state == 0) {
        if (!m_crashStreamOpen) {
            if (state == 1 || ((CVoiceList *) & g_soundMgr.m_voicePool)->CountKind1() == 0) {
                m_crashStreamOpen = ((CFeStreamVoice *) s)->Open(m_crashStreamPath, 0, 4, 0);
            }
        }
    } else if (state == 6) {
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
// Starts the track's looped sound voice (volume 0.7, priority 2) the first time it is called, and marks it started.
void CTrackAudio::StartHeartbeat()
{
    CONV_STACK_THIS();
    CSoundParams params;
    if (!m_heartbeatStarted) {
        m_heartbeatTime = g_worldTime;
        params.m_sound = m_heartSound;
        params.m_volume = 0.7f;
        params.m_looped = true;
        params.m_priority = 2;
        CVoice *loopVoice = g_soundMgr.m_player.Play(&params);
        m_heartbeatVoice = loopVoice;
        loopVoice->m_rwSound->m_priority = 0xFF;
        if (m_heartbeatVoice)
            m_heartbeatVoice->flags37 |= 0x10;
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
// Starts the car-alarm style one-shot at pos (when flag is set and any local racer's flag is set): volume is
// interpolated between +0x89C and +0x8A0 by t, pitch is randomised. With one local racer the voice is kept
// (+0x874, its id at +0x8AC); otherwise it is only started.
void CTrackAudio::PlayAirRam(const CVec3f *pos, float t, bool flag)
{
    CONV_STACK_THIS();
    if (!flag)
        return;
    CSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    CSound *sound = FindBankSound(m_bank, &kAirRamSound, 1);
    params.m_sound = sound;
    float volumeMin = m_airRamMinVolume;
    params.m_volume = (m_airRamMaxVolume - volumeMin) * t + volumeMin;
    bool anyRacerFlagged = false;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacerTrack *racer = (CRacerTrack *)&g_raceState.racerPool[i];
        anyRacerFlagged = anyRacerFlagged || racer->m_crashing;
    }
    if (!anyRacerFlagged)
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
        params.m_priority = 3;
        CVoice *voice = g_soundMgr.m_player.Play(&params);
        m_airRamVoice = voice;
        m_loopStarted = true;
        if (voice)
            m_airRamVoiceId = voice->m_id;
    } else {
        params.m_priority = 3;
        CVoice *voice = g_soundMgr.m_player.Play(&params);
        m_airRamVoice = voice;
        if (voice) {
            voice->SetParams(&params);
            m_airRamVoice = 0;
        }
    }
}
#define g_engineDuckTime IN_OBJECT(g_vehicleAudioMgr, 0xc, float *)  // 0x0040E12C (g_soundMgr+0x2E1C: the count cue may retrigger after this time)
// Only for the linker, which drops the array: the compiler must see that this global's address is taken.
__declspec(selectany) void *volatile g_linkEscapeEngineDuck[] = { &g_engineDuckTime };

// FUNCTION: 0x001516c0
// Plays a positional replay cue at pos if any local player's listener faces it: the louder variant
// while a local player's HUD is hidden, on a second voice too when surround is off, then
// forwards pos to the two track-audio cue starters.
void CTrackAudio::PlayExplosion(const CVec4 *pos)
{
    CONV_STACK_THIS();
    bool hudHidden = false;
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
        if (hudHidden || *((bool *)&g_hudHidden + player * 0x27E0))
            hudHidden = true;
    CSound *sound;
    float volume;
    if (hudHidden) {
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
    params.m_priority = 2;
    CVoice *voice = g_soundMgr.m_player.Play(&params);
    if (voice) {
        voice->flags37 |= 0x10;
        voice->SetParams(&params);
    }
    if (!g_soundMgr.m_surround) {
        voice = g_soundMgr.m_player.Play(&params);
        if (voice) {
            params.m_volume = 0.5f;
            voice->flags37 |= 0x10;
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
extern float g_hornLoopVolume;             // 0x003EC408 (volume of the alarm loop)

// FUNCTION: 0x00151990
// Keeps the car-alarm loop voice (+0x868) running: while a local racer's car is flagged, it
// randomly (one pick in g_hornOdds, additive generator) starts the loop, then follows that
// car's position and velocity and fades the voice; stops it when no local racer is flagged.
void CTrackAudio::UpdateHornLoop()
{
    if (m_hornSkipped)
        return;
    int flaggedCount = 0;
    for (int racerIndex = 0; racerIndex < g_raceState.numLocal; racerIndex++) {
        CRacerTrack *racer = (CRacerTrack *)&g_raceState.racerPool[racerIndex];
        const CVec3f *racerPos = &racer->m_pos;
        CVec3f pos;
        pos.x = racerPos->x;
        pos.y = racerPos->y;
        pos.z = racerPos->z;
        bool flagged = racer->m_crashing;
        if (flagged)
            flaggedCount++;
        if (!m_hornVoice) {
            if (flagged) {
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
        } else if (flagged && m_hornRacer == racerIndex) {
            CVec4 vel;
            vel = racer->m_info->m_vel;
            LOOP_PARAMS(m_hornParams)->m_vx = vel.x;
            LOOP_PARAMS(m_hornParams)->m_vy = vel.y;
            LOOP_PARAMS(m_hornParams)->m_vz = vel.z;
            (LOOP_PARAMS(m_hornParams))->UpdateFade(&pos, &m_hornVoice, g_worldTime, 1.0f, g_hornLoopVolume);
        }
    }
    if (!flaggedCount)
        ReleaseVoice(SFX_VOICE(m_hornVoice));
}

int g_forceRadiatorSteam = 0;                             // 0x004A1DD0
extern float g_radiatorSteamVolume;             // 0x003EC40C (volume of the alarm loop; defined at the end of the file)

// FUNCTION: 0x00151b70
// Like UpdateFireLoop for the second loop voice (+0x860): starts it for the first local racer whose
// car state asks for it (or while an ambient flag is set), moves and fades it, and stops it when the
// last racer of the loop does not want it. The place of `active = 0` among the position reads must stay.
void CTrackAudio::UpdateRadiatorSteam()
{
    int active;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacerTrack *racer = (CRacerTrack *)&g_raceState.racerPool[i];
        const CVec3f &p = racer->m_pos;
        CVec3f pos;
        pos.x = p.x;
        pos.y = p.y;
        active = 0;
        pos.z = p.z;
        if (racer->m_info &&
            (((racer->m_info->m_car->m_pointMask & 0x0F) && racer->m_crashing) || g_forceRadiatorSteam)) {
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
                vel = racer->m_info->m_vel;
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
            RwSoundStop(v->sound, 0);
            RwSoundSetCallback(v->sound, 0);
            v->active = false;
            v->level = 0.0f;
            v->flags &= 1;
            SFX_VOICE(m_radiatorSteamVoice) = 0;
        }
    }
}

extern float g_carFireVolume;             // 0x003EC410 (volume of the track loops; defined at the end of the file)

// FUNCTION: 0x00151d30
// Keeps the loop voice (+0x878) of the first local racer whose car state asks for it: starts it, moves it with
// the car and fades it, and stops it when the last racer of the loop does not want it (`active` is cleared per racer).
void CTrackAudio::UpdateFireLoop()
{
    int active;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacerTrack *racer = (CRacerTrack *)&g_raceState.racerPool[i];
        const CVec3f &p = racer->m_pos;
        CVec3f pos;
        pos.x = p.x;
        active = 0;
        pos.y = p.y;
        pos.z = p.z;
        if ((racer->m_info->m_car->m_pointMask & 0xF0) && racer->m_crashing) {
            active = 1;
            if (!m_carFireVoice) {
                float startTime;
                StartLoop(&pos, m_carFireSound, g_carFireVolume, LOOP_PARAMS(m_fireParams),
                            &m_carFireVoice, &startTime);
                m_carFireRacer = (signed char)i;
                m_loopStarted = active;
            } else if (m_carFireRacer == i) {
                CVec4 vel;
                vel = racer->m_info->m_vel;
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
            RwSoundStop(voice->sound, 0);
            RwSoundSetCallback(voice->sound, 0);
            voice->active = false;
            voice->level = 0.0f;
            voice->flags &= 1;
            SFX_VOICE(m_carFireVoice) = 0;
        }
    }
}
