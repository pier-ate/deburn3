// Harness driver for src/cg1/movie/movie_003.cpp.
#include <string.h>
// The real d3d8ltcg.lib (CIL, joins LTCG) instead of d3dstub.h stand-ins (esc15); xboxkrnl for its kernel
// imports, /FORCE:UNRESOLVED for the four CRT/XAPI symbols (XMemAlloc, XMemFree, sprintf, _vsnprintf) it also wants.
// HARNESS-LINK: d3d8ltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include "cg1/packedtexture.h"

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
