// Texture dictionaries: named textures searched with _stricmp. CTexDict::Find (0x0002DDF0) is
// defined in src/track/texdict.cpp; render, HUD and front end all use it. CGtTexture is the game's own packed texture, not
// RenderWare's RwTexture.
#ifndef TRACK_TEXDICT_H
#define TRACK_TEXDICT_H

struct D3DPalette;

// A texture as Direct3D takes it (the first 0x14 bytes are a D3DTexture), with its name. `class` and the name are the original's: the
// order of CB3HUDComponent's textures in memory follows from both.
class CGtTexture
{
public:
    char        pad[0x14];
    D3DPalette *palette;                // 0x14 the first of its colours (CPackedTexture::m_surfaces)
    char  pad18[0x38 - 0x18];
    int   width;                        // 0x38 in pixels
    int   height;                       // 0x3C
    char  pad40[0x48 - 0x40];
    char  name[32];                     // 0x48
    unsigned char mipLevels;            // 0x68
    unsigned char numSurfaces;          // 0x69 its colours or frames (CPackedTexture, cg1/packedtexture.h, is the same object)
};

// The textures of one file, for example the HUD's (g_hudTextures). The dictionary is the file itself in memory, so its textures are gone
// when that memory is given back.
struct CTexDict
{
    char      pad[8];
    int       count;                    // 0x08
    struct Entry { int a, b; CGtTexture *tex; int c; } *entries; // 0x0C (Find reads only tex; what a, b and c are is not known)

    CGtTexture *Find(const char *name);   // 0x0002DDF0 (this=ESI, ret 4)
};

#endif
