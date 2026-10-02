// Harness driver for src/frontend/online/C_vt_003ABE7C.cpp.
#include "frontend/online/screens_C_vt_003ABE7C.h"
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
bool g_fe_4D617E;
CVec4 g_feColourHighlight;
#define ONL_WIDGETMGR
#define ONL_CDDD0
#define ONL_ALIGNED_CALLEE
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

// The colours sit inside the front-end object at 0x557880, whose address escapes (recipe 7).
void *volatile g_escapeColours[] = { &g_feFade, &g_feColourHighlight };
extern const int g_onlineRowTexts2[]; const int g_onlineRowTexts2[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
void FeDrawIcon() { g_onlSink[1] = 11; }
void FeDrawIconText() { g_onlSink[2] = 22; }
void FeDrawCell() { g_onlSink[4] = 33; }
void FeDrawCellText() { g_onlSink[5] = 44; }
void COnlineScreen3ABE7C::Slot0() {}
void COnlineScreen3ABE7C::Slot1() {}
COnlineScreen3ABE7C g_screenFriends;

// CDDD0 holds an aligned local, so its callers keep the stack aligned (the dead push ecx slot).
void AlignedCaller1()
{
    ONL_ALIGNED_FRAME();
    g_screenFriends.HideDialog();
}
void AlignedCaller2(int n)
{
    ONL_ALIGNED_FRAME();
    g_widgetMgr.m_w0F40.Func_CDDD0(true, n);
    g_screenFriends.HideDialog();
}
extern "C" __declspec(dllexport) int HarnessEntry(int index)
{
    int r = 0;
    g_screenFriends.SetRowIcon(index > 3, index);
    g_screenFriends.SetRowHeader(index, index + 1);
    g_screenFriends.SetRowLabel(index, index + 2);
    AlignedCaller1();
    AlignedCaller2(index);
    return r;
}
