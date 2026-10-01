// Harness driver for src/audio/vehicleaudiomgr.cpp.
#include "audio/vehicleaudiomgr.h"

// Virtual methods owned by other TUs (vehicleaudio.cpp, vehicleaudioai.cpp, ...).
void CVehicleAudio::Init(int, int, int) {}
void CVehicleAudio::Update(int) {}
void CVehicleAudio::Stop() {}
void CVehicleAudio::Load(int, int) {}
void CVehicleAudio::Release() {}
void CVehicleAudioAI::Init(int, int, int) {}
void CVehicleAudioAI::Update(int) {}
void CVehicleAudioAI::Stop() {}
void CVehicleAudioAI::Load(int, int) {}
void CVehicleAudioAI::Release() {}
void CVehicleAudioAI::Pause() {}
void CVehicleSoundBank::Play(int, int, int, int) {}
void CVehicleSoundBank::Set(int, int, int, int) {}
void CVehicleSoundBank::Update() {}
void CVehicleSoundBank::Stop() {}
void CVehicleSoundBank::Release() {}
void CVehicleSoundSlot::Play(int, int, int, int) {}
void CVehicleSoundSlot::Set(int, int, int, int) {}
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
