// Harness driver for src/cg1/render2d/state2d.cpp.
#include "rw/rwcore.h"
#include "cg1/twod.h"

void Set2DZTest(bool enable);

extern "C" {
RwUInt32 g_rwXbRenderState[168];
RwUInt32 g_rwXbRenderStateDirty[168];
RwUInt32 g_rwXbRenderStateList[168];
RwInt32  g_rwXbRenderStateNumDirty;
}
extern unsigned int g_2dBatchCount;
static void (*volatile g_hook)();
void Flush2D() { g_hook(); g_2dBatchCount = 0; }

extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    Set2DZTest(true);             // 0x18ED8F
    if (which)
        Set2DZTest(false);
}
