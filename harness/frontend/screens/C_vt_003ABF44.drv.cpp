// Harness driver for src/frontend/screens/C_vt_003ABF44.cpp.
#define SS_GLOBALS
#define SS_D4700
#include "screen_standins.h"

void C_vt_003AB5D0::Slot0(int arg) {}
// 0xD5AD0 C_vt_003AB5D0::Release (virtual slot 1, called directly: this=ECX).
void C_vt_003AB5D0::Release() { ((CSsPinned *)this)->Touch(); g_ssSink[4] = 1; }
void C_vt_003ABF44::Slot0() {}
void C_vt_003ABF44::Slot1() {}
C_vt_003ABF44 g_screen;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_screenMgr.m_s1004.Func_806D0();       // 0x80431: push esi; call
    g_screen.Func_806D0();
}
