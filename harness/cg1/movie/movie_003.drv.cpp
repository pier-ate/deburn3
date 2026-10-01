// Harness driver for src/cg1/movie/movie_003.cpp.
#include <string.h>
#include "cg1/movie/d3dstub.h"

// 0x62E8C: measure, un-fix, copy, re-fix both copies.
extern "C" __declspec(dllexport) int HarnessEntry(CPackedTexture *tex, CPackedTexture *dst, int n)
{
    int size = tex->GetDataSize();
    tex->Unfixup();
    memcpy(dst, tex, size);
    tex->Fixup();
    dst->Fixup();
    return n / dst->m_numSurfaces;
}
