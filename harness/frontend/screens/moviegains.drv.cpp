// Harness driver for src/frontend/screens/moviegains.cpp (C_vt_003ABFF4 Slot0 0x714A0, Slot1 0x715F0).
#define SS_GLOBALS
#define SS_PLAY
#define SS_D4700
#define SS_D5AD0
#include "screen_standins.h"
#define FE_STANDIN_MENUACCEPT
#include "../fe_standins.h"
#include "cg1/audiostream.h"
#include "audio/soundmgr.h"
#include "audio/musicplayerdata.h"

CAudioStreamPool g_audioStreamPool;
void *volatile g_mgEscape[] = { &g_audioStreamPool, &g_feScreenPhase, &g_feFlag_55927F, &g_feScreenTimer,
                                &g_fe_557A68, &g_fe_557A6C };

// 0x1CE9F0 CAudioStream::Resume: this=ESI.
void CAudioStream::Resume() { g_ssSink[20] = m_state; g_ssClob(); g_ssSink[21] = m_flags; }
// 0x1CEA80 CAudioStream::Stop: this=ESI.
void CAudioStream::Stop() { g_ssClob(); g_ssSink[22] = m_state; g_ssClob(); g_ssSink[23] = m_flags; }
// 0x1CE920 CAudioStream::Close: this=EAX.
bool CAudioStream::Close() { bool r = m_inUse; g_ssClob(); return r; }

C_vt_003ABFF4 g_screen;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Slot0();
    s->Slot1();
}
