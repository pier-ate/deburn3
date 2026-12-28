// Harness driver for src/frontend/widgets/table.cpp.
#include "frontend/widgetmgr.h"
#include "frontend/feicons.h"
#include "frontend/fedraw.h"
#include "frontend/fetextpos.h"
#include "frontend/barsprites.h"
#include "common/align.h"
#include "common/pin.h"
#include "core/conv.h"

extern "C" int __cdecl _purecall() { return 0; }
void CB3TableComponent::UpdateFrame(int arg) {}
void CB3TableComponent::Release() {}
CB3TableComponent g_w4A8;
extern int g_feArrowsEnabled;
extern float g_hudGridBottom, g_hudGridTop;

// The size callbacks are only called through pointers.
typedef CVec2 (*PFN_RowSize)(void *, CFeIconRow *);
typedef CVec2 (*PFN_BoxSize)(void *, CFeIconBox *);
PFN_RowSize volatile g_rowSize = &SizeFeIconRow;
PFN_BoxSize volatile g_boxSize = &SizeFeIconBox;
static volatile float g_sink;

// Stand-ins for the callees of 0xED6C0.
static void (*volatile g_clob9)();
static volatile int g_sink9[8];
static volatile float g_sinkF9[4];
// 0x1C3380: text and out on the stack, index=EDI, ret 8; returns out (8-aligned frame in the game).
// The real bodies (they are leaves that touch only XMM0/XMM1, so the caller keeps XMM2+ across them).
struct CFeTextMetric { float a, b, c; };
struct CFeTextLayout
{
    char           pad0[8];
    int            lines;               // +0x08
    int            cols;                // +0x0C
    CFeTextMetric *rows;                // +0x10
    CFeTextMetric *colv;                // +0x14
};
// 0xFAD30 CFeSpriteSetup::SetupPanelEx: the real body.
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_sink9[5] = (int)spr; }
#include "../../../src/frontend/render/panelexsprite.cpp"
// 0x48430: the bar draw callback (only its address is used).
struct CHudSprite;

// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_hudGridBottom, g_hudGridTop
void *volatile g_w9Escape[] = { &g_w4A8 };

extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    g_w4A8.SetArrows(0);            // 0x81AB8: push 0; mov ecx,0x554900; call
    g_w4A8.SetArrows(which);
    g_w4A8.FitToText();            // 0x75936: push 0x554900; call
}
