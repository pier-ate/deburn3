// Harness driver for src/frontend/screens/C_vt_003AC014.cpp.
#define SS_GLOBALS
#include "screen_standins.h"
#include "frontend/flow.h"
#include "game/eventrequest.h"

bool g_feFlag_55927C;
int g_fe_463AF0;
CCarSlots g_carSlots;
void *volatile g_p19Escape[] = { &g_feFlag_55927C, &g_fe_463AF0, &g_carSlots };

// 0x62EE0: this=EDI, returns al.
bool CCarSlots::Func_62EE0()
{
    ALIGN_NEED();
    volatile int *p = &g_ssSink[g_ssSink[5]];
    g_ssClob();
    p[0] = (int)this;
    g_ssClob();
    p[1] = (int)this;
    return g_ssSink[1] != 0;
}
// 0x77BC0: no arguments, calls out.
void Func_77BC0() { ALIGN_NEED(); g_ssSink[2]++; g_ssClob(); }
// 0x2F650: t on the stack, ret 4.
void __stdcall RenderLoadingFrame(float t) { ALIGN_NEED(); CONV_STACK(t); g_ssF[0] = t; g_ssClob(); }
// 0xC2ED0: this on the stack, ret 4.
void C_vt_003AB4B8::Reset() { ALIGN_NEED(); CONV_STACK_THIS(); g_ssSink[3] = 1; g_ssClob(); }
void C_vt_003AB4B8::Slot0(int arg) { g_ssSink[4] = arg; }
void C_vt_003AB4B8::Release() { g_ssClob(); }

void C_vt_003AC014::Slot1() {}
C_vt_003AC014 g_screen;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Slot0();
}
