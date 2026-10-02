// Harness driver for src/frontend/widgets/widgets_009.cpp.
#include "frontend/widgetmgr.h"
#include "frontend/feicons.h"
#include "frontend/fedraw.h"

extern "C" int __cdecl _purecall() { return 0; }
void C_vt_003AB4A8::Slot0(int arg) {}
void C_vt_003AB4A8::Release() {}
C_vt_003AB4A8 g_w4A8;
int g_feArrowsEnabled;

// The size callbacks are only called through pointers.
typedef CVec2 (*PFN_RowSize)(void *, CFeIconRow *);
typedef CVec2 (*PFN_BoxSize)(void *, CFeIconBox *);
PFN_RowSize volatile g_rowSize = &SizeFeIconRow;
PFN_BoxSize volatile g_boxSize = &SizeFeIconBox;
static volatile float g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    g_w4A8.SetArrows(0);            // 0x81AB8: push 0; mov ecx,0x554900; call
    g_w4A8.SetArrows(which);
}
