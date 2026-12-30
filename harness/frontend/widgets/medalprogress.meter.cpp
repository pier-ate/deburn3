// 0xFA4E0 SetupMedalPile as the real body (medalpilesprite.cpp: d=EBX direct, ret 0xC) plus the 2D-library
// stand-ins that file needs (copied from harness/frontend/render/medalpilesprite.drv.cpp). g_frontEndShared.m_white is the driver's.
#include "frontend/barsprites.h"
#include "cg1/twod.h"
#include "core/conv.h"
#include "common/pin.h"
#include "common/align.h"

static volatile int g_meterSink;
static void (*volatile g_meterClob)();
static volatile int g_meterPoly[6];
extern C2DTexture *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture  *g_2dBoundTexture;
// esc676: Flush2D = the real batch2d.cpp body (r2d6 case file).
void *volatile g_keepSetPalette = (void *)&D3DDevice_SetPalette;
// esc100: the game's order (corners stored first = EAX, colour pinned to ECX by a shift count).
int g_rectsColourShift;
// esc676: Draw2DRects = the real batch2d.cpp body (r2d6 case file).
#include "../../../src/frontend/render/medalpilesprite.cpp"
