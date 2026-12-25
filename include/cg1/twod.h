// 2D/UI rendering library (0x1BF760-0x1C8A60): the parts used inline by game code. Owned by
// src/cg1/render2d/render2d_006.cpp (config/tu_split.csv tu 548, 0x1C57C0-0x1C8690), which holds
// Flush2D, Draw2DRects and the out-of-line copy of Set2DTexture (0x1C6AF0). Was
// include/render/twod.h; the HUD's texture binding (HudSetTexture, g_hudBoundTexture,
// g_hudBatchCount, g_d3dTexture, HudFlushBatch in hud/hudwidget.h) was this same code.
#ifndef CG1_TWOD_H
#define CG1_TWOD_H

#include "core/vec2.h"
#include "track/texdict.h"              // CTexture (palette at +0x14)

// D3D8 (XDK 5849, d3d8ltcg.lib): IDirect3DDevice8::SetPalette.
#ifndef _D3D8_H_          // <D3D8.h> declares it identically (returns void); don't redeclare
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette);   // 0x0034DE60
#endif

// The textures the 2D library binds are the texture dictionaries' CTexture.
typedef CTexture C2DTexture;

struct C2DColour
{
    float r, g, b, a;
};

// The 2D library's shared scratch arrays for rectangle corners and UVs (508 each). They are ONE object in the game:
// a corner store and a UV load may alias, and UV addresses are derived from the corners' (+0xFE0)
// (h9d: 0x4E960 173 -> 8, 0x1C1CB0 169 -> 8, 0x1C28E0 17 -> MATCH).
struct S2dScratch
{
    CVec2 corners[508];                 // 0x0000
    CVec2 uvs[508];                     // 0x0FE0
};
extern S2dScratch g_2dScratch;          // 0x0049FAD0
#define g_2dCorners (g_2dScratch.corners)
#define g_2dUVs     (g_2dScratch.uvs)
extern C2DTexture  *g_2dTexture;        // 0x004A1B78, texture of the batch being built
extern unsigned int g_2dBatchCount;     // 0x004A1B9C, vertices queued
extern bool g_2dState8F;                // 0x004A1B98, RenderWare render-state 0x8F mirror (render2d_007.cpp)
extern C2DTexture  *g_2dBoundTexture;   // 0x0075DB70
extern float        g_2dTextSlant;      // 0x00752F70 (slant factor of the glyph quads, FeTextRectsA; 0.0 in the image)
extern CVec2        g_2dZero;           // 0x004A42C0 (zero origin of the textured sprite draw)

extern unsigned     g_2dVSConst[8];     // 0x004A1AE0, vertex shader constants 94 and 95 of the 2D shader
#define g_2dTexelBias (*(CVec2 *)&g_2dVSConst[6])       // 0x004A1AF8, UV bias added to the rectangles (Set2DTexelBias, 0x001C8650) (b6x)
void Set2DTextureOutOfLine(C2DTexture *tex);                        // 0x001C6AF0 (tex=ESI)
void Set2DTexelBias(float x, float y);                              // 0x001C8650

void Set2DTextureOutOfLine(C2DTexture *tex);                        // 0x001C6AF0 (tex=ESI)
void Set2DTexelBias(float x, float y);                              // 0x001C8650
void Flush2D();                                                     // 0x001C69C0
// 0x001C7430: count axis-aligned rectangles, corners corners[2i]/[2i+1], offset by origin.
// esc99/esc100: the REAL declaration orders of 0x1C7430, 0x1C7710 and 0x1C7C90 (every caller converted
// in esc100; the old (corners, colour, origin, ...) declarations are gone). colour=ECX (forwarded to
// Pack2DColour), the corners=EAX, origin/count/uvs on the stack. The declaration order shows in every
// caller (R9): the corners (EAX) are set up before the colour (ECX) when the colour is a stack local
// (game: 47/66 and 51/62 call sites `mov eax,corners` before `lea ecx,[esp+x]`).
void Draw2DRects(const C2DColour *colour, const CVec2 *origin, const CVec2 *corners, int count,
                 const CVec2 *uvs);                                                   // 0x001C7430
struct CVec4;
void Draw2DTexturedStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count,
                         const CVec2 *uvs);                                           // 0x001C7710
void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count);   // 0x001C7C90 (4/4 sites)

// 0x001C6AF0 out of line (texture in ESI).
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

// render2d_006 additions (names are placeholders)
struct CFeHeapLayer;
struct CSpriteView;
struct CVec4;
void Set2DPrimitive(int prim);                                       // 0x001C6A20 (prim=ESI)
void Set2DStateA(int index);                                        // 0x001C8470 (index=ESI)
void Set2DStateB(int index);                                        // 0x001C83D0 (index=ESI)
unsigned Apply2DPoolFlags(CFeHeapLayer *rec, unsigned prev);        // 0x001C6320 (rec=EDI, prev=EDX)
unsigned Pack2DColour(const CVec4 *c);                              // 0x001C6920 (c=ECX)
// 0x001C6660: totalSize=ECX, nodeCount=EDX, the rest on the stack (ret 0x10). An LTCG-custom function with
// nodeCount declared FIRST: every game caller (0x15C85, 0x52849, 0x63062) sets ECX (totalSize) up before EDX
// (nodeCount), and call sites set register args up right to left in declaration order; an explicit __fastcall
// (totalSize, nodeCount) sets EDX first (esc268/esc293). Never pin it.
void __stdcall InitSpriteView(int nodeCount, int totalSize, CSpriteView *view, int numPools, int layers,
                              void *mem);

void Draw2DTriangles(const CVec4 *colour, int tris, const CVec2 *origin, const CVec2 *pts, const CVec2 *uvs);   // 0x001C81C0 (tris=EAX, colour=ECX)

void Set2DMode(int mode);                                          // 0x001C82E0 (mode=ESI)

// 0x001C7710 Draw2DTexturedStrip (pts=EAX, colour=ECX, origin/count/uvs on the stack; p249_cg1, placeholder
// name) and 0x001C7C90 Draw2DStrip (the untextured strip): declared above in the game's order.

// 0x001C7960 (points=EAX; origin, count, uvs, colours on the stack): strip with a uv and a colour per point.
// `origin` is the single offset vector added to every point. LTCG passes the second parameter (points) in EAX.
void Draw2DColouredVerts(const CVec2 *origin, const CVec2 *points, int count, const CVec2 *uvs, const CVec4 *colours);

// 0x001BF760: resets the RenderWare Xbox render/stage states to the 2D library defaults (tail-jumps RwXbFlushRenderStates).
void Reset2DRenderState();

#endif
