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

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_items[0].InitChoice(0x3DB, g_choices, 12, 0, 0);
    g_items[1].InitRange(&g_range, 0x3DC, 0, 0);
    g_items[2].InitChoice(0x3DE, g_choices, 2, 0, 0);
    g_items[3].InitRange(&g_range, 0x3DD, 0, 0);
    // Flow states 0x69FF0 / 0x6C720: edx = the menu screen.
    g_screenMgr.m_s0214.Reset();
    g_screenMgr.m_s30D0.Reset();
}
