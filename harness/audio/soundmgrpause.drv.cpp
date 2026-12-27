// Harness driver for src/audio/soundmgrpause.cpp.
#include <xtl.h>
#define SOUNDCORE_MGR
#define SOUNDCORE_OWN_VSLOTS
#include "soundcore.standins.h"

extern "C" HRESULT WINAPI IDirectSoundStream_Pause(LPDIRECTSOUNDSTREAM s, DWORD p)
{ g_coreSink = p + (int)s; g_coreFp(); return 0; }
PIN_FUNC(IDirectSoundStream_Pause);

extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
int g_sink;
float g_vol;
#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_soundMgr.StopAll();               // 0x148C4: mov esi,0x40B310
    g_soundMgr.PauseAll();                 // virtual (and 0x16FBF-style direct calls)
    g_soundMgr.UnpauseAll();                 // 0x1701D: mov ecx,0x40B310
    g_soundMgr.SetSfxVolume(g_vol);     // 0x2087C: mov esi,0x40B310
    g_sink++;
}
#pragma inline_depth()
