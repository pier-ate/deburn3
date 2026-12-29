// Harness driver for src/cg1/render2d/rendertarget.cpp.
#include "cg1/rendertarget.h"
#include "cg1/movie/rwstub.h"

struct CTargetSize { int width, height, depth; };
struct CTargetSet
{
    CRenderTarget m_a;                  // +0x000 (+0x310 in the game)
    CRenderTarget m_b;
    CRenderTarget m_c;
};

// 0x2ECC0: three targets, sizes from a descriptor, each followed by m_lodScale = 1.
extern "C" __declspec(dllexport) void HarnessEntry(CTargetSize *size, CTargetSet *set)
{
    set->m_a.Create(size->width, size->height, size->depth);
    set->m_a.m_lodScale = 1.0f;
    set->m_b.Create(0, 0, 0);
    set->m_b.m_lodScale = 1.0f;
    set->m_c.Create(0, 0, 0);
    set->m_c.m_lodScale = 1.0f;
}

// ---- the driver of movie_002.cpp until q2x (tools/filemerge.py) ----
struct CBlurSetup
{
    char          m_pad[0x8F0];
    CRenderTarget m_target;             // +0x8F0
};
int *g_rasterSlots;                     // 0x759288

// 0x3D39C: two 640x480x32 rasters, the second's flags kept in EBP, then a target on them.
extern "C" __declspec(dllexport) void HarnessEntry_movie_002(CBlurSetup *s, int flags, int slot)
{
    RwRaster *raster  = RwRasterCreate(640, 480, 32, 0x85);
    RwRaster *zRaster = RwRasterCreate(640, 480, 32, flags);
    *(int *)((char *)g_rasterSlots + slot) = (int)s + 0x890;
    s->m_target.CreateFromRasters(raster, zRaster);
    s->m_target.m_lodScale = 1.0f;
}
