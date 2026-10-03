// Harness driver for src/frontend/widgets/widgets_010.cpp.
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fetextpos.h"
#include "../../../src/net/net_004.cpp"
#define FE_FEFREE
#define FE_ALLOC
#define FE_SETUPTEXT
#include "widget_standins.h"
#include "common/align.h"

extern "C" int __cdecl _purecall() { return 0; }
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { g_feSink[2] = (int)spr; }
int g_feScreenPhase;
int g_feTextureId;
CFeHeapLayer *g_feHeapLayers;
void *volatile g_w010Escape[] = { &g_feHeapLayers, &g_feTextureId };

void C_vt_003AB550::Slot0(int arg) {}
C_vt_003AB590 g_w590;
C_vt_003AB550 g_w550;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, int arg)
{
    FE_ALIGNED_FRAME();
    ALIGN_PROVIDER();                   // HarnessEntry provides an aligned entry to EDA80 (R7b: dead push ecx pad)
    w->Slot0(arg);
    w->Release();
    g_w590.Slot0(arg);
    g_w590.Release();
    g_w550.Release();
    static const CVec2 v0(0, 168), v1(0.5f, 0.5f), v2(64, 112), v3(0, 0), v4(513, 113);
    g_w550.Func_EDA80(3, &v0, &v1, &v2, &v3, &v4, arg, 32.0f, true, 1.0f, 0x67, 0);
}
