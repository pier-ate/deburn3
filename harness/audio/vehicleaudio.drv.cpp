// Harness driver for src/audio/vehicleaudio.cpp.
#define SOUNDCORE_MGR
#include "soundcore.standins.h"
#include "sfxplayer.standins.h"
#include "audio/vehicleaudiomgr.h"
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
typedef void (CVehicleAudio::*PFN_VA_Update)(CRacer *);
PIN_METHOD(CVehicleAudio, UpdateCommon, PFN_VA_Update);      // kept at the declared convention (address-taken in the game)
// 0x137600: racer=EAX, va on the stack, ret 4.
void __stdcall VehicleAudioFunc137600(CRacer *racer, CVehicleAudio *va)
{
    CONV_STACK(va);
    g_coreSink = *(int *)racer;
    g_coreFp();
    g_coreSink = va->m_prevGear;
}
// 0x137AF0: racer=ECX (shift count), va=ESI (used twice after a call).
void VehicleAudioFunc137AF0(CRacer *racer, CVehicleAudio *va)
{
    g_coreSink = 1 << (int)racer;
    g_coreFp();
    g_coreSink = va->m_prevGear;
    g_coreFp();
    g_coreSink = va->m_bc;
}
// 0x136610: racer=EAX, this on the stack, ret 4.
void CVehicleAudio::UpdateEngine(CRacer *racer)
{
    CONV_STACK_THIS();
    g_coreSink = (int)racer;
    g_coreFp();
    g_coreSink = m_bc;
}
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
typedef bool (CVehicleAudio::*PFN_VA_Init)(CgsID, int);
PIN_METHOD(CVehicleAudio, InitCommon, PFN_VA_Init);

bool CVehicleSoundSlot::Play(char kind, CgsID id, int c) { g_coreSink = kind + (int)id + (int)(id >> 32) + c; g_coreFp(); return c != 0; }
bool CVehicleSoundBank::Play(char kind, CgsID id, int c) { g_coreSink = kind + (int)id + c; g_coreFp(); return c != 0; }
void CVehicleSoundBank::Set(int a, int b, int c, int d) { g_coreSink = a + b + c + d; g_coreFp(); }
void CVehicleSoundBank::Update() { g_coreSink = 17; g_coreFp(); }
void CVehicleSoundBank::Stop() { g_coreSink = 18; g_coreFp(); }
void CVehicleSoundBank::Release() { g_coreSink = 19; g_coreFp(); }
// The manager (0x0040E120) as raw storage: constructing it would need every vehicle sound's virtuals.
char g_vehicleAudioMgrStorage[sizeof(CVehicleAudioMgr)];
#pragma comment(linker, "/alternatename:?g_vehicleAudioMgr@@3UCVehicleAudioMgr@@A=?g_vehicleAudioMgrStorage@@3PADA")
void *volatile harness_escape_mgr = g_vehicleAudioMgrStorage;
void CVehicleSoundSlot::Set(int a, int b, int c, int d) { g_coreSink = a + b + c + d; g_coreFp(); }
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
float g_boostVolume, g_boostReadyVolume, g_boostInVolume, g_boostOutVolume, g_boostChainVolume, g_aiBoostInVolume, g_aiBoostLoopVolume;
const char *g_boostCfgPath = "cfg";
const char *g_boostGroupA = "ga";
const char *g_boostGroupB = "gb";
void *volatile harness_escape_boost[] = {&g_boostVolumesRegistered, &g_boostVolume, &g_boostReadyVolume, &g_boostInVolume, &g_boostOutVolume, &g_boostChainVolume, &g_aiBoostInVolume, &g_aiBoostLoopVolume};
// 0x13B480: this=EAX (callee-saved registers preserved).
void CEngineLayers::Clear() { g_coreSink = (int)this; g_coreFp(); }
// g_vehicleTuned479EC0: defined in src/audio/vehicleaudio.cpp (tools/datadefs.py)
int g_numVehicleCfgs;
void *volatile harness_escape_vdb[] = {&g_surroundTuned, &g_vehicleTuned479EC0, (void *)&g_numVehicleCfgs, &g_valueDB};

// 0x73A184: the race state (racers and counts read by UpdateRacerSounds, 0x13B270).
CRaceState g_raceState;
void *volatile harness_escape_race[] = {&g_raceState, &g_vehicleSoundTwoPlayerSelf, &g_vehicleSoundTwoPlayerOther, &g_vehicleSoundCfgVolume, &g_vehicleSoundSpeedLow, &g_vehicleSoundSpeedHigh, &g_vehicleSoundLayerMin};
// 0x135900 (slot 1 of 0x3AD15C): called through the vtable.
void CVehicleAudioAI::Update(int a) { g_coreSink = a; g_coreFp(); }
int g_sink;
bool g_752D33;
float g_audio47A020;
float g_boostBarSizes[4];
void *volatile harness_escape_47A020[] = {&g_audio47A020, g_boostBarSizes};
void *volatile harness_escape_752D33 = &g_752D33;

// Globals read by CEngineLayers::Update (0x13DCA0): the slot table and two layer scales.
CRacerSlotRec g_slotCars[16];
float g_layerScaleA, g_layerScaleB;
float g_worldTime;
void *volatile harness_escape_layers[] = {&g_slotCars, &g_layerScaleA, &g_layerScaleB, &g_worldTime};

static const void *const *volatile g_coreEsc;
// 0x13DE10: wheels=EAX, grounded=ECX, eight stack arguments, ret 0x20 (not decompiled).
void __stdcall UpdateLayerGroup(const void *const *wheels, bool grounded, CEngineLayers *layers, int carField,
                                CSfxVoice **voices, const CVec4 *pos, int side, int *state, int human, bool noKind)
{
    CONV_STACK(layers); CONV_STACK(carField); CONV_STACK(voices); CONV_STACK(pos);
    CONV_STACK(side); CONV_STACK(state); CONV_STACK(human); CONV_STACK(noKind);
    g_coreEsc = wheels;
    g_coreSink = grounded;
    g_coreFp();
    g_coreSink = (int)layers + carField + (int)voices + (int)pos + side + (int)state + human + noKind;
    g_coreFp();
}
#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry(CVehicleAudio *va, const char *name, CRacer *racer, CVehicleAudioSet *set)
{
    UpdateRacerSounds(set);                         // 0x13f0c0 (set pushed)
    va->Update((int)racer);
    va->Stop();
    va->InitCommon(*(CgsID *)name, 0);               // 0x135f55: this=ECX
    va->ResetState();                               // 0x137f68 (this=ESI)
    va->m_layers.Stop();
    va->m_layers.Update(racer);                     // 0x1372fc: this=EBX, racer=EDI
    CVehicleAudio::UpdateVoiceC(racer, va);                        // 0x13743e: this=ECX, racer=EAX
    CVehicleAudio::UpdateVoiceD(racer, va);                        // 0x137447: this=EBX, racer=EAX
    g_sink += va->m_layers.Load();                  // 0x137193: this pushed
    g_sink += va->m_decel.Init(name);               // 0x136048: name=EAX, this=EDI, test al
}
#pragma inline_depth()
