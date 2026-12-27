// Harness driver for src/audio/b3xboxfx.cpp.
#include <xtl.h>
#include "audio/soundmgr.h"
#include "audio/dspimage.h"
#include "common/pin.h"

#include "common/soundmgrstorage.h"
#pragma comment(linker, "/include:?LoadEffects@CSoundMgr@@UAEXXZ")      // reached through the table only, which the storage does not name
// g_audioDevice: defined in src/audio/b3xboxfx.cpp (tools/datadefs.py)
float g_sfxVolumeScale, g_soundPitchScale;

typedef void (*Hook)();
volatile int g_sink;
static void Nop() { g_sink++; }
Hook volatile g_hook = Nop;

// RW-side and XDK callees: standard conventions, clobber the scratch registers.
extern "C" int AudioOpenDevice(int a, int b) { g_hook(); return a + b; }
extern "C" void AudioDeviceReset() { g_hook(); }
extern "C" void AudioMixerReset() { g_hook(); g_sink += 2; }
extern "C" void *AudioLoadDspImage(int a, const CDspImageDesc *desc, int b, int c, int d)
{ g_hook(); return (void *)(desc->f00 + a + b + c + d); }
extern "C" DWORD WINAPI XGetAudioFlags() { g_hook(); return g_sink; }
PIN_FUNC(AudioOpenDevice);
PIN_FUNC(AudioDeviceReset);
PIN_FUNC(AudioMixerReset);
PIN_FUNC(AudioLoadDspImage);
PIN_FUNC(XGetAudioFlags);

void CSoundMgr::PauseAll() { g_sink = 0; }
void CSoundMgr::UnpauseAll() { g_sink = 1; }
bool CSoundMgr::IsPaused() { g_sink = 2; return false; }
void CSoundMgr::DisableEffects() { m_effectsOn = false; }
void CSoundMgr::UpdateEngine(float, float, float, float) { g_hook(); }

extern "C" __declspec(dllexport) void HarnessEntry(CSoundMgr *m)
{
    m->LoadEffects();               // virtual call through the vtable
}
