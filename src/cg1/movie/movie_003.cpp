// CPackedTexture un-fix-up, config/tu_split.csv tu 554.
#include "cg1/packedtexture.h"

// FUNCTION: 0x001c8da0
// Harness links the real d3d8ltcg.lib (esc15): LTCG gives BlockUntilNotBusy/IsBusy the resource in ECX.
// Address -> offset: the inverse of Fixup (0x1C8E20), before the block is copied elsewhere.
void CPackedTexture::Unfixup()
{
    BlockUntilNotBusy();     // wait for the GPU before the header is rewritten
    IsBusy();
    int offset     = -(int)this;
    int dataOffset = -(int)((DWORD)this & 0x7FFFFFFF);
    if (m_numSurfaces > 0) {
        for (int i = 0; i < m_numSurfaces; i++) {
            m_surfaces[i]->BlockUntilNotBusy();
            m_surfaces[i]->IsBusy();
            m_surfaces[i]->Data += dataOffset;
            m_surfaces[i] = (D3DSurface *)((DWORD)m_surfaces[i] + offset);
        }
    }
    Data += dataOffset;
}
