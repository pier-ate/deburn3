// Harness driver for src/render/render_026.cpp.
#include "render/hudbar.h"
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
void Flush2D()
{
    g_flushHook();
    g_2dBatchCount = 0;
}

// Stand-ins shaped like the 2D library so LTCG picks the original conventions for Draw2DRects
// (0x1C7430: corners in EAX, colour in ECX passed straight on to PackColour, the rest on the stack).
struct C2DVertex { float x, y, z; unsigned colour; float u, v; };
C2DVertex g_2dVerts[256];               // 0x00752F78
int       g_2dState;                    // 0x004A1B60
int       g_2dPrim;                     // 0x004A1AD0
float     g_colourScale = 255.0f;

unsigned PackColour(const C2DColour *c)                 // 0x1C6920 (colour in ECX)
{ ASM_OPAQUE();
    int a = (int)(c->a * g_colourScale);
    int r = (int)(c->r * g_colourScale);
    int g = (int)(c->g * g_colourScale);
    int b = (int)(c->b * g_colourScale);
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
    if (g_2dState == 2)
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

CHudElement g_bar;
CVec2       g_ends[4];              // 0x4080D0.. pairs passed in ECX/EDX
CVec2       g_out;

extern "C" __declspec(dllexport) void HarnessEntry(const float *fill, float t)
{
    g_bar.m_draw = DrawSplitBar;    // installed as a callback (0x4F206)
    g_bar.m_draw(&g_bar, fill);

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
