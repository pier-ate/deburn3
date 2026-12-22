// Harness driver for src/audio/vehicleaudio.cpp.
#define SOUNDCORE_MGR
#include "soundcore.standins.h"
#include "sfxplayer.standins.h"
#include "audio/vehicleaudiomgr.h"
extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
extern const float g_k3A69BC = 0.05f;
extern const float g_k3A55F8 = 0.75f;
extern const float g_k3A7F38 = 0.375f;
extern const float g_k39CC00 = 0.85f;
extern const float g_k3A69B4 = 0.2f;
extern const float g_k3A7ED8 = 0.01f;
extern const float g_k3A5A58 = 0.28f;
extern const float g_k39D074 = 0.42f;
extern const float g_k3A69C0 = 0.9f;
extern const float g_k3A2928 = 100.0f;
#include "core/valuedb.h"
#include "audio/sound3d.h"
#include "game/racers.h"

// 0x1C9C80: this, name, flags and size on the stack, ret 0x10.
void *CSoundBankList::Load(const char *name, int flags, int size)
{
    CONV_STACK_THIS();
    CONV_STACK(name);
    CONV_STACK(flags);
    CONV_STACK(size);
    g_coreSink = (int)name + flags + size;
    g_coreFp();
    return (void *)m_pad[0];
}

CEngineLayerCfg g_engineLayerCfg[3];
const char *g_genericBankPath;
void *volatile harness_escape_va[] = {g_engineLayerCfg, &g_genericBankPath};

CVoiceRec g_voiceRecords[158];
unsigned char g_freeVoiceList[256];
unsigned int g_numFreeVoices;
void *volatile harness_escape_pool[] = {g_voiceRecords, g_freeVoiceList, &g_numFreeVoices};

// 0x1CCDA0: this=ESI (used twice after a call).
void CVoice::Stop() { g_coreFp(); g_coreSink = m_id; g_coreFp(); g_coreSink = m_id + flags37; }

// CVehicleAudio::UpdateCommon (0x1372F0) is defined in src/audio/vehicleaudio.cpp; its callees are not.
// (p562: now CVehicleSound::Update, virtual: no pin needed.)
// 0x1CD0D0: this=ESI, seven stack arguments, ret 0x1C.
void CVoice::SetMixLevels(float a, float b, float c, float d, float e, float f, int flag)
{
    CONV_STACK(a); CONV_STACK(b); CONV_STACK(c); CONV_STACK(d); CONV_STACK(e); CONV_STACK(f); CONV_STACK(flag);
    g_coreFp();
    g_coreSink = m_id + (int)a + (int)b + (int)c + (int)d + (int)e + (int)f + flag;
    g_coreFp();
    g_coreSink = m_id + flags37;
}
// Slots this TU doesn't define here.
// 0x136F80 keeps the declared convention in the game (this=ECX, three stack dwords, ret 0xC).
// (p562: now CVehicleSound::Init, virtual: no pin needed.)

bool CVehicleSoundSlot::Play(char kind, CgsID id, int c) { g_coreSink = kind + (int)id + (int)(id >> 32) + c; g_coreFp(); return c != 0; }
bool CVehicleSoundBank::Play(char kind, CgsID id, int c) { g_coreSink = kind + (int)id + c; g_coreFp(); return c != 0; }
void CVehicleSoundBank::Set(CEngineAudioSource *a, float b, float c, float d) { g_coreSink = (int)a + *(int *)&b + *(int *)&c + *(int *)&d; g_coreFp(); }
void CVehicleSoundBank::Update() { g_coreSink = 17; g_coreFp(); }
void CVehicleSoundBank::Stop() { g_coreSink = 18; g_coreFp(); }
void CVehicleSoundBank::Release() { g_coreSink = 19; g_coreFp(); }
// The manager (0x0040E120) as raw storage: constructing it would need every vehicle sound's virtuals.
char g_vehicleAudioMgrStorage[sizeof(CVehicleAudioMgr)];
#pragma comment(linker, "/alternatename:?g_vehicleAudioMgr@@3UCVehicleAudioMgr@@A=?g_vehicleAudioMgrStorage@@3PADA")
void *volatile harness_escape_mgr = g_vehicleAudioMgrStorage;
void CVehicleSoundSlot::Set(CEngineAudioSource *a, float b, float c, float d) { g_coreSink = (int)a + *(int *)&b + *(int *)&c + *(int *)&d; g_coreFp(); }
void CVehicleSoundSlot::Update() { g_coreSink = 7; g_coreFp(); }
void CVehicleSoundSlot::Stop() { g_coreSink = 8; g_coreFp(); }
void CVehicleSoundSlot::Release() { g_coreSink = 9; g_coreFp(); }

CPlayerSlot g_playerSlots[6];
void *volatile harness_escape_slots = &g_playerSlots;

CVehicleAudioCfg g_vehicleCfgs[6];
void *volatile harness_escape_cfgs = g_vehicleCfgs;
CVehicleAudio g_va;
void *volatile harness_escape_vaobj = &g_va;

bool g_surroundTuned;
bool g_boostVolumesRegistered;
float g_engineDuckTime;
float g_boostVolume, g_boostReadyVolume, g_boostInVolume, g_boostOutVolume, g_boostChainVolume, g_aiBoostInVolume, g_aiBoostLoopVolume;
const char *g_boostCfgPath = "cfg";
const char *g_boostGroupA = "ga";
const char *g_boostGroupB = "gb";
void *volatile harness_escape_boost[] = {&g_engineDuckTime, &g_boostVolumesRegistered, &g_boostVolume, &g_boostReadyVolume, &g_boostInVolume, &g_boostOutVolume, &g_boostChainVolume, &g_aiBoostInVolume, &g_aiBoostLoopVolume};
// CEngineLayers::Clear (0x13B480) is the real body in src/audio/vehicleaudio.cpp.
bool g_skidTuned;
extern const char *g_skidCfg, *g_skidGroup[7];
void *volatile harness_escape_skid[] = { &g_skidCfg, g_skidGroup};
// g_vehicleTuned479EC0: defined in src/audio/vehicleaudio.cpp (tools/datadefs.py)
int g_numVehicleCfgs;
// esc336: g_valueDB escaped again (esc305 had removed it as DIRECT-RW; 0x137F50 went 6 -> 21, 0x13B480 931 -> 954 without it).
void *volatile harness_escape_vdb[] = {&g_surroundTuned, &g_vehicleTuned479EC0, (void *)&g_numVehicleCfgs, &g_valueDB};

// 0x73A184: the race state (racers and counts read by UpdateRacerSounds, 0x13B270).
CRaceState g_raceState;
void *volatile harness_escape_race[] = {&g_raceState, &g_vehicleSoundTwoPlayerSelf, &g_vehicleSoundTwoPlayerOther, &g_vehicleSoundCfgVolume, &g_vehicleSoundSpeedLow, &g_vehicleSoundSpeedHigh, &g_vehicleSoundLayerMin};
// 0x135900 (slot 1 of 0x3AD15C): called through the vtable.
void CVehicleAudioAI::Update(int a) { g_coreSink = a; g_coreFp(); }
int g_sink;
bool g_noFrontEndReturn;
float g_audio47A020;
float g_boostBarSizes[4];
void *volatile harness_escape_47A020[] = {&g_audio47A020, g_boostBarSizes};
void *volatile harness_escape_752D33 = &g_noFrontEndReturn;

// Globals read by CEngineLayers::Update (0x13DCA0): the slot table and two layer scales.
CRacerSlotRec g_slotCars[16];
float g_layerScaleA, g_layerScaleB;
float g_worldTime;
void *volatile harness_escape_layers[] = {&g_slotCars, &g_layerScaleA, &g_layerScaleB, &g_worldTime};

// 0x136610 / 0x13DE10 globals: wheel-sound tuning (0x3EC074/78), sound ids (0x39BBF8), debug record (0x479DA0).
float g_engineStepForward = 5.5f, g_engineStepRight = 5.5f;
const CgsID g_engineSoundIds[18] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18};
CEngineSoundDebug g_engineSoundDebug;
float g_slipRateLo = -0.4f, g_slipRateHi = 1.0f, g_humanLayerScale = 0.5f;
float g_wheelSlipScale[7] = {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
float g_layerPitchBase[2] = {1000.0f, -1000.0f};
float g_slipPositiveScale = 0.025f, g_slipLimitHi = 20.0f, g_slipLimitLo = 20.0f;
void *volatile harness_escape_layertune[] = {&g_slipRateLo, &g_slipRateHi, &g_humanLayerScale, g_wheelSlipScale, g_layerPitchBase, &g_slipPositiveScale, &g_slipLimitHi, &g_slipLimitLo};
void *volatile harness_escape_dbg[] = {&g_engineSoundDebug};
// CVehicleAudioSet::Init (0x137F50): the tuning globals it loads fresh for every registration.
extern int g_vehicleAudioPlayerMark, g_vehicleAudioAIMark, g_vehicleAudioRowMark;
extern const char *g_soundMiscCfg, *g_soundMiscGroup, *g_soundSurfaceCfg, *g_soundSurfaceGroup[10];
extern float g_vehicleSoundMasterScale;
// esc284: these globals are never written or address-taken in the game, yet unescaping them costs 0x137F50 6 -> 27.
void *volatile harness_escape_setinit[] = {&g_soundMiscCfg, &g_soundMiscGroup, &g_soundSurfaceCfg, g_soundSurfaceGroup, &g_vehicleSoundMasterScale};
#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry(CVehicleAudio *va, const char *name, CRacer *racer, CVehicleAudioSet *set)
{
    set->Init();                                    // 0x13e985: this=EDI
    UpdateRacerSounds(set);                         // 0x13f0c0 (set pushed)
    va->Update((int)racer);
    va->Stop();
    va->InitCommon(*(CgsID *)name, 0);               // 0x135f55: this=ECX
    va->ResetState();                               // 0x137f68 (this=ESI)
    va->m_layers.Stop();
    va->m_layers.Update(racer);                     // 0x1372fc: this=EBX, racer=EDI
    CVehicleAudio::UpdateVoiceC(va, racer);                        // 0x13743e: this=ECX, racer=EAX
    CVehicleAudio::UpdateVoiceD(va, racer);                        // 0x137447: this=EBX, racer=EAX
    g_sink += va->m_layers.Load();                  // 0x137193: this pushed
    g_sink += va->m_decel.Init(name);               // 0x136048: name=EAX, this=EDI, test al
}
#pragma inline_depth()
