// Front-end screens, TU 0x80730-0x809D0 (config/tu_split.csv tu 218, .CRT$XCU segment 208:
// headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/conv.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/felobby.h"
#include "frontend/flowscreens.h"
#include "frontend/C_vt_003AB568.h"
#include "gamemodes/modec.h"
#include "core/textbank.h"

extern char g_fe_559F8C[];              // 0x00559F8C

// The detail screen's two stored choices (+0x04 mode, +0x08 index into the list).
// MERGE ITEM: name them in CDetailView (flowscreens.h).
static inline int &DetailMode(CDetailView *s) { return ((int *)s)[1]; }
static inline int &DetailIndex(CDetailView *s) { return ((int *)s)[2]; }

// Sets the preview widget up for the id the list widget has selected (tracks, vehicles or nothing).
static __forceinline void PickSetup(int first)
{
    switch (g_widgetMgr.m_w6EF0.m_mode) {
    case 1:
    case 2: {
        int idx = g_widgetMgr.m_w6EF0.m_index;
        int lo = ((int *)g_widgetMgr.m_w6EF0.m_vehicles)[idx * 2];
        int hi = ((int *)g_widgetMgr.m_w6EF0.m_vehicles)[idx * 2 + 1];
        g_widgetMgr.m_w5B58.Setup(first, lo, hi, 0, 1, 0);
        break;
    }
    default:
        g_widgetMgr.m_w5B58.Setup(first, 0, 0, 0, 1, 0);
        break;
    case 0: {
        int idx = g_widgetMgr.m_w6EF0.m_index;
        int lo = ((int *)g_widgetMgr.m_w6EF0.m_tracks)[idx * 2];
        int hi = ((int *)g_widgetMgr.m_w6EF0.m_tracks)[idx * 2 + 1];
        g_widgetMgr.m_w5B58.Setup(first, lo, hi, 0, 1, 0);
        break;
    }
    }
}

// FUNCTION: 0x00080730 OpenDetail (NONMATCHING: screen/a homes swapped (game ebp=screen, esi=a), caption SetText tail registers (game edx, ours eax) and the lo/hi id loads are ordered hi-first in ours; tried: per-arm explicit ifs, forceinline switch helper with default before case 0, goto-shared SetText, lo/hi locals)
// Opens the detail screen for a choice: mode 0 = tracks, 1 and 2 = vehicles. Fills the list widget
// with the id picked in the list widget (tracks, vehicles or nothing) and shows its caption.
bool __stdcall OpenDetail(CDetailView *screen, int a, int b)
{
    if (g_feCurrentScreen == (void *)g_fe_559F8C) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = screen;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    int style = 12;
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w6EF0.Init(a, b, 0);
    DetailMode(screen) = a;
    DetailIndex(screen) = b;
    const unsigned short *caption;
    switch (a) {
    case 2:
        caption = g_textBank->strings[0xA74 / 4];
    show:
        g_widgetMgr.m_w0A98.SetText(0xE, caption);
        break;
    case 1:
        caption = g_textBank->strings[0xA40 / 4];
        goto show;
    case 0:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x3278 / 4]);
        style = 15;
        break;
    }
    g_widgetMgr.m_w0D80.Func_D4700(0x101, 0, style);
    if (g_widgetMgr.m_w5B58.m_active)
        g_widgetMgr.m_w5B58.Release();
    switch (DetailMode(screen)) {
    case 2:
        PickSetup(2);
        return true;
    case 1:
        PickSetup(1);
        return true;
    case 0:
        PickSetup(0);
        break;
    }
    return true;
}
