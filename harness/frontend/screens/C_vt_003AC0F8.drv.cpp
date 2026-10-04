// Harness driver for src/frontend/screens/C_vt_003AC0F8.cpp: the option-menu builder 0x8F580's
// call sites of the two initialisers.
#include "frontend/menuoption.h"
#include "core/textbank.h"
#include "frontend/screenmgr.h"
#define SS_GLOBALS
#include "screen_standins.h"

extern const int g_choices[12];
const int g_choices[12] = { 0x3FF, 0x400 };
COptionRange g_range;
COption g_items[8];

// 0x79360: this=EDI (used twice after an opaque call, load/store only).
void C_vt_003AC0F8::Func_79360()
{
    ALIGN_NEED();
    AlignNeedLeaf0();
    AlignNeedLeaf1();
    int *p = (int *)g_ssPtr;
    g_ssClob();
    g_ssSink[0] = *(volatile int *)this;
    g_ssSink[1] = *((volatile int *)this + 1);
    g_ssSink[3] = *p;
    g_ssSink[4] = p[1];
}
// 0x79590: this on the stack, ret 4.
void C_vt_003AC0F8::Func_79590()
{
    CONV_STACK_THIS();
    ALIGN_NEED();
    AlignNeedLeaf2();
    AlignNeedLeaf3();
    g_ssSink[2] = (int)this;
    g_ssClob();
}
void C_vt_003AC0F8::Slot1() {}
C_vt_003AC0F8 g_s0F8;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_s0F8.Slot0();
    g_items[0].InitChoice(0x3DB, g_choices, 12, 0, 0);
    g_items[1].InitRange(&g_range, 0x3DC, 0, 0);
    g_items[2].InitChoice(0x3DE, g_choices, 2, 0, 0);
    g_items[3].InitRange(&g_range, 0x3DD, 0, 0);
    // Flow states 0x69FF0 / 0x6C720: edx = the menu screen.
    g_screenMgr.m_s0214.Reset();
    g_screenMgr.m_s30D0.Reset();
}
