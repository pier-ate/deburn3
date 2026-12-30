// Harness driver for src/cg1/render2d/packedtexture.cpp.
#include <string.h>
// esc15: the real d3d8ltcg.lib instead of d3dstub.h (CIL, joins LTCG).
// HARNESS-LINK: d3d8ltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include "cg1/packedtexture.h"
#include "common/pin.h"

// The game passes `this` in ECX at all 9 call sites; pinning reproduces that register choice.
typedef void (CPackedTexture::*FixupFn)();
PIN_METHOD(CPackedTexture, Fixup, FixupFn);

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

// More Fixup callers shaped like the game's (9 sites): a model's four texture slots
// (0x188880, offsets then fix-up, tail call on the last) and a dictionary loop (0x1474B).
struct CModelTextures { char m_pad[0x98]; CPackedTexture *m_tex[4]; };
static inline void FixSlot(CModelTextures *m, int i)
{
    if (m->m_tex[i]) {
        m->m_tex[i] = (CPackedTexture *)((char *)m->m_tex[i] + (int)m);
        m->m_tex[i]->Fixup();
    }
}
extern "C" __declspec(dllexport) void HarnessFixModel(CModelTextures *m)
{
    FixSlot(m, 0);
    FixSlot(m, 1);
    FixSlot(m, 2);
    FixSlot(m, 3);
}
struct CTexEntry { int a, b; CPackedTexture *tex; int c; };
struct CTexDict { int m_0, m_4, m_count; CTexEntry *m_entries; };
extern "C" __declspec(dllexport) void HarnessFixDict(CTexDict *d)
{
    for (int i = 0; i < d->m_count; i++)
        d->m_entries[i].tex->Fixup();
}

// ---- the driver of movie_003.cpp until q2x (tools/filemerge.py) ----

