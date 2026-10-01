// Harness driver for src/cg1/movie/movie_001.cpp.
#include "cg1/rendertarget.h"
#include "cg1/movie/rwstub.h"

struct CTargetSize { int width, height, depth; };
struct CTargetSet
{
    CRenderTarget m_a;                  // +0x000 (+0x310 in the game)
    CRenderTarget m_b;
    CRenderTarget m_c;
};

// 0x2ECC0: three targets, sizes from a descriptor, each followed by m_90 = 1.
extern "C" __declspec(dllexport) void HarnessEntry(CTargetSize *size, CTargetSet *set)
{
    set->m_a.Create(size->width, size->height, size->depth);
    set->m_a.m_90 = 1.0f;
    set->m_b.Create(0, 0, 0);
    set->m_b.m_90 = 1.0f;
    set->m_c.Create(0, 0, 0);
    set->m_c.m_90 = 1.0f;
}
