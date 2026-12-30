// A D3D texture header followed by the headers of its sub-surfaces, with all the pixel data in
// one contiguous block after it. Stored with offsets instead of pointers: Fixup (0x1C8E20) turns
// them into live addresses, Unfixup (0x1C8DA0) turns them back; GetDataSize (0x1C8F20) measures
// the block. Used after loading (0x1474B, 0x310FE, 0x188893 to 0x1888DB, 0x19B569) and by CCarSlots::Set (0x62E8C to 0x62EB5),
// which copies a car's texture to another place. A car's texture has its paints, palettes of the same picture, in place of the surfaces.
#ifndef CG1_PACKEDTEXTURE_H
#define CG1_PACKEDTEXTURE_H

#include <xtl.h>

// A texture as the game's files hold it. The same object as CGtTexture (track/texdict.h), which has its name.
struct CPackedTexture : public D3DTexture
{
    void Fixup();                       // 0x1C8E20 (this=ECX)
    void Unfixup();                     // 0x1C8DA0 (this=EDI)
    int  GetMipChainSize();             // 0x1C8E90 (this=ECX)
    int  GetDataSize();                 // 0x1C8F20 (this=EDI)

    D3DSurface   *m_surfaces[8];        // +0x14, offsets from `this` while packed
    D3DFORMAT     m_format;             // +0x34 (D3DFMT_P8 = 0x0B, D3DFMT_DXT1 = 0x0C, ...)
    int           m_width;              // +0x38
    int           m_height;             // +0x3C
    int           m_paletteBits;        // +0x40 (4: 16-entry palette, else 256)
    char          m_pad44[4];
    char          m_name[0x20];         // +0x48
    unsigned char m_mipLevels;          // +0x68
    unsigned char m_numSurfaces;        // +0x69
};

#endif
