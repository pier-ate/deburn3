// RenderWare stand-ins shared by the cg1 harness drivers: pinned so they keep cdecl, like the
// extracted RenderWare code the game calls.
#include "common/pin.h"
#include "cg1/rwcore.h"

int g_rwSink;
volatile double g_rwDouble;
static char s_rwObj[0x100];
// Every stand-in calls out through a pointer, so it clobbers EAX/ECX/EDX and memory like real
// RenderWare code.
static void RwNop() {}
void (*volatile g_rwHook)() = RwNop;
extern "C" RwCamera *RwCameraCreate(void) { g_rwHook(); return (RwCamera *)s_rwObj; }
extern "C" RwFrame *RwFrameCreate(void) { g_rwHook(); return (RwFrame *)(s_rwObj + 0x80); }
extern "C" void *_rwObjectHasFrameSetFrame(void *o, RwFrame *f) { g_rwHook(); g_rwSink += (int)f; return o; }
// The double keeps EAX/ECX/EDX busy the way the real function does; with it the caller gets
// 0x1C8C10's register assignment (this=ESI, width=EBX, height=EDI, depth on the stack).
extern "C" RwRaster *RwRasterCreate(RwInt32 w, RwInt32 h, RwInt32 d, RwInt32 f)
{
    double x = w;
    g_rwDouble = x * g_rwDouble;
    double *p = &x;
    g_rwSink += (int)p + h + d + f;
    return (RwRaster *)s_rwObj;
}
extern "C" RwCamera *RwCameraSetNearClipPlane(RwCamera *c, RwReal z) { g_rwHook(); g_rwSink += (int)z; return c; }
extern "C" RwCamera *RwCameraSetFarClipPlane(RwCamera *c, RwReal z) { g_rwHook(); g_rwSink -= (int)z; return c; }
PIN_FUNC(RwCameraCreate);
PIN_FUNC(RwFrameCreate);
PIN_FUNC(_rwObjectHasFrameSetFrame);
PIN_FUNC(RwRasterCreate);
PIN_FUNC(RwCameraSetNearClipPlane);
PIN_FUNC(RwCameraSetFarClipPlane);
