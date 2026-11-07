// Stand-ins for the cg1 2D library (render2d_006, 0x1C57C0-0x1C8690), shared by render drivers.
// Copied from harness/render/render_026.drv.cpp: shaped so LTCG gives Draw2DRects the game's
// convention (corners in EAX, colour in ECX passed straight on to PackColour, the rest pushed).
#include "cg1/twod.h"

C2DTexture  *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture  *g_2dBoundTexture;
D3DPalette  *g_2dLastPalette;

extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_2dLastPalette = palette;
    (void)stage;
}
void *g_keep2dSetPalette = (void *)&D3DDevice_SetPalette;   // address taken: standard __stdcall

// The real Flush2D calls RenderWare (cdecl), so it clobbers EAX/ECX/EDX: call through a pointer.
void (*g_2dFlushHook)();
void Flush2D()
{
    g_2dFlushHook();
    g_2dBatchCount = 0;
}

struct C2DVertex { float x, y, z; unsigned colour; float u, v; };
C2DVertex g_2dVerts[256];               // 0x00752F78
int       g_2dModeB;                    // 0x004A1B60
int       g_2dPrim;                     // 0x004A1AD0
float     g_2dColourScale = 255.0f;

unsigned PackColour(const C2DColour *c)                 // 0x1C6920 (colour in ECX)
{
    int a = (int)(c->a * g_2dColourScale);
    int r = (int)(c->r * g_2dColourScale);
    int g = (int)(c->g * g_2dColourScale);
    int b = (int)(c->b * g_2dColourScale);
    return (((((a << 8) | r) << 8) | g) << 8) | b;
}

void Set2DPrimitive(int prim)                           // 0x1C6A20 (prim in ESI)
{
    if (prim != g_2dPrim) {
        if (g_2dBatchCount > 0)
            Flush2D();
        g_2dPrim = prim;
    }
}

// esc100: the game's declaration order (colour=ECX via PackColour, origin, corners=EAX, count, uvs).
void Draw2DRects(const C2DColour *colour, const CVec2 *origin, const CVec2 *corners, int count,
                 const CVec2 *uvs)
{
    if (g_2dModeB == 2)
        return;
    unsigned argb = PackColour(colour);
    Set2DPrimitive(0);
    while (count > 0) {
        int room = (int)(256 - g_2dBatchCount) >> 2;
        int n = (unsigned)count > (unsigned)room ? room : count;
        if (n <= 0) {
            Flush2D();
            n = (unsigned)count > 64u ? 64 : count;
        }
        count -= n;
        C2DVertex *v = &g_2dVerts[g_2dBatchCount];
        g_2dBatchCount += n * 4;
        for (; n > 0; n--, corners += 2, uvs += 2, v += 4) {
            v[0].x = origin->x + corners[0].x; v[0].y = origin->y + corners[0].y;
            v[0].colour = argb; v[0].u = uvs[0].x; v[0].v = uvs[0].y;
            v[1].x = origin->x + corners[1].x; v[1].y = origin->y + corners[0].y;
            v[1].colour = argb; v[1].u = uvs[1].x; v[1].v = uvs[0].y;
            v[2].x = origin->x + corners[1].x; v[2].y = origin->y + corners[1].y;
            v[2].colour = argb; v[2].u = uvs[1].x; v[2].v = uvs[1].y;
            v[3].x = origin->x + corners[0].x; v[3].y = origin->y + corners[1].y;
            v[3].colour = argb; v[3].u = uvs[0].x; v[3].v = uvs[1].y;
        }
    }
}

CVec2 g_2dCorners[508];                 // 0x0049FAD0
CVec2 g_2dUVs[508];                     // 0x004A0AB0
