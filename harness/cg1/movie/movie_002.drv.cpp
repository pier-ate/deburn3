// Harness driver for src/cg1/movie/movie_002.cpp.
#include "cg1/rendertarget.h"
#include "cg1/movie/rwstub.h"

struct CBlurSetup
{
    char          m_pad[0x8F0];
    CRenderTarget m_target;             // +0x8F0
};
int *g_rasterSlots;                     // 0x759288

// 0x3D39C: two 640x480x32 rasters, the second's flags kept in EBP, then a target on them.
extern "C" __declspec(dllexport) void HarnessEntry(CBlurSetup *s, int flags, int slot)
{
    RwRaster *raster  = RwRasterCreate(640, 480, 32, 0x85);
    RwRaster *zRaster = RwRasterCreate(640, 480, 32, flags);
    *(int *)((char *)g_rasterSlots + slot) = (int)s + 0x890;
    s->m_target.CreateFromRasters(raster, zRaster);
    s->m_target.m_90 = 1.0f;
}
