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
    int lo, hi;
    switch (g_widgetMgr.m_w6EF0.m_mode) {
    case 1:
    case 2: {
        int idx = g_widgetMgr.m_w6EF0.m_index;
        lo = ((int *)g_widgetMgr.m_w6EF0.m_vehicles)[idx * 2];
        hi = ((int *)g_widgetMgr.m_w6EF0.m_vehicles)[idx * 2 + 1];
        break;
    }
    default:
        lo = 0;
        hi = 0;
        break;
    case 0: {
        int idx = g_widgetMgr.m_w6EF0.m_index;
        lo = ((int *)g_widgetMgr.m_w6EF0.m_tracks)[idx * 2];
        hi = ((int *)g_widgetMgr.m_w6EF0.m_tracks)[idx * 2 + 1];
        break;
    }
    }
    g_widgetMgr.m_w5B58.Setup(first, lo, hi, 0, 1, 0);
}

// FUNCTION: 0x00080730 OpenDetail (NONMATCHING esc400 140 -> 11: PickSetup sets lo/hi per case (default 0/0) and makes ONE Setup call after the switch (the game's `xor eax,eax; xor ecx,ecx; jmp` arm and the zero pushes from ECX); the caption switch is plain SetText calls per case with case 1 written first, so the cross-jumped tail stays in case 2 as in the game. Left: screen/a homes swapped (game screen = stack param in EBP, a = EAX copied to ESI; ours screen = EAX/ESI, a = stack/EBP). Tried for that: CONV_STACK(screen) 75, declaration (a, b, screen) (no change: usage-driven), caption switch on DetailMode(screen) (no change); esc403: member `bool CDetailView::Open(int a, int b)` same 11 (this=EAX), plus CONV_STACK_THIS 75 (a ALSO goes to the stack then: ours treats `a` as a stack param on its own merit, R2 "first used late", the game does not), SetCurrentScreen inline (same 11, kept); earlier: per-arm explicit ifs, forceinline switch helper with default before case 0, goto-shared SetText, lo/hi locals with a call per case)
// Opens the detail screen for a choice: mode 0 = tracks, 1 and 2 = vehicles. Fills the list widget
// with the id picked in the list widget (tracks, vehicles or nothing) and shows its caption.
bool __stdcall OpenDetail(CDetailView *screen, int a, int b)
{
    SetCurrentScreen(screen);
    int style = 12;
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w6EF0.Init(a, b, 0);
    DetailMode(screen) = a;
    DetailIndex(screen) = b;
    switch (a) {
    case 1:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0xA40 / 4]);
        break;
    case 2:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0xA74 / 4]);
        break;
    case 0:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x3278 / 4]);
        style = 15;
        break;
    }
    g_widgetMgr.m_w0D80.Func_D4700(0x101, style);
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
