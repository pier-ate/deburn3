// Stand-ins for src/render/radialblur.cpp's CreateEffectTargets (0x2ECC0): CRenderTarget::Create (0x1C8C10:
// this=ESI, width=EBX, height=EDI, depth on the stack, ret 4; an 8-aligned frame) and the RenderWare camera calls.
#include "core/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "cg1/rendertarget.h"

static void (*volatile g_rtFp)();
static volatile int g_rtSink;
void CRenderTarget::Create(int width, int height, int depth)
{
    CONV_STACK(depth);
    g_rtSink = depth;
    ALIGN_NEED();
    g_rtFp();
    g_rtSink = (int)this;
    g_rtSink = height;
    g_rtSink = width;
    g_rtFp();
    g_rtSink = (int)this;
    g_rtSink = height;
    g_rtSink = width;
    g_rtFp();
    g_rtSink = (int)this;
    g_rtSink = height;
    g_rtFp();
    g_rtSink = (int)this;
}
extern "C" RwCamera *RwCameraSetViewWindow(RwCamera *c, const RwV2d *w) { g_rtFp(); g_rtSink += (int)w->x; return c; }
extern "C" RwCamera *RwCameraSetNearClipPlane(RwCamera *c, RwReal z) { g_rtFp(); g_rtSink += (int)z; return c; }
extern "C" RwCamera *RwCameraSetFarClipPlane(RwCamera *c, RwReal z) { g_rtFp(); g_rtSink -= (int)z; return c; }
PIN_FUNC(RwCameraSetViewWindow);
PIN_FUNC(RwCameraSetNearClipPlane);
PIN_FUNC(RwCameraSetFarClipPlane);
