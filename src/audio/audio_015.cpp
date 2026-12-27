// Track (world) audio: crash and ambience sounds (provisional; config/tu_split.csv tu 410,
// 0x14A6A0-0x151EC0, .CRT$XCU segment 391; header blocks H1 H2 H3 H5 H4). The object is
// g_trackAudio (0x0040F270, audio/trackaudio.h).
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

// ---- MVP draft (round 23): the track audio load step, polled by CAudioGame::Func_13EA20 state 9. ----
#include "audio/ambientaudio.h"

// The file's own constants, in the game's order (row 405 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krCueRepeatTime     = 3.0f;
const float krSoundRange40      = 40.0f;
const CgsID kCarAlarmSound = 0x4ED677740EA40000ui64;  // the car alarm started at a place, 0x0039CB28
const CgsID kTrkAlarmId39CB30 = 0xA3A389300F680000ui64;  // generic bank: +0x84C, the second car alarm, 0x0039CB30
const CgsID kSurfaceLoopSound = 0xB929D7BEAFAEFA00ui64;  // 0x0039CB38
const CgsID kTrkSoundId39CB40 = 0x506B883E31600000ui64;  // track bank -> +0x848, 0x0039CB40
const CgsID kTrkSoundId39CB48 = 0x5BBD7A38F6600000ui64;  // track bank -> +0x844, 0x0039CB48
const CgsID kTrkSoundId39CB50 = 0x6BF0BC91E1000000ui64;  // track bank -> +0x858, "FIRE", 0x0039CB50
const CgsID kEmitterSound = 0x8ACA4A6DD9FD3040ui64;  // 0x0039CB58
const CgsID kTrkSoundId39CB60 = 0x76F072305A000000ui64;  // track bank -> +0x85C, 0x0039CB60
const CgsID kImpactSoundA = 0x7DFA26669FBC1200ui64;  // 0x0039CB68
const CgsID kImpactSoundB = 0x7DFA266635D86140ui64;  // 0x0039CB70
const CgsID kImpactSoundC = 0x7DFA266669AA26C0ui64;  // 0x0039CB78
const CgsID kTrkLoopId39CB80 = 0x72231F8981A32F40ui64;  // track bank, looped -> +0x854, the scrape loop, 0x0039CB80
const CgsID kScrapeSoundA = 0x72231F8BBB3BDC00ui64;  // 0x0039CB88
const CgsID kScrapeSoundB = 0x72231F97E86ADBC0ui64;  // 0x0039CB90
const CgsID kScrapeSoundC = 0x72231F9BBA8081C0ui64;  // 0x0039CB98
const CgsID kLoudSoundId = 0x684B27D360000000ui64;  // the louder and the quieter cue are the same sound; the game has the id twice, 0x0039CBA0
const CgsID kQuietSoundId = 0x684B27D360000000ui64;  // 0x0039CBA8
const CgsID kCueSound1 = 0x5950A10FD8618A40ui64;  // 0x0039CBB0
const CgsID kCueSound2 = 0x5950A10FD8889A40ui64;  // 0x0039CBB8
const CgsID kCueSound3 = 0x5950A10FD86F3640ui64;  // 0x0039CBC0
const CgsID kCueSound4 = 0x5950A10FD8964640ui64;  // 0x0039CBC8
const CgsID kCueSound5 = 0x5950A10FD86D9380ui64;  // 0x0039CBD0
const CgsID kCueSound6 = 0x5950A10FD894A380ui64;  // 0x0039CBD8
const CgsID kFadeSoundId = 0x5950A10FDA1B4380ui64;  // 0x0039CBE0
extern const CgsID kCarAlarm = 0x5950493B04D7AF00ui64;  // "CARALARMLP", 0x0039CBE8 (read by 0x151EC0 in audio_016.cpp)
const float krTrackHalf         = 0.5f;
const float krVolumeStep        = 0.01f;
const float krAlarmRange        = 15.0f;
const float krTrackThree        = 3.0f;
extern const float g_k39CC00    = 0.85f;                 // 0x0039CC00 (q37x: the copy all code reads)
#define krPropVolumeShare g_k39CC00
const float krSoundRange50      = 50.0f;
const float krCarAlarmVolume    = 0.55f;
static const CgsID kRockIdE[17] = {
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
static const CgsID kRockIdB[17] = {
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
static const CgsID kRockIdA[17] = {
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
static const CgsID kRockIdH[17] = {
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
static const CgsID kRockIdF[17] = {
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
static const CgsID kRockIdG[17] = {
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
static const CgsID kRockIdC[17] = {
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
static const CgsID kRockIdD[17] = {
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
extern const float g_k39D074    = 0.42f;                 // 0x0039D074 (q37x: the copy all code reads; from audio_017.cpp)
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

// The file's own values (q37x: in front of the code, as their texts stand behind those of the functions in the game).
const char *g_soundCrashCfg = "../export/ValueDB/Sound/Crash.cfg"; // 0x003EC328 (q27x: nothing reads it)
const char *g_cfg3EC32C = "../export/ValueDB/Sound/Payload.cfg"; // 0x003EC32C
// (q27x) Groups of crash sound tunables; nothing reads these 22, the code names its groups itself.
const char *g_soundCrashGroups[22] = {                   // 0x003EC330
    "Sound", "Sound/Scrape/Low", "Sound/Scrape/High", "Sound/Scrape", "Sound/Crash", "Sound/Component/Glass",
    "Sound/Component/Large/Deform", "Sound/Component/Small/Deform", "Sound/Component/Large/Remove", "Sound/Component/Small/Remove",
    "Sound/World/Nudge", "Sound/Traffic/World", "Sound/Car/Nudge", "Sound/World/Crash", "Sound/Car/Crash",
    "Sound/Prop/BodyPart/Large", "Sound/Prop/BodyPart/Small", "Sound/Prop/BodyPart/Wheel",
    "Sound/Particulate Glass/", "Sound/Kerb/", "Sound/Crash Extra/", "Sound/Explosion/",
};
const char *g_trkPropGroup3EC388 = "Sound/Prop/Cone/";   // 0x003EC388
const char *g_trkPropGroup3EC38C = "Sound/Prop/Card Box/"; // 0x003EC38C
const char *g_trkPropGroup3EC390 = "Sound/Prop/Metal Box/"; // 0x003EC390
const char *g_trkPropGroup3EC394 = "Sound/Prop/Woodbox/"; // 0x003EC394
const char *g_trkPropGroup3EC398 = "Sound/Prop/Signpost/"; // 0x003EC398
const char *g_trkPropGroup3EC39C = "Sound/Prop/Barrier/"; // 0x003EC39C
const char *g_trkPropGroup3EC3A0 = "Sound/Prop/Metal Barrier/"; // 0x003EC3A0
const char *g_trkGroup3EC3A4 = "Sound/Prop/Barrel/";     // 0x003EC3A4
const char *g_trkGroup3EC3A8 = "Sound/Prop/Crate/";      // 0x003EC3A8
const char *g_trkGroup3EC3AC = "Sound/Prop/Boat/";       // 0x003EC3AC
const char *g_trkGroup3EC3B0 = "Sound/Prop/Hay Bale/";   // 0x003EC3B0
const char *g_trkGroup3EC3B4 = "Sound/Prop/Hay Drum/";   // 0x003EC3B4
const char *g_trkGroup3EC3B8 = "Sound/Prop/Cable Drum/"; // 0x003EC3B8
const char *g_trkGroup3EC3BC = "Sound/Prop/Container/";  // 0x003EC3BC
const char *g_trkGroup3EC3C0 = "Sound/Prop/Log/";        // 0x003EC3C0
const char *g_soundCrashStreamGroup = "Sound/Crash Stream/"; // 0x003EC3C4 (q27x: nothing reads it)
const char *g_trkStreamName3EC3C8 = "crash3.rws";        // 0x003EC3C8
float g_crashSoundTuning[14] = {                         // 0x003EC3CC (q27x: nothing reads them)
    1.0f, 7.0f, 15.0f, 0.8f, 7.0f, 35.0f, 2.0f, 0.01f, 0.99f, 0.01f, 15.0f, 0.01f, 0.3f, 0.5f,
};
unsigned int g_audio3EC404 = 12;                         // 0x003EC404
float g_audio3EC408 = 0.48f;                             // 0x003EC408
float g_audio3EC40C = 0.4f;                              // 0x003EC40C volume of the alarm loop
float g_audio3EC410 = 0.8f;                              // 0x003EC410 volume of the track loops
float g_trackAudioConeCos = 0.17364818f;                 // 0x003EC414
float g_audio3EC418 = 0.7f;                              // 0x003EC418
float g_audio3EC41C = 2.0f;                              // 0x003EC41C
float g_audio3EC420 = 1.0f;                              // 0x003EC420 (q27x: nothing reads it)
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
// A random factor around 1: 1 +- amount (this=EAX; the generator is the alarm picker's).
// esc147: the generator is stepped through an `int *`, not the named members. The code is the same, but
// LTCG's summary of a store through a plain pointer is "may write any escaped object", so every caller
// reloads params.m_sound from its slot after the call (the game's `mov reg,[esp+N]` before the
// sample-rate fild); member stores are field-typed and let the callers keep the sound in a register.
float CTrackAudio::Jitter(float amount)
{
    int *seed = &m_randA;
    seed[0] = (seed[0] << 16) + (seed[0] >> 16);
    seed[0] += seed[1];
    seed[1] += seed[0];
    // b3x: 0x14A6F0 reads 0x54F46C (the scale of CRandom::Float, compiled in C_vt_003AB368.cpp), not this file's krRandomIntToUnit
    return (float)(unsigned)seed[0] * g_breakerRandScale * amount * 2.0f + 1.0f - amount;
}

// Raw field access for the track-audio block (CAudioGame1150, the same object as g_trackAudio).
template <class T> static inline T &Fld(CAudioGame1150 *p, int off) { return *(T *)((char *)p + off); }
extern int g_audio3EC42C;               // 0x003EC42C (data, placeholder name): reset to 0 when still -1
extern const char *g_trkGroup3EC3A4;   // 0x3EC3A4 (.data pointer to the value group name)
extern const char *g_trkGroup3EC3A8;   // 0x3EC3A8 (.data pointer to the value group name)
extern const char *g_trkGroup3EC3AC;   // 0x3EC3AC (.data pointer to the value group name)
extern const char *g_trkGroup3EC3B0;   // 0x3EC3B0 (.data pointer to the value group name)
extern const char *g_trkGroup3EC3B4;   // 0x3EC3B4 (.data pointer to the value group name)
extern const char *g_trkGroup3EC3B8;   // 0x3EC3B8 (.data pointer to the value group name)
extern const char *g_trkGroup3EC3BC;   // 0x3EC3BC (.data pointer to the value group name)
extern const char *g_trkGroup3EC3C0;   // 0x3EC3C0 (.data pointer to the value group name)
extern const char *g_cfg3EC32C;         // 0x003EC32C (.data pointer to the Sound/Tracks cfg path format)
extern float g_audio3EC418;             // 0x003EC418 (.data float, placeholder name)
extern float g_audio3EC41C;             // 0x003EC41C (.data float 2.0, placeholder name)

// FUNCTION: 0x0014a710 (MATCH l1a 96 -> 0 in 12 builds: the source order read off the game's register chains. The allocator met the
// stores in source order and gave each constant the lowest free XMM register; the scheduler interleaved the chains afterwards. So the
// constants that pass through one register stand in that order in the source, and the group order follows from which registers were
// busy (0x5AC .. 0x5E4 around the first 1.0 / 0.8 / 0.5 / 1.2, 0x610 before 0x5F8, 0x680 before 0x684). i1a unchanged: about 1,000 store orders climbed in a cut-down file from ascending offsets
// end level with this order and with other registers; h11a no change, 9 forms (member / array / setter stores: only the statement order counts); h6a unchanged: the stores written in the game's exact order 196, with literals or with named constants
// alike. f42n 185 -> 96 (stmtsweep x3, 667 = 667 insns, all eight pooled constants now hoisted to the entry like the game's): stores 0x5AC/0x5E4/0x5A8/0x610 moved after 0x1B8, then 0x600 after 0x598, 0x628 after 0x618; the emitted store order is the scheduler's value grouping, in neither form the game's; 185;w49af re-read, no change: the cause is the scheduler grouping same-value stores (ours emits [esi+0x5ac] and [esi+0x5e4] back to back from one XMM0 load, the game keeps source order and CSEs each constant across the stores in between, rotating XMM4/5/1/7), not the source statement order; f23a: what differs is the XMM home of each constant, not the code: the heavy constants agree (1.0 XMM0, 0.8 XMM1, 1.2 XMM2, 0.5 then 1000 XMM3, 1.1 then 500 XMM4, 0.0 XMM5, 0.7 XMM6, 0.75 XMM7 = most uses first, lowest free register), but the game gives the one- to three-use constants of the first 24 stores rotating registers (4,5,4,7,0,7,4,5,0,6,7,4,5,0,2,6,7,4,5) and reloads 100 / 1.3 / 0.2 / 800 / 0.3 per use, where ours puts them all in XMM0 and shares 100 and 99; with every constant in XMM0 our scheduler then groups the stores by value, the game's stay in source order; tried f23a (build/agent_f23a): AssignRef on all 133 float stores (stores in source order, loads still XMM0: 199), a void reference setter (185), docs/research/batches/f23a.md; all stores, the 8 RegisterFloat calls and their arguments are in the original order, but the game hoists eight pooled constants (0.4 0.6 0.8 100 0.015 1.3 0.02 0.5) into XMM4/5/1/7/0/6/2/3 up front and reuses registers, ours reloads XMM0 per store and numbers the registers differently; tried: straight store list, eight named const-float locals (identical output))
// Loads the track-audio block's tuning defaults (cue distances, volumes, pitch windows) and registers
// the Max/Min Impulse and Volume values of eight cue groups with the value database (this=EAX).
void CAudioGame1150::Func_14A710()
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
    g_audio3EC418 = g_audio3EC41C;
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_trkGroup3EC3A4, &Fld<float>(this, 0x730), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_trkGroup3EC3A4, &Fld<float>(this, 0x734), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_trkGroup3EC3A4, &Fld<float>(this, 0x738), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_trkGroup3EC3A4, &Fld<float>(this, 0x73c), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_trkGroup3EC3A8, &Fld<float>(this, 0x740), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_trkGroup3EC3A8, &Fld<float>(this, 0x744), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_trkGroup3EC3A8, &Fld<float>(this, 0x748), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_trkGroup3EC3A8, &Fld<float>(this, 0x74c), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_trkGroup3EC3AC, &Fld<float>(this, 0x750), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_trkGroup3EC3AC, &Fld<float>(this, 0x754), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_trkGroup3EC3AC, &Fld<float>(this, 0x758), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_trkGroup3EC3AC, &Fld<float>(this, 0x75c), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_trkGroup3EC3B0, &Fld<float>(this, 0x760), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_trkGroup3EC3B0, &Fld<float>(this, 0x764), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_trkGroup3EC3B0, &Fld<float>(this, 0x768), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_trkGroup3EC3B0, &Fld<float>(this, 0x76c), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_trkGroup3EC3B4, &Fld<float>(this, 0x770), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_trkGroup3EC3B4, &Fld<float>(this, 0x774), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_trkGroup3EC3B4, &Fld<float>(this, 0x778), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_trkGroup3EC3B4, &Fld<float>(this, 0x77c), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_trkGroup3EC3B8, &Fld<float>(this, 0x780), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_trkGroup3EC3B8, &Fld<float>(this, 0x784), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_trkGroup3EC3B8, &Fld<float>(this, 0x788), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_trkGroup3EC3B8, &Fld<float>(this, 0x78c), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_trkGroup3EC3BC, &Fld<float>(this, 0x790), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_trkGroup3EC3BC, &Fld<float>(this, 0x794), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_trkGroup3EC3BC, &Fld<float>(this, 0x798), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_trkGroup3EC3BC, &Fld<float>(this, 0x79c), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_trkGroup3EC3C0, &Fld<float>(this, 0x7a0), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_trkGroup3EC3C0, &Fld<float>(this, 0x7a4), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_trkGroup3EC3C0, &Fld<float>(this, 0x7a8), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_trkGroup3EC3C0, &Fld<float>(this, 0x7ac), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
}

// FUNCTION: 0x0014b3d0 (w8b MATCH: the 0x53C store after 0x554 (found by moving each constant store through the list, build/agent_w8b/gen1.py: 15.0 is then one of the three entry-hoisted constants, as in the game); history of the earlier NONMATCHING attempts: float store/load schedule of the 0x528-0x574 block and the 0x514/0x518 zero; the game's emitted order as source gives one XMM0 for all constants, the source here (pairs +4 then +0 per 16-byte group) gives the game's XMM0/XMM2/XMM3 rotation but a different schedule; the game zeroes 0x514/0x518 with its own xor eax,eax, ours BL/EBX; tried: Fld<void *> pair, inline Clear(), struct-copy zero, __int64 zero, memset 8 (gives the xor eax but a lea ecx base), offset-sorted, column-first orders; suspect: the 0x528 block is 5 x 16-byte records initialised by an inline ctor/helper, and 0x514 a late-expanded memset; best score 35; esc586 23 -> 13: the second half of the 0x528 block stored 528, 538, 548, 550, 530, 540 (permuter swap_adjacent + a one-move search, build/agent_esc586/gen14.py); left: the own xor eax for 0x514/0x518 (float 0.0f pair 65, chained 20) and the 0x530/0x538/0x540/0x550 XMM rotation; w2d 13 -> 2: the 0x514/0x518 zero as the 8-byte `char` loop gives the game's own xor eax, plus the 0x544 store moved and 0x530/0x538 swapped)
// Sets the track audio block to its start-up state: clears the voices and flags, loads the default
// distances/volumes of the cue windows and the replay listener gain (this=ESI).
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
    for (int k = 0; k < 8; k++)         // esc222: the 8-byte loop clear (unrolled to two dword stores with its own xor)
        Fld < char > (this, 0x514 + k) = 0;
    for (int i = 0; i < 6; ++i) {
        Fld < int > (this, 0x34 + i * 0x40) = Fld < int > (this, i * 0x40 + 0x30) = 0;
    }
    Fld < float > (this, 0x52C) = 55.0f;
    Fld < float > (this, 0x534) = 2.5f;
    Fld < float > (this, 0x54C) = 1.2f;
    Fld < float > (this, 0x554) = 1.0f;
    Fld < float > (this, 0x53C) = 15.0f;    // w8b: after 0x554 the entry-hoisted constants are 55 / 15 / 0.6 as in the game (2 -> MATCH)
    Fld < float > (this, 0x544) = 5.5f;     // w2d (permuter): after 0x554, 6 -> 4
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
    Func_14A710();
    Fld < bool > (this, 0x8D8) = false;
    Fld < bool > (this, 0x93E) = false;
    Fld < int > (this, 0x000) = 1;
    if (-1 == g_audio3EC42C) {
        g_audio3EC42C = 0;
    }
}
#define g_752D80 IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80
extern const char *g_trkPropGroup3EC388;    // 0x003EC388 "Sound/Prop/Cone/"
extern const char *g_trkPropGroup3EC38C;    // 0x003EC38C "Sound/Prop/Card Box/"
extern const char *g_trkPropGroup3EC390;    // 0x003EC390 "Sound/Prop/Metal Box/"
extern const char *g_trkPropGroup3EC394;    // 0x003EC394 "Sound/Prop/Woodbox/"
extern const char *g_trkPropGroup3EC398;    // 0x003EC398 "Sound/Prop/Signpost/"
extern const char *g_trkPropGroup3EC39C;    // 0x003EC39C "Sound/Prop/Barrier/"
extern const char *g_trkPropGroup3EC3A0;    // 0x003EC3A0 "Sound/Prop/Metal Barrier/"
extern const char *g_trkStreamName3EC3C8;   // 0x003EC3C8 "crash3.rws"
extern const CgsID kTrkAlarmId39CB30;       // 0x0039CB30 (generic bank: +0x84C, the second car alarm)
extern const CgsID kTrkSoundId39CB48;       // 0x0039CB48 (track bank -> +0x844)
extern const CgsID kTrkSoundId39CB40;       // 0x0039CB40 (track bank -> +0x848)
extern const CgsID kTrkSoundId39CB50;       // 0x0039CB50 (track bank -> +0x858)
extern const CgsID kTrkSoundId39CB60;       // 0x0039CB60 (track bank -> +0x85C)
extern const CgsID kTrkLoopId39CB80;        // 0x0039CB80 (track bank, looped -> +0x854, the scrape loop)

// The game-mode rules object's type queries, slots 36/37 (the same view as C_vt_003AD188.cpp's).
class CTrkModeTypes
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07();
    virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31();
    virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35();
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

// The inlined voice stop of 0x14B600 (same shape as StopVoice864).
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

// FUNCTION: 0x0014b600 Func_14B600
// (esc382 MATCH: the driver's CFeStreamVoice::Open stand-in replaced by the real 0x1CB6C0 body, with
// convention-shaped stand-ins for its own callees 0x1CB5B0/0x1CBB50/0x1CBBC0 (this=ESI) and 0x1CBD50
// (harness/audio/audio_015.p314.cpp): Open then takes c in EDI and this in EAX as in the game. History:
// (was 97.4%: the game's FindSound takes id in EBX (`push eax; mov ebx,&id; ...; xor ebx,ebx`), so after Func_14C4E0 the game zeroes EAX for the bool stores; our link passes FindSound's id on the stack and keeps zero in EBX; MakeSoundPath's name arrives in ESI in the game (stack in ours); the first 0x520/0x524 seed pair is stored high word first in the game (ours: the u64 store, low first); tried for MakeSoundPath: stand-in with dir/ext/out/p4 pinned to the stack, no change; esc375 150 -> 8: FindSound now takes id in EBX (0x14E960's CueStart wrapper, esc57); the game keeps BOTH seed pairs (the first is a dead store): the first pair through an `int *seed` pointer (high word first), the second through Fld, so MSVC can't see one address and keeps it (both through seed: 71, u64 store: dropped); 0x514/0x518 is an 8-byte loop clear (esc222: its own `xor edx,edx`); left: the bool-store zero `xor eax,eax` scheduled one pair earlier than the game, and `xor edi,edi` vs ours ESI before the 0x1CB6C0 call; best score 8; esc381 8 -> 1: the second seed pair through its own `int *seed2 = &t->m_randA` (members, Fld<unsigned>, an unsigned first pointer, t->m_randA as the first pointer: all 8; first pair through the members: 87). Left: CFeStreamVoice::Open's c (the last `0`) is EDI in the game, ESI in our stand-in (standinaudit DIFF:regs; harness/audio/audio_015.p314.cpp): a real-shaped stand-in body put c on the stack (30), path kept live to the end 2; the real body passes c on in EAX to 0x1CBD50 and pushes it to 0x1CBBC0, so copying it with those callees is the next step; best score 1)
// The track audio load step (g_trackAudio, polled until it returns true). State (+0x00) 1/0x17/0x18 loads
// the prop bank into +0x880 ("sound\crashmod.awd" in a replay, else MakeSoundPath("g_crsh04")), registers the
// prop impulse/volume values from "Sound/Tracks/<track>.cfg", finds the track sounds, resets the voices,
// the six loops and the crash stream (+0x884, "tracks\crash%d.rws"); state 2 opens the road-rage/crash-mode
// stream (+0x888) for mode type 6 or sub-type 3..5; state 3 waits for it. Other states return true.
bool CAudioGame1150::Func_14B600()
{
    CONV_STACK_THIS();
    CTrackAudio *t = (CTrackAudio *)this;
    switch (Fld<int>(this, 0)) {
    case 1:
    case 0x17:
    case 0x18: {
        if (!t->m_bank) {
            if (!Fld<bool>(this, 0x8E1)) {
                if (g_game.IsShowingReplay()) {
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
        TRK_REG_GROUP(g_trkPropGroup3EC388, 0x1B0)
        TRK_REG_GROUP(g_trkPropGroup3EC38C, 0x240)
        TRK_REG_GROUP(g_trkPropGroup3EC390, 0x1E0)
        TRK_REG_GROUP(g_trkPropGroup3EC394, 0x1C8)
        TRK_REG_GROUP(g_trkPropGroup3EC398, 0x228)
        TRK_REG_GROUP(g_trkPropGroup3EC39C, 0x1F8)
        TRK_REG_GROUP(g_trkPropGroup3EC3A0, 0x210)
#undef TRK_REG_GROUP
        Fld<bool>(this, 0x8D8) = true;
        t->Func_14C4E0();
        int *seed = &Fld<int>(this, 0x520);
        seed[1] = 0x02B9D6F8;
        seed[0] = (int)0xFD462907;
        // esc381: the second pair through its own pointer as well (8 -> 1: the bool-store zero then
        // comes after it as in the game); through Fld/the members it stays 8.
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
        Fld<CSound *>(this, 0x84C) = g_soundMgr.m_banks.FindSound(&kTrkAlarmId39CB30, 0);
        Fld<CSound *>(this, 0x844) = FindBankSound(t->m_bank, &kTrkSoundId39CB48, 0);
        Fld<CSound *>(this, 0x848) = FindBankSound(t->m_bank, &kTrkSoundId39CB40, 0);
        Fld<CSound *>(this, 0x858) = FindBankSound(t->m_bank, &kTrkSoundId39CB50, 0);
        Fld<CSound *>(this, 0x85C) = FindBankSound(t->m_bank, &kTrkSoundId39CB60, 0);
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
        Fld<CSound *>(this, 0x854) = FindBankSound(t->m_bank, &kTrkLoopId39CB80, 1);
        TrkStopSfxVoice(Fld<CSfxVoice *>(this, 0x864));
        Fld<int>(this, 0x864) = 0;
        if (!g_752D80) {
            if (g_raceState.numLocal == 1) {
                CStreamVoice *s = Fld<CStreamVoice *>(this, 0x884);
                if (!s)
                    Fld<CStreamVoice *>(this, 0x884) = ((CFeVoicePool *)&g_soundMgr.m_voicePool)->Acquire(0);
                else
                    s->Func_1CB900b();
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
            Fld<CStreamVoice *>(this, 0x888)->Func_1CB900b();
        } else {
            Fld<CStreamVoice *>(this, 0x888) = ((CFeVoicePool *)&g_soundMgr.m_voicePool)->Acquire(0);
        }
        t->Func_1513E0(&Fld<char>(this, 0x4E2));
        strcat(&Fld<char>(this, 0x4E2), g_trkStreamName3EC3C8);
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
void CTrackAudio::Func_14C4E0()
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
    virtual int Slot36();
};

#define g_clockState IN_OBJECT(g_world, 0x18, int *)  // 0x0060EA18 (+0x18 of the entity manager; 1 = running)

// The listener matrix of a camera: the quaternion's rotation with the camera position as the
// translation row (ToMatrix leaves that row unset).
static inline CMatrix MakeListenerMatrix(const CQuat &q, const CVec4 &pos)
{
    // esc215: assigned whole, then the translation row (no row-by-row copy from a temporary: that loads
    // all three rows before storing them).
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

// esc66 (esc44 wrapper): called straight from Update's aligned body, CLayeredLoop::Update 0x152290's callee
// CLayeredLoop::Start 0x152330 lost EBX in the final link (tools/ebxhunt.py).
static __forceinline void TrackLoopUpdate(CLayeredLoop *loop, bool active)
{
    loop->Update(active);
}

// FUNCTION: 0x0014c880
// Per-frame race audio update: ticks the sound timers, refreshes each local player's listener
// matrix, runs the engine/alarm/loop sounds, and works out whether the track loops are active.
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
        if (mode && mode->Slot36() == 3)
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
    Func_151990();
    if (boostEmpty) {
        ReleaseVoice(At<CSfxVoice *>(0x864));
        ReleaseVoice(At<CSfxVoice *>(0x860));
        ReleaseVoice(At<CSfxVoice *>(0x878));
    } else {
        Func_150670();
        Func_151B70();
        Func_151D30();
    }
    Func_150B90();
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
    Func_150E80(active);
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
        slot->Func_1CB900b();
        g_soundMgr.m_voicePool.Release(slot);
        slot = 0;
    }
}

// FUNCTION: 0x0014cdf0
// this=EDI.
void CTrackAudio::Func_14CDF0()
{
    ReleaseStream(At<CStreamVoice *>(0x884));
    ReleaseStream(At<CStreamVoice *>(0x888));
}

// FUNCTION: 0x0014cec0
// Releases the track audio object g_trackAudio (this=EAX): fades the six layered loops out and forgets
// their voices (flags |= 4, fade times 0.1), unloads the per-track bank, stops the car alarm voices.
// Each voice is written out separately: through a `CVoice *&` helper the next voice load would be
// hoisted above the m_sounds zero stores, unlike the game.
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
    track->Func_14CDF0();
    *(int *) this = 0x18;
}

// Calls Func_150D40 (this=EBX) through a wrapper that holds no aligned object, so the callers' aligned
// frames do not re-home its EBX `this` on the stack (esc44).
static __forceinline void StartCone150D40(CTrackAudio *ta, const CVec4 *pos)
{
    ta->Func_150D40(pos);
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

// FUNCTION: 0x0014d0f0 (matches with the ddc src/drivers (esc239); earlier notes: the game copies m_speed through XMM0 (movss) where ours uses an EDX int copy, which then swaps ECX/EDX in the later m_racer reloads; tried: no pin, CONV_STACK(ta), level/scale locals, m_life read first (64->40), helper SetTrackLoop, level*scale, level hoisted to the top; esc215: SetTrackLoop store orders value/volume/pos/pad34 (70), same with the life local (43), 0x14E7D0's order value/pad34/volume/pos without the life local (64); suspect: the original level value crosses something (a branch or a float use) that keeps it in XMM; best score 40)
void CTrackCar::Func_14D0F0(CTrackAudio *audio, float dt)
{
    CONV_STACK(audio);
    CVec4 carPos = m_matrix->row[3];
    // Feeds this car's position/speed into the track audio: updates the player's
    // layered loop, then triggers the cone/engine sounds depending on state.
    if (m_racer->m_kind == 0) {
        CLayeredLoop *loop = &audio->m_loops[m_racer->m_slot];
        int life = loop->m_life;
        // volatile: the only form found (ddc) that copies m_speed through XMM0 (movss) as the game does,
        // not an int copy through EDX (volatile-policy exception; no non-volatile form known yet).
        volatile float *value = &loop->m_value;
        value[0] = m_speed;
        loop->m_volume = 1.0f;
        *(int *)loop->pad34 = 0;
        *(CVec4 *)loop = carPos;
        if (life < 25)
            loop->m_life = life + 2;
        loop->m_trigger = true;
    }
    if (m_210) {
        if (m_racer->m_kind == 0 && audio->At<bool>(0x8DB) && !audio->At<bool>(0x8E0)) {
            bool play = true;
            if (g_game.IsShowingReplay()) {
                if (m_1540) {
                    audio->Func_1512C0();
                    if (g_worldTime - audio->At<float>(0x8E8) < 1.0f)
                        return;
                }
                play = m_212 && audio->At<float>(0x8A8) > krAlarmRange;
            }
            if (play)
                StartCone150D40(audio, &carPos);
        }
        if (m_racer->m_kind == 0)
            audio->Func_14F130(&carPos, dt / m_1F0, 0);
        else
            audio->Func_14F130(&carPos, dt / m_1F0 * 0.5f, 0);
    } else {
        if (m_racer->m_kind == 0)
            audio->Func_14EEA0(&carPos, dt / m_1F0 * 10.0f);
        else
            audio->Func_14EEA0(&carPos, dt / m_1F0 * 0.5f);
    }
}
extern float g_trackAudioConeCos;       // 0x003EC414 (data, placeholder name): the replay listener cone
#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0

extern float g_trackAudioConeCos;       // 0x003EC414 (data, placeholder name): the replay listener cone
#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0

// FUNCTION: 0x0014d2c0
// Plays one of two crash-cue variants (picked by the additive generator) at the car once its window
// m_6B8..m_6BC has opened (this=ECX, car=EAX; car+0x194 is the cue time). The state byte +0x8C9 holds a
// random 20..39 retrigger delay; the voice's two bytes at +0x84/+0x87 are set to 0xFF.
void CTrackAudio::Func_14D2C0(CCarEntity *car)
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
    params.m_20 = 1.0f;
    params.m_volume = (At<float>(0x6C4) - At<float>(0x6C0)) * blend + At<float>(0x6C0);
    rng[0] = (rng[0] << 16) + (rng[0] >> 16);
    rng[0] += rng[1];
    rng[1] += rng[0];
    // Two calls (the compiler merges their tails), not one call with a ?: argument (62 -> 2).
    if ((unsigned)rng[0] % 10 < 5)
        params.m_sound = FindBankSound(At<void *>(0x880), &kImpactSoundA, 1);
    else
        params.m_sound = FindBankSound(At<void *>(0x880), &kImpactSoundC, 1);
    float jit = Jitter(g_k3A69C4) * freqScale;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * jit;
    params.m_priority = 3;
    if (g_game.IsShowingReplay()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || Func_1518F0(i, &carPos, g_trackAudioConeCos);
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
// Plays one of two crash variants at the car, picked by the additive generator (this=ECX, car=ESI).
void CTrackAudio::Func_14D580(CCarEntity *car)
{
    if (At<unsigned char>(0x8C6) == 0) {
        m_randA = (m_randA << 16) + (m_randA >> 16);
        m_randA += m_randB;
        m_randB += m_randA;
        if ((unsigned)m_randA % 10 < 5)
            Func_14DB50(&car->m_matrix->row[3], At<void *>(0x5A8), false);
        else
            Func_14D8A0(&car->m_matrix->row[3], At<void *>(0x5A8), false);
    }
}

#define g_hudHidden IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA (the first racer's byte; stride 0x27E0)


#define g_hudHidden IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA (the first racer's byte; stride 0x27E0)

// FUNCTION: 0x0014d5f0 ?Func_14D5F0@CTrackAudio@@QAEXPBUCVec4@@M_N@Z
// Plays the third HUD-hidden cue (window m_598..m_5A4, state byte +0x8CB, sound 0x72231F8BBB3BDC00) at
// worldPos; cueTime places it in the window. Unlike its twins 0x14D8A0/0x14DB50 it has no re-trigger
// flag: lowPriority picks the priority.
void CTrackAudio::Func_14D5F0(const CVec4 *worldPos, float cueTime, bool lowPriority)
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
    if (g_game.IsShowingReplay()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || Func_1518F0(i, worldPos, g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 45.0f;
        volume = volume * krPropVolumeShare;
    } else {
        params.m_maxDistance = 15.0f;
    }
    params.m_volume = volume;
    params.m_20 = 1.0f;
    params.m_sound = FindBankSound(At<void *>(0x880), &kScrapeSoundA, 1);
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * freqScale;
    params.m_priority = lowPriority ? 1 : 3;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014d8a0
// Plays the HUD-hidden one-shot cue (window m_5A0..m_5AC, state byte +0x8CC = 30, sound 0x72231F97E86ADBC0), twin of 0x14DB50.
// Only while some local racer's HUD is hidden; `force` overrides an already active cue. The time arrives as a float's bits in `timeBits`
// (this=EAX, pos/timeBits/force on the stack, ret 0xC).
void CTrackAudio::Func_14D8A0(const CVec4 *pos, void *timeBits, bool force)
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
    if (g_game.IsShowingReplay()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || Func_1518F0(i, pos, g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 45.0f;
        volume = volume * krPropVolumeShare;
    } else {
        params.m_maxDistance = 15.0f;
    }
    params.m_volume = volume;
    params.m_20 = 1.0f;
    params.m_sound = FindBankSound(At<void *>(0x880), &kScrapeSoundB, 1);
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * freqScale;
    params.m_priority = 3;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014db50
// Starts the one-shot HUD-hidden cue sound at `pos` (this=EAX, pos/time/forced on the stack, ret 0xC): needs a
// local racer with the HUD hidden; `timeBits` carries the time as a float's bits. Fades volume and pitch along
// the window m_59C..m_5A8; in a replay it is louder and reaches farther when a local racer's listener faces pos.
void CTrackAudio::Func_14DB50(const CVec4 *pos, void *timeBits, bool forced)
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
    if (g_game.IsShowingReplay()) {
        bool inListenerCone = false;
        for (int racer = 0; racer < g_numLocalRacers; racer++)
            inListenerCone = inListenerCone || Func_1518F0(racer, pos, g_trackAudioConeCos);
        if (!inListenerCone)
            return;
        params.m_maxDistance = 45.0f;
        volume = volume * krPropVolumeShare;
    } else {
        params.m_maxDistance = 15.0f;
    }
    params.m_volume = volume;
    params.m_20 = 1.0f;
    params.m_sound = FindBankSound(At<void *>(0x880), &kScrapeSoundC, 1);
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * freqScale;
    params.m_priority = 3;
    g_soundMgr.m_player.Play(&params);
}


// A cue group's tuning ("Max/Min Impulse", "Max/Min Volume", registered by Func_14A710): the volume fades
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
    return audio->Func_1518F0(racer, pos, cosLimit);
}

// FUNCTION: 0x0014ddf0
// h2h 272 -> MATCH: each case stores params.m_volume itself (the draft's `volume = -1` local took XMM0 from t; an
// unknown id keeps the constructor's -1), the fade is one inline over a window record, the cone test goes through an
// inline member call (the position pointer in EAX), and the distance is m_maxDistance, not m_minDistance.
// Starts the rock-slide / crash scrape cue of the car's body-part sound record: its 64-bit sound-class id
// picks the id table (indexed by the state byte +0x8C1) and the fade window (+0x730..+0x7AC) that gives the
// volume (this=EAX, car on the stack, t=XMM0, ret 4). Plays at the car, jittered pitch; in a replay only where a
// local racer's listener faces the car, farther and quieter.
void CTrackAudio::Func_14DDF0(CCarEntity *car, float t)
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
        id = kRockIdA[(signed char)At<char>(0x8C1)];
        params.m_volume = ImpactVolume(t, At<SImpactWindow>(0x750));
        break;
    case 0x537E8FD3B1000000ui64:
        id = kRockIdB[(signed char)At<char>(0x8C1)];
        params.m_volume = ImpactVolume(t, At<SImpactWindow>(0x730));
        break;
    case 0x5970064FC9FA8000ui64:
        id = kRockIdC[(signed char)At<char>(0x8C1)];
        params.m_volume = ImpactVolume(t, At<SImpactWindow>(0x780));
        break;
    case 0x5B568999817A5C00ui64:
        id = kRockIdD[(signed char)At<char>(0x8C1)];
        params.m_volume = ImpactVolume(t, At<SImpactWindow>(0x790));
        break;
    case 0x5BBA30EB90C68000ui64:
        id = kRockIdE[(signed char)At<char>(0x8C1)];
        params.m_volume = ImpactVolume(t, At<SImpactWindow>(0x740));
        break;
    case 0x8FB24F74B8000000ui64:
        id = kRockIdH[(signed char)At<char>(0x8C1)];
        if (At<float>(0x7A4) >= t)
            return;
        params.m_volume = ImpactVolume(t, At<SImpactWindow>(0x7A0));
        break;
    case 0x76716724D9535000ui64:
        id = kRockIdG[(signed char)At<char>(0x8C1)];
        params.m_volume = ImpactVolume(t, At<SImpactWindow>(0x770));
        break;
    case 0x76716724D92C4000ui64:
        id = kRockIdF[(signed char)At<char>(0x8C1)];
        params.m_volume = ImpactVolume(t, At<SImpactWindow>(0x760));
        break;
    }
    params.m_20 = 1.0f;
    params.m_sound = g_soundMgr.m_banks.FindSound(&id, 1);
    if (!params.m_sound)
        return;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
    params.m_frequency *= Jitter(g_k3A69C4);
    params.m_priority = 3;
    if (g_game.IsShowingReplay()) {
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
// History (esc215 145 -> 122:pos now arrives in EAX as in the game (pos read into params first, record read as c->recs[idx].field with no rec pointer, id first, generator stepped through `int *seed` as in Jitter); left: ours keeps zero in EBX (push ebx) where the game uses EDX, the game loads the id into EDI/EAX early and stores it after the params zeros (ours loads/stores half by half), 1.0f hoisted in XMM4, the m_randB store after the fild; tried: id after the early returns (137), a rec reference (139), fmul order g_breakerRandScale/[+0x7B0] swapped in source (no change: the compiler picks it); earlier: decl order (idx,pos), m_pos struct copy, px/py/pz locals, id as two dwords; best score 122; now 88. esc374: the zero in EBX is the FindSound stand-in's fault: standinaudit DIFF:regs, ours id=EDI (game EBX, the caller's `push ebx; lea ebx,[esp+0x20]` around the call), so the caller keeps its zero in EBX and tests the result with `cmp eax,ebx`. Tried in the driver stand-in: a pre-loop `g_coreSink = (int)id` (88), extra after-loop uses of f (93, flags into ECX); in the source, `CSound *sound` local for the null test (88). Next: a FindSound stand-in with id=EBX for all three callers 0x14B600/0x14DDF0/0x14E510. esc375 88 -> 6: the real cause was 0x14E960's own CVec4 pos (esc57: an aligned object takes EBX from every function below it, so the shared FindSound body took id on the stack and the own body put it in EDI): 0x14E960 calls this through the CueStart forceinline wrapper (FindSound now this=EAX, id=EBX, flags pushed, ret 4 as in the game), and CONV_STACK_THIS() here keeps the game's this-on-the-stack that the R11-limited call gave; then `float r = (float)(unsigned)m_randA * g_breakerRandScale;` as a local gives the game's fmul order (8 -> 6). Left: the m_randA store one instruction after the level fmul in the game; tried (all 6): Jitter's `int *seed` step, the rand step split around the level statement, an `int ra` local stored after level; `(m7B0 * level)` grouping 46; writing g_breakerRandScale in the driver: no change; esc378 (all 6): level computed after the rand step, the step as one expression `(a << 16) + ((a >> 16) + b)` (before or after level), ClampF inlined into level; best score 6; esc381 MATCH: level is maths.h's inline LerpF (its two-statement body; the hand split `level = (b - a) * frac; level += a;` matches too), which sinks the m_randA store below the fmul; tried with no gain: `a + (b - a) * frac`, a `t = ClampF(..)` local)
// Starts a cue's one-shot voice once its window has opened: ramps the level along the window, picks a
// random detune and plays it with fixed mix levels (this on the stack, pos=EAX, idx=ECX, ret 0xC).
void CTrackAudio::Func_14E510(int idx, const CVec4 *pos, bool one, float f)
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
    // esc381: maths.h's LerpF (`d = (b - a) * t; return d + a;`, two statements) lets the m_randA store
    // sink below the x87 fmul as in the game; the one-expression `(b - a) * frac + a` stores it first.
    float level = LerpF(a, b, frac);
    m_randA = (m_randA << 16) + (m_randA >> 16);
    m_randA += m_randB;
    m_randB += m_randA;
    // esc375: the random scale as its own local gives the game's fmul order (scale, then [+0x7B0]).
    float r = (float)(unsigned) m_randA * g_breakerRandScale;
    params.m_volume = (level - r * At<float>(0x7B0) * level);
    if (one) {
        params.m_volume *= 0.5f;
    }
    params.m_20 = 1.0f;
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

// FUNCTION: 0x0014e780  (matches with the ddc src/drivers (esc239); earlier notes: block layout; the game's compare chain keeps the shared handler's body right after the type==5 test, ours puts it at the end; tried: switch, if-chains in 4 shapes, gotos, ordering of the handlers; esc22: the cmp chain is an if-chain (a switch gives a jump table), and the calls here convert flag with setne because Func_150040/150260 take bool: making them char moves pos to the stack in the stand-ins, so fix the callee stand-in conventions first; esc33: block layout now equal to the game with one goto label per handler placed in the LAST test that reaches it (types 5 and 6); left: the convention, game flag=ECX/type=EDX/3 stack dwords, ours type=ECX and flag on the stack (ret 0x10); with the || chain it was type=ESI/flag=DL; sv61_03: block layout and the 3 stack dwords are now right, the rest is the callee entries: ours calls Func_150040/150260 with pos+flag on the stack (push esi; push edx; ret 8 in the callees: `push ebx; mov ebx,[esp+0x5c]`), the game passes pos in EBX and only flag (push ecx); suspect: fix 0x150040/0x150260's own convention (pos must arrive in EBX direct, R7d/R11), then flag/type registers here follow; best score 35; esc105: fixed by calling this from the 16-aligned 0x14E960 through the CueDispatch forceinline wrapper (pos now EBX in the callees, 3 stack dwords, ret 0xc): 36 -> 9, left only flag/type in EDX/ECX where the game has ECX/EDX; tried: local flag copy, CONV_STACK(t) (both 9); esc122: declaration (type, flag) everywhere (9, registers unchanged: the body's allocation decides; game sites set EDX up before CL, so (flag, type) stays), driver flag constant 1 (9), no CONV_STACK_THIS / CONV_STACK(pos) (25-27))
// Dispatches on the cue type (0,1,4,5 one handler; 2,3,6 the other).
void CTrackAudio::Func_14E780(char flag, int type, const CVec4 *pos, float t)
{
    CONV_STACK_THIS();
    CONV_STACK(pos);
    if (type == 0) {
        Func_150040(pos, t, flag);
        return;
    }
    if (type == 1) {
        Func_150040(pos, t, flag);
        return;
    }
    if (type == 2) {
        Func_150260(pos, t, flag);
        return;
    }
    if (type == 3) {
        Func_150260(pos, t, flag);
        return;
    }
    if (type == 4) {
        Func_150040(pos, t, flag);
        return;
    }
    if (type == 5) {
        Func_150040(pos, t, flag);
        return;
    }
    if (type == 6) {
        Func_150260(pos, t, flag);
    }
}

// The car and layer fields read by 0x14E7D0 (TODO(merge): game/racers.h's CRacer).
struct CCueCarLoop
{
    char  pad000[0xBC];
    float m_bc;                         // +0xBC
    char  pad0C0[0x210 - 0xC0];
    char  m_210;                        // +0x210 selects the start routine
    char  pad211[0x13F4 - 0x211];
    struct { char pad[0x19BC]; signed char m_slot; } *m_13F4;   // +0x13F4 -> slot index at +0x19BC
};

// FUNCTION: 0x0014e7d0
// Starts the layered loop of each car (type-2 emitter) taking part in a cue, at the cue position, scaled down
// when the other side is a type 0/1/2 emitter; then the plain start for a type 3/4 pair
// (this and t on the stack, ret 8; cue=ESI, pos=EDI).
void CTrackAudio::Func_14E7D0(const CVec4 *pos, const CTrackCue *cue, float t)
{
    float scale = 1.0f;
    if (cue->m_a->m_type == 2) {
        CCueCarLoop *car = (CCueCarLoop *)cue->m_a->m_car;
        int slot = car->m_13F4->m_slot;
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
        if (car->m_210)
            Func_14F690(pos, t);
        else
            Func_14F3E0(pos, t);
    }
    if (cue->m_b->m_type == 2) {
        CCueCarLoop *car = (CCueCarLoop *)cue->m_b->m_car;
        int slot = car->m_13F4->m_slot;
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
        if (car->m_210)
            Func_14F690(pos, t);
        else
            Func_14F3E0(pos, t);
    }
    signed char typeA = cue->m_a->m_type;
    if (typeA == 3 || typeA == 4) {
        signed char typeB = cue->m_b->m_type;
        if (typeB == 3 || typeB == 4)
            Func_14F690(pos, t);
    }
}

// esc105: the 16-aligned Func_14E960 (its own CVec4 pos copy) calls the dispatcher through a wrapper with no
// aligned object, so 0x150040/0x150260 below keep pos in EBX (esc44).
static __forceinline void CueDispatch(CTrackAudio *ta, char flag, int type, const CVec4 *pos, float t)
{
    ta->Func_14E780(flag, type, pos, t);
}

// esc375: the same wrapper for the one-shot cue starter, so FindSound 0x1C9E50 below it keeps id in EBX (esc57).
static __forceinline void CueStart(CTrackAudio *ta, int idx, const CVec4 *pos, float t)
{
    ta->Func_14E510(idx, pos, 0, t);
}

// FUNCTION: 0x0014e960
// (formerly not matching: matches with the ddc src/drivers (esc239); earlier notes: only the Func_14E780 call differs: the game passes flag=CL, type=EDX, ours (that callee's own convention is : type in ESI, flag in DL) type=ESI, flag=DL; everything else, incl. the two jump tables and the pos copy, matches; tried: type local before the pos copy, bool flag on 0x14E780 (moves flag to the stack), int flag on 0x14E780 (this fn 17->15 but 0x14E780 worse, reverted); sv54_07: the other diff is the Func_14E510 call, game pos=EAX (lea eax), ours pos=EDX: also the callee's own  convention; suspect: fix 0x14E510/0x14E780 entries first, this body is right; best score 17; esc105: 0x14E780 called through CueDispatch (no aligned object) 17 -> 15; esc215: 0x14E510's entry now pos=EAX (15 -> 9), left only the 0x14E780 flag/type registers; best score 9)
// Starts the sound of a cue from the types of its two emitters (0-4 / 5-6 / car).
void CTrackAudio::Func_14E960(const CTrackCue *cue)
{
    signed char typeA = cue->m_a->m_type;
    CVec4 pos;
    pos = cue->m_pos;
    switch (typeA) {
    case 0: case 1: case 2: case 3: case 4:
        switch (cue->m_b->m_type) {
        case 0: case 1: case 2: case 3: case 4:
            Func_14E7D0(&pos, cue, cue->m_t);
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
                Func_150480(false, &carB->m_matrix->row[3], carB->m_194);
            else
                CueDispatch(this, 0, carB->m_2B8, &carB->m_matrix->row[3], carB->m_194);
            return;
        }
        }
        break;
    case 5: case 6:
        switch (cue->m_b->m_type) {
        case 0: case 1: case 2: case 3: case 4:
            Func_14E7D0(&pos, cue, cue->m_t);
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
                Func_150480(false, &carB->m_matrix->row[3], carB->m_194);
            else
                CueDispatch(this, 0, carB->m_2B8, &carB->m_matrix->row[3], carB->m_194);
            return;
        }
        }
        break;
    }
}


// FUNCTION: 0x0014eac0
void CTrackAudio::Func_14EAC0(const CVec4 *pos, float t)
{
    if (m_bank) {
        if (t > At<float>(0x598))
            Func_14D5F0(pos, t, 0);
        Func_14EB00(pos, t);
    }
}

// FUNCTION: 0x0014eb00 ?Func_14EB00@CTrackAudio@@QAEXPBUCVec4@@M@Z
// esc147: pitch spill = the harness FindBankSound calling non-/GL code; m_sound reload = Jitter's `int *`
// generator step (0x14A6B0); `rateScale` local = the game's x87 product; one Play after the if/else: the
// compiler duplicates the call and epilogue into both arms itself (two Play calls in the source get the
// Play register set-up hoisted above the branch, with EDI pushed in the prologue).
// Plays the cue whose time window is at +0x5E0 once, at position `pos`: volume and pitch fade
// across the window as `time` advances; in a replay it is louder and reaches farther.
void CTrackAudio::Func_14EB00(const CVec4 *pos, float time)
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
    params.m_20 = 1.0f;
    params.m_sound = FindBankSound(At<void *>(0x880), &kCueSound1, 1);
    float rateScale = Jitter(g_k3A69C4) * pitch;
    params.m_frequency = rateScale * (float)params.m_sound->m_data->m_sampleRate;
    params.m_priority = 3;
    if (g_game.IsShowingReplay()) {
        params.m_maxDistance = 105.0f;
        params.m_volume = params.m_volume * krPropVolumeShare;
    } else {
        params.m_maxDistance = 35.0f;
    }
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014ecb0
// Starts the one-shot track sound (the pitch-shifted cue) at `pos` when its time window
// (m_5F8..m_5FC) holds `time`: volume and pitch are interpolated across the window. In a replay
// it is louder and reaches farther when a local racer's listener faces the position.
void CTrackAudio::Func_14ECB0(const CVec4 *pos, float time)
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
    params.m_20 = 1.0f;
    params.m_sound = FindBankSound(At<void *>(0x880), &kCueSound2, 1);
    float rateScale = Jitter(g_k3A69C4) * pitch;
    params.m_frequency = rateScale * (float)params.m_sound->m_data->m_sampleRate;
    params.m_priority = 3;
    if (g_game.IsShowingReplay()) {
        bool listenerFacing = false;
        for (int racer = 0; racer < g_numLocalRacers; racer++) {
            listenerFacing = listenerFacing || Func_1518F0(racer, pos, g_trackAudioConeCos);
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
// esc147: the params.m_sound reload after Jitter comes from Jitter stepping its generator through an `int *`.
// Starts the one-shot track cue at `pos` once its time window (0x6A0..0x6A4) has opened and the retrigger
// counter (0x8C8) is clear; the volume/pitch are interpolated across the window and the next retrigger
// delay (20..39) is drawn from the random generator. In replays it only plays if a local view sees `pos`.
void CTrackAudio::Func_14EEA0(const CVec4 *pos, float time)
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
    params.m_20 = 1.0f;
    if (At<bool>(0x8DF))
        volume = volume * 2.0f;
    params.m_volume = volume;
    params.m_sound = FindBankSound(At<void *>(0x880), &kImpactSoundA, 1);
    float rateScale = Jitter(g_k3A69C4) * pitch;
    params.m_frequency = rateScale * (float)params.m_sound->m_data->m_sampleRate;
    params.m_priority = 3;
    if (g_game.IsShowingReplay()) {
        bool visible = false;
        for (int viewIndex = 0; viewIndex < g_numLocalRacers; viewIndex++)
            visible = visible || Func_1518F0(viewIndex, pos, g_trackAudioConeCos);
        if (!visible)
            return;
        params.m_maxDistance = 150.0f;
        params.m_volume = params.m_volume * krPropVolumeShare;
    } else {
        params.m_maxDistance = krSoundRange50;
    }
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014f130 ?Func_14F130@CTrackAudio@@QAEXPBUCVec4@@M_N@Z
// Starts the one-shot cue of the window m_6E8..m_6EC (state byte +0x8C8 = 20) and drops the voice at +0x87C when
// +0x8E4 is set; louder when +0x8DF is set, farther and louder-in-range in a replay. `lowPriority` picks the priority
// (this=EAX, pos/time/lowPriority on the stack, ret 0xC).
// Note: the params.m_sound reload after Jitter comes from Jitter's own body (it steps the generator through an `int *`, see 0x14A6B0).
void CTrackAudio::Func_14F130(const CVec4 *pos, float time, bool lowPriority)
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
    params.m_20 = 1.0f;
    if (At<bool>(0x8DF))
        volume = volume * 2.0f;
    params.m_volume = volume;
    params.m_sound = FindBankSound(At<void *>(0x880), &kImpactSoundB, 1);
    float jitteredScale = Jitter(g_k3A69C4) * freqScale;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * jitteredScale;
    params.m_priority = lowPriority ? 1 : 2;
    if (g_game.IsShowingReplay()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || Func_1518F0(i, pos, g_trackAudioConeCos);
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
// when +0x8DF is set. In a replay it only plays where a local racer's listener faces `pos`, louder and farther.
// (this=ECX, pos=EAX, time=XMM0)
// The params.m_sound reload after Jitter is Jitter's mod set: it steps its generator through an `int *`, which
// LTCG treats as a write that may hit the escaped params. `jittered` gives the game's `fmul st(1)` / `fstp st(0)`.
void CTrackAudio::Func_14F3E0(const CVec4 *pos, float time)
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
    params.m_20 = 1.0f;
    if (At<unsigned char>(0x8DF))
        volume = volume * 2.0f;
    params.m_volume = volume;
    params.m_sound = FindBankSound(At<void *>(0x880), &kImpactSoundC, 1);
    float jittered = Jitter(g_k3A69C4) * freqScale;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * jittered;
    if (g_game.IsShowingReplay()) {
        bool listenerFacesPos = false;
        for (int racer = 0; racer < g_numLocalRacers; racer++)
            listenerFacesPos = listenerFacesPos || Func_1518F0(racer, pos, g_trackAudioConeCos);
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
// h1h 129 -> MATCH, with two behaviour bugs fixed: the copies' second random offset goes to m_z (not m_vy) and
// Jitter * vol to m_volume (not m_20) (0x14FA25, 0x14FA49: 123). The generator step is CRandom::Int() on
// `(CRandom *)&m_randA` written at each use (34; through one named pointer 133), the first product in a named local
// (28), and the offset built one statement per operation (`d *= 4; d -= 2`: 0; one expression 28).
// Starts the one-shot cue of the window m_700..m_704 (state byte +0x8C7 = 20), fading volume and pitch along
// the window; louder when +0x8DF is set; in a replay it plays only where a local racer's listener faces pos
// (farther, quieter). The first voice also keeps two jittered copies (+0x8C2 once-flag, pitch scales +0x7B8 and
// +0x7C0) with x and z offset by a random amount (this and t on the stack, pos=EAX, ret 8).
void CTrackAudio::Func_14F690(const CVec4 *pos, float t)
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
    params.m_20 = 1.0f;
    if (At<bool>(0x8DF))
        volume = volume * 2.0f;
    params.m_volume = volume;
    params.m_sound = FindBankSound(At<void *>(0x880), &kImpactSoundB, 1);
    float jit = Jitter(g_k3A69C4) * freqScale;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * jit;
    params.m_priority = 3;
    if (g_game.IsShowingReplay()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || Func_1518F0(i, pos, g_trackAudioConeCos);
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
        params.m_sound = FindBankSound(At<void *>(0x880), &kImpactSoundB, 1);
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
        params.m_sound = FindBankSound(At<void *>(0x880), &kImpactSoundB, 1);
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
// Dispatches on the crash kind: 0/1/4/5 take one handler, 2/3/6 the other. The jump-into-block
// shape reproduces the game's compare chain (each handler placed after the last test reaching it).
void CTrackAudio::Func_14FC30(int type, const CVec4 *pos, float t)
{
    CONV_STACK(pos);
    if (type == 0) goto handlerA;
    if (type == 1) goto handlerA;
    if (type == 2) goto handlerB;
    if (type == 3) goto handlerB;
    if (type == 4) goto handlerA;
    if (type == 5) {
    handlerA:
        Func_14FC80(pos, t);
        return;
    }
    if (type == 6) {
    handlerB:
        Func_14FE60(pos, t);
    }
}

// FUNCTION: 0x0014fc80
// Like Func_14ECB0 for the cue whose time window is at +0x610: fades its volume and pitch across the window
// and starts the one-shot sound (this=EAX, pos=EBX, t=XMM0).
// esc43: convention this=EAX, pos=EBX (cone flag scoped inside the replay block keeps 0x14FC30's MATCH).
// esc147: pitch spill = the harness FindBankSound calling non-/GL code (SOUNDCORE_FINDBANK_NOGL); m_sound
// reload = Jitter's `int *` generator step (0x14A6B0); `rateScale` local = the game's x87 product.
void CTrackAudio::Func_14FC80(const CVec4 *pos, float time)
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
    params.m_20 = 1.0f;
    params.m_sound = FindBankSound(At<void *>(0x880), &kCueSound3, 1);
    float rateScale = Jitter(g_k3A69C4) * pitch;
    params.m_frequency = rateScale * (float)params.m_sound->m_data->m_sampleRate;
    if (g_game.IsShowingReplay()) {
        bool inCone = false;
        for (int racer = 0; racer < g_numLocalRacers; racer++) {
            inCone = inCone || Func_1518F0(racer, pos, g_trackAudioConeCos);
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
// Like Func_14ECB0 for the cue whose time window is at +0x628: fades its volume and pitch across the window
// and starts the one-shot sound (this=EAX, pos=EBX, t=XMM0).
// esc43: convention this=EAX, pos=EBX (cone flag scoped inside the replay block keeps 0x14FC30's MATCH).
// esc147: the pitch spill before the ctor is the harness FindBankSound calling non-/GL code
// (SOUNDCORE_FINDBANK_NOGL); the m_sound reload after Jitter is Jitter's `int *` generator step (0x14A6B0);
// the `rateScale` local gives the game's `fmul st(1)` / `fstp st(0)` product.
void CTrackAudio::Func_14FE60(const CVec4 *pos, float time)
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
    params.m_20 = 1.0f;
    params.m_sound = FindBankSound(At<void *>(0x880), &kCueSound4, 1);
    float rateScale = Jitter(g_k3A69C4) * pitch;
    params.m_frequency = rateScale * (float)params.m_sound->m_data->m_sampleRate;
    if (g_game.IsShowingReplay()) {
        bool inCone = false;
        for (int racer = 0; racer < g_numLocalRacers; racer++) {
            inCone = inCone || Func_1518F0(racer, pos, g_trackAudioConeCos);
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
// ramps the volume and pitch along the window, and plays it at `pos` (this=EAX, pos=EBX, t=XMM0, flag on
// the stack, ret 4). In a replay it only plays when a local racer's listener faces the position, louder and farther.
void CTrackAudio::Func_150040(const CVec4 *pos, float time, char useAltVolume)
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
    params.m_20 = 1.0f;
    params.m_sound = FindBankSound(win->m_bank, &kCueSound5, 1);
    float jitter = Jitter(g_k3A69C4) * pitch;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * jitter;
    if (g_game.IsShowingReplay()) {
        bool listenerFacesPos = false;
        for (int racer = 0; racer < g_numLocalRacers; racer++)
            listenerFacesPos = listenerFacesPos || Func_1518F0(racer, pos, g_trackAudioConeCos);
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
// In a replay it only plays when a local racer's listener faces the position, louder and farther.
void CTrackAudio::Func_150260(const CVec4 *pos, float time, char useAltVolume)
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
    params.m_20 = 1.0f;
    params.m_sound = FindBankSound(r->m_bank, &kCueSound6, 1);
    float jitter = Jitter(g_k3A69C4) * pitch;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * jitter;
    if (g_game.IsShowingReplay()) {
        bool inCone = false;
        for (int racer = 0; racer < g_numLocalRacers; racer++)
            inCone = inCone || Func_1518F0(racer, pos, g_trackAudioConeCos);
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
// esc147: the m_sound reload after Jitter is Jitter's `int *` generator step (0x14A6B0); the volume is a
// multiply per arm of `if (useVolumeA)` (a select-then-multiply `(flag ? a : b) * level` is sunk past the ctor).
// Starts the one-shot fade-in voice: once the fade time has come, ramps volume and pitch along the
// time between m_680 and m_684 (this=EAX, pos=EDX, time=XMM0, useVolumeA on the stack, ret 4).
void CTrackAudio::Func_150480(bool useVolumeA, const CVec4 *pos, float time)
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
    params.m_20 = 1.0f;
    params.m_sound = FindBankSound(fade->m_bank, &kFadeSoundId, 1);
    float jitter = Jitter(g_k3A69C4) * pitch;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * jitter;
    if (!fade->m_8DF) {
        params.m_priority = 3;
        g_soundMgr.m_player.Play(&params);
    }
    }
}

// FUNCTION: 0x00150620
// Stops the voice at +0x864 (this=EDI) and forgets it.
void CTrackAudio::StopVoice864()
{
    CSfxVoice *voice = (CSfxVoice *)m_voice864;
    if (voice) {
        RwSoundStop(voice->sound, 0);
        RwSoundSetCallback(voice->sound, 0);
        voice->active = false;
        voice->level = 0.0f;
        voice->flags &= 1;
        m_voice864 = 0;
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
    bool           m_18FA;              // +0x18FA local human racer
    char           pad18FB[0x2440 - 0x18FB];
    CRacerCarInfo *m_info;              // +0x2440
};

// A CSoundParams block that leaves its defaults to a later `= CSoundParams()` (one shared frame slot).
struct CSoundParamsSlot : CSoundParams
{
    CSoundParamsSlot() : CSoundParams(NoInit()) {}
};

// FUNCTION: 0x00150670
// esc615: the game builds its CSoundParams twice (Play path, SetParams path) in one 0x50 frame slot: one
// object, declared once without defaults (CSoundParamsSlot) and constructed in each path with an explicit
// constructor call. VC7.1 never shares a frame slot between two scoped aggregate locals (two locals: 0x9c
// frame, score 66, also with non-escaping stand-ins or an inline helper); `= CSoundParams()` copies a temporary (356).
// Rumble/scrape loop of the local racers' cars (this on the stack, ret 4): while a flagged racer's
// car record shows no active emitter the loop voice (+0x864) is started, ramped up to its ceiling
// (+0x7D8) and then follows the car; otherwise it ramps down and is stopped. Stops it when no local
// racer is flagged.
void CTrackAudio::Func_150670()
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
                        StopVoice864();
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
void CTrackAudio::Func_1509F0(const CVec3f *pos, CSound *sound, float volume, CSoundParams *params,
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


// The game calls CVec4::Length (0x13C10) out of line here (this=EAX); a wrapper keeps it a call. `inline`
// makes it a COMDAT like the real out-of-line copy, so callers assume the full clobber set (R8, esc174).
inline __declspec(noinline) float LengthOf(const CVec4 &v) { return v.Length(); }

// FUNCTION: 0x00150b90
// Plays the one-shot sound of every flagged emitter slot (4 slots of 0xC0 bytes at +0x820 of the
// car record, flag at +0x8D2) for each local racer, unless audio is muted (flag at +0x8DF).
void CTrackAudio::Func_150B90()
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
            params.m_sound = FindBankSound(At<void *>(0x880), &kEmitterSound, 1);
            params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
            params.m_priority = 5;
            g_soundMgr.m_player.Play(&params);
        }
    }
}

// FUNCTION: 0x00150d40
// Single-player only: when the sound position is within 50 m of listener 0 (and, in replays, inside the
// listener's cone; otherwise the current event isn't the excluded one), fades out the crash stream and sets the crash flags.
// this=EBX direct (callers go through the StartCone150D40 wrapper).
void CTrackAudio::Func_150D40(const CVec4 *soundPos)
{
    if (g_raceState.numLocal > 1)
        return;
    if (g_game.IsShowingReplay()) {
        if (!Func_1518F0(0, soundPos, 0.8660254f))
            return;
    } else {
        // 0x004CFB24 = g_game+0x28984: the first player flow's +4 (g_playerFlows 0x4CFB20; audio_020's g_musicFlowTarget)
        CEventInfo *event = *(CEventInfo **)((char *)&g_game + 0x28984);
        CgsID eventId = 0;              // 0 when there is no event (both halves in registers)
        if (event)
            eventId = event->id;
        if (eventId == 0xBA38E7C8878337FFui64)
            return;
    }
    CVec4 offset = Vec4Sub(*soundPos, At<CVec4>(0x280));
    if (LengthOf(offset) < 50.0f) {
        At<CStreamVoice *>(0x884)->Func_1CBCA0(-1, krCrashStreamFront, krCrashStreamRear, krCrashStreamCentre, krCrashStreamSub);
        CStreamVoice *crashStream = At<CStreamVoice *>(0x884);
        if (crashStream->state != 6) {
            RwStreamCmd_1F9310(crashStream->handle, 0);
            RwStreamSetState(crashStream->handle, 2);
            crashStream->state = 6;
            crashStream->Func_1CBA60();
        }
        crashStream->m_195 = 0;
        At<CStreamVoice *>(0x884)->m_18C = 3;
        At<CStreamVoice *>(0x884)->flags18D |= 0x10;
        At<char>(0x8DD) = 0;
        At<char>(0x8E0) = 1;
        At<char>(0x8DC) = 1;
        At<float>(0x8A4) = 2.0f;
    }
}

// FUNCTION: 0x00150e80 Func_150E80
// esc384 MATCH (22 -> 0): the stream-state test reads `state` once for 1 and then re-reads
// At<CStreamVoice *>(0x884)->state for 4 and 0 (the game's `mov ecx,eax` copy); `s->state` through the local
// pointer CSEs into one register. History (was NONMATCHING): structure, calls, ret 8, block order and constants match; the game hoists EBX=0 after the numLocal test (cmp byte [..],bl, mov byte [..],bl, null tests as cmp r,bl; edi=6) where ours hoists EBX=1 at entry and uses imm/test forms; same zero-register cause as 0x14DB50; tried: char flags, bool flags; esc32: the entry compare `g_numLocalRacers > 1` pins its constant in EBX at entry (`>= 2` pins 2 instead), while the game keeps it as an immediate and gives EBX to 0; esc215: CChannelLevels::SetLevel stand-in unpinned + noinline (orig this=ECX, channel=EAX, ret 4): 322 -> 317)
// esc382: 110 -> 22 with no change here: the driver's CFeStreamVoice::Open is now the real 0x1CB6C0 body
// (see 0x14B600).
// Fades and (re)starts the two crash streams (this and `active` on the stack, ret 8): keeps the
// replay/crash stream levels in step with the clock, restarts the stream file when it stops.
void CTrackAudio::Func_150E80(bool active)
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
                s->Func_1CBA60();
            }
            s->m_195 = 0;
            ((CChannelLevels *) At < CStreamVoice * > (0x888))->m_level[0] = At < float > (0x83C);
            At < CStreamVoice * > (0x888)->m_18C = 2;
            At < bool > (0x8E2) = 0;
        }
    } else if (At < CStreamVoice * > (0x888)) {
        ((CChannelLevels *) At < CStreamVoice * > (0x888))->m_level[0] = At < float > (0x83C);
    }
    if (!At < CStreamVoice * > (0x884)) {
        return;
    }
    if (active) {
        if (!g_game.IsShowingReplay()) {
            if (g_clockState != 1) {
                ((CChannelLevels *) At < CStreamVoice * > (0x884))->m_level[0] = 0.0f;
                // esc632: g_audio3EC418, not 0.7f (game mulss [0x3EC418] at 0x150F77/0x150FA1/0x151132;
                // its .data value is 0.7 but Func_14A710 overwrites it with g_audio3EC41C = 2.0 at 0x14AE03).
                ((CChannelLevels *) At < CStreamVoice * > (0x884))->m_level[1] = At < float > (0x834) * g_audio3EC418;
                At < bool > (0x8DF) = 1;
            } else {
                ((CChannelLevels *) At < CStreamVoice * > (0x884))->m_level[0] = At < float > (0x834) * g_audio3EC418;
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
                    (At < CStreamVoice * > (0x884))->Func_1CB900b();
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
            At < CStreamVoice * > (0x884)->Func_1CB900b();
            At < bool > (0x8DE) = 0;
            At < bool > (0x8DC) = 0;
        } else {
            float left = (At < float > (0x8B4) - g_worldTime) * 2.0f;
            ((CChannelLevels *) At < CStreamVoice * > (0x884))->SetLevel(At < bool > (0x8C0), left * (At < float > (0x834) * g_audio3EC418));   // esc632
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
                Func_1513E0(&At < char > (0x4B0));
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
void CTrackAudio::Func_1512C0()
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
// characters 3-4, "_v1", each part ended by a backslash (buf=EAX).
void CTrackAudio::Func_1513E0(char *buf)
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
void CTrackAudio::Func_151490(const CVec3f *pos, float t, bool flag)
{
    CONV_STACK_THIS();
    if (!flag)
        return;
    CSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    CSound *sound = FindBankSound(At<void *>(0x880), &kCarAlarmSound, 1);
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
    float jitter = (float)(unsigned)m_randA * g_breakerRandScale * g_k3A69C4 * 2.0f + 1.0f - g_k3A69C4;     // b3x: 0x151602 reads 0x54F46C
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
// Link-only escape (p572, esc229 linkctx.py kind 2). /OPT:REF drops the array.
__declspec(selectany) void *volatile g_linkEscapeEngineDuck[] = { &g_engineDuckTime };

// The louder and the quieter cue are the same sound; the game has the id twice (0x39CBA0, 0x39CBA8). i8t: at file scope,
// because /OPT:ICF folds two equal function-local static constants into one.

// FUNCTION: 0x001516c0
// Plays a positional replay cue at pos if any local player's listener faces it: the louder variant
// while a local player's HUD is hidden, on a second voice too when surround is off, then
// forwards pos to the two track-audio cue starters.
void CTrackAudio::Func_1516C0(const CVec4 *pos)
{
    CONV_STACK_THIS();
    bool hudHidden = false;
    bool listenerFacing = false;
    for (int player = 0; player < g_raceState.numLocal; player++)
        listenerFacing = listenerFacing || Func_1518F0(player, pos, g_trackAudioConeCos);
    if (!listenerFacing)
        return;
    CSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_20 = 1.0f;
    for (int player = 0; player < g_raceState.numLocal; player++)
        if (hudHidden || *((bool *)&g_hudHidden + player * 0x27E0))
            hudHidden = true;
    CSound *sound;
    float volume;
    if (hudHidden) {
        g_engineDuckTime = g_worldTime + 0.75f;
        sound = FindBankSound(At<void *>(0x880), &kLoudSoundId, 1);
        volume = 1.0f;
    } else {
        sound = FindBankSound(At<void *>(0x880), &kQuietSoundId, 1);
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
    Func_14D5F0(pos, 100000.0f, 1);
    Func_14F130(pos, 100000.0f, 1);
}

// FUNCTION: 0x001518f0
// match_m36: ClampedDotR (the EAX operand declared last) gives the game's lea order; `? 1 : 0` stored to the bool
// gives the full-register `mov eax,1 / xor eax,eax` tail.
// True when `pos` lies inside the cone of listener `idx` (the listeners are 0x40 bytes apart at
// +0x270: a direction at +0x00 and a position at +0x10).
// noinline: the game calls it out of line from 0x14DDF0; inlined there, its CVec4s made 0x14DDF0 an R11 caller
// of FindSound 0x1C9E50 (id off EBX).
__declspec(noinline) bool CTrackAudio::Func_1518F0(int idx, const CVec4 *pos, float cosLimit)
{
    const CVec4 &listenerPos = At<CVec4>((idx + 10) * 0x40);
    CVec4 dir;
    dir.v = At<CVec4>(idx * 0x40 + 0x270).v;
    CVec4 d = Vec4Sub(*pos, listenerPos);
    NormaliseFastInline(d);
    return ClampedDotR(dir, d) > cosLimit ? 1 : 0;
}

extern unsigned int g_audio3EC404;                       // 0x003EC404
extern float g_audio3EC408;             // 0x003EC408 (volume of the alarm loop)

// FUNCTION: 0x00151990 (harness MATCH since esc35 escape fix; old note: only scheduling of the velocity copy: the game loads g_audio3EC408 and pushes it between the velocity stores (EAX/push interleaved) while ours loads it after all three stores; racer addressing, convention, calls match (reading pos through a `const CVec3f *pp = &racer->m_pos` pointer makes the induction pointer racer+0x48 like the game: try it on 0x151B70/0x151D30); tried: z-first, active-first, CVec3f copy, pointer-walk racer, pp pointer)
// Keeps the car-alarm loop voice (+0x868) running: while a local racer's car is flagged, it
// randomly (one pick in g_audio3EC404, additive generator) starts the loop, then follows that
// car's position and velocity and fades the voice; stops it when no local racer is flagged.
void CTrackAudio::Func_151990()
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
                if ((unsigned)m_randA % g_audio3EC404 == 0) {
                    float startTime;
                    Func_1509F0(&pos, m_alarmSoundB, g_audio3EC408, (CSoundParams *)&At<char>(0x7E8),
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
            ((CSoundParams *)&At<char>(0x7E8))->UpdateFade(&pos, (CVoice **)&At<char>(0x868), g_worldTime, 1.0f, g_audio3EC408);
        }
    }
    if (!flaggedCount)
        ReleaseVoice(At<CSfxVoice *>(0x868));
}

int g_ambientFlag4A1DD0 = 0;                             // 0x004A1DD0
extern float g_audio3EC40C;             // 0x003EC40C (volume of the alarm loop; defined at the end of the file)

// FUNCTION: 0x00151b70 (MATCH m3s 8 -> 0: the stop tail as in 0x151D30. History: h12a 8 unchanged: AssignRef on m_860, a member helper, a held local 8, slot references 26; w21b: twin 0x151990 (MATCH) ends in ReleaseVoice(At<CSfxVoice *>(0x868)) with a counted flaggedCount and a racer pointer in EDI, so it does not show the game's `mov eax,[esi+0x860]; test; je; mov edi,eax` copy; the only 3 diff rows are that load/test/copy, unchanged; racer IV base now = game via `const CVec3f &p = racer->m_pos` (sv60_02, 23 -> 14); pos.z/active store order fixed by `active = 0` before `pos.z = p.z` (esc140, 14 -> 8); left: the stop tail tests the voice in EAX then copies to EDI (ours loads EDI directly); tried: ReleaseVoice, chained m_840 store, store inside the argument, CVec3f copy of the position, double-read tail, z-pointer pos, info local; esc140 (all 8 with active first, or 10 with an extra test): by-value Stop helper under `if (v)`, ref helper with the copy inside its null test, a derived-struct member Stop, a pointer/reference to the slot, an inline getter for the voice, early returns, `if (!active && m_860)` before ReleaseVoice (10); esc274: the `m_860 = 0` store moved inside the null test (the game's je skips it; score unchanged), tried ReleaseVoice, block-scoped/condition-declared v, CVoice* test then CSfxVoice* read, slot reference (all 8); esc370 (all 8): a CVoice ** slot local in the loop for both call arguments, an int-typed voice test, early returns with a second copy local, a `CVoice **slot` tail (test and store through it, or test only), v assigned in the loop's test, `v = 0` at the top; a `CSfxVoice *&slot` declared before the loop for everything: 44 rows; xmmclobber: no callee clobber difference; esc569: permuter 600 s mix 532 variants (8); the matched look-alike 0x151990 (ReleaseVoice tail) loads EDI directly, the game loop here holds &m_860 in EDI (`lea edi,[esi+0x860]`) for the two calls, 0x151990's loop has its racer pointer in EDI instead; esc664: 24 more tail forms tried on the twin 0x151D30 (see its note), all identical code; f37a: a loop guard does not make the copy either: `for (v = slot; v; v = slot)` and a guarded do-while fold to the same code (8), `while (slot) { v = slot; .. }` 30, `while (!active && slot)` 20, `while ((v = slot) != 0)` 33; best score 8)
// Like Func_151D30 for the second loop voice (+0x860): starts it for the first local racer whose
// car state asks for it (or while an ambient flag is set), moves and fades it, and stops it when no
// racer wants it (this=ESI).
void CTrackAudio::Func_151B70()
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
            (((racer->m_info->m_car->m_1016 & 0x0F) && racer->m_18FA) || g_ambientFlag4A1DD0)) {
            active = 1;
            if (!At<CVoice *>(0x860)) {
                float startTime;
                CSound *sound = At<CSound *>(0x840) = FindBankSound(At<void *>(0x880), &kSurfaceLoopSound, 1);
                Func_1509F0(&pos, sound, g_audio3EC40C, (CSoundParams *)&At<char>(0x3E0),
                            (CVoice **)&At<char>(0x860), &startTime);
                At<signed char>(0x8D2) = (signed char)i;
                At<bool>(0x8D6) = active;
            } else if (At<signed char>(0x8D2) == i) {
                CVec4 vel;
                vel = racer->m_info->m_vel;
                At<float>(0x3EC) = vel.x;
                At<float>(0x3F0) = vel.y;
                At<float>(0x3F4) = vel.z;
                ((CSoundParams *)&At<char>(0x3E0))->UpdateFade(&pos, (CVoice **)&At<char>(0x860), g_worldTime, 1.0f, g_audio3EC40C);
            }
        }
    }
    if (!active) {
        if (At<CSfxVoice *>(0x860)) {
            // m3s: read again through a reference, the voice gets a register of its own (game: mov edi,eax)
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

extern float g_audio3EC410;             // 0x003EC410 (volume of the track loops; defined at the end of the file)

// FUNCTION: 0x00151d30 (MATCH m3s 8 -> 0: the stop tail tests the slot and reads it again through a reference local (twin 0x151B70). History: i1a: 27 in the whole-program link (0x151B70: 39) because g_audio3EC410 / g_audio3EC40C are exported
// there and so re-read late; both are only loaded in the image, never address-taken: config/data_noescape.csv. h15a 8 unchanged, 14 more forms of the tail here and in 0x151B70, 8-10; structure, convention (this=ESI, aligned frame), calls and the loop-carried state in EBX/[esp+0xC] match; differences: the induction pointer is racer+0x44 (ours) vs racer+0x48 (game), so every racer offset is +/-4, and the game schedules the g_audio3EC410 load/push and the velocity stores interleaved; tried: int active, per-component pos, nested stop test, info pointer first, z-first pos, byte-offset racer pointer, volume local; suspect: the game's racer view reads one more field near +0x48 (or pos.z as base), and the stop tail's `mov edi,eax` copy = an inline helper taking the voice by value; esc140: `const CVec3f &p = racer->m_pos` as in 0x151B70 gives 26 -> 20 (active first is neutral with it); esc297 20 -> 8: `active = 0` before `pos.y = p.y` (or first) puts the game's xor ebx/test dl before the y/z stores; left: the stop tail's `mov edi,eax` copy, as in 0x151B70 (cond-assign `(voice = slot) != 0` and `!= 0` forms: 8); esc664: the tail shape `mov eax,[m]; test; je; mov edi,eax` exists at exactly two sites in all decompiled game functions (here and 0x151B70; build/agent_esc664/testcopy.py), so it is not a helper's signature (0x151990's tail, the same ReleaseVoice code, loads EDI directly in the game too); 24 tail forms all give identical code (8): 4-byte aggregate copy / memcpy of the slot (esc660), int or CVoice* test then cast, a second aggregate copy, phi forms (`active ? 0 : slot`, `v = 0; if (!active) v = slot;`, if/else, bool stop, goto, early returns); a `CVoice **slot` variable declared at the top and assigned in the loop (uninitialised at the tail) becomes a real register variable and breaks the loop (115-149); best score 8)
// Keeps the loop voice (+0x878) of the first local racer whose car state asks for it: starts it, moves
// it with the car and fades it, and stops it when no racer wants it (this=ESI).
void CTrackAudio::Func_151D30()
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
                Func_1509F0(&pos, At<CSound *>(0x858), g_audio3EC410, (CSoundParams *)&At<char>(0x428),
                            (CVoice **)&At<char>(0x878), &startTime);
                At<signed char>(0x8D5) = (signed char)i;
                At<bool>(0x8D6) = active;
            } else if (At<signed char>(0x8D5) == i) {
                CVec4 vel;
                vel = racer->m_info->m_vel;
                At<float>(0x434) = vel.x;
                At<float>(0x438) = vel.y;
                At<float>(0x43C) = vel.z;
                ((CSoundParams *)&At<char>(0x428))->UpdateFade(&pos, (CVoice **)&At<char>(0x878), g_worldTime, 1.0f, g_audio3EC410);
            }
        }
    }
    if (!active) {
        if (At<CSfxVoice *>(0x878)) {
            // m3s: read again through a reference, the voice gets a register of its own (game: mov edi,eax)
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
