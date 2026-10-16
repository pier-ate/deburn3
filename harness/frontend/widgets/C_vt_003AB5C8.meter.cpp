// 0xFA4E0 SetupMeter as the real body (net_001.cpp: d=EBX direct, ret 0xC) plus the 2D-library
// stand-ins that file needs (copied from harness/net/net_001.drv.cpp). g_feWhite is the driver's.
#include "net/fesprites.h"
#include "cg1/twod.h"
#include "core/conv.h"
#include "common/pin.h"
#include "common/align.h"

static volatile int g_meterSink;
static void (*volatile g_meterClob)();
static volatile int g_meterPoly[6];

C2DTexture  *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture  *g_2dBoundTexture;
C2DTexture  *g_promptIconTex[8];
CVec2 g_meterUV0[4] = { CVec2(0.1875f, 0.734375f), CVec2(0.1875f, 0.5f), CVec2(0.1875f, 0.296875f), CVec2(0.1875f, 0.0625f) };
CVec2 g_meterUV1[4] = { CVec2(0.8125f, 0.90625f), CVec2(0.8125f, 0.671875f), CVec2(0.8125f, 0.46875f), CVec2(0.8125f, 0.234375f) };
void Flush2D() { g_meterClob(); g_2dBatchCount = 0; }
void *volatile g_keepSetPalette = (void *)&D3DDevice_SetPalette;
// esc100: the game's order (corners stored first = EAX, colour pinned to ECX by a shift count).
int g_rectsColourShift;
void Draw2DRects(const C2DColour *colour, const CVec2 *origin, const CVec2 *corners, int count,
                 const CVec2 *uvs)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs);
    ALIGN_NEED();
    g_meterPoly[0] = (int)corners;
    g_rectsColourShift <<= (int)colour;
    g_meterClob();
    g_meterPoly[2] = (int)origin;
    g_meterPoly[3] = count;
    g_meterPoly[4] = (int)uvs;
}
#include "../../../src/net/net_001.cpp"
