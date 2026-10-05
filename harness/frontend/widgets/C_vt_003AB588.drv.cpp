// Harness driver for src/frontend/widgets/C_vt_003AB588.cpp.
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/fecommon.h"
#include "net/fesprites.h"
#include "common/align.h"

extern "C" int __cdecl _purecall() { return 0; }
void C_vt_003AB588::Slot0(int arg) {}
void C_vt_003AB588::Release() {}
C_vt_003AB588 g_w588;
int g_feNextLayer;
CFeWidget *g_feWidgets;
float g_fe_571950;
float g_fe_5718C8;
float g_fe_5718AC;
char  g_feCameraTarget[16];
// 0xFB810 CFeSpriteSetup::SetupBar: the real body gives the real convention.
float g_barHeight;
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { *(volatile int *)&g_barHeight = (int)spr; }
#include "../../../src/net/net_005.cpp"
CFeTexDict g_feTexDict;
CFeHeapLayer *g_feHeapLayers;
void *volatile g_escape588[] = { &g_feWidgets, &g_feNextLayer, &g_feHeapLayers };

static CVec2 *volatile g_alignedPtr588;
__declspec(noinline) void CallMoveBar(float t)
{
    CVec2 al(1.0f, 2.0f);               // 0xE33B0 has a 16-aligned frame
    g_alignedPtr588 = &al;
    g_w588.MoveBar(t);
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_w588.Init();
    CallMoveBar(1.0f);
    g_w588.Func_E3980();
}
