// Harness driver for src/render/hudbar.cpp.
#include "render/hudbar.h"
#include "hud/hudwidget.h"
#include "common/pin.h"                // ASM_OPAQUE (esc41, R6d)

// Stand-ins for the 2D library (other TU) and D3D.
C2DTexture  *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture  *g_2dBoundTexture;
C2DTexture  *g_hudBarTexture;
D3DPalette  *g_lastPalette;
int          g_sink;

extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_lastPalette = palette;
    (void)stage;
}
void *g_keepSetPalette = (void *)&D3DDevice_SetPalette;   // address taken: standard __stdcall

// The real Flush2D calls RenderWare (cdecl), so it clobbers EAX/ECX/EDX: call through a pointer.
void (*g_flushHook)();
// esc676: Flush2D = the real batch2d.cpp body (r2d6 case file).

// Stand-ins shaped like the 2D library so LTCG picks the original conventions for Draw2DRects
// (0x1C7430: corners in EAX, colour in ECX passed straight on to PackColour, the rest on the stack).
struct C2DVertex { float x, y, z; unsigned colour; float u, v; };
C2DVertex g_2dVerts[256];               // 0x00752F78
extern int g_2dScissorMode;                    // 0x004A1B60
extern int g_2dPrim;                     // 0x004A1AD0
float     g_colourScale = 255.0f;

unsigned PackColour(const C2DColour *c)                 // 0x1C6920 (colour in ECX)
{ ASM_OPAQUE();
    int a = (int)(c->a * g_colourScale);
    int r = (int)(c->r * g_colourScale);
    int g = (int)(c->g * g_colourScale);
    int b = (int)(c->b * g_colourScale);
    return (((((a << 8) | r) << 8) | g) << 8) | b;
}

// esc676: Set2DPrimitive = the real batch2d.cpp body (r2d6 case file).

// esc100: the game's declaration order (colour=ECX via PackColour, origin, corners=EAX, count, uvs).
// esc676: Draw2DRects = the real batch2d.cpp body (r2d6 case file).

CHudSprite  g_bar;
CVec2       g_ends[4];              // 0x4080D0.. pairs passed in ECX/EDX
CVec2       g_out;

extern "C" __declspec(dllexport) void HarnessEntry(const float *fill, float t)
{
    g_bar.draw = DrawSplitBar;          // installed as a callback (0x4F206)
    g_bar.draw(&g_bar, (void *)fill);

    // 0xDB7C4/0xDB831/0xDBB81/0xDBC01: ECX/EDX are global points, t is computed in XMM, the
    // result is copied to a local that is used after a join.
    CVec2 p;
    if (t < 0.5f)
        p = Lerp(g_ends[0], g_ends[1], t * 2.0f);
    else if (t < 0.75f)
        p = Lerp(g_ends[2], g_ends[3], (t - 0.5f) / 0.25f);
    else
        p = g_ends[3];
    g_out = p;
}
