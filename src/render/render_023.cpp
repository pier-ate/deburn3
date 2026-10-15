// render_023 (config/tu_split.csv tu 86, 0x45EE0-0x48090, .CRT$XCU segment 80).
// Full-screen blur passes drawn from the frame-end path (0x1AE68E calls 0x461C0 with the blur
// parameters in EAX, then 0x474D0): four screen-aligned quads sampling the back buffer.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include <xtl.h>
#include "rw/rwcore.h"
#include "render/graphicsmgr.h"
#include "core/maths.h"

// FUNCTION: 0x00045ee0
// States for the blur quads: opaque, no z, no culling, all four stages clamped, pre-transformed
// vertices with four texture coordinate sets.
void SetScreenBlurStates()
{
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_ZERO);
    RwXbSetRenderState(D3DRS_DITHERENABLE, TRUE);
    RwXbSetStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    RwXbSetStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    RwXbSetStageState(1, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    RwXbSetStageState(1, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    RwXbSetStageState(2, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    RwXbSetStageState(2, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    RwXbSetStageState(3, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    RwXbSetStageState(3, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    RwXbSetVertexShader(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX4);
    RwXbSetPixelShader(g_graphicsManager.m_screenBlurPS);
}

#include <math.h>
#include "render/water.h"
extern "C" void RwXbDrawWithState(int mode, int count, int verts, int stride);   // 0x001D7D50 (cdecl)

struct SScreenBlurVertex                // 0x34 bytes: D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX4
{
    float x, y, z, rhw;
    DWORD diffuse;
    float t[4][2];
};

static __forceinline int Mvp_GmInt(int off) { return *(int *)((char *)&g_graphicsManager + off); }

// The safe-area rectangle both passes use (gm+0x9B0/+0x9B4 x margins, +0x9B8 y margin, the viewport
// Y +0x604 and Height +0x60C as unsigned, the screen width +0x3BC).
static __forceinline void Mvp_BlurSafeRect(float r[4])
{
    r[0] = (float)Mvp_GmInt(0x9B0);
    r[1] = (float)(DWORD)Mvp_GmInt(0x604) + (float)Mvp_GmInt(0x9B8);
    r[2] = (float)Mvp_GmInt(0x3BC) - (float)Mvp_GmInt(0x9B4);
    r[3] = (float)(DWORD)Mvp_GmInt(0x60C) - (float)Mvp_GmInt(0x9B8);
}

static __forceinline void Mvp_BlurVertex(SScreenBlurVertex *v, float x, float y, DWORD diffuse)
{
    v->x = x;
    v->y = y;
    v->z = 0.0f;
    v->rhw = 1.0f;
    v->diffuse = diffuse;
}

// FUNCTION: 0x000461c0 (NONMATCHING the game fully unrolls the four taps through CVec2 temporaries copied via integer registers with the pow on x87 and a 0x184 frame; ours is a rolled loop of plain floats, 0x130 frame; tried: 1 compile of the MVP draft shape with MaxF/MinF clamps)
// First speed-blur pass (EntityMgr_Prepare 0x1AE68E, params = the view's blur block in EAX): the
// current render target (the back buffer after the view composite) -> the half-size target
// gm+0x8A8 (no depth), SetScreenBlurStates, PS gm+0x474 (average of the four taps; lerps by
// c0.a/c1.a/c2.a = 1/2, 0.66, 3/4). Taps: the scale, then pow(s, -1.25) three times; each zoomed
// rectangle is clamped to the safe area (MaxF/MinF, the game's inline-asm helpers).
// The game builds every tap through CVec2 temporaries copied via integer registers.
void DrawScreenBlur(const float *p)
{
    char *gm = (char *)&g_graphicsManager;
    float r[4];
    Mvp_BlurSafeRect(r);
    int w = Mvp_GmInt(0x4F8), h = Mvp_GmInt(0x4FC);
    DWORD diffuse = (DWORD)(int)(p[8] * 255.0f) << 24;
    float cx = p[4] * (float)w, cy = p[5] * (float)h;
    float sx = p[6], sy = p[7];
    SScreenBlurVertex v[4];
    for (int k = 0; k < 4; k++) {
        if (k) {
            sx = (float)pow((double)sx, -1.25);
            sy = (float)pow((double)sy, -1.25);
        }
        float ax = cx - (cx - r[0]) * sx, bx = cx - (cx - r[2]) * sx;
        float ay = cy - (cy - r[1]) * sy, by = cy - (cy - r[3]) * sy;
        ax = MaxF(ax, r[0]);
        ay = MaxF(ay, r[1]);
        bx = MinF(bx, r[2]);
        by = MinF(by, r[3]);
        v[0].t[k][0] = ax; v[0].t[k][1] = ay;
        v[1].t[k][0] = bx; v[1].t[k][1] = ay;
        v[2].t[k][0] = bx; v[2].t[k][1] = by;
        v[3].t[k][0] = ax; v[3].t[k][1] = by;
    }
    float hw = (float)(w / 2), hh = (float)(h / 2);
    Mvp_BlurVertex(&v[0], 0.0f, 0.0f, diffuse);
    Mvp_BlurVertex(&v[1], hw, 0.0f, diffuse);
    Mvp_BlurVertex(&v[2], hw, hh, diffuse);
    Mvp_BlurVertex(&v[3], 0.0f, hh, diffuse);
    SetScreenBlurStates();
    static const float c[3][4] = { { 0.0f, 0.25f, 0.5f, 0.5f }, { 0.0f, 0.25f, 0.5f, 0.66f },
                                   { 0.0f, 0.25f, 0.5f, 0.75f } };
    D3DDevice_SetPixelShaderConstant(0, c[0], 1);
    D3DDevice_SetPixelShaderConstant(1, c[1], 1);
    D3DDevice_SetPixelShaderConstant(2, c[2], 1);
    D3DSurface *src = D3DDevice_GetRenderTarget2();
    D3DDevice_SetRenderTarget((D3DSurface *)(gm + 0x8A8), NULL);
    for (int s = 0; s < 4; s++)
        g_rwXbStageTexture[s] = src;
    RwXbDrawWithState(8, 4, (int)v, sizeof(SScreenBlurVertex));
    D3DResource_Release(src);
}

// FUNCTION: 0x000474d0 (NONMATCHING 3000-byte body: the game builds every tap through CVec2 temporaries copied via integer registers and runs the pow on x87 with the results stored to a 0x14C frame; this is the plain-float version of the old MVP draft; tried: 1 compile of the draft shape)
// Second speed-blur pass (EntityMgr_Prepare 0x1AE693, params = the view's blur block in EDI): the
// half-size target gm+0x8A8 -> the back buffer, SRCALPHA / INVSRCALPHA, PS gm+0x478. Taps: pow(s, K)
// four times with K = pow(-1.1, 3) = -1.331, unclamped, over the 320x240 texel rectangle.
void DrawScreenBlur2(const float *p)
{
    char *gm = (char *)&g_graphicsManager;
    double k = pow((double)-1.1f, 3.0);
    DWORD diffuse = (DWORD)(int)(p[8] * 255.0f) << 24;
    float hw = (float)(Mvp_GmInt(0x4F8) / 2), hh = (float)(Mvp_GmInt(0x4FC) / 2);
    float cx = p[4] * hw, cy = p[5] * hh;
    float sx = p[6], sy = p[7];
    SScreenBlurVertex v[4];
    for (int i = 0; i < 4; i++) {
        sx = (float)pow((double)sx, k);
        sy = (float)pow((double)sy, k);
        float ax = cx - cx * sx, bx = cx - (cx - hw) * sx;
        float ay = cy - cy * sy, by = cy - (cy - hh) * sy;
        v[0].t[i][0] = ax; v[0].t[i][1] = ay;
        v[1].t[i][0] = bx; v[1].t[i][1] = ay;
        v[2].t[i][0] = bx; v[2].t[i][1] = by;
        v[3].t[i][0] = ax; v[3].t[i][1] = by;
    }
    float r[4];
    Mvp_BlurSafeRect(r);
    Mvp_BlurVertex(&v[0], r[0], r[1], diffuse);
    Mvp_BlurVertex(&v[1], r[2], r[1], diffuse);
    Mvp_BlurVertex(&v[2], r[2], r[3], diffuse);
    Mvp_BlurVertex(&v[3], r[0], r[3], diffuse);
    RwXbSetRenderState(0x3E, 0x302);            // RW cache slot 0x3E (SRCBLEND) = SRCALPHA
    RwXbSetRenderState(0x3F, 0x303);            // RW cache slot 0x3F (DESTBLEND) = INVSRCALPHA
    RwXbSetPixelShader(g_graphicsManager.m_screenBlurPS2);
    static const float c[2][4] = { { 0.0f, 0.25f, 0.5f, 0.5f }, { 0.0f, 0.25f, 0.5f, 0.75f } };
    D3DDevice_SetPixelShaderConstant(0, c[0], 1);
    D3DDevice_SetPixelShaderConstant(1, c[1], 1);
    RestoreBackBuffer(&g_graphicsManager);
    for (int s = 0; s < 4; s++)
        g_rwXbStageTexture[s] = gm + 0x8A8;
    RwXbDrawWithState(8, 4, (int)v, sizeof(SScreenBlurVertex));
    SetPlainTexturedPassStates();
}

// FeViewPassA 0x41480 and FeViewPassB 0x41EC0 (the speed blur) are in src/render/water.cpp; the notes on
// the record layout and the two passes live there (the declarations that were here are in frontend/feview.h).
