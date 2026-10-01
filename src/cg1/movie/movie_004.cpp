// CPackedTexture fix-up and size, config/tu_split.csv tu 555.
#include "cg1/packedtexture.h"

// FUNCTION: 0x001c8e20  (NONMATCHING: register swap only; the game keeps the slot pointer in ESI and the surface in EDX, the harness the reverse. this=ECX needs the harness pin)
void CPackedTexture::Fixup()
{
    Register(this);
    if (m_numSurfaces > 0) {
        for (int i = 0; i < m_numSurfaces; i++) {
            m_surfaces[i] = (D3DSurface *)((DWORD)m_surfaces[i] + (DWORD)this);
            m_surfaces[i]->Register(this);
        }
    }
}

// FUNCTION: 0x001c8e90
int CPackedTexture::GetMipChainSize()
{
    int total  = 0;
    int levels = m_mipLevels;
    for (int level = 0; level < levels; level++) {
        int w = m_width >> level;
        int h = m_height >> level;
        if (w == 0)
            w = 1;
        if (h == 0)
            h = 1;
        int size;
        if (m_format == D3DFMT_P8) {
            size = h * w;
        } else {
            int shift = (m_format != D3DFMT_DXT1) + 3;  // 8 or 16 bytes per 4x4 block
            w >>= 2;
            h >>= 2;
            if (w == 0)
                w = 1;
            if (h == 0)
                h = 1;
            size = (h * w) << shift;
        }
        total += size;
    }
    return total;
}

// FUNCTION: 0x001c8f20
// Bytes from the header to the end of the data (the palette follows the last surface).
int CPackedTexture::GetDataSize()
{
    int size = -(int)((DWORD)this & 0x7FFFFFFF);
    if (m_numSurfaces > 0) {
        int paletteSize = (m_paletteBits == 4) ? 16 : 256;
        size += m_surfaces[m_numSurfaces - 1]->Data + paletteSize * 4;
    } else {
        size += GetMipChainSize() + Data;
    }
    return size;
}
