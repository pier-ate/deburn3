// Stand-ins for the cg1 2D library (render2d_006, 0x1C57C0-0x1C8690), shared by render drivers.
// Copied from harness/render/render_026.drv.cpp: shaped so LTCG gives Draw2DRects the game's
// convention (corners in EAX, colour in ECX passed straight on to PackColour, the rest pushed).
#include "cg1/twod.h"

C2DTexture  *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture  *g_2dBoundTexture;
D3DPalette  *g_2dLastPalette;

// h16b: opaque (the game's 0x34DE60 calls BlockOnTime etc.): as a leaf it left XMM0 alive across the call.
void (*volatile g_2dPaletteHook)(unsigned long);
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_2dLastPalette = palette;
    g_2dPaletteHook(stage);
}
void *g_keep2dSetPalette = (void *)&D3DDevice_SetPalette;   // address taken: standard __stdcall

// The real Flush2D calls RenderWare (cdecl), so it clobbers EAX/ECX/EDX: call through a pointer.
void (*g_2dFlushHook)();
// esc676: Flush2D = the real render2d_006.cpp body (r2d6 case file).

struct C2DVertex { float x, y, z; unsigned colour; float u, v; };
C2DVertex g_2dVerts[256];               // 0x00752F78
extern int g_2dModeB;                    // 0x004A1B60
extern int g_2dPrim;                     // 0x004A1AD0
float     g_2dColourScale = 255.0f;

unsigned PackColour(const C2DColour *c)                 // 0x1C6920 (colour in ECX)
{
    int a = (int)(c->a * g_2dColourScale);
    int r = (int)(c->r * g_2dColourScale);
    int g = (int)(c->g * g_2dColourScale);
    int b = (int)(c->b * g_2dColourScale);
    return (((((a << 8) | r) << 8) | g) << 8) | b;
}

// esc676: Set2DPrimitive = the real render2d_006.cpp body (r2d6 case file).

// esc100: the game's declaration order (colour=ECX via PackColour, origin, corners=EAX, count, uvs).
// esc676: Draw2DRects = the real render2d_006.cpp body (r2d6 case file).

S2dScratch g_2dScratch;                 // 0x0049FAD0 corners[508], 0x004A0AB0 uvs[508]
