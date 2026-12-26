// 2D library: a cached on/off render state (config/tu_split.csv tu 549).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomconsts.h"
#include "core/consts/unitscale.h"
#include "core/consts/oldnames.h"
#include "rw/rwcore.h"
#include "cg1/twod.h"
#include "core/conv.h"

// RenderWare Xbox driver render-state slot 0x8F (value at 0x75D6DC). Its D3D meaning isn't known.
enum { RWXB_RS_2D_8F = 0x8F };

bool g_2dState8F;                       // 0x004A1B98 (extern in cg1/twod.h; read by vehicle_012 and render2d_006)

// FUNCTION: 0x001c8690
// Flushes the queued 2D vertices before switching the state, so they draw with the old one.
void Set2DState8F(bool enable)
{
    CONV_STACK(enable);
    if (g_2dState8F != enable) {
        if (g_2dBatchCount > 0)
            Flush2D();
        if (enable)
            RwXbSetRenderState(RWXB_RS_2D_8F, 1);
        else
            RwXbSetRenderState(RWXB_RS_2D_8F, 0);
        g_2dState8F = enable;
    }
}
