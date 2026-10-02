// Harness driver for src/cg1/render2d/movieplayer.cpp.
#include "cg1/viewcamera.h"
#include "common/pin.h"

// RenderWare: cdecl, pinned, clobbering like real code.
int g_rwSink;
static void RwNop() { g_rwSink++; }
void (*volatile g_rwHook)() = RwNop;
extern "C" RwMatrix *RwMatrixUpdate(RwMatrix *m) { g_rwHook(); m->flags &= 0xFFFDFFFC; return m; }
extern "C" RwFrame *RwFrameUpdateObjects(RwFrame *f) { g_rwHook(); g_rwSink += (int)f; return f; }
extern "C" RwCamera *RwCameraSetViewWindow(RwCamera *c, const RwV2d *w) { g_rwHook(); g_rwSink += (int)w->x; return c; }
PIN_FUNC(RwMatrixUpdate);
PIN_FUNC(RwFrameUpdateObjects);
PIN_FUNC(RwCameraSetViewWindow);

CViewCamera g_viewCamera;       // 0x4D6200
char        g_frameSetup;

extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    g_frameSetup = 1;
    g_viewCamera.Update();
    if (which)
        g_viewCamera.Update();
}
