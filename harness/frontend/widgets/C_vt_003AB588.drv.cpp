// Harness driver for src/frontend/widgets/C_vt_003AB588.cpp.
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"

extern "C" int __cdecl _purecall() { return 0; }
void C_vt_003AB588::Slot0(int arg) {}
void C_vt_003AB588::Release() {}
C_vt_003AB588 g_w588;
int g_feNextLayer;
CFeWidget *g_feWidgets;
void *volatile g_escape588[] = { &g_feWidgets, &g_feNextLayer };

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_w588.Init();
}
