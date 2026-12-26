// Harness driver for src/frontend/online/C_vt_003ABF84.cpp.
#define OWN_g_textBank            // (b6x) config/inobject_keep.txt
#include "frontend/online/screens_C_vt_003ABF84.h"
#include "common/conv.h"
#include "common/pin.h"
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#include "render/graphicsmgr.h"
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };

static void (*volatile g_clob)();
static volatile int g_sink[8];
static void *volatile g_crtEsc[8];

SOnlineBoardRow g_onlineBoard[8];

// CRT qsort (0x2434C0, outside LTCG): cdecl, pointer arguments escape.
extern "C" void __cdecl qsort(void *base, size_t n, size_t size, int (__cdecl *cmp)(const void *, const void *))
{
    g_crtEsc[0] = base;
    g_sink[0] = n + size;
    g_sink[1] = cmp(base, (char *)base + size);
}
PIN_FUNC(qsort);

// 0x8A2B0 / 0x8A2F0: `this` unused, the argument on the stack (ret 4).
void COnlineScreen3ABF84::ApplyDecrease(int arg) { CONV_STACK(arg); g_sink[2] = arg; g_clob(); }
void C_vt_003ABF04::Slot3(int arg) { CONV_STACK(arg); g_sink[3] = arg; g_clob(); }
void COnlineScreen3ABF84::Slot0() {}
void COnlineScreen3ABF84::Slot1() {}
COnlineScreen3ABF84 g_screenBF84;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreenItemI14 *s = &g_screenBF84;
    s->Slot2(1);
    s->Slot3(2);
}
