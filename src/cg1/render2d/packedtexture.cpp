// Textures stored in one block with their pixels (CPackedTexture): offsets to addresses and back, and the size.
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomconsts.h"
#include "core/consts/unitscale.h"
#include "cg1/packedtexture.h"

// FUNCTION: 0x001c8da0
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

// FUNCTION: 0x001c8e20
// Offset -> address, after the block has been loaded.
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
