#define SOUNDCORE_MGR
// Harness driver for src/audio/vehicleaudiomgr.cpp.
#include "audio/vehicleaudiomgr.h"
#define SC_REAL_MGR_DATA
#define SOUNDCORE_OWN_MANAGER       // (q33x) g_soundMgr is defined by the file itself
#include "soundcore.standins.h"
#include "audio/audiogame.h"
#include "audio/listener.h"
#include "audio/musicpreset.h"
#include "camera/enginedsp.h"
#include "cg1/audioengine.h"
#include "core/loadqueue.h"
#include "core/valuedb.h"
#include "game/memoryblock.h"
#include "game/savegame.h"
#include "input/options.h"
#include "app/racetask.h"
#include "gamemodes/memorymanagerxbox.h"
#include "physics/vehiclestats.h"
#include "vehicle/poolcar.h"

// Virtual methods owned by other TUs (vehicleaudio.cpp, vehicleaudioai.cpp, ...).
bool CVehicleSound::Init(CgsID, int) { return false; }      // p562: the base's own slot 0/1 (vehicleaudio.cpp)
void CVehicleSound::Update(int) {}
bool CVehicleAudio::Init(CgsID, int) { return false; }
void CVehicleAudio::Update(int) {}
void CVehicleAudio::Stop() {}
void CVehicleAudio::Load(CgsID) {}
void CVehicleAudio::Release() {}
bool CVehicleAudioAI::Init(CgsID, int) { return false; }
void CVehicleAudioAI::Update(int) {}
void CVehicleAudioAI::Stop() {}
void CVehicleAudioAI::Load(CgsID) {}
void CVehicleAudioAI::Release() {}
void CVehicleAudioAI::Pause() {}
bool CVehicleSoundSet::LoadSet(char, CgsID, int) { return false; }     // p562: the base's own slot 0 (trafficaudio.cpp)
bool CVehicleSoundBank::LoadSet(char, CgsID, int) { return false; }
void CVehicleSoundBank::Update(CEngineAudioSource *, float, float, float) {}
void CVehicleSoundBank::Unload() {}
void CVehicleSoundBank::Start() {}
void CVehicleSoundBank::Stop() {}
bool CVehicleSoundSlot::LoadSet(char, CgsID, int) { return false; }
void CVehicleSoundSlot::Update(CEngineAudioSource *, float, float, float) {}
void CVehicleSoundSlot::Unload() {}
void CVehicleSoundSlot::Start() {}
void CVehicleSoundSlot::Stop() {}

// The abstract bases reference _purecall (CRT); the harness links with /NODEFAULTLIB.
extern "C" int __cdecl _purecall() { return 0; }

struct CTrafficCarStub { char pad[0x176]; unsigned char model; };
CVehicleStats       g_trafficModelStats[16];       // 0x00479560
CPoolCar            g_car;
CTrafficCarStub     g_carDesc;

extern "C" __declspec(dllexport) void HarnessEntry(CTrafficCarStub *desc)
{
    // 0x120D86: movzx ecx,[ebx+0x176]; imul 0xB0; add 0x479560; mov eax,esi; call
    SetTrafficMassAndSuspension(&g_car, &g_trafficModelStats[desc->model]);
}

// ---- the driver of soundmgr.cpp before the merge (tools/filemerge.py) ----
volatile int g_smSink;
static int volatile g_smA, g_smB;
void *volatile g_smEsc;

// Data owned by other TUs.
CMusicPreset g_musicPreset;
extern float g_sfxVolumeStep;
float g_djVolumeScale = 1.0f, g_identVolumeScale = 0.85f;
extern const char *g_sfxBankPath;
extern const char *g_sfxVolumeCfg;
extern const char *g_sfxVolumeGroup;
extern int g_soundEngineTable[];
int g_soundFilterOutputs[6];
void CB3SoundListener::Update() { g_smSink = m_slot; }
bool CB3SoundListener::Reset(int player) { return player != 0; }
void CAudioListener::Update() { g_smSink = 1; }
void CAudioListener::Init(int i) { g_smSink = i; }
void *volatile harness_escape_sm[] = {&g_memoryManager.m_soundVoices, &g_memoryManager.m_streamPool, &g_memoryManager.mode, &g_options,
    &g_fileDevice, &g_musicPreset, &g_djVolumeScale, &g_identVolumeScale, g_soundEngineTable,
    g_soundFilterOutputs, &g_listenerCtl};

// 0x18BB0 (game/memorymanager.cpp), this=ECX id=EDX.
int CMemoryBlock::TryAcquire(int id)
{
    if (mode >= 0 && mode != id)
        return 0;
    if (busy != 0)
        return 0;
    busy = -1;
    return address;
}

// RW audio side (cdecl, outside LTCG).
extern "C" int AudioCreateListener(int a, int b, int c, int d) { g_smSink = a + b + c + d; g_coreFp(); return g_smSink; }
volatile int g_smSinkA, g_smSinkB, g_smSinkC;
extern "C" void AudioListenerPrepareA(int h) { g_smSinkA = h; g_coreFp(); }
extern "C" void AudioListenerPrepareB(int h) { g_smSinkB = h; g_coreFp(); g_smSinkB = 2; }
extern "C" void AudioSetListenerMode(int m) { g_smSinkC = m; g_coreFp(); g_smSinkC = 3; g_coreFp(); }
PIN_FUNC(AudioCreateListener); PIN_FUNC(AudioListenerPrepareA); PIN_FUNC(AudioListenerPrepareB);
PIN_FUNC(AudioSetListenerMode);

// 0x135740: this=ESI, volume on the stack, ret 4.
void CSoundMgr::SetSfxVolume(float volume)
{
    CSoundMgr *mgr = this;
    CONV_STACK(volume);
    g_coreFp();
    g_smSink = (int)volume;
    g_smEsc = mgr;
    *(float *)((char *)mgr + 0x4794) = volume;
}

// 0x1CA350: this=ESI, config on the stack, ret 4.
void CSoundMgr::InitEngine(const SSoundConfig *config)
{
    CONV_STACK(config);
    g_smEsc = (void *)config;
    g_coreSink = m_bankMemory;
    g_coreFp();
    g_coreSink = m_voiceMemory + m_6b5c;
    g_coreFp();
}

// 0x1CA4A0: this=EDI, four stack arguments, ret 0x10.
bool CSoundMgr::OpenEngine(int a, int b, int c, int d)
{
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(c);
    CONV_STACK(d);
    int x = g_smA;
    g_coreSink = a + b + c + d + x;
    g_coreFp();
    g_coreSink = m_6b60 + x;
    g_coreFp();
    g_coreSink = x + x;
    g_coreFp();
    g_coreSink = m_bankMemory + x;
    g_coreFp();
    g_smSink = x - 1;
    g_coreFp();
    g_smSink = x - m_voiceMemory;
    return x > 2;
}

// 0x1526A0: this=ESI, effects=EAX.
void CEngineDsp::Init(void *effects)
{
    g_smSink = (int)effects;
    g_coreFp();
    g_smSink = pad01[0];
    g_coreFp();
    g_smSink = pad01[1];
}

// 0x13E980: this=EBX (two longer-lived values take ESI/EDI).
void CAudioGame::Init()
{
    int a = g_smA, b = g_smB;
    g_coreFp();
    g_smSink = ((char *)&m_groupMask)[0] + a + b;
    g_coreFp();
    g_smSink = ((char *)&m_groupMask)[1] + a + b;
    g_coreFp();
    g_smSink = ((char *)&m_groupMask)[2] + a + b;
}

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

#pragma inline_depth(0)
extern "C" __declspec(dllexport) int HarnessEntry_soundmgr(int which)
{
    switch (which) {
    case 0: g_soundMgr.Init(); return 0;                   // 0x15F10: mov edi,0x40B310; call 0x135040
    case 1: return g_soundMgr.Start();                     // mov eax,0x40B310; call 0x135240
    case 2: g_soundMgr.ApplyOptions((CGameOptions *)&g_options); return 0;
    }
    return 0;
}
#pragma inline_depth()
