// Harness driver for src/audio/vehicleaudiomgr.cpp.
#include "audio/vehicleaudiomgr.h"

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
bool CVehicleSoundSet::Play(char, CgsID, int) { return false; }     // p562: the base's own slot 0 (audio_014.cpp)
bool CVehicleSoundBank::Play(char, CgsID, int) { return false; }
void CVehicleSoundBank::Set(CEngineAudioSource *, float, float, float) {}
void CVehicleSoundBank::Update() {}
void CVehicleSoundBank::Stop() {}
void CVehicleSoundBank::Release() {}
bool CVehicleSoundSlot::Play(char, CgsID, int) { return false; }
void CVehicleSoundSlot::Set(CEngineAudioSource *, float, float, float) {}
void CVehicleSoundSlot::Update() {}
void CVehicleSoundSlot::Stop() {}
void CVehicleSoundSlot::Release() {}

// The abstract bases reference _purecall (CRT); the harness links with /NODEFAULTLIB.
extern "C" int __cdecl _purecall() { return 0; }

struct CTrafficCarStub { char pad[0x176]; unsigned char model; };
CTrafficAudioParams g_trafficAudioParams[16];       // 0x00479560
CTrafficAudioCar    g_car;
CTrafficCarStub     g_carDesc;

extern "C" __declspec(dllexport) void HarnessEntry(CTrafficCarStub *desc)
{
    // 0x120D86: movzx ecx,[ebx+0x176]; imul 0xB0; add 0x479560; mov eax,esi; call
    SetTrafficAudioParams(&g_car, &g_trafficAudioParams[desc->model]);
}
