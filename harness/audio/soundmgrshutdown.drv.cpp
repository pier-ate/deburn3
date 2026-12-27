// Harness driver for src/audio/soundmgrshutdown.cpp.
#define SOUNDCORE_MGR
#include "soundcore.standins.h"

int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    if (g_soundMgr.Shutdown())          // 0x1564D0: mov eax,0x40B310
        g_sink++;
}
