// Harness driver for src/audio/audio_022.cpp.
#include "audio/soundmgr.h"
#include "audio/proximityaudio.h"


// g_soundMgr is owned by the audio TUs; only its m_banks/m_player addresses matter here, so
// alias it to raw storage instead of pulling in its vtable.
extern "C" char g_soundMgrStorage[0x6B68];
char g_soundMgrStorage[0x6B68];
#pragma comment(linker, "/alternatename:?g_soundMgr@@3VCSoundMgr@@A=_g_soundMgrStorage")
float          g_pitch[8];              // 0x0040E310
CVec4          g_points[8];
CProximityAudio g_prox;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    // 0x1561E1: pitch = g_pitch[i] + 1.0f, volume 1.0f, position is a local CVec4 (EAX)
    CVec4 p = g_points[i];
    g_prox.PlaySound(p, 1.0f, g_pitch[i] + 1.0f);
    CVec4 q = g_points[i + 1];
    g_prox.PlaySound(q, 1.0f, g_pitch[0] + 1.0f);
    g_prox.Update();                    // 0x13F0D7 (this pushed)
}
