// 2D library: a cached on/off render state.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomconsts.h"
#include "core/consts/unitscale.h"
#include "rw/rwcore.h"
#include "cg1/twod.h"
#include "core/conv.h"

// RenderWare Xbox driver render-state slot 0x8F (value at 0x75D6DC). It is D3DRS_ZENABLE (143), the z test.
enum { RWXB_RS_ZENABLE = 0x8F };

bool g_2dZTest;                       // 0x004A1B98 (extern in cg1/twod.h; also switched by vehicle/cartags.cpp and frontend/render/fe3d.cpp)
unsigned int g_2dBatchCount;                             // 0x004A1B9C
char g_unknown4A1BA0[0x20];                              // 0x004A1BA0 nothing touches it (perhaps of a file behind this one)


// FUNCTION: 0x001c8690
// Flushes the queued 2D vertices before switching the state, so they draw with the old one.
void Set2DZTest(bool enable)
{
    CONV_STACK(enable);
    if (g_2dZTest != enable) {
        if (g_2dBatchCount > 0)
            Flush2D();
        if (enable)
            RwXbSetRenderState(RWXB_RS_ZENABLE, 1);
        else
            RwXbSetRenderState(RWXB_RS_ZENABLE, 0);
        g_2dZTest = enable;
    }
}
