// 2D/UI rendering library (0x1BF760-0x1C8A60): the parts used inline by game code.
// TODO(merge): the library's own TU (0x1C6AF0 is the out-of-line copy of Set2DTexture).
#ifndef RENDER_TWOD_H
#define RENDER_TWOD_H

#include "render/vec2.h"

struct D3DPalette;

// D3D8 (XDK 5849, d3d8ltcg.lib): IDirect3DDevice8::SetPalette.
extern "C" long __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette);   // 0x0034DE60

struct C2DTexture
{
    char        m_pad[0x14];
    D3DPalette *m_palette;              // +0x14
};

struct C2DColour
{
    float r, g, b, a;
};

extern C2DTexture  *g_2dTexture;        // 0x004A1B78, texture of the batch being built
extern unsigned int g_2dBatchCount;     // 0x004A1B9C, vertices queued
extern C2DTexture  *g_2dBoundTexture;   // 0x0075DB70

void Flush2D();                                                     // 0x001C69C0
// 0x001C7430: count axis-aligned rectangles, corners corners[2i]/[2i+1], offset by origin.
void Draw2DRects(const CVec2 *corners, const C2DColour *colour, const CVec2 *origin, int count,
                 const CVec2 *uvs);

// 0x001C6AF0 out of line (texture in ESI).
inline void Set2DTexture(C2DTexture *tex)
{
    if (tex != g_2dTexture) {
        if (g_2dBatchCount > 0)
            Flush2D();
        if (tex->m_palette)
            D3DDevice_SetPalette(0, tex->m_palette);
        g_2dBoundTexture = tex;
        g_2dTexture = tex;
    }
}

#endif
