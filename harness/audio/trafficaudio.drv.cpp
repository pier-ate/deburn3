// Harness driver for src/audio/trafficaudio.cpp.
#include "core/inobject.h"
#include "audio/trafficaudio.h"
extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
extern const float g_k38994C = 2.2369363f;  // 0x0038994C (rdataconst.h)
extern const float g_k3A2808 = 500.0f;  // 0x003A2808 (rdataconst.h)
extern const float g_k3A69B4 = 0.2f;    // 0x003A69B4 (rdataconst.h)
extern const float g_k3A7ED8 = 0.01f;   // 0x003A7ED8 (rdataconst.h)
extern const float g_k3A69BC = 0.05f;   // 0x003A69BC (rdataconst.h)
extern const float g_k39CC00 = 0.85f;   // 0x0039CC00
extern const float g_k39B2B0 = 0.35f;   // 0x0039B2B0
extern const float g_k39C514; // 0x0039C514
#include "audio/vehicleaudiomgr.h"
#include "audio/soundmgr.h"
#include "fx/effectsmanager.h"
#include "audio/sound3d.h"
#include "audio/audiogame.h"
#include "camera/enginedsp.h"
#include <new>
#include "core/valuedb.h"

extern "C" char g_soundMgrStorage[0x6B68];
char g_soundMgrStorage[0x6B68];
#pragma comment(linker, "/alternatename:?g_soundMgr@@3VCSoundMgr@@A=_g_soundMgrStorage")

void *volatile harness_escape_dsp[] = {&g_engineDsp};
static int (*volatile g_abPick)();
float *volatile g_updVol;
volatile float g_curveB;
extern const char *g_modelSuffixLow;  extern const char *g_modelSuffixHigh;
void *volatile harness_escape_ab[] = {&g_vehicleList, &g_modelSuffixLow, &g_modelSuffixHigh};

// Virtual slots of CVehicleSoundSlot other than Stop (0x14A3E0 is in the source under test).
static void (*volatile g_slotFp)();
static volatile int g_slotSink;
extern const CgsID kFallbackSound;
extern const CgsID kFallbackSound;
#define g_crashSceneActive IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80
extern int g_activeTrains;
void *volatile harness_escape_slot[] = { &g_crashSceneActive, &g_voiceRecords, &g_freeVoiceList, &g_numFreeVoices};
static char g_bankObjStorage[0xC8];
static CVehicleSoundBank *volatile g_bankObj;
#define g_trafficRacerDist IN_OBJECT(g_world, 0x39234, float (*)[6][254])  // 0x00647C34
int g_frameCount;
float g_breakerRandScale;
extern float g_rpmModulationPeriod;
extern float g_rpmModulationTime;
extern float g_rpmModulationAmplitude;
CRandom g_soundRandom;
// 0x148EE0 CVehicleSoundSet::Load's data.
#define g_racerModelTable IN_OBJECT(g_world, 0x12b7a8, char *(*)[8])  // 0x0073A1A8
// esc644: it reads g_slotStepBlend/PeriodMin/PeriodMax (defined and escaped below, harness_escape_step), once the
// alias names g_vehSnd*.
void *volatile harness_escape_load[] = { g_racerModelTable };
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_breakerRandScale
void *volatile harness_escape_jitter[] = {&g_frameCount, &g_frameTime, &g_rpmModulationAmplitude, &g_rpmModulationPeriod, &g_rpmModulationTime, &g_soundRandom, &g_trafficSoundRandom, &g_slotCars, &g_trafficRacerDist};
extern const char *g_esmGroup;  extern const char *g_esmCfgPath;
extern int g_esmMonitorId2;  extern int g_esmMonitorId1;
extern bool g_esmRegistered;
extern float g_esmOffroadPeriod;  extern float g_esmLandModTime;  extern float g_esmAirSatTime;  extern float g_esmAirSatScalar;
void *volatile harness_escape_esm[] = {&g_esmCfgPath, &g_esmGroup, &g_esmRegistered, &g_esmAirSatTime, &g_esmAirSatScalar, &g_esmLandModTime, &g_esmOffroadPeriod};
extern float g_offroadSaturationTime;  extern float g_offroadPeriodMin;  extern float g_offroadPeriodMax;  extern float g_offroadStartSpeed;  extern float g_offroadEndSpeed;  extern float g_offroadMaxAmplitude;  extern float g_offroadLerpTime;
void *volatile harness_escape_step[] = {&g_offroadSaturationTime, &g_offroadMaxAmplitude, &g_offroadStartSpeed, &g_offroadEndSpeed, &g_offroadLerpTime, &g_offroadPeriodMin, &g_offroadPeriodMax};
extern float g_ambSqueakVolumeRange;  extern float g_ambSqueakPitchRange;  extern float g_ambSqueakBaseVolume;  extern float g_ambSqueakBasePitch;  extern float g_ambRailsVolume;  extern float g_ambPitchGainStep;  extern float g_ambMinPitchGain;  extern float g_ambMinDistance;  extern float g_ambMaxPitchGain;  extern float g_ambMaxDistance;
extern int g_ambSqueakLengthVar;  extern int g_ambSqueakLength;  extern int g_ambSqueakGapVar;  extern int g_ambSqueakGap;
extern const char *g_ambGroup;  extern const char *g_ambCfgPath;
extern bool g_ambTuningRegistered;
// 0x1434E0 CAmbientSlotsPlace::Init: Sound/Traffic.cfg group and path strings (.data pointers, never written).
extern const char *g_trafficGroupSmall;  extern const char *g_trafficGroupLarge;  extern const char *g_trafficGroup;  extern const char *g_trafficCfgPath;  extern const char *g_pitchCurveGroup;  extern const char *g_boostGroup;  extern const char *g_boostCfgPath;
extern int g_trafficSoundMonitorId;
void *volatile harness_escape_amb[] = {&g_ambMaxPitchGain, &g_ambMinPitchGain, &g_ambPitchGainStep, &g_ambSqueakBaseVolume,
    &g_ambSqueakVolumeRange, &g_ambRailsVolume, &g_ambMaxDistance, &g_ambMinDistance, &g_ambSqueakBasePitch,
    &g_ambSqueakPitchRange, &g_ambSqueakLength, &g_ambSqueakGap, &g_ambSqueakLengthVar, &g_ambSqueakGapVar,
    &g_ambGroup, &g_ambCfgPath, &g_ambTuningRegistered};
static CAmbientSlots *g_resetSlots;
static bool g_resetOk;
// CAmbientSlots::Reset's caller (0x13EE8C) isn't aligned in the game: reach it through a pointer held in data.
static void ResetCaller() { g_resetOk = g_resetSlots->Reset(); }
static void (*volatile g_resetCaller)() = &ResetCaller;
// esc675: Update's only caller (0x13F0B7, in CVehicleAudioMgr::UpdateGameAudio: `sub esp,0x3c`, no aligned frame)
// gives it no aligned entry either. Called directly from the aligned HarnessEntry it padded its frame by 4
// (0x20 against the game's 0x1c) and pushed EBX/EBP at entry.
static void TrafficAmbientCaller() { ((CAmbientSlotsPlace *)g_resetSlots)->Update(); }
static void (*volatile g_trafficAmbientCaller)() = &TrafficAmbientCaller;
static char g_slotObjStorage[0xD0];
static CVehicleSoundSlot *volatile g_slotObj;

// 0x149906: push ebp; lea edi,[esp+0x28]; lea ebx,[esp+0x34]; mov eax,esi (a frame with float locals, no vector locals).
__declspec(noinline) void DopplerCaller(CEngineAudioSource *src, float *gainOut, float *pitchOut, CVehicleSoundBank *bank)
{
    EngineListenerResponse(src, gainOut, pitchOut, bank);
}
// 0x13E980 CAudioGame::Init's call at 0x13E9A6: lea eax,[ebx+0x1a90] (member of the parent object, no aligned locals).
__declspec(noinline) void AudioGameInitCaller(CAudioGame *g)
{
    g->m_ambientAudio.Init();
}
extern "C" __declspec(dllexport) int HarnessEntry(CAmbientSlots *audio, CVehicleSoundBanks *banks, CB3SoundCrashedTraffic *loop, CAmbientSlot *slot, CgsID id, char *out)
{
    int r = 0;
    AmbientPlayAt(slot->m_soundB, slot, g_frameTime, g_rpmModulationAmplitude, g_rpmModulationPeriod, g_rpmModulationTime, (CVoice **)out);   // 0x1474e9
    audio->ReleaseAll();                // 0x13F251 (this=EAX)
    if (audio->IsAnyAudible())          // 0x13F7B6
        r++;
    banks->Init();                      // 0x13E990 (this=EAX)
    AudioGameInitCaller((CAudioGame *)audio);
    slot->InitTuning();                 // 0x143502: mov eax,ebp (the 16-slot loop)
    // CB3SoundCrashedTraffic::Init's only caller is CAmbientSlots::Reset (0x145F27, this=EAX), in the unit.
    loop->m_owner = (CPoolCar *)g_abPick();   // 0x14266E: this in EDI across the call
    loop->StopVoice();
    r += (int)loop->m_owner;
    loop->StopVoices();
    loop->UpdateVoices();               // 0x142786 (this=ESI)
    loop->UpdateSkid();                 // 0x1427a4 (this=EAX)
    WreckLoopStartCrash(loop);             // 0x14277d (loop pushed)
    WreckLoopStartSkid(loop);         // 0x14279b (loop pushed)
    g_resetSlots = audio;
    g_trafficAmbientCaller();           // 0x13F0B7 (this pushed), from a caller that is not aligned (esc675)
    // 0x13EE8C (this pushed): the game's caller doesn't align for Reset, so CB3SoundCrashedTraffic::Init realigns itself.
    g_resetSlots = audio;
    g_resetCaller();
    r += g_resetOk;
    CAmbientVoice *av = &slot->m_whoosh;
    av->Reset(r, g_abPick());           // 0x147828 (this=EDI, two pushes)
    GetVehicleModelPath(id, slot->m_whoosh.m_count != 0, out);   // 0x148F5D
    KeepWreckNoise((char *)audio, (CVehicle *)slot);   // 0x1805a4 (snd=EBX, car=EDI)
    if (!g_slotObj)
        g_slotObj = new (g_slotObjStorage) CVehicleSoundSlot;
    ((CVehicleSoundSet *)g_slotObj)->Update((CEngineAudioSource *)r, *(float *)&r, *(float *)&r, *(float *)&r);   // slot 1 of 0x3AD190 (the vcall site of 0x13F0xx)
    ((CVehicleSoundSet *)g_slotObj)->Start();      // slot 3 of 0x3AD190
    ((CVehicleSoundSet *)g_slotObj)->Stop();   // slot 4 of 0x3AD190
    if (!g_bankObj)
        g_bankObj = new (g_bankObjStorage) CVehicleSoundBank;
    ((CVehicleSoundSet *)g_bankObj)->Stop();   // slot 4 of 0x3AD148
    r += ((CVehicleSoundSet *)g_bankObj)->LoadSet((char)r, id, r);   // slot 0 of 0x3AD148
    r += ((CVehicleSoundSet *)g_slotObj)->LoadSet((char)r, id, r);   // slot 0 of 0x3AD190
    AmbientSlotStartA(slot);            // 0x1476bb
    AmbientSlotStartB(slot);            // 0x147005
    AmbientSlotStartHorn(slot);         // 0x1471C8
    float jitter = 0.0f;
    ShakeEngineAfterShift((CVoiceJitter *)loop, &jitter, (CRacer *)slot);   // 0x1498D4 (racer=EDI, state=ECX, acc=EBX)
    r += (int)jitter;
    r += (int)((CSoundCurve *)slot)->Eval(*g_updVol, g_curveB);   // 0x148BEC (this=ESI, a=XMM0, b pushed)
    {
        float gainOut = 0.0f, pitchOut = 0.0f;
        DopplerCaller((CEngineAudioSource *)slot, &gainOut, &pitchOut, (CVehicleSoundBank *)audio);   // 0x149906
        r += (int)(gainOut + pitchOut);
    }
    {
        float *o = (float *)((char *)slot + 0xE0);
        slot->UpdateDoppler(o, o + 1, *g_updVol);   // 0x146FE5 (this=EAX, &+0xE0, &+0xE4, float)
    }
    slot->Retire();                     // 0x145F85 (this=EDI)
    slot->UpdateVoice((float)r);   // 0x14766a (this=EDX, one push)
    slot->UpdateParamsB(*g_updVol);     // 0x147011 (this=ESI, one push)
    slot->UpdateHornDoppler(*g_updVol);     // 0x1474a4 (this=ESI, one push)
    slot->UpdateParams(*(float *)((char *)slot + 0xE0), *g_updVol);   // 0x1476df (this=EAX, two pushes)
    return r;
}
