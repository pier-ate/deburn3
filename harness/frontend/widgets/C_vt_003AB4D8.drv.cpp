// Harness driver for src/frontend/widgets/C_vt_003AB4D8.cpp.
#define W3A_WIDGETMGR
#define W3A_FEFREE
#define W3A_ALLOC
#define W3A_SETUPTEXT
#define W3A_FONTTEXT
#include "w3a_standins.h"

int     g_feTextureId;
CFeFade g_feFade;

void C_vt_003AB4D8::Slot0(int arg) {}    // elsewhere
C_vt_003AB4D8 g_entryBox;

extern "C" __declspec(dllexport) int HarnessEntry(int arg)
{
    CVec2 aligned(1.0f, 2.0f);          // the caller (0xB3xxx) has an 8-aligned frame
    g_w3Sink[3] = (int)&aligned;
    g_w3Sink[4] = (int)&g_feTextureId;  // address-taken in the game
    C_vt_003AB4D8 *w = &g_widgetMgr.m_w7634;
    w->Init();                          // 0xB407A: result unused
    g_w3Sink[2] = w->NumRows();
    w->FreeExtra();
    CFeWidget *base = &g_entryBox;
    base->Release();
    return w->NumRows();
}

// CRT ceil (0x243373, not LTCG): standard convention, kept by taking its address.
#include <math.h>
static volatile double g_ceilSink;
extern "C" double __cdecl ceil(double x) { g_ceilSink = x; g_w3Clob(); return g_ceilSink; }
void *volatile g_pinCeil = (void *)(double (__cdecl *)(double))&ceil;
