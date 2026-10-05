// Stand-in for CPartFxEnd::PartAnchor (0x128C30; this=EDX, fromModel=AL, wide + return slot on the stack, ret 8)
// and the out-of-line header inlines 0x11570 / 0x11640 / 0x116E0, and CQuatPos::ToMatrix (0x13E50).
#include "physics/partfx.h"
#include "common/conv.h"
#include "common/pin.h"
#pragma inline_depth(0)
#include "../../src/core/vec4.cpp"
#include "../../src/app/app_001.cpp"

static void (*volatile g_paFp)();
static volatile int g_paSink;
static CVec4 g_paVec;

CVec4 CPartFxEnd::PartAnchor(bool wide, unsigned char fromModel)
{
    CONV_STACK(wide);
    g_paSink = fromModel;
    g_paSink = (int)this;
    g_paSink = wide;
    g_paFp();
    return g_paVec;
}
