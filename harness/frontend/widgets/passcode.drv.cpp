// Harness driver for src/frontend/widgets/passcode.cpp.
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_ALLOC
#define FE_SETUPTEXT
#define FE_FONTTEXT
#define FE_FONTTEXT_GAMEBODY
#include "widget_standins.h"
#include "core/rdataconst.h"
extern const float g_k3A1A00 = 120.0f;
extern const float g_k396EB0 = 320.0f;


void CB3PassCodeComponent::UpdateFrame(int arg) {}    // elsewhere
CB3PassCodeComponent g_entryBox;

extern "C" __declspec(dllexport) int HarnessEntry(int arg)
{
    CVec2 aligned(1.0f, 2.0f);          // the caller (0xB3xxx) has an 8-aligned frame
    g_feSink[3] = (int)&aligned;
    g_feSink[4] = (int)&g_frontEndShared.m_spritePool.m_rootNode;  // address-taken in the game
    CB3PassCodeComponent *w = &g_widgetMgr.m_passCode;
    w->Init();                          // 0xB407A: result unused
    g_feSink[2] = g_widgetMgr.m_pageText.NumTextLines();
    g_widgetMgr.m_pageText.RemoveBar();
    CFeWidget *base = &g_entryBox;
    base->Release();
    return g_widgetMgr.m_pageText.NumTextLines();
}

// CRT ceil (0x243373, not LTCG): standard convention, kept by taking its address.
#include <math.h>
static volatile double g_ceilSink;
extern "C" double __cdecl ceil(double x) { g_ceilSink = x; g_feClob(); return g_ceilSink; }
void *volatile g_pinCeil = (void *)(double (__cdecl *)(double))&ceil;
