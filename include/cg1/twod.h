// The 2D drawing library: coloured and textured rectangles, strips and triangles for the front end and the HUD, gathered
// into batches of vertices with one texture. Code: src/cg1/render2d/batch2d.cpp.
#ifndef CG1_TWOD_H
#define CG1_TWOD_H

#include "core/vec2.h"
#include "track/texdict.h"              // CGtTexture (palette at +0x14)

// D3D8 (XDK 5849, d3d8ltcg.lib): IDirect3DDevice8::SetPalette.
#ifndef _D3D8_H_          // <D3D8.h> declares it identically (returns void); don't redeclare
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette);   // 0x0034DE60
#endif

// The textures the 2D library binds are the texture dictionaries' CGtTexture.
typedef CGtTexture C2DTexture;

// A colour, each part 0 to 1.
struct C2DColour
{
    float r, g, b, a;
};

// The 2D library's shared scratch arrays for rectangle corners and UVs (508 each). Must stay one object, as in the
// game (0x4E960, 0x1C1CB0, 0x1C28E0).
struct S2dScratch
{
#ifdef TWOD_PLAIN_SCRATCH               // batch2d.cpp, which defines it: plain numbers. CVec2 has a constructor, and with one the object lies elsewhere in memory
    float corners[508][2];              // 0x0000
    float uvs[508][2];                  // 0x0FE0
#else
    CVec2 corners[508];                 // 0x0000
    CVec2 uvs[508];                     // 0x0FE0
#endif
};
extern S2dScratch g_2dScratch;          // 0x0049FAD0
#define g_2dCorners (g_2dScratch.corners)
#define g_2dUVs     (g_2dScratch.uvs)
extern C2DTexture  *g_2dTexture;        // 0x004A1B78, texture of the batch being built
extern unsigned int g_2dBatchCount;     // 0x004A1B9C, vertices queued
extern bool g_2dZTest;                // 0x004A1B98, the z test (render state 0x8F, D3DRS_ZENABLE) for what is drawn next (state2d.cpp)
extern C2DTexture  *g_2dBoundTexture;   // 0x0075DB70
extern float        g_2dTextSlant;      // 0x00752F70 (slant factor of the glyph quads, FeTextRectsA; 0.6, set at start-up in cg1/audio/soundbank.cpp)
extern CVec2        g_2dZero;           // 0x004A42C0 (zero origin of the textured sprite draw)

extern unsigned     g_2dVSConst[8];     // 0x004A1AE0, vertex shader constants 94 and 95 of the 2D shader
#define g_2dDepth (*(CVec2 *)&g_2dVSConst[6])       // 0x004A1AF8, z and w of all vertices (Set2DDepth); the depth on the screen is z / w
void Set2DTextureOutOfLine(C2DTexture *tex);                        // 0x001C6AF0 (tex=ESI)
void Set2DDepth(float x, float y);                              // 0x001C8650

void Set2DTextureOutOfLine(C2DTexture *tex);                        // 0x001C6AF0 (tex=ESI)
void Set2DDepth(float x, float y);                              // 0x001C8650
void Flush2D();                                                     // 0x001C69C0
// 0x001C7430: count axis-aligned rectangles, corners corners[2i]/[2i+1], offset by origin.
// For this and the next two functions: colour=ECX, the corners=EAX, origin/count/uvs on the stack. Must keep the order of the
// parameters, which every caller depends on.
void Draw2DRects(const C2DColour *colour, const CVec2 *origin, const CVec2 *corners, int count,
                 const CVec2 *uvs);                                                   // 0x001C7430
struct CVec4;
void Draw2DTexturedStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count,
                         const CVec2 *uvs);                                           // 0x001C7710
void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count);   // 0x001C7C90, without a texture

// Makes `tex` the texture of the shapes drawn next; draws the batch gathered so far if it had another one.
// Set2DTextureOutOfLine (0x001C6AF0) is the same as a function that is called.
inline void Set2DTexture(C2DTexture *tex)
{
    if (tex != g_2dTexture) {
        if (g_2dBatchCount > 0)
            Flush2D();
        if (tex->palette)
            D3DDevice_SetPalette(0, tex->palette);
        g_2dBoundTexture = tex;
        g_2dTexture = tex;
    }
}

struct CFeHeapLayer;
struct CSpriteView;
struct CVec4;
void Set2DPrimitive(int prim);                                       // 0x001C6A20 (prim=ESI)
void Set2DTextureAddress(int index);                                        // 0x001C8470 (index=ESI)
void Set2DTextureFilter(int index);                                        // 0x001C83D0 (index=ESI)
unsigned Apply2DPoolFlags(CFeHeapLayer *rec, unsigned prev);        // 0x001C6320 (rec=EDI, prev=EDX)
unsigned Pack2DColour(const CVec4 *c);                              // 0x001C6920 (c=ECX)
// 0x001C6660: totalSize=ECX, nodeCount=EDX, the rest on the stack (ret 0x10). Must keep nodeCount as
// the first parameter and must not be __fastcall: the callers (0x15C85, 0x52849, 0x63062) set up totalSize first.
void __stdcall InitSpriteView(int nodeCount, int totalSize, CSpriteView *view, int numPools, int frameCount,
                              void *mem);

void Draw2DTriangles(const CVec4 *colour, int tris, const CVec2 *origin, const CVec2 *pts, const CVec2 *uvs);   // 0x001C81C0 (tris=EAX, colour=ECX)

// g_2dScissorMode (cg1/render2d/batch2d.cpp), what Set2DScissor made of its rectangle.
enum E2DScissorMode
{
    SCISSORMODE_OFF     = 0,
    SCISSORMODE_SET     = 1,            // only what lies in the rectangle is drawn
    SCISSORMODE_NOTHING = 2             // no part of it is on the screen, so nothing is drawn
};

void Set2DMode(int mode);                                          // 0x001C82E0 (mode=ESI)

// 0x001C7960 (points=EAX; origin, count, uvs, colours on the stack): strip with a uv and a colour per point.
// `origin` is the single offset vector added to every point.
void Draw2DColouredVerts(const CVec2 *origin, const CVec2 *points, int count, const CVec2 *uvs, const CVec4 *colours);

// 0x001BF760: resets the RenderWare Xbox render/stage states to the 2D library defaults.
void Reset2DRenderState();

#endif
