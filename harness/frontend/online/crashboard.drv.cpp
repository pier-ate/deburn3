// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/online/crashboard.cpp.
#define OWN_g_textBank            // (b6x) config/inobject_keep.txt
#define FE_STANDIN_PLAY
#define ONL_LIST_NEXT
#define ONL_SETTEXT_CAD00
#define ONL_SETTEXT_ALIGN
#include "frontend/online/crashboard.h"
#include "common/conv.h"
#include "common/pin.h"
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#include "render/graphicsmgr.h"
#include "frontend/online/onlinescreens.h"
#include "common/align.h"
#include "online_standins.h"
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };

static void (*volatile g_clob)();
static volatile int g_sink[8];
static void *volatile g_crtEsc[8];


// CRT qsort (0x2434C0, outside LTCG): cdecl, pointer arguments escape.
extern "C" void __cdecl qsort(void *base, size_t n, size_t size, int (__cdecl *cmp)(const void *, const void *))
{
    g_crtEsc[0] = base;
    g_sink[0] = n + size;
    g_sink[1] = cmp(base, (char *)base + size);
}
PIN_FUNC(qsort);

// 0x8A2B0 / 0x8A2F0: `this` unused, the argument on the stack (ret 4).
void CB3OnlineCrashResultsPage::StoreRow(const SOnlineBoardRow *arg) { CONV_STACK(arg); g_sink[2] = (int)arg; g_clob(); }
void CB3RoadRageResultsPage::ReplaceRow(const SOnlineBoardRow *arg) { CONV_STACK(arg); g_sink[3] = (int)arg; g_clob(); }
void CB3OnlineCrashResultsPage::Release() {}
CB3OnlineCrashResultsPage g_screenBF84;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CResultBoardBase *s = &g_screenBF84;
    s->AddRow((const SOnlineBoardRow *)1);
    s->ReplaceRow((const SOnlineBoardRow *)2);
}

// ---- the driver of C_vt_003AC084.cpp before the merge (tools/filemerge.py) ----
void CB3OnlineCrashRecordsMenuPage::Release() {}    // 0x20CD0, the shared empty function
CB3OnlineCrashRecordsMenuPage g_screen6E20;
CB3OnlineCrashResultsPage g_screen9500;
extern "C" char g_widgetMgrStorage[0x8000];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
void UpdateOnlineScreen(CB3OnlineCrashResultsPage *screen, CPad *player);
extern const float g_k395D54 = 140.0f;  // 0x00395D54
// 0x8A730: this=EAX, player=EDI (used twice after the opaque call)
volatile int g_sinkP;
void UpdateOnlineScreen(CB3OnlineCrashResultsPage *screen, CPad *player)
{
    ALIGN_NEED();
    g_sinkP = (int)screen;
    g_feClob1();
    g_sinkP = (int)player;
    int k = g_sinkP + 1;                // esc45: a local created later takes ESI, player keeps EDI
    g_feClob2();
    g_sinkP += (int)player + k;
    g_feClob1();
    g_sinkP = k;
}

// Both Slot0s are virtual-only: call them through the vtable (esc36), not directly.
CScreen *volatile g_screenPtrA = &g_screen6E20;
CResultBoardBase *volatile g_screenPtrB = &g_screen9500;
extern "C" __declspec(dllexport) void HarnessEntry_C_vt_003AC084()
{
    g_screenPtrA->Update();
    g_screenPtrB->Update();
}
