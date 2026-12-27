// Harness driver for src/audio/proximityaudio.cpp.
// esc677: the whole-program inline threshold (esc419's T56). At the linker's default Update 0x155FD0 expanded
// CVec4::operator= 0x116A0 and operator+= 0x13BD0, which the game (and ltcgfull) call out of line: 102 -> 58.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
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
    g_prox.PlaySound(g_points[i], 1.0f, g_pitch[i] + 1.0f);
    g_prox.PlaySound(g_points[i + 1], 1.0f, g_pitch[0] + 1.0f);
    g_prox.Update();                    // 0x13F0D7 (this pushed)
}
