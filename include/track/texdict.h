// Texture dictionaries: named textures searched with _stricmp. CTexDict::Find (0x0002DDF0) is
// defined in src/track/track_006.cpp and has 64 callers across render, HUD and front end.
// Moved out of include/hud/hudwidget.h (header consolidation). It belongs in a render/texture
// header once the render code owns one; CTexture is probably RenderWare's RwTexture.
#ifndef TRACK_TEXDICT_H
#define TRACK_TEXDICT_H

struct D3DPalette;

struct CTexture
{
    char        pad[0x14];
    D3DPalette *palette;                // 0x14
    char  pad18[0x48 - 0x18];
    char  name[32];                     // 0x48
};

struct CTexDict
{
    char      pad[8];
    int       count;                    // 0x08
    struct Entry { int a, b; CTexture *tex; int c; } *entries; // 0x0C

    CTexture *Find(const char *name);   // 0x0002DDF0 (this=ESI, ret 4)
};

#endif
