// Non-LTCG RenderWare stand-ins for 0x2EE70 / 0x2F380 (RasterDestroy 0x1DE710, FrameDestroy 0x1DD3A0,
// CameraDestroy 0x1D94D0, RasterSubRaster 0x1DE810). Distinct sinks keep ICF from folding them.
#include "rw/rwcore.h"
static void (*volatile g_rwxFp)();
const void *volatile g_rwxSink, *volatile g_rwxSinkR, *volatile g_rwxSinkF, *volatile g_rwxSinkC;
extern "C" {
RwInt32 RwRasterDestroy(RwRaster *r) { g_rwxSinkR = r; g_rwxFp(); return 1; }
RwInt32 RwFrameDestroy(RwFrame *f) { g_rwxSinkF = f; g_rwxFp(); g_rwxSinkF = 0; return 1; }
RwInt32 RwCameraDestroy(RwCamera *c) { g_rwxSinkC = c; g_rwxFp(); g_rwxSinkC = c; g_rwxFp(); return 1; }
RwRaster *RwRasterSubRaster(RwRaster *s, RwRaster *r, RwRect *rect)
{
    g_rwxSink = s; g_rwxSink = r; g_rwxSink = rect;
    rect->x = 1; rect->w = 2;
    g_rwxFp();
    return s;
}
void *_rwObjectHasFrameSetFrame(void *o, RwFrame *f) { g_rwxSink = o; g_rwxSink = f; g_rwxFp(); return o; }
}
