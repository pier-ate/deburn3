// Storage and stand-ins for what CGraphicsManager::Construct (0x3C8A0) addresses. Undefined symbols all share one address
// under /FORCE:UNRESOLVED, which cost 164 points of its score (tools/foldaudit.py).
#include <xtl.h>
#include "render/graphicsmgr.h"
#include "cg1/spheretree.h"
#include "game/locks.h"
#include "core/conv.h"
#include "common/pin.h"

struct SCubeProbe;
extern int            g_rasterExtOffset;
int            g_rasterExtOffset;
// The font table (render/radialblur.cpp). q31x: the shaders are in graphicsmgr.cpp itself.
struct SResourceImage { void *table; unsigned size; void *nextFont; };
SResourceImage g_resourceImages[3];

static void (*volatile g_gdFp)();
static void *volatile g_gdSink[3];

// 0x2EF90 and 0x40B90: one pushed argument, ret 4.
void __stdcall InitBlurEffects(CGraphicsManager *gm) { CONV_STACK(gm); g_gdSink[0] = gm; g_gdFp(); }
void __stdcall InitCubeProbe(SCubeProbe *probe) { CONV_STACK(probe); g_gdSink[1] = probe; g_gdFp(); }
void Reset2DRenderState() { g_gdSink[2] = 0; g_gdFp(); }     // 0x1BF760
PIN_FUNC(InitBlurEffects);
PIN_FUNC(InitCubeProbe);
PIN_FUNC(Reset2DRenderState);
