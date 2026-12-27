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
int g_audio3EC42C = -1;                                  // 0x003EC42C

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

// Raw field access for the track-audio block (CAudioGame1150, the same object as g_trackAudio).
template <class T> static inline T &Fld(CAudioGame1150 *p, int off) { return *(T *)((char *)p + off); }
extern int g_audio3EC42C;               // 0x003EC42C (data, placeholder name): reset to 0 when still -1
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
    // cue group 0x598
    Fld<float>(this, 0x5AC) = 0.4f;
    Fld<float>(this, 0x5A8) = 0.6f;
    Fld<float>(this, 0x5A4) = 0.015f;
    Fld<float>(this, 0x598) = 0.01f;
    Fld<float>(this, 0x59C) = 0.04f;
    Fld<float>(this, 0x5BC) = 0.8f;
    Fld<float>(this, 0x5B0) = 0.5f;
    Fld<float>(this, 0x5C0) = 1.0f;
    Fld<float>(this, 0x5B4) = 0.8f;
    Fld<float>(this, 0x5C4) = 1.0f;
    Fld<float>(this, 0x5B8) = 0.8f;
    Fld<float>(this, 0x5A0) = 0.02f;
    Fld<float>(this, 0x5D4) = 1.2f;
    Fld<float>(this, 0x5C8) = 0.8f;
    Fld<float>(this, 0x5CC) = 0.8f;
    // 0x5D8
    Fld<float>(this, 0x5D8) = 1.3f;
    Fld<float>(this, 0x5E0) = 0.035f;
    Fld<float>(this, 0x5E4) = 0.4f;
    Fld<float>(this, 0x5DC) = 1.2f;
    Fld<float>(this, 0x5D0) = 0.8f;
    Fld<float>(this, 0x5F0) = 0.7f;
    Fld<float>(this, 0x5F4) = 1.2f;
    Fld<float>(this, 0x5E8) = 0.8f;
    Fld<float>(this, 0x5EC) = 1.0f;
    // 0x610
    Fld<float>(this, 0x610) = 99.0f;
    Fld<float>(this, 0x614) = 1e+02f;
    Fld<float>(this, 0x618) = 0.12f;
    Fld<float>(this, 0x61C) = 0.12f;
    Fld<float>(this, 0x620) = 0.8f;
    Fld<float>(this, 0x624) = 1.2f;
    // 0x5F8
    Fld<float>(this, 0x5F8) = 0.05f;
    Fld<float>(this, 0x5FC) = 0.3f;
    Fld<float>(this, 0x600) = 0.6f;
    Fld<float>(this, 0x608) = 0.8f;
    Fld<float>(this, 0x60C) = 1.2f;
    Fld<float>(this, 0x604) = 1.0f;
    // 0x628
    Fld<float>(this, 0x628) = 99.0f;
    Fld<float>(this, 0x62C) = 1e+02f;
    Fld<float>(this, 0x638) = 0.8f;
    Fld<float>(this, 0x63C) = 1.2f;
    Fld<float>(this, 0x630) = 0.5f;
    Fld<float>(this, 0x634) = 0.5f;
    // 0x6A0
    Fld<float>(this, 0x6A0) = 6.0f;
    Fld<float>(this, 0x6A4) = 22.0f;
    Fld<float>(this, 0x6B0) = 0.8f;
    Fld<float>(this, 0x6B4) = 1.1f;
    Fld<float>(this, 0x6A8) = 0.2f;
    Fld<float>(this, 0x6AC) = 0.6f;
    // 0x6E8
    Fld<float>(this, 0x6E8) = 2.0f;
    Fld<float>(this, 0x6EC) = 1e+01f;
    Fld<float>(this, 0x6F8) = 0.9f;
    Fld<float>(this, 0x6FC) = 1.3f;
    Fld<float>(this, 0x6F0) = 0.8f;
    Fld<float>(this, 0x6F4) = 1.0f;
    // 0x6D0
    Fld<float>(this, 0x6D0) = 7e+02f;
    Fld<float>(this, 0x6D4) = 4e+03f;
    Fld<float>(this, 0x6D8) = 0.25f;
    Fld<float>(this, 0x6E4) = 1.1f;
    Fld<float>(this, 0x6E0) = 0.7f;
    Fld<float>(this, 0x6DC) = 0.8f;
    // 0x700
    Fld<float>(this, 0x700) = 1e+02f;
    Fld<float>(this, 0x704) = 5e+03f;
    Fld<float>(this, 0x714) = 1.05f;
    Fld<float>(this, 0x708) = 0.3f;
    Fld<float>(this, 0x710) = 0.75f;
    Fld<float>(this, 0x70C) = 1.0f;
    Fld<float>(this, 0x7B8) = 0.67f;
    Fld<float>(this, 0x7C0) = krCarAlarmVolume;
    // 0x640
    Fld<float>(this, 0x640) = 8e+02f;
    Fld<float>(this, 0x644) = 1.5e+03f;
    Fld<float>(this, 0x654) = 1.1f;
    Fld<float>(this, 0x648) = 0.2f;
    Fld<float>(this, 0x650) = 0.8f;
    Fld<float>(this, 0x64C) = 1.0f;
    Fld<float>(this, 0x658) = 0.7f;
    // 0x65C
    Fld<float>(this, 0x65C) = 0.5f;
    Fld<float>(this, 0x660) = 8e+02f;
    Fld<float>(this, 0x664) = 5e+03f;
    Fld<float>(this, 0x674) = 1.1f;
    Fld<float>(this, 0x668) = 0.2f;
    Fld<float>(this, 0x670) = 0.8f;
    Fld<float>(this, 0x66C) = 1.0f;
    Fld<float>(this, 0x678) = 0.7f;
    // 0x67C
    Fld<float>(this, 0x67C) = 0.5f;
    Fld<float>(this, 0x680) = 1e+03f;
    Fld<float>(this, 0x684) = 2.5e+03f;
    Fld<float>(this, 0x688) = 0.7f;
    Fld<float>(this, 0x68C) = 1.0f;
    Fld<float>(this, 0x690) = 0.8f;
    Fld<float>(this, 0x694) = 1.2f;
    Fld<float>(this, 0x698) = 1.0f;
    Fld<float>(this, 0x69C) = 1.0f;
    Fld<float>(this, 0x1B0) = 5e+02f;
    Fld<float>(this, 0x1B4) = 1e+03f;
    Fld<float>(this, 0x1B8) = 0.0f;
    Fld<float>(this, 0x1BC) = 0.75f;
    Fld<unsigned>(this, 0x1a8) = 0x65F9FEE6u;
    Fld<unsigned>(this, 0x1ac) = 0xBEADD709u;
    Fld<float>(this, 0x1C8) = 5e+02f;
    Fld<float>(this, 0x1CC) = 1e+03f;
    Fld<float>(this, 0x1D0) = 0.0f;
    Fld<float>(this, 0x1D4) = 1.0f;
    Fld<unsigned>(this, 0x1c0) = 0xACFD55A6u;
    Fld<unsigned>(this, 0x1c4) = 0xCFC16BCBu;
    Fld<float>(this, 0x1E0) = 5e+02f;
    Fld<float>(this, 0x1E4) = 1e+03f;
    Fld<float>(this, 0x1E8) = 0.0f;
    Fld<float>(this, 0x1EC) = 0.0f;
    Fld<unsigned>(this, 0x1d8) = 0x385610A6u;
    Fld<unsigned>(this, 0x1dc) = 0x941C524Fu;
    Fld<float>(this, 0x1F8) = 5e+02f;
    Fld<float>(this, 0x1FC) = 1e+03f;
    Fld<float>(this, 0x200) = 0.0f;
    Fld<float>(this, 0x204) = 1.0f;
    Fld<unsigned>(this, 0x1f0) = 0x54C18AA6u;
    Fld<unsigned>(this, 0x1f4) = 0x537E9066u;
    Fld<float>(this, 0x210) = 5e+02f;
    Fld<float>(this, 0x214) = 1e+03f;
    Fld<float>(this, 0x218) = 0.0f;
    Fld<float>(this, 0x21C) = 1.0f;
    Fld<unsigned>(this, 0x208) = 0x4DB8A626u;
    Fld<unsigned>(this, 0x20c) = 0x9643AE7Du;
    Fld<float>(this, 0x228) = 5e+02f;
    Fld<float>(this, 0x22C) = 1e+03f;
    Fld<float>(this, 0x230) = 0.0f;
    Fld<float>(this, 0x234) = 1.0f;
    Fld<unsigned>(this, 0x220) = 0xB177D0A6u;
    Fld<unsigned>(this, 0x224) = 0xB7923A54u;
    Fld<float>(this, 0x240) = 5e+02f;
    Fld<float>(this, 0x244) = 1e+03f;
    Fld<float>(this, 0x248) = 0.0f;
    Fld<float>(this, 0x24C) = 0.75f;
    Fld<unsigned>(this, 0x238) = 0xEDE1FA6u;
    Fld<unsigned>(this, 0x23c) = 0x595059AFu;
    Fld<float>(this, 0x7D8) = 0.38f;
    Fld<float>(this, 0x7DC) = 0.0035f;
    Fld<float>(this, 0x7E0) = 0.7f;
    Fld<float>(this, 0x7E4) = 0.04f;
    Fld<float>(this, 0x718) = 15.0f;
    Fld<float>(this, 0x71C) = 8e+01f;
    Fld<float>(this, 0x720) = 0.5f;
    Fld<float>(this, 0x724) = 0.75f;
    Fld<float>(this, 0x728) = 0.9f;
    Fld<float>(this, 0x72C) = 1.1f;
    Fld<float>(this, 0x6B8) = 5e+03f;
    Fld<float>(this, 0x6BC) = 1e+04f;
    Fld<float>(this, 0x6C8) = 0.7f;
    Fld<float>(this, 0x6CC) = 1.2f;
    Fld<float>(this, 0x6C0) = 0.8f;
    Fld<float>(this, 0x6C4) = 1.0f;
    Fld<float>(this, 0x7B0) = 0.25f;
    Fld<bool>(this, 0x8e1) = false;
    Fld<float>(this, 0x89C) = 1.0f;
    Fld<float>(this, 0x8A0) = 1.0f;
    Fld<float>(this, 0x594) = 5e+02f;
    g_crashStreamScale = g_crashStreamScaleStart;
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_payloadBarrelGroup, &Fld<float>(this, 0x730), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_payloadBarrelGroup, &Fld<float>(this, 0x734), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_payloadBarrelGroup, &Fld<float>(this, 0x738), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_payloadBarrelGroup, &Fld<float>(this, 0x73c), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_payloadCrateGroup, &Fld<float>(this, 0x740), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_payloadCrateGroup, &Fld<float>(this, 0x744), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_payloadCrateGroup, &Fld<float>(this, 0x748), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_payloadCrateGroup, &Fld<float>(this, 0x74c), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_payloadBoatGroup, &Fld<float>(this, 0x750), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_payloadBoatGroup, &Fld<float>(this, 0x754), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_payloadBoatGroup, &Fld<float>(this, 0x758), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_payloadBoatGroup, &Fld<float>(this, 0x75c), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_payloadHayBaleGroup, &Fld<float>(this, 0x760), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_payloadHayBaleGroup, &Fld<float>(this, 0x764), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_payloadHayBaleGroup, &Fld<float>(this, 0x768), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_payloadHayBaleGroup, &Fld<float>(this, 0x76c), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_payloadHayDrumGroup, &Fld<float>(this, 0x770), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_payloadHayDrumGroup, &Fld<float>(this, 0x774), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_payloadHayDrumGroup, &Fld<float>(this, 0x778), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_payloadHayDrumGroup, &Fld<float>(this, 0x77c), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_payloadCableDrumGroup, &Fld<float>(this, 0x780), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_payloadCableDrumGroup, &Fld<float>(this, 0x784), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_payloadCableDrumGroup, &Fld<float>(this, 0x788), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_payloadCableDrumGroup, &Fld<float>(this, 0x78c), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_payloadContainerGroup, &Fld<float>(this, 0x790), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_payloadContainerGroup, &Fld<float>(this, 0x794), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_payloadContainerGroup, &Fld<float>(this, 0x798), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_payloadContainerGroup, &Fld<float>(this, 0x79c), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_payloadLogGroup, &Fld<float>(this, 0x7a0), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_payloadLogGroup, &Fld<float>(this, 0x7a4), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_payloadLogGroup, &Fld<float>(this, 0x7a8), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_payloadLogGroup, &Fld<float>(this, 0x7ac), g_payloadSoundCfg, 0.0f, 0.0f, 0, 0);
}

// FUNCTION: 0x0014b3d0
// Sets the track audio block to its start-up state: clears the voices and flags, loads the default
// distances/volumes of the cue windows and the replay listener gain.
// The order of the 0x528-0x574 stores must stay: it decides which registers hold the constants.
void CAudioGame1150::Init()
{
    Fld < float > (this, 0x7C8) = Fld < float > (this, 0x7C4) = 0.0f;
    Fld < bool > (this, 0x8C5) = false;
    Fld < bool > (this, 0x8C6) = false;
    Fld < bool > (this, 0x8C7) = false;
    Fld < bool > (this, 0x8CB) = false;
    Fld < bool > (this, 0x8CC) = false;
    Fld < bool > (this, 0x8CD) = false;
    Fld < bool > (this, 0x8C3) = false;
    Fld < bool > (this, 0x8C4) = false;
    Fld < bool > (this, 0x8CE) = false;
    Fld < bool > (this, 0x8CF) = false;
    for (int k = 0; k < 8; k++)         // must stay a byte loop: two int stores share a register with the zeros around them
        Fld < char > (this, 0x514 + k) = 0;
    for (int i = 0; i < 6; ++i) {
        Fld < int > (this, 0x34 + i * 0x40) = Fld < int > (this, i * 0x40 + 0x30) = 0;
    }
    Fld < float > (this, 0x52C) = 55.0f;
    Fld < float > (this, 0x534) = 2.5f;
    Fld < float > (this, 0x54C) = 1.2f;
    Fld < float > (this, 0x554) = 1.0f;
    Fld < float > (this, 0x53C) = 15.0f;
    Fld < float > (this, 0x544) = 5.5f;
    Fld < float > (this, 0x55C) = 0.2f;
    Fld < float > (this, 0x564) = 0.0f;
    Fld < float > (this, 0x56C) = 1.0f;
    Fld < float > (this, 0x574) = 1.0f;
    Fld < float > (this, 0x528) = 50.0f;
    Fld < float > (this, 0x530) = 2.0f;
    Fld < float > (this, 0x548) = 0.9f;
    Fld < float > (this, 0x550) = 0.6f;
    Fld < float > (this, 0x538) = 20.0f;
    Fld < float > (this, 0x540) = 4.0f;
    Fld < float > (this, 0x558) = 0.5f;
    Fld < float > (this, 0x560) = 0.0f;
    Fld < float > (this, 0x568) = 0.9f;
    Fld < float > (this, 0x570) = 1.0f;
    Fld < float > (this, 0x834) = 1.0f;
    Fld < float > (this, 0x838) = 0.85f;
    Fld < float > (this, 0x83C) = g_sfxGainCScale;
    Fld < int > (this, 0x884) = 0;
    Fld < bool > (this, 0x8DC) = false;
    Fld < int > (this, 0x888) = 0;
    Fld < bool > (this, 0x8E2) = false;
    Fld < bool > (this, 0x8E3) = false;
    Fld < int > (this, 0x87C) = 0;
    LoadTuningDefaults();
    Fld < bool > (this, 0x8D8) = false;
    Fld < bool > (this, 0x93E) = false;
    Fld < int > (this, 0x000) = 1;
    if (-1 == g_audio3EC42C) {
        g_audio3EC42C = 0;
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
    virtual void Release(); virtual void Destruct(); virtual void StartLoadingTrack(); virtual void V07();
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
    switch (Fld<int>(this, 0)) {
    case 1:
    case 0x17:
    case 0x18: {
        if (!t->m_bank) {
            if (!Fld<bool>(this, 0x8E1)) {
                if (g_game.IsCrashMode()) {
                    strcpy(&Fld<char>(this, 0x2D0), "sound\\crashmod.awd");
                } else {
                    char path[0x100];
                    MakeSoundPath("g_crsh04", "sound\\", ".awd", path, 2);
                    strcpy(&Fld<char>(this, 0x2D0), path);
                }
            }
            t->m_bank = g_soundMgr.m_banks.Load(&Fld<char>(this, 0x2D0), 1, 0x2000);
            if (!t->m_bank) {
                Fld<bool>(this, 0x8E1) = true;
                return false;
            }
            Fld<bool>(this, 0x8E1) = false;
        }
        if (Fld<bool>(this, 0x8D8)) {
#define TRK_UNREG(off) UnregisterValue(&Fld<float>(this, off))
            TRK_UNREG(0x1B4); TRK_UNREG(0x1B0); TRK_UNREG(0x1BC); TRK_UNREG(0x1B8);
            TRK_UNREG(0x1CC); TRK_UNREG(0x1C8); TRK_UNREG(0x1D4); TRK_UNREG(0x1D0);
            TRK_UNREG(0x1E4); TRK_UNREG(0x1E0); TRK_UNREG(0x1EC); TRK_UNREG(0x1E8);
            TRK_UNREG(0x1FC); TRK_UNREG(0x1F8); TRK_UNREG(0x204); TRK_UNREG(0x200);
            TRK_UNREG(0x214); TRK_UNREG(0x210); TRK_UNREG(0x21C); TRK_UNREG(0x218);
            TRK_UNREG(0x22C); TRK_UNREG(0x228); TRK_UNREG(0x234); TRK_UNREG(0x230);
            TRK_UNREG(0x244); TRK_UNREG(0x240); TRK_UNREG(0x24C); TRK_UNREG(0x248);
#undef TRK_UNREG
            Fld<bool>(this, 0x8D8) = false;
        }
        char track[0x10];
        CgsIDToTrimmedString(*(const CgsID *)&g_raceState.f0c, track);
        char *cfg = &Fld<char>(this, 0x470);
        sprintf(cfg, "../export/ValueDB/Sound/Tracks/%s.cfg", track);
#define TRK_REG_GROUP(grp, b) \
        g_valueDB->m_registry.RegisterFloat("Max Impulse", grp, &Fld<float>(this, b + 4), cfg, 0.0f, 0.0f, 0, 0); \
        g_valueDB->m_registry.RegisterFloat("Min Impulse", grp, &Fld<float>(this, b + 0), cfg, 0.0f, 0.0f, 0, 0); \
        g_valueDB->m_registry.RegisterFloat("Max Volume", grp, &Fld<float>(this, b + 0xC), cfg, 0.0f, 0.0f, 0, 0); \
        g_valueDB->m_registry.RegisterFloat("Min Volume", grp, &Fld<float>(this, b + 8), cfg, 0.0f, 0.0f, 0, 0);
        TRK_REG_GROUP(g_propConeGroup, 0x1B0)
        TRK_REG_GROUP(g_propCardBoxGroup, 0x240)
        TRK_REG_GROUP(g_propMetalBoxGroup, 0x1E0)
        TRK_REG_GROUP(g_propWoodBoxGroup, 0x1C8)
        TRK_REG_GROUP(g_propSignpostGroup, 0x228)
        TRK_REG_GROUP(g_propBarrierGroup, 0x1F8)
        TRK_REG_GROUP(g_propMetalBarrierGroup, 0x210)
#undef TRK_REG_GROUP
        Fld<bool>(this, 0x8D8) = true;
        t->SelectTrackIndex();
        int *seed = &Fld<int>(this, 0x520);
        seed[1] = 0x02B9D6F8;
        seed[0] = (int)0xFD462907;
        // The game seeds the same pair twice. Must go through two pointers: the compiler drops the first pair otherwise.
        int *seed2 = &t->m_randA;
        seed2[1] = 0x00024B04;
        seed2[0] = (int)0xFFFDB4FB;
        Fld<bool>(this, 0x8C5) = false;
        Fld<float>(this, 0x7C4) = 0.0f;
        Fld<bool>(this, 0x8C6) = false;
        Fld<float>(this, 0x7C8) = 0.0f;
        Fld<bool>(this, 0x8C7) = false;
        Fld<bool>(this, 0x8CB) = false;
        Fld<bool>(this, 0x8CC) = false;
        Fld<bool>(this, 0x8CD) = false;
        Fld<bool>(this, 0x8C3) = false;
        Fld<bool>(this, 0x8C4) = false;
        Fld<bool>(this, 0x8CE) = false;
        Fld<bool>(this, 0x8CF) = false;
        Fld<bool>(this, 0x8C2) = false;
        Fld<bool>(this, 0x8CA) = false;
        for (int k = 0; k < 8; k++)
            Fld<char>(this, 0x514 + k) = 0;
        Fld<CSound *>(this, 0x84C) = g_soundMgr.m_banks.FindSound(&kCrashHornSound, 0);
        Fld<CSound *>(this, 0x844) = FindBankSound(t->m_bank, &kCreakSound, 0);
        Fld<CSound *>(this, 0x848) = FindBankSound(t->m_bank, &kAtmosSound, 0);
        Fld<CSound *>(this, 0x858) = FindBankSound(t->m_bank, &kCarFireSound, 0);
        Fld<CSound *>(this, 0x85C) = FindBankSound(t->m_bank, &kHeartSound, 0);
        TrkStopSfxVoice(Fld<CSfxVoice *>(this, 0x868));
        TrkStopSfxVoice(Fld<CSfxVoice *>(this, 0x860));
        TrkStopSfxVoice(Fld<CSfxVoice *>(this, 0x870));
        TrkStopSfxVoice(Fld<CSfxVoice *>(this, 0x86C));
        CVoice *v874 = Fld<CVoice *>(this, 0x874);
        if (v874 && v874->m_id == Fld<int>(this, 0x8AC) && v874->IsPlaying())
            Fld<CVoice *>(this, 0x874)->Stop();
        TrkStopSfxVoice(Fld<CSfxVoice *>(this, 0x878));
        TrkStopSfxVoice(Fld<CSfxVoice *>(this, 0x87C));
        Fld<int>(this, 0x874) = 0;
        Fld<int>(this, 0x868) = 0;
        Fld<int>(this, 0x860) = 0;
        Fld<int>(this, 0x870) = 0;
        Fld<int>(this, 0x86C) = 0;
        Fld<int>(this, 0x878) = 0;
        Fld<int>(this, 0x87C) = 0;
        Fld<bool>(this, 0x8D6) = false;
        Fld<bool>(this, 0x8D7) = false;
        for (int i = 0; i < 6; i++)
            ((CAmbientAudio *)&t->m_loops[i])->Reset();
        Fld<CSound *>(this, 0x854) = FindBankSound(t->m_bank, &kGlassDebrisSound, 1);
        TrkStopSfxVoice(Fld<CSfxVoice *>(this, 0x864));
        Fld<int>(this, 0x864) = 0;
        if (!g_crashSceneActive) {
            if (g_raceState.numLocal == 1) {
                CStreamVoice *s = Fld<CStreamVoice *>(this, 0x884);
                if (!s)
                    Fld<CStreamVoice *>(this, 0x884) = ((CFeVoicePool *)&g_soundMgr.m_voicePool)->Acquire(0);
                else
                    s->Close();
                sprintf(&Fld<char>(this, 0x4B0), "tracks\\crash%d.rws",Fld<unsigned char>(this, 0x890)++ % 20 + 1);
                Fld<bool>(this, 0x8DE) = false;
                Fld<bool>(this, 0x8DD) = false;
            }
        } else {
            Fld<int>(this, 0x884) = 0;
        }
        unsigned char n = Fld<unsigned char>(this, 0x890);
        Fld<bool>(this, 0x8DC) = false;
        Fld<bool>(this, 0x8DB) = false;
        Fld<bool>(this, 0x8E2) = false;
        Fld<bool>(this, 0x8E3) = false;
        Fld<bool>(this, 0x93E) = false;
        Fld<bool>(this, 0x8DF) = false;
        Fld<unsigned char>(this, 0x890) = n + 1;
        Fld<float>(this, 0x894) = g_worldTime;
        Fld<float>(this, 0x898) = 0.0f;
        Fld<float>(this, 0x8E8) = 0.0f;
        Fld<bool>(this, 0x8E4) = false;
        t->m_alarmTick = 0;
        t->m_numAlarms = 0;
        for (int i = 0; i < kMaxCarAlarms; i++) {
            t->m_alarmVoices[i] = 0;
            t->m_alarmCars[i] = 0;
        }
        Fld<int>(this, 0) = 2;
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
            Fld<int>(this, 0) = 0x17;
            return true;
        }
        CStreamVoice *s = Fld<CStreamVoice *>(this, 0x888);
        if (s) {
            if (s->state != 5 && s->state != 4) {
                s->state = 5;
                RwStreamSetState(s->handle, 1);
            }
            s->m_196 = 0;
            Fld<CStreamVoice *>(this, 0x888)->Close();
        } else {
            Fld<CStreamVoice *>(this, 0x888) = ((CFeVoicePool *)&g_soundMgr.m_voicePool)->Acquire(0);
        }
        t->GetTrackSoundDir(&Fld<char>(this, 0x4E2));
        strcat(&Fld<char>(this, 0x4E2), g_crash3StreamName);
        Fld<int>(this, 0) = 3;
    }
wait_stream:
    if (Fld<CStreamVoice *>(this, 0x888)->state != 1 &&
        TrkCountKind1((CVoiceList *)&g_soundMgr.m_voicePool) != 0)
        return false;
    if (!((CFeStreamVoice *)Fld<CStreamVoice *>(this, 0x888))->Open(&Fld<char>(this, 0x4E2), 0, 4, 0))
        return false;
    Fld<bool>(this, 0x8E2) = true;
    Fld<int>(this, 0) = 0x17;
    return true;
}

// FUNCTION: 0x0014c4e0
// Selects the track's audio set index (stored at +0x8C1) from the current race's track id: each track
// has a "_v1" and a "_v2" variant name (us_, eu_ and AS_ regions; c = circuit, m = marathon, p = point-to-point).
void CTrackAudio::SelectTrackIndex()
{
    CgsID trackId = *(CgsID *)&g_raceState.f0c;
    if (trackId == CgsIDFromString("us_c1_v1") || trackId == CgsIDFromString("us_c1_v2")) {
        At<unsigned char>(0x8C1) = 0;
        return;
    }
    if (trackId == CgsIDFromString("us_c2_v1") || trackId == CgsIDFromString("us_c2_v2")) {
        At<unsigned char>(0x8C1) = 1;
        return;
    }
    if (trackId == CgsIDFromString("us_c3_v1") || trackId == CgsIDFromString("us_c3_v2")) {
        At<unsigned char>(0x8C1) = 2;
        return;
    }
    if (trackId == CgsIDFromString("us_m1_v1") || trackId == CgsIDFromString("us_m1_v2")) {
        At<unsigned char>(0x8C1) = 10;
        return;
    }
    if (trackId == CgsIDFromString("us_m2_v1") || trackId == CgsIDFromString("us_m2_v2")) {
        At<unsigned char>(0x8C1) = 11;
        return;
    }
    if (trackId == CgsIDFromString("us_p1_v1") || trackId == CgsIDFromString("us_p1_v2")) {
        At<unsigned char>(0x8C1) = 12;
        return;
    }
    if (trackId == CgsIDFromString("eu_c1_v1") || trackId == CgsIDFromString("eu_c1_v2")) {
        At<unsigned char>(0x8C1) = 3;
        return;
    }
    if (trackId == CgsIDFromString("eu_c2_v1") || trackId == CgsIDFromString("eu_c2_v2")) {
        At<unsigned char>(0x8C1) = 4;
        return;
    }
    if (trackId == CgsIDFromString("eu_c3_v1") || trackId == CgsIDFromString("eu_c3_v2")) {
        At<unsigned char>(0x8C1) = 5;
        return;
    }
    if (trackId == CgsIDFromString("eu_c4_v1") || trackId == CgsIDFromString("eu_c4_v2")) {
        At<unsigned char>(0x8C1) = 6;
        return;
    }
    if (trackId == CgsIDFromString("eu_m1_v1") || trackId == CgsIDFromString("eu_m1_v2")) {
        At<unsigned char>(0x8C1) = 13;
        return;
    }
    if (trackId == CgsIDFromString("eu_m2_v1") || trackId == CgsIDFromString("eu_m2_v2")) {
        At<unsigned char>(0x8C1) = 14;
        return;
    }
    if (trackId == CgsIDFromString("eu_p1_v1") || trackId == CgsIDFromString("eu_p1_v2")) {
        At<unsigned char>(0x8C1) = 15;
        return;
    }
    if (trackId == CgsIDFromString("AS_c1_v1") || trackId == CgsIDFromString("AS_c1_v2")) {
        At<unsigned char>(0x8C1) = 7;
        return;
    }
    if (trackId == CgsIDFromString("AS_c2_v1") || trackId == CgsIDFromString("AS_c2_v2")) {
        At<unsigned char>(0x8C1) = 8;
        return;
    }
    if (trackId == CgsIDFromString("AS_c3_v1") || trackId == CgsIDFromString("AS_c3_v2")) {
        At<unsigned char>(0x8C1) = 9;
        return;
    }
    if (trackId == CgsIDFromString("AS_m1_v1") || trackId == CgsIDFromString("AS_m1_v2")) {
        At<unsigned char>(0x8C1) = 16;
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
    Tick(At<unsigned char>(0x8C5));
    Tick(At<unsigned char>(0x8C6));
    Tick(At<unsigned char>(0x8C7));
    Tick(At<unsigned char>(0x8C8));
    Tick(At<unsigned char>(0x8C9));
    Tick(At<unsigned char>(0x8CA));
    Tick(At<unsigned char>(0x8CB));
    Tick(At<unsigned char>(0x8CC));
    Tick(At<unsigned char>(0x8CD));
    Tick(At<unsigned char>(0x8C3));
    Tick(At<unsigned char>(0x8C4));
    Tick(At<unsigned char>(0x8CE));
    Tick(At<unsigned char>(0x8CF));
    Tick(At<unsigned char>(0x8C2));
    Tick(At<unsigned char>(0x8D0));
    Tick(At<unsigned char>(0x514));
    Tick(At<unsigned char>(0x515));
    Tick(At<unsigned char>(0x516));
    Tick(At<unsigned char>(0x517));
    Tick(At<unsigned char>(0x518));
    Tick(At<unsigned char>(0x519));
    Tick(At<unsigned char>(0x51A));
    Tick(At<unsigned char>(0x51B));
    if (currentLink) {
        CModeSlot36 *mode = (CModeSlot36 *)g_game.current->mode;
        if (mode && mode->GetOfflineGameModeType() == 3)
            boostModeActive = true;
    }
    for (int playerIdx = 0; playerIdx < g_raceState.numLocal; playerIdx++) {
        CRacer &racer = g_raceState.racerPool[playerIdx];
        if (*((char *)&racer + 0x18FA))
            active = true;
        if (boostModeActive && racer.progress.boost <= 0.0f) {
            active = false;
            boostEmpty = true;
        }
        const CQuat &cameraQuat = *(const CQuat *)((char *)&g_game + 0x28BF0 + playerIdx * 0xC50);
        At<CMatrix>(0x250 + playerIdx * 0x40) = MakeListenerMatrix(cameraQuat, *(const CVec4 *)((const char *)&cameraQuat + 0x10));
    }
    At<bool>(0x8DF) = g_clockState != 1;
    UpdateHornLoop();
    if (boostEmpty) {
        ReleaseVoice(At<CSfxVoice *>(0x864));
        ReleaseVoice(At<CSfxVoice *>(0x860));
        ReleaseVoice(At<CSfxVoice *>(0x878));
    } else {
        UpdateGlassDebris();
        UpdateRadiatorSteam();
        UpdateFireLoop();
    }
    PlayKerbBounces();
    UpdateCarAlarms();
    if (active) {
        if (g_raceState.numLocal == 1) {
            CVoice *voice = At<CVoice *>(0x874);
            if (voice && voice->m_id == At<int>(0x8AC) && voice->IsPlaying()) {
                CSoundParams params;
                const CVec3f *carPos = (const CVec3f *)((char *)&g_raceState.racerPool[0] + 0x40);
                params.m_x = carPos->x;
                params.m_y = carPos->y;
                params.m_z = carPos->z;
                At<CVoice *>(0x874)->SetParams(&params);
            } else {
                At<CVoice *>(0x874) = 0;
            }
        }
    } else if (At<char>(0x8D6)) {
        At<char>(0x8D6) = 0;
        At<char>(0x8DA) = 0;
    }
    for (int loopIdx = 0; loopIdx < 6; loopIdx++)
        TrackLoopUpdate(&m_loops[loopIdx], active);
    if (!active) {
        if (At<char>(0x8E0))
            At<char>(0x8E0) = 0;
    } else if (At<char>(0x8DD)) {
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
        s->m_196 = 0;
        slot->Close();
        g_soundMgr.m_voicePool.Release(slot);
        slot = 0;
    }
}

// FUNCTION: 0x0014cdf0
// Releases the two crash streams.
void CTrackAudio::ReleaseCrashStreams()
{
    ReleaseStream(At<CStreamVoice *>(0x884));
    ReleaseStream(At<CStreamVoice *>(0x888));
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
                voice->m_fadeA = voice->m_fadeB = g_k3A69C4;
                track->m_loops[layer].m_voices[0] = 0;
            }
            voice = track->m_loops[layer].m_voices[1];
            if (voice) {
                voice->flags37 |= 4;
                voice->m_fadeA = voice->m_fadeB = g_k3A69C4;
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
    *(int *) this = 0x18;
}

// Must stay a wrapper without an aligned object: StartCrashStream gets its `this` in another place otherwise.
static __forceinline void StartCone150D40(CTrackAudio *ta, const CVec4 *pos)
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
        if (m_racer->m_kind == 0 && audio->At<bool>(0x8DB) && !audio->At<bool>(0x8E0)) {
            bool play = true;
            if (g_game.IsCrashMode()) {
                if (m_1540) {
                    audio->StartHeartbeat();
                    if (g_worldTime - audio->At<float>(0x8E8) < 1.0f)
                        return;
                }
                play = m_touching && audio->At<float>(0x8A8) > krAlarmRange;
            }
            if (play)
                StartCone150D40(audio, &carPos);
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
// m_6B8..m_6BC has opened (car+0x194 is the cue time). The state byte +0x8C9 holds a
// random 20..39 retrigger delay; the voice's two bytes at +0x84/+0x87 are set to 0xFF.
void CTrackAudio::PlayTrafficWorldHit(CCarEntity *car)
{
    if (At<bool>(0x8DF))
        return;
    if (At<unsigned char>(0x8C9))
        return;
    float cueTime = *(float *)((char *)car + 0x194);
    if (At<float>(0x6B8) > cueTime)
        return;
    CVec4 carPos = car->m_matrix->row[3];
    int *rng = &m_randA;
    rng[0] = (rng[0] << 16) + (rng[0] >> 16);
    rng[0] += rng[1];
    rng[1] += rng[0];
    unsigned retriggerRoll = (unsigned)rng[0] % 20;
    float blend = (cueTime - At<float>(0x6B8)) / (At<float>(0x6BC) - At<float>(0x6B8));
    At<unsigned char>(0x8C9) = (unsigned char)(retriggerRoll + 20);
    blend = ClampF(blend, 0.0f, 1.0f);
    float freqScale = (At<float>(0x6CC) - At<float>(0x6C8)) * blend + At<float>(0x6C8);
    CgsSoundParams params;
    params.m_x = carPos.x;
    params.m_y = carPos.y;
    params.m_z = carPos.z;
    params.m_pitch = 1.0f;
    params.m_volume = (At<float>(0x6C4) - At<float>(0x6C0)) * blend + At<float>(0x6C0);
    rng[0] = (rng[0] << 16) + (rng[0] >> 16);
    rng[0] += rng[1];
    rng[1] += rng[0];
    // Must be two calls, not one with a ?: argument.
    if ((unsigned)rng[0] % 10 < 5)
        params.m_sound = FindBankSound(At<void *>(0x880), &kImpactWorldSound, 1);
    else
        params.m_sound = FindBankSound(At<void *>(0x880), &kImpactNudgeSound, 1);
    float jit = Jitter(g_k3A69C4) * freqScale;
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
        struct CVoiceHw { char pad00[0x84]; unsigned char m_84; char pad85[2]; unsigned char m_87; };
        unsigned char full = 0xFF;
        (*(CVoiceHw **)((char *)voice + 0xC))->m_87 = full;
        (*(CVoiceHw **)((char *)voice + 0xC))->m_84 = full;
    }
}

// FUNCTION: 0x0014d580
// Plays one of two scrape cues at the car, picked by the additive generator.
void CTrackAudio::PlayGlassSideOrWindscreen(CCarEntity *car)
{
    if (At<unsigned char>(0x8C6) == 0) {
        m_randA = (m_randA << 16) + (m_randA >> 16);
        m_randA += m_randB;
        m_randB += m_randA;
        if ((unsigned)m_randA % 10 < 5)
            PlayGlassWindscreen(&car->m_matrix->row[3], At<void *>(0x5A8), false);
        else
            PlayGlassSides(&car->m_matrix->row[3], At<void *>(0x5A8), false);
    }
}

#define g_hudHidden IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA (the first racer's byte; stride 0x27E0)


#define g_hudHidden IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA (the first racer's byte; stride 0x27E0)

// FUNCTION: 0x0014d5f0 ?PlayGlassFront@CTrackAudio@@QAEXPBUCVec4@@M_N@Z
// Plays the third HUD-hidden cue (window m_598..m_5A4, state byte +0x8CB, sound 0x72231F8BBB3BDC00) at
// worldPos; cueTime places it in the window. Unlike its twins 0x14D8A0/0x14DB50 it has no re-trigger
// flag: lowPriority picks the priority.
void CTrackAudio::PlayGlassFront(const CVec4 *worldPos, float cueTime, bool lowPriority)
{
    if (At<bool>(0x8DF))
        return;
    bool hidden = false;
    for (int i = 0; i < g_numLocalRacers; i++)
        hidden = hidden || (&g_hudHidden)[i * 0x27E0];
    if (!hidden)
        return;
    if (At<unsigned char>(0x8CB))
        return;
    CSoundParams params;
    At<unsigned char>(0x8CB) = 30;
    CVec3f pos;
    pos.x = worldPos->x;
    pos.y = worldPos->y;
    pos.z = worldPos->z;
    params.m_pos = pos;
    float blend = (cueTime - At<float>(0x598)) / (At<float>(0x5A4) - At<float>(0x598));
    blend = ClampF(blend, 0.0f, 1.0f);
    float volume = (At<float>(0x5BC) - At<float>(0x5B0)) * blend + At<float>(0x5B0);
    float freqScale = (At<float>(0x5D4) - At<float>(0x5C8)) * blend + At<float>(0x5C8);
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
    params.m_sound = FindBankSound(At<void *>(0x880), &kGlassFrontSound, 1);
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * freqScale;
    params.m_priority = lowPriority ? 1 : 3;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014d8a0
// Plays the HUD-hidden one-shot cue (window m_5A0..m_5AC, state byte +0x8CC = 30, sound 0x72231F97E86ADBC0), twin of 0x14DB50.
// Only while some local racer's HUD is hidden; `force` overrides an already active cue. The time arrives as a float's bits in `timeBits`.
void CTrackAudio::PlayGlassSides(const CVec4 *pos, void *timeBits, bool force)
{
    float time = *(float *)&timeBits;
    if (At<bool>(0x8DF))
        return;
    bool hidden = false;
    for (int i = 0; i < g_numLocalRacers; i++)
        hidden = hidden || (&g_hudHidden)[i * 0x27E0];
    if (!hidden)
        return;
    if (At<unsigned char>(0x8CC) && !force)
        return;
    CSoundParams params;
    At<unsigned char>(0x8CC) = 30;
    CVec3f p;
    p.x = pos->x;
    p.y = pos->y;
    p.z = pos->z;
    params.m_pos = p;
    float frac = (time - At<float>(0x5A0)) / (At<float>(0x5AC) - At<float>(0x5A0));
    frac = ClampF(frac, 0.0f, 1.0f);
    float volume = (At<float>(0x5C4) - At<float>(0x5B8)) * frac + At<float>(0x5B8);
    float freqScale = (At<float>(0x5DC) - At<float>(0x5D0)) * frac + At<float>(0x5D0);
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
    params.m_sound = FindBankSound(At<void *>(0x880), &kGlassSidesSound, 1);
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * freqScale;
    params.m_priority = 3;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014db50
// Starts the one-shot HUD-hidden cue sound at `pos` (sound 0x72231F9BBA8081C0): needs a local racer with the HUD
// hidden; `timeBits` carries the time as a float's bits. Fades volume and pitch along the window m_59C..m_5A8;
// in a replay it is quieter but reaches farther, and only plays when a local racer's listener faces pos.
void CTrackAudio::PlayGlassWindscreen(const CVec4 *pos, void *timeBits, bool forced)
{
    float time = *(float *)&timeBits;
    if (At<bool>(0x8DF))
        return;
    bool anyHudHidden = false;
    for (int racer = 0; racer < g_numLocalRacers; racer++)
        anyHudHidden = anyHudHidden || (&g_hudHidden)[racer * 0x27E0];
    if (!anyHudHidden)
        return;
    if (At<unsigned char>(0x8CD) && !forced)
        return;
    CSoundParams params;
    At<unsigned char>(0x8CD) = 30;      // cooldown
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    float fade = (time - At<float>(0x59C)) / (At<float>(0x5A8) - At<float>(0x59C));
    fade = ClampF(fade, 0.0f, 1.0f);
    float freqScale = (At<float>(0x5D8) - At<float>(0x5CC)) * fade + At<float>(0x5CC);
    float volume = (At<float>(0x5C0) - At<float>(0x5B4)) * fade + At<float>(0x5B4);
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
    params.m_sound = FindBankSound(At<void *>(0x880), &kGlassWindscreenSound, 1);
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * freqScale;
    params.m_priority = 3;
    g_soundMgr.m_player.Play(&params);
}


// A cue group's tuning ("Max/Min Impulse", "Max/Min Volume", registered by LoadTuningDefaults): the volume fades
// between the two volumes as the impulse goes from min to max.
struct SImpactWindow
{
    float maxImpulse, minImpulse;
    float maxVolume, minVolume;
};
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
    char *rec = *(char **)(*(char **)(*(char **)(*(char **)((char *)car + 0x2B0) + 0xCC4) + 0x1024) + 8)
              + *(short *)((char *)car + 0x2B8) * 0x50;
    unsigned __int64 key = *(unsigned __int64 *)rec;
    if (krCueRepeatTime > t || At<unsigned char>(0x8CA))
        return;
    CgsID id;
    CSoundParams params;
    At<unsigned char>(0x8CA) = 4;
    CVec4 *pos = &car->m_matrix->row[3];
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    switch (key) {
    case 0x55784E69E8000000ui64:
        id = kBoatPayloadSounds[(signed char)At<char>(0x8C1)];
        params.m_volume = ImpactVolume(t, At<SImpactWindow>(0x750));
        break;
    case 0x537E8FD3B1000000ui64:
        id = kBarrelPayloadSounds[(signed char)At<char>(0x8C1)];
        params.m_volume = ImpactVolume(t, At<SImpactWindow>(0x730));
        break;
    case 0x5970064FC9FA8000ui64:
        id = kCableDrumPayloadSounds[(signed char)At<char>(0x8C1)];
        params.m_volume = ImpactVolume(t, At<SImpactWindow>(0x780));
        break;
    case 0x5B568999817A5C00ui64:
        id = kContainerPayloadSounds[(signed char)At<char>(0x8C1)];
        params.m_volume = ImpactVolume(t, At<SImpactWindow>(0x790));
        break;
    case 0x5BBA30EB90C68000ui64:
        id = kCratePayloadSounds[(signed char)At<char>(0x8C1)];
        params.m_volume = ImpactVolume(t, At<SImpactWindow>(0x740));
        break;
    case 0x8FB24F74B8000000ui64:
        id = kLogPayloadSounds[(signed char)At<char>(0x8C1)];
        if (At<float>(0x7A4) >= t)
            return;
        params.m_volume = ImpactVolume(t, At<SImpactWindow>(0x7A0));
        break;
    case 0x76716724D9535000ui64:
        id = kHayDrumPayloadSounds[(signed char)At<char>(0x8C1)];
        params.m_volume = ImpactVolume(t, At<SImpactWindow>(0x770));
        break;
    case 0x76716724D92C4000ui64:
        id = kHayBalePayloadSounds[(signed char)At<char>(0x8C1)];
        params.m_volume = ImpactVolume(t, At<SImpactWindow>(0x760));
        break;
    }
    params.m_pitch = 1.0f;
    params.m_sound = g_soundMgr.m_banks.FindSound(&id, 1);
    if (!params.m_sound)
        return;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
    params.m_frequency *= Jitter(g_k3A69C4);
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

// The CTrackAudio fields read by 0x150480.
struct CTrackAudioFade
{
    char          pad000[0x680];
    float         m_680, m_684;         // +0x680 start and end time
    float         m_688, m_68C;         // +0x688 volume range
    float         m_690, m_694;         // +0x690 pitch range
    float         m_698, m_69C;         // +0x698 volume scales (flag set / clear)
    char          pad6A0[0x880 - 0x6A0];
    void         *m_bank;               // +0x880
    char          pad884[0x8D0 - 0x884];
    unsigned char m_8D0;                // +0x8D0 state (5 = started)
    char          pad8D1[0x8DF - 0x8D1];
    unsigned char m_8DF;                // +0x8DF disabled
};

// The cue record table read by 0x14E510 (CTrackAudio +0x190, stride 0x18) and its state bytes (+0x514).
struct CTrackCueRec
{
    CgsID id;                           // +0x00 sound id
    float start, end;                   // +0x08 time window
    float a, b;                         // +0x10 level range
};
struct CTrackAudioCues
{
    char          pad000[0x190];
    CTrackCueRec  recs[1];              // +0x190
};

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
    float start = At<float>(idx * 24 + 0x198), end = At<float>(idx * 24 + 0x19C);
    float a = At<float>(idx * 24 + 0x1A0), b = At<float>(idx * 24 + 0x1A4);
    CgsID id = At<CgsID>(idx * 24 + 0x190);
    if (start > f) {
        return;
    }
    if (At<unsigned char>(0x514 + idx)) {
        return;
    }
    At<unsigned char>(idx + 0x514) = 4;
    float frac = (f - start) / (end - start);
    frac = ClampF(frac, 0.0f, 1.0f);
    // Must be LerpF: `(b - a) * frac + a` in one expression gives another order.
    float level = LerpF(a, b, frac);
    m_randA = (m_randA << 16) + (m_randA >> 16);
    m_randA += m_randB;
    m_randB += m_randA;
    // Kept as a local: it decides the order of the multiplications.
    float r = (float)(unsigned) m_randA * g_breakerRandScale;
    params.m_volume = (level - r * At<float>(0x7B0) * level);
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
// Dispatches on the cue type (0,1,4,5 one handler; 2,3,6 the other). Must stay a chain of tests: a switch gives a jump table.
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
    float m_bc;                         // +0xBC
    char  pad0C0[0x210 - 0xC0];
    char  m_crashed;                        // +0x210 selects the start routine
    char  pad211[0x13F4 - 0x211];
    struct { char pad[0x19BC]; signed char m_slot; } *m_racer;   // +0x13F4 -> slot index at +0x19BC
};

// FUNCTION: 0x0014e7d0
// Starts the layered loop of each car (type-2 emitter) taking part in a cue, at the cue position, 2.5 times as loud
// when the other side is a type 0/1/2 emitter; then the plain start for a type 3/4 pair.
void CTrackAudio::PlayCarHit(const CVec4 *pos, const CTrackCue *cue, float t)
{
    float scale = 1.0f;
    if (cue->m_a->m_type == 2) {
        CCueCarLoop *car = (CCueCarLoop *)cue->m_a->m_car;
        int slot = car->m_racer->m_slot;
        signed char otherType = cue->m_b->m_type;
        float level = car->m_bc;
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
    if (cue->m_b->m_type == 2) {
        CCueCarLoop *car = (CCueCarLoop *)cue->m_b->m_car;
        int slot = car->m_racer->m_slot;
        signed char otherType = cue->m_a->m_type;
        float level = car->m_bc;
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
    signed char typeA = cue->m_a->m_type;
    if (typeA == 3 || typeA == 4) {
        signed char typeB = cue->m_b->m_type;
        if (typeB == 3 || typeB == 4)
            PlayCarCrash(pos, t);
    }
}

// CueDispatch and CueStart must stay wrappers without an aligned object: called straight from PlayCue, which has a
// CVec4 of its own, the functions below them get other registers.
static __forceinline void CueDispatch(CTrackAudio *ta, char flag, int type, const CVec4 *pos, float t)
{
    ta->PlayBodyPartHit(flag, type, pos, t);
}

static __forceinline void CueStart(CTrackAudio *ta, int idx, const CVec4 *pos, float t)
{
    ta->PlayPropHit(idx, pos, 0, t);
}

// FUNCTION: 0x0014e960
// Starts the sound of a cue from the types of its two emitters (0-4 / 5-6 / car).
void CTrackAudio::PlayCue(const CTrackCue *cue)
{
    signed char typeA = cue->m_a->m_type;
    CVec4 pos;
    pos = cue->m_pos;
    switch (typeA) {
    case 0: case 1: case 2: case 3: case 4:
        switch (cue->m_b->m_type) {
        case 0: case 1: case 2: case 3: case 4:
            PlayCarHit(&pos, cue, cue->m_t);
            return;
        case 5: case 6:
            if (typeA != 0) {
                CCueCar *carB = cue->m_b->m_car;
                if (carB->m_220)
                    CueStart(this, g_cueTable[carB->m_220[2]], &pos, cue->m_t);
            }
            return;
        case 7: {
            CCueCar *carB = cue->m_b->m_car;
            if (!carB->m_2BA)
                PlayWheelHit(false, &carB->m_matrix->row[3], carB->m_194);
            else
                CueDispatch(this, 0, carB->m_2B8, &carB->m_matrix->row[3], carB->m_194);
            return;
        }
        }
        break;
    case 5: case 6:
        switch (cue->m_b->m_type) {
        case 0: case 1: case 2: case 3: case 4:
            PlayCarHit(&pos, cue, cue->m_t);
            return;
        case 5: case 6:
            if (cue->m_b->m_type != 0) {
                CCueCar *carB = cue->m_b->m_car;
                if (carB->m_220)
                    CueStart(this, g_cueTable[carB->m_220[2]], &pos, cue->m_t);
            }
            return;
        case 7: {
            CCueCar *carB = cue->m_b->m_car;
            if (!carB->m_2BA)
                PlayWheelHit(false, &carB->m_matrix->row[3], carB->m_194);
            else
                CueDispatch(this, 0, carB->m_2B8, &carB->m_matrix->row[3], carB->m_194);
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
        if (t > At<float>(0x598))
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
    if (At<bool>(0x8DF) || At<float>(0x5E0) > time || At<bool>(0x8C3))
        return;
    float progress = (time - At<float>(0x5E0)) / (At<float>(0x5E4) - At<float>(0x5E0));
    At<unsigned char>(0x8C3) = 4;
    progress = ClampF(progress, 0.0f, 1.0f);
    float pitch = (At<float>(0x5F4) - At<float>(0x5F0)) * progress + At<float>(0x5F0);
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_volume = (At<float>(0x5EC) - At<float>(0x5E8)) * progress + At<float>(0x5E8);
    params.m_pitch = 1.0f;
    params.m_sound = FindBankSound(At<void *>(0x880), &kLargeDeformSound, 1);
    float rateScale = Jitter(g_k3A69C4) * pitch;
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
// (m_5F8..m_5FC) has opened: volume and pitch are interpolated across the window. In a replay
// it only plays when a local racer's listener faces the position, quieter but farther.
void CTrackAudio::PlaySmallPartDeform(const CVec4 *pos, float time)
{
    if (At<bool>(0x8DF) || At<float>(0x5F8) > time || At<bool>(0x8C4))
        return;
    float windowFrac = (time - At<float>(0x5F8)) / (At<float>(0x5FC) - At<float>(0x5F8));
    At<unsigned char>(0x8C4) = 7;
    windowFrac = ClampF(windowFrac, 0.0f, 1.0f);
    float pitch = (At<float>(0x60C) - At<float>(0x608)) * windowFrac + At<float>(0x608);
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_volume = (At<float>(0x604) - At<float>(0x600)) * windowFrac + At<float>(0x600);
    params.m_pitch = 1.0f;
    params.m_sound = FindBankSound(At<void *>(0x880), &kSmallDeformSound, 1);
    float rateScale = Jitter(g_k3A69C4) * pitch;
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
    if (At<float>(0x6A0) > time)
        return;
    if (At<unsigned char>(0x8C8))
        return;
    m_randA = (m_randA << 16) + (m_randA >> 16);
    m_randA += m_randB;
    m_randB += m_randA;
    unsigned retriggerDelay = (unsigned)m_randA % 20;
    float windowFrac = (time - At<float>(0x6A0)) / (At<float>(0x6A4) - At<float>(0x6A0));
    At<unsigned char>(0x8C8) = (unsigned char)(retriggerDelay + 20);
    windowFrac = ClampF(windowFrac, 0.0f, 1.0f);
    float volume = (At<float>(0x6AC) - At<float>(0x6A8)) * windowFrac + At<float>(0x6A8);
    float pitch = (At<float>(0x6B4) - At<float>(0x6B0)) * windowFrac + At<float>(0x6B0);
    CSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_pitch = 1.0f;
    if (At<bool>(0x8DF))
        volume = volume * 2.0f;
    params.m_volume = volume;
    params.m_sound = FindBankSound(At<void *>(0x880), &kImpactWorldSound, 1);
    float rateScale = Jitter(g_k3A69C4) * pitch;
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
// Starts the one-shot cue of the window m_6E8..m_6EC (state byte +0x8C8 = 20) and drops the voice at +0x87C when
// +0x8E4 is set; twice as loud when +0x8DF is set, farther but quieter in a replay. `lowPriority` picks the priority.
void CTrackAudio::PlayWorldCrash(const CVec4 *pos, float time, bool lowPriority)
{
    if (At<float>(0x6E8) > time)
        return;
    if (At<unsigned char>(0x8C8))
        return;
    if (At<bool>(0x8E4)) {
        CVoice *oldVoice = At<CVoice *>(0x87C);
        if (oldVoice) {
            oldVoice->Stop();
            At<CVoice *>(0x87C) = 0;
        }
    }
    float frac = (time - At<float>(0x6E8)) / (At<float>(0x6EC) - At<float>(0x6E8));
    At<unsigned char>(0x8C8) = 20;
    frac = ClampF(frac, 0.0f, 1.0f);
    float volume = (At<float>(0x6F4) - At<float>(0x6F0)) * frac + At<float>(0x6F0);
    float freqScale = (At<float>(0x6FC) - At<float>(0x6F8)) * frac + At<float>(0x6F8);
    CSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_pitch = 1.0f;
    if (At<bool>(0x8DF))
        volume = volume * 2.0f;
    params.m_volume = volume;
    params.m_sound = FindBankSound(At<void *>(0x880), &kImpactFatalSound, 1);
    float jitteredScale = Jitter(g_k3A69C4) * freqScale;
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
// Starts the one-shot cue sound of the time window m_6D0..m_6D4 once `time` has reached it (the state byte
// +0x8C7 is then set to 20 + a random 0..19). Volume and pitch are faded along the window, volume is doubled
// when +0x8DF is set. In a replay it only plays where a local racer's listener faces `pos`, quieter but farther.
void CTrackAudio::PlayCarNudge(const CVec4 *pos, float time)
{
    if (At<float>(0x6D0) > time)
        return;
    if (At<unsigned char>(0x8C7))
        return;
    m_randA = (m_randA << 16) + (m_randA >> 16);
    m_randA += m_randB;
    m_randB += m_randA;
    unsigned randomDelay = (unsigned)m_randA % 20;
    float fade = (time - At<float>(0x6D0)) / (At<float>(0x6D4) - At<float>(0x6D0));
    At<unsigned char>(0x8C7) = (unsigned char)(randomDelay + 20);
    fade = ClampF(fade, 0.0f, 1.0f);
    float volume = (At<float>(0x6DC) - At<float>(0x6D8)) * fade + At<float>(0x6D8);
    float freqScale = (At<float>(0x6E4) - At<float>(0x6E0)) * fade + At<float>(0x6E0);
    CSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_pitch = 1.0f;
    if (At<unsigned char>(0x8DF))
        volume = volume * 2.0f;
    params.m_volume = volume;
    params.m_sound = FindBankSound(At<void *>(0x880), &kImpactNudgeSound, 1);
    float jittered = Jitter(g_k3A69C4) * freqScale;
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
// Starts the one-shot cue of the window m_700..m_704 (state byte +0x8C7 = 20), fading volume and pitch along
// the window; louder when +0x8DF is set; in a replay it plays only where a local racer's listener faces pos
// (farther, quieter). Unless the +0x8C2 counter runs, two jittered copies follow (pitch scales +0x7B8 and +0x7C0),
// each moved in x and z by up to 2 m. Their offsets must stay one operation per statement, with the generator written out.
void CTrackAudio::PlayCarCrash(const CVec4 *pos, float t)
{
    if (At<float>(0x700) > t)
        return;
    if (At<unsigned char>(0x8C7))
        return;
    if (At<bool>(0x8DB) && !At<bool>(0x8E0))
        StartCone150D40(this, pos);
    float frac = (t - At<float>(0x700)) / (At<float>(0x704) - At<float>(0x700));
    At<unsigned char>(0x8C7) = 20;
    frac = ClampF(frac, 0.0f, 1.0f);
    float volume = (At<float>(0x70C) - At<float>(0x708)) * frac + At<float>(0x708);
    float freqScale = (At<float>(0x714) - At<float>(0x710)) * frac + At<float>(0x710);
    CSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_pitch = 1.0f;
    if (At<bool>(0x8DF))
        volume = volume * 2.0f;
    params.m_volume = volume;
    params.m_sound = FindBankSound(At<void *>(0x880), &kImpactFatalSound, 1);
    float jit = Jitter(g_k3A69C4) * freqScale;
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
        *((unsigned char *)*(void **)((char *)voice + 0xC) + 0x87) = 0xFF;
        *((unsigned char *)*(void **)((char *)voice + 0xC) + 0x84) = 0xFF;
    }
    if (At<unsigned char>(0x8C2))
        return;
    At<unsigned char>(0x8C2) = 0xFF;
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
        params.m_sound = FindBankSound(At<void *>(0x880), &kImpactFatalSound, 1);
        params.m_volume = Jitter(g_k3A69B4) * vol;
        params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * Jitter(g_k3A69B4) * At<float>(0x7B8);
        voice = g_soundMgr.m_player.Play(&params);
        if (voice) {
            voice->SetMixLevels(krPropMixFrontLeft, krPropMixFrontRight, krPropMixCentre, krPropMixSub, krPropMixRearLeft, krPropMixRearRight, 1);
            *((unsigned char *)*(void **)((char *)voice + 0xC) + 0x87) = 0xFF;
            *((unsigned char *)*(void **)((char *)voice + 0xC) + 0x84) = 0xFF;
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
        params.m_sound = FindBankSound(At<void *>(0x880), &kImpactFatalSound, 1);
        params.m_volume = Jitter(g_k3A69B4) * vol;
        params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * Jitter(g_k3A69B4) * At<float>(0x7C0);
        voice = g_soundMgr.m_player.Play(&params);
        if (voice) {
            voice->SetMixLevels(krPropMixFrontLeft, krPropMixFrontRight, krPropMixCentre, krPropMixSub, krPropMixRearLeft, krPropMixRearRight, 1);
            *((unsigned char *)*(void **)((char *)voice + 0xC) + 0x87) = 0xFF;
            *((unsigned char *)*(void **)((char *)voice + 0xC) + 0x84) = 0xFF;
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
    if (At<bool>(0x8DF) || At<float>(0x610) > time || At<bool>(0x8C3))
        return;
    float fade = (time - At<float>(0x610)) / (At<float>(0x614) - At<float>(0x610));
    At<unsigned char>(0x8C3) = 4;
    fade = ClampF(fade, 0.0f, 1.0f);
    float pitch = (At<float>(0x624) - At<float>(0x620)) * fade + At<float>(0x620);
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_volume = (At<float>(0x61C) - At<float>(0x618)) * fade + At<float>(0x618);
    params.m_pitch = 1.0f;
    params.m_sound = FindBankSound(At<void *>(0x880), &kLargeRemoveSound, 1);
    float rateScale = Jitter(g_k3A69C4) * pitch;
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
    if (At<bool>(0x8DF) || At<float>(0x628) > time || At<bool>(0x8C4))
        return;
    float fade = (time - At<float>(0x628)) / (At<float>(0x62C) - At<float>(0x628));
    At<unsigned char>(0x8C4) = 7;
    fade = ClampF(fade, 0.0f, 1.0f);
    float pitch = (At<float>(0x63C) - At<float>(0x638)) * fade + At<float>(0x638);
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_volume = (At<float>(0x634) - At<float>(0x630)) * fade + At<float>(0x630);
    params.m_pitch = 1.0f;
    params.m_sound = FindBankSound(At<void *>(0x880), &kSmallRemoveSound, 1);
    float rateScale = Jitter(g_k3A69C4) * pitch;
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

// The CTrackAudio fields read by 0x150040 and 0x150260 (two cue windows at +0x640 and +0x660).
struct CTrackAudioWindows
{
    char          pad000[0x640];
    float         m_640, m_644, m_648, m_64C, m_650, m_654, m_658, m_65C;
    float         m_660, m_664, m_668, m_66C, m_670, m_674, m_678, m_67C;
    char          pad680[0x880 - 0x680];
    void         *m_bank;               // +0x880
    char          pad884[0x8CE - 0x884];
    unsigned char m_8CE, m_8CF;         // +0x8CE/+0x8CF state of the two windows
    char          pad8D0[0x8DF - 0x8D0];
    unsigned char m_8DF;                // +0x8DF disabled
};

// FUNCTION: 0x00150040
// Starts the one-shot fade sound of the cue window at +0x640 (like 0x150480): once its start time has come
// ramps the volume and pitch along the window, and plays it at `pos`. In a replay it only plays when a local
// racer's listener faces the position, quieter but farther.
void CTrackAudio::PlayLargeBodyPartHit(const CVec4 *pos, float time, char useAltVolume)
{
    CTrackAudioWindows *win = (CTrackAudioWindows *)this;
    if (win->m_8DF)
        return;
    if (win->m_640 > time)
        return;
    if (win->m_8CE)
        return;
    float frac = (time - win->m_640) / (win->m_644 - win->m_640);
    win->m_8CE = 15;
    frac = ClampF(frac, 0.0f, 1.0f);
    float level = (win->m_64C - win->m_648) * frac + win->m_648;
    float volume;
    if (useAltVolume)
        volume = win->m_658 * level;
    else
        volume = win->m_65C * level;
    float pitch = (win->m_654 - win->m_650) * frac + win->m_650;
    if (g_k3A69C4 > pitch)
        return;
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_volume = volume;
    params.m_pitch = 1.0f;
    params.m_sound = FindBankSound(win->m_bank, &kLargeBodyPartSound, 1);
    float jitter = Jitter(g_k3A69C4) * pitch;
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
    CTrackAudioWindows *r = (CTrackAudioWindows *)this;
    if (r->m_8DF)
        return;
    if (r->m_660 > time)
        return;
    if (r->m_8CF)
        return;
    float frac = (time - r->m_660) / (r->m_664 - r->m_660);
    r->m_8CF = 10;
    frac = ClampF(frac, 0.0f, 1.0f);
    float level = (r->m_66C - r->m_668) * frac + r->m_668;
    float volume;
    if (useAltVolume)
        volume = r->m_678 * level;
    else
        volume = r->m_67C * level;
    float pitch = (r->m_674 - r->m_670) * frac + r->m_670;
    if (g_k3A69C4 > pitch)
        return;
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_volume = volume;
    params.m_pitch = 1.0f;
    params.m_sound = FindBankSound(r->m_bank, &kSmallBodyPartSound, 1);
    float jitter = Jitter(g_k3A69C4) * pitch;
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
// time between m_680 and m_684. The volume must stay a multiplication in each arm, not `(flag ? a : b) * level`.
void CTrackAudio::PlayWheelHit(bool useVolumeA, const CVec4 *pos, float time)
{
    CTrackAudioFade *fade = (CTrackAudioFade *)this;
    if (fade->m_8DF)
        return;
    if (fade->m_680 > time)
        return;
    if (fade->m_8D0)
        return;
    float progress = (time - fade->m_680) / (fade->m_684 - fade->m_680);
    fade->m_8D0 = 5;
    progress = ClampF(progress, 0.0f, 1.0f);
    float level = (fade->m_68C - fade->m_688) * progress + fade->m_688;
    float volume;
    if (useVolumeA)
        volume = fade->m_698 * level;
    else
        volume = fade->m_69C * level;
    float pitch = (fade->m_694 - fade->m_690) * progress + fade->m_690;
    if (!(g_k3A69C4 > pitch)) {
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_volume = volume;
    params.m_pitch = 1.0f;
    params.m_sound = FindBankSound(fade->m_bank, &kLooseWheelSound, 1);
    float jitter = Jitter(g_k3A69C4) * pitch;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * jitter;
    if (!fade->m_8DF) {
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
    char          padC0[0xCC4 - 0xC0];
    struct { char pad[0x1016]; unsigned char m_1016; } *m_car;     // +0xCC4
};
struct CRacerTrack
{
    char           pad00[0x40];
    CVec3f         m_pos;               // +0x40
    char           pad4C[0x18FA - 0x4C];
    bool           m_18FA;              // +0x18FA his HUD is hidden (crash, Impact Time, replay): g_hudHidden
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
    if (At < unsigned char > (0x8DF)) {
        return;
    }
    {
        int flagged = 0;
        for (i = 0; i < g_raceState.numLocal; i++) {
            CRacerTrack *racer = (CRacerTrack *) & g_raceState.racerPool[i];
            if (!racer->m_18FA) {
                continue;
            }
            flagged++;
            bool quiet = true;
            if (*(unsigned char *)(((char *) racer->m_info) + 0x212)) {
                quiet = false;
            }
            if (*(unsigned char *)(((char *) racer->m_info) + 0x8D3)) {
                quiet = false;
            }
            if (*(unsigned char *)(0x993 + ((char *) racer->m_info))) {
                quiet = false;
            }
            if (*(unsigned char *)(((char *) racer->m_info) + 0xA53)) {
                quiet = false;
            }
            if (*(unsigned char *)(((char *) racer->m_info) + 0xB13)) {
                quiet = false;
            }
            if (!At < CVoice * > (0x864) && quiet) {
                At < float > (0x7CC) = 0.0f;
                params.CSoundParams::CSoundParams();
                params.m_x = racer->m_pos.x;
                params.m_y = racer->m_pos.y;
                params.m_z = racer->m_pos.z;
                params.m_looped = true;
                params.m_volume = 0.0f;
                params.m_sound = At < CSound * > (0x854);
                params.m_frequency = params.m_sound->m_data->m_sampleRate;
                params.m_priority = 3;
                CVoice *voice = g_soundMgr.m_player.Play(&params);
                At < CVoice * > (0x864) = voice;
                if (!voice)
                    return;
                At < bool > (0x8D9) = false;
                At < int > (0x7D4) = voice->m_id;
                At < signed char > (0x8D1) = i;
            } else if (At < CVoice * > (0x864) && At < signed char > (0x8D1) == i) {
                if (quiet) {
                    float level;
                    if (!At < bool > (0x8D9)) {
                        level = (At < float > (0x7DC) + At < float > (0x7CC));
                    } else {
                        level = (At < float > (0x7E0) * At < float > (0x7CC));
                    }
                    At < float > (0x7CC) = level;
                    if (level > At < float > (0x7D8)) {
                        At < bool > (0x8D9) = true;
                        At < float > (0x7CC) = At < float > (0x7D8);
                    }
                } else {
                    At < float > (0x7CC) = level_0 = At < float > (0x7CC) - At < float > (0x7E4);
                    At < bool > (0x8D9) = false;
                    if (0.0f > level_0) {
                        StopGlassDebris();
                        continue;
                    }
                }
                params.CSoundParams::CSoundParams();
                params.m_x = racer->m_pos.x;
                params.m_y = racer->m_pos.y;
                params.m_z = racer->m_pos.z;
                params.m_volume = At < float > (0x7CC);
                At < CVoice * > (0x864)->SetParams(&params);
            }
        }
        if (!flagged) {
            CSfxVoice *voice = (CSfxVoice *) At < CVoice * > (0x864);
            if (voice) {
                RwSoundStop(voice->sound, 0);
                RwSoundSetCallback(voice->sound, 0);
                voice->active = false;
                voice->level = 0.0f;
                voice->flags &= 1;
                At < CVoice * > (0x864) = 0;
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
    if (!At < unsigned char > (0x8DF)) {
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
// Plays the one-shot sound of every flagged emitter slot (4 slots of 0xC0 bytes at +0x820 of the
// car record, flag at +0x8D2) for each local racer, unless audio is muted (flag at +0x8DF).
void CTrackAudio::PlayKerbBounces()
{
    if (At<unsigned char>(0x8DF))
        return;
    for (int racerIndex = 0; racerIndex < g_raceState.numLocal; racerIndex++) {
        CRacerTrack *racer = (CRacerTrack *)&g_raceState.racerPool[racerIndex];
        for (int slotOffset = 0; slotOffset < 0x300; slotOffset += 0xC0) {
            if (!*(unsigned char *)((char *)racer->m_info + slotOffset + 0x8D2))
                continue;
            char *emitter = (char *)racer->m_info + slotOffset;
            CSoundParams params;
            params.m_x = *(float *)(emitter + 0x820);
            params.m_y = *(float *)(emitter + 0x824);
            params.m_z = *(float *)(emitter + 0x828);
            params.m_looped = false;
            params.m_volume = 1.0f;
            params.m_sound = FindBankSound(At<void *>(0x880), &kKerbBounceSound, 1);
            params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
            params.m_priority = 5;
            g_soundMgr.m_player.Play(&params);
        }
    }
}

// FUNCTION: 0x00150d40
// Single-player only: when the sound position is within 50 m of listener 0 (and, in replays, inside the
// listener's cone; otherwise the current event isn't the excluded one), fades out the crash stream and sets the crash flags.
// The callers go through the StartCone150D40 wrapper.
void CTrackAudio::StartCrashStream(const CVec4 *soundPos)
{
    if (g_raceState.numLocal > 1)
        return;
    if (g_game.IsCrashMode()) {
        if (!IsInListenerCone(0, soundPos, 0.8660254f))
            return;
    } else {
        // 0x004CFB24 = g_game+0x28984: the first player flow's +4 (g_playerFlows 0x4CFB20; audio/musicplayer's g_musicFlowTarget)
        CEventInfo *event = *(CEventInfo **)((char *)&g_game + 0x28984);
        CgsID eventId = 0;              // 0 when there is no event (both halves in registers)
        if (event)
            eventId = event->id;
        if (eventId == 0xBA38E7C8878337FFui64)
            return;
    }
    CVec4 offset = Vec4Sub(*soundPos, At<CVec4>(0x280));
    if (LengthOf(offset) < 50.0f) {
        At<CStreamVoice *>(0x884)->SetMixLevels(-1, krCrashStreamFront, krCrashStreamRear, krCrashStreamCentre, krCrashStreamSub);
        CStreamVoice *crashStream = At<CStreamVoice *>(0x884);
        if (crashStream->state != 6) {
            RwStreamCmd_1F9310(crashStream->handle, 0);
            RwStreamSetState(crashStream->handle, 2);
            crashStream->state = 6;
            crashStream->ApplyVolume();
        }
        crashStream->m_195 = 0;
        At<CStreamVoice *>(0x884)->m_streamGroup = 3;
        At<CStreamVoice *>(0x884)->flags18D |= 0x10;
        At<char>(0x8DD) = 0;
        At<char>(0x8E0) = 1;
        At<char>(0x8DC) = 1;
        At<float>(0x8A4) = 2.0f;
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
    if (At < bool > (0x8E2)) {
        CStreamVoice *s = At < CStreamVoice * > (0x888);
        if (s) {
            if (6 != s->state) {
                RwStreamCmd_1F9310(s->handle, true);
                RwStreamSetState(s->handle, 2);
                s->state = 6;
                s->ApplyVolume();
            }
            s->m_195 = 0;
            ((CChannelLevels *) At < CStreamVoice * > (0x888))->m_level[0] = At < float > (0x83C);
            At < CStreamVoice * > (0x888)->m_streamGroup = 2;
            At < bool > (0x8E2) = 0;
        }
    } else if (At < CStreamVoice * > (0x888)) {
        ((CChannelLevels *) At < CStreamVoice * > (0x888))->m_level[0] = At < float > (0x83C);
    }
    if (!At < CStreamVoice * > (0x884)) {
        return;
    }
    if (active) {
        if (!g_game.IsCrashMode()) {
            if (g_clockState != 1) {
                ((CChannelLevels *) At < CStreamVoice * > (0x884))->m_level[0] = 0.0f;
                // g_crashStreamScale starts as 0.7, but LoadTuningDefaults sets it to g_crashStreamScaleStart = 2.0.
                ((CChannelLevels *) At < CStreamVoice * > (0x884))->m_level[1] = At < float > (0x834) * g_crashStreamScale;
                At < bool > (0x8DF) = 1;
            } else {
                ((CChannelLevels *) At < CStreamVoice * > (0x884))->m_level[0] = At < float > (0x834) * g_crashStreamScale;
                ((CChannelLevels *) At < CStreamVoice * > (0x884))->m_level[1] = 0.0f;
                At < bool > (0x8DF) = 0;
            }
        } else {
            if (At < float > (0x8A8) > 15.0f) {
                At < float > (0x8A4) = 1.0f;
            } else {
                if (At < float > (0x8A4) > 0.0f) {
                    At < float > (0x8A4) -= krVolumeStep;
                }
                if (At < float > (0x8A4) <= 0.0f && At < bool > (0x8DC)) {
                    At < float > (0x8A4) = 0.0f;
                    (At < CStreamVoice * > (0x884))->Close();
                    At < bool > (0x8E0) = 0;
                    At < bool > (0x8DC) = 0;
                }
            }
            ((CChannelLevels *) At < CStreamVoice * > (0x884))->m_level[0] = At < float > (0x838) * ClampF(At < float > (0x8A4), 0.0f, 1.0f);
            ((CChannelLevels *) At < CStreamVoice * > (0x884))->m_level[1] = 0.0f;
        }
    } else if (At < CStreamVoice * > (0x884)->state == 6) {
        if (!At < bool > (0x8DE)) {
            float now = g_worldTime;
            At < float > (0x8B0) = now;
            At < float > (0x8B4) = now + 0.5f;
            At < bool > (0x8C0) = g_clockState != 1;
            At < bool > (0x8DE) = 1;
        } else if (g_worldTime > At < float > (0x8B4)) {
            At < CStreamVoice * > (0x884)->Close();
            At < bool > (0x8DE) = 0;
            At < bool > (0x8DC) = 0;
        } else {
            float left = (At < float > (0x8B4) - g_worldTime) * 2.0f;
            ((CChannelLevels *) At < CStreamVoice * > (0x884))->SetLevel(At < bool > (0x8C0), left * (At < float > (0x834) * g_crashStreamScale));
        }
    }
    CStreamVoice *s = At < CStreamVoice * > (0x884);
    int state = s->state;
    if (state == 1 || At < CStreamVoice * > (0x884)->state == 4 || At < CStreamVoice * > (0x884)->state == 0) {
        if (!At < bool > (0x8DB)) {
            if (state == 1 || ((CVoiceList *) & g_soundMgr.m_voicePool)->CountKind1() == 0) {
                At < bool > (0x8DB) = ((CFeStreamVoice *) s)->Open(&At < char > (0x4B0), 0, 4, 0);
            }
        }
    } else if (state == 6) {
        if (At < bool > (0x8DB)) {
            if (At < unsigned char > (0x891)++ % 5 == 0 && !g_raceState.pointToPoint && !g_raceState.pad15[0]) {
                char name[20];
                int n = At < unsigned char > (0x892)++ % 2 + 1;
                GetTrackSoundDir(&At < char > (0x4B0));
                sprintf(name, "crash%d.rws", n);
                strcat(&At < char > (0x4B0), name);
                At < bool > (0x8DB) = 0;
                return;
            }
            sprintf(&At < char > (0x4B0), "tracks\\crash%d.rws", At < unsigned char > (0x890)++ % 20 + 1);
            At < bool > (0x8DB) = 0;
        }
    }
}

// FUNCTION: 0x001512c0
// Starts the track's looped sound voice (volume 0.7, priority 2) the first time it is called, and marks it started.
void CTrackAudio::StartHeartbeat()
{
    CONV_STACK_THIS();
    CSoundParams params;
    if (!At<char>(0x8E4)) {
        At<float>(0x8E8) = g_worldTime;
        params.m_sound = At<CSound *>(0x85C);
        params.m_volume = 0.7f;
        params.m_looped = true;
        params.m_priority = 2;
        CVoice *loopVoice = g_soundMgr.m_player.Play(&params);
        At<CVoice *>(0x87C) = loopVoice;
        *((unsigned char *)((CSfxVoice *)loopVoice)->sound + 0x84) = 0xFF;
        if (At<CVoice *>(0x87C))
            At<CVoice *>(0x87C)->flags37 |= 0x10;
    }
    At<char>(0x8E4) = 1;
}

// FUNCTION: 0x001513e0
// The track's sound directory, "tracks", the first two characters of the track id's text, then
// characters 3-4 and "_v1", each part ended by a backslash: "us_c1_v2" gives "tracks\us\c1_v1\" (always _v1).
void CTrackAudio::GetTrackSoundDir(char *buf)
{
    char name[16];
    CgsID id = *(const CgsID *)&g_raceState.f0c;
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
    CSound *sound = FindBankSound(At<void *>(0x880), &kAirRamSound, 1);
    params.m_sound = sound;
    float volumeMin = At<float>(0x89C);
    params.m_volume = (At<float>(0x8A0) - volumeMin) * t + volumeMin;
    bool anyRacerFlagged = false;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacerTrack *racer = (CRacerTrack *)&g_raceState.racerPool[i];
        anyRacerFlagged = anyRacerFlagged || racer->m_18FA;
    }
    if (!anyRacerFlagged)
        return;
    if (At<unsigned char>(0x8DF))
        params.m_volume = params.m_volume * 0.5f;
    // Jitter(g_k3A69C4) inlined (0x14A6B0).
    m_randA = (m_randA << 16) + (m_randA >> 16);
    m_randA += m_randB;
    m_randB += m_randA;
    float jitter = (float)(unsigned)m_randA * g_breakerRandScale * g_k3A69C4 * 2.0f + 1.0f - g_k3A69C4;
    params.m_frequency = (float)sound->m_data->m_sampleRate * (jitter * 1.5f);
    if (g_raceState.numLocal == 1) {
        if (At<CVoice *>(0x874))
            return;
        params.m_priority = 3;
        CVoice *voice = g_soundMgr.m_player.Play(&params);
        At<CVoice *>(0x874) = voice;
        At<char>(0x8D6) = 1;
        if (voice)
            At<int>(0x8AC) = voice->m_id;
    } else {
        params.m_priority = 3;
        CVoice *voice = g_soundMgr.m_player.Play(&params);
        At<CVoice *>(0x874) = voice;
        if (voice) {
            voice->SetParams(&params);
            At<CVoice *>(0x874) = 0;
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
        sound = FindBankSound(At<void *>(0x880), &kLoudExplosionSound, 1);
        volume = 1.0f;
    } else {
        sound = FindBankSound(At<void *>(0x880), &kQuietExplosionSound, 1);
        volume = 0.5f;
    }
    params.m_volume = volume;
    params.m_maxDistance = 450.0f;
    params.m_sound = sound;
    params.m_minDistance = g_k3A2928;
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
    const CVec4 &listenerPos = At<CVec4>((idx + 10) * 0x40);
    CVec4 dir;
    dir.v = At<CVec4>(idx * 0x40 + 0x270).v;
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
    if (At<bool>(0x8DA))
        return;
    int flaggedCount = 0;
    for (int racerIndex = 0; racerIndex < g_raceState.numLocal; racerIndex++) {
        CRacerTrack *racer = (CRacerTrack *)&g_raceState.racerPool[racerIndex];
        const CVec3f *racerPos = &racer->m_pos;
        CVec3f pos;
        pos.x = racerPos->x;
        pos.y = racerPos->y;
        pos.z = racerPos->z;
        bool flagged = racer->m_18FA;
        if (flagged)
            flaggedCount++;
        if (!At<CVoice *>(0x868)) {
            if (flagged) {
                m_randA = (m_randA << 16) + (m_randA >> 16);
                m_randA += m_randB;
                m_randB += m_randA;
                if ((unsigned)m_randA % g_hornOdds == 0) {
                    float startTime;
                    StartLoop(&pos, m_hornSound, g_hornLoopVolume, (CSoundParams *)&At<char>(0x7E8),
                                (CVoice **)&At<char>(0x868), &startTime);
                    At<signed char>(0x8D3) = (signed char)racerIndex;
                    At<bool>(0x8D6) = true;
                } else {
                    At<bool>(0x8DA) = true;
                }
            }
        } else if (flagged && At<signed char>(0x8D3) == racerIndex) {
            CVec4 vel;
            vel = racer->m_info->m_vel;
            At<float>(0x7F4) = vel.x;
            At<float>(0x7F8) = vel.y;
            At<float>(0x7FC) = vel.z;
            ((CSoundParams *)&At<char>(0x7E8))->UpdateFade(&pos, (CVoice **)&At<char>(0x868), g_worldTime, 1.0f, g_hornLoopVolume);
        }
    }
    if (!flaggedCount)
        ReleaseVoice(At<CSfxVoice *>(0x868));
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
            (((racer->m_info->m_car->m_1016 & 0x0F) && racer->m_18FA) || g_forceRadiatorSteam)) {
            active = 1;
            if (!At<CVoice *>(0x860)) {
                float startTime;
                CSound *sound = At<CSound *>(0x840) = FindBankSound(At<void *>(0x880), &kRadiatorSteamSound, 1);
                StartLoop(&pos, sound, g_radiatorSteamVolume, (CSoundParams *)&At<char>(0x3E0),
                            (CVoice **)&At<char>(0x860), &startTime);
                At<signed char>(0x8D2) = (signed char)i;
                At<bool>(0x8D6) = active;
            } else if (At<signed char>(0x8D2) == i) {
                CVec4 vel;
                vel = racer->m_info->m_vel;
                At<float>(0x3EC) = vel.x;
                At<float>(0x3F0) = vel.y;
                At<float>(0x3F4) = vel.z;
                ((CSoundParams *)&At<char>(0x3E0))->UpdateFade(&pos, (CVoice **)&At<char>(0x860), g_worldTime, 1.0f, g_radiatorSteamVolume);
            }
        }
    }
    if (!active) {
        if (At<CSfxVoice *>(0x860)) {
            // Must be read again through a reference: the voice then gets a register of its own.
            CSfxVoice *&slot = At<CSfxVoice *>(0x860);
            CSfxVoice *v = slot;
            RwSoundStop(v->sound, 0);
            RwSoundSetCallback(v->sound, 0);
            v->active = false;
            v->level = 0.0f;
            v->flags &= 1;
            At<CSfxVoice *>(0x860) = 0;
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
        if ((racer->m_info->m_car->m_1016 & 0xF0) && racer->m_18FA) {
            active = 1;
            if (!At<CVoice *>(0x878)) {
                float startTime;
                StartLoop(&pos, At<CSound *>(0x858), g_carFireVolume, (CSoundParams *)&At<char>(0x428),
                            (CVoice **)&At<char>(0x878), &startTime);
                At<signed char>(0x8D5) = (signed char)i;
                At<bool>(0x8D6) = active;
            } else if (At<signed char>(0x8D5) == i) {
                CVec4 vel;
                vel = racer->m_info->m_vel;
                At<float>(0x434) = vel.x;
                At<float>(0x438) = vel.y;
                At<float>(0x43C) = vel.z;
                ((CSoundParams *)&At<char>(0x428))->UpdateFade(&pos, (CVoice **)&At<char>(0x878), g_worldTime, 1.0f, g_carFireVolume);
            }
        }
    }
    if (!active) {
        if (At<CSfxVoice *>(0x878)) {
            // Must be read again through a reference: the voice then gets a register of its own.
            CSfxVoice *&slot = At<CSfxVoice *>(0x878);
            CSfxVoice *voice = slot;
            RwSoundStop(voice->sound, 0);
            RwSoundSetCallback(voice->sound, 0);
            voice->active = false;
            voice->level = 0.0f;
            voice->flags &= 1;
            At<CSfxVoice *>(0x878) = 0;
        }
    }
}
