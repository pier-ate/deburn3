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
// esc676: Flush2D = the real render2d_006.cpp body (r2d6 case file).
void *volatile g_keepSetPalette = (void *)&D3DDevice_SetPalette;
// esc100: the game's order (corners stored first = EAX, colour pinned to ECX by a shift count).
int g_rectsColourShift;
// esc676: Draw2DRects = the real render2d_006.cpp body (r2d6 case file).
#include "../../../src/net/net_001.cpp"
