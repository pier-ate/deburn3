#define FE_STANDIN_MENUACCEPT
#define FE_STANDIN_PLAY
// Harness driver for src/frontend/screens/crasheventtitle.cpp.
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/femode.h"
#include "assets/progressiondata.h"
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#include "common/align.h"
#include "frontend/fescreen.h"

extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
void *volatile g_escape006[] = { &g_frontEndShared.m_screen, &g_frontEndShared.m_startFlag, &g_frontEndShared.m_timer, &g_frontEndShared.m_phase, &g_frontEndShared.m_loading };

// 0xC9240: this=ECX, style=EAX, text on the stack, ret 4; calls out.
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    CONV_STACK(text);
    ALIGN_NEED();
    g_feSink[3] = style;
    g_feSink[5] = (int)this;
    g_feClob1();
    g_feSink[4] = (int)text;
    return true;
}

static void __fastcall FastSink(int a, int b) { g_feSink[6] = a + b; g_feClob2(); }
static void (__fastcall *volatile g_pinFast)(int, int) = &FastSink;
// 0xD4700: this, a, b on the stack, c in EDX, ret 0xC.
bool CB3PromptsComponent::Prepare(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK_THIS();
    CONV_STACK(ab);
    ALIGN_NEED();
    g_pinFast(0, c);
    g_feClob2();
    g_feSink[7] = a + b + (int)this;
    return true;
}

// 0xD3AF0: this=EDI (kept), plain ret.
bool CB3PromptBarComponent::Refresh()
{
    ALIGN_NEED();
    int *p = (int *)this;
    g_feSink[10] = 1;
    g_feClob1();
    g_feSink[11] = p[1];
    for (int i = 0; i < 4; i++) {
        g_feClob1();
        g_feSink[13] = p[i];
    }
    return true;
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_screenMgr.m_crashIntro.Activate();
}

// ---- the driver of C_vt_003AC00C.cpp until q2x (tools/filemerge.py) ----
void CB3CrashIntroPage::Release() {}
CB3CrashIntroPage g_screen;
