// CPackedTexture un-fix-up, config/tu_split.csv tu 554.
#include "cg1/packedtexture.h"

// Wait for the GPU to finish with a resource before its header is rewritten.
static inline void WaitForResource(D3DResource *res)
{
    res->BlockUntilNotBusy();
    res->IsBusy();
}

// FUNCTION: 0x001c8da0  (NONMATCHING: callee conventions only. The game passes the resource to the d3d8ltcg functions 0x351B50/0x34C970 in ECX; the harness stand-ins get EAX, which shifts EBX to EBP and the frame. Body order matches)
// Address -> offset: the inverse of Fixup (0x1C8E20), before the block is copied elsewhere.
void CPackedTexture::Unfixup()
{
    WaitForResource(this);
    int offset     = -(int)this;
    int dataOffset = -(int)((DWORD)this & 0x7FFFFFFF);
    if (m_numSurfaces > 0) {
        for (int i = 0; i < m_numSurfaces; i++) {
            WaitForResource(m_surfaces[i]);
            m_surfaces[i]->Data += dataOffset;
            m_surfaces[i] = (D3DSurface *)((DWORD)m_surfaces[i] + offset);
        }
    }
    Data += dataOffset;
}
