// render_023 (config/tu_split.csv tu 86, 0x45EE0-0x48090, .CRT$XCU segment 80).
// Full-screen blur passes drawn from the frame-end path (0x1AE68E calls 0x461C0 with the blur
// parameters in EAX, then 0x474D0): four screen-aligned quads sampling the back buffer.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include <xtl.h>
#include "rw/rwcore.h"
#include "render/graphicsmgr.h"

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

#ifdef B3_MVP
// ---- 0x461C0 / 0x474D0: the speed blur (MVP drafts from the disassembly, mvp_loop41) ----
// Both take the view's blur parameters (g_currentView2+0x60, filled by BlurSetup 0x459C0) in a register
// (0x461C0: EAX, 0x474D0: EDI) and draw one D3DPT_QUADLIST of four XYZRHW|DIFFUSE|TEX4 vertices (0x34
// bytes) through RwXbDrawWithState 0x1D7D50. Every texture stage samples the same source with its own zoom
// about the blur centre (params +0x10/+0x14 x the screen size); the zooms are the scale (+0x18/+0x1C) raised
// again and again to a fixed power. The diffuse alpha is params+0x20 * 255.
//   0x461C0: the current render target (the back buffer, after the view composite 0x3DA90) -> the half-size
//            target gm+0x8A8 (no depth), SetScreenBlurStates 0x45EE0, PS gm+0x474 (0x3EA868: the average
//            of the four taps, lerps by c0.a/c1.a/c2.a = 1/2, 0.66, 3/4). Taps: scale, then pow(s, -1.25)
//            three times; each zoomed rectangle is clamped to the safe area. The target stays bound.
//   0x474D0: gm+0x8A8 -> the back buffer (RestoreBackBuffer 0x402C0), SRCALPHA / INVSRCALPHA, PS gm+0x478
//            (0x3EA958: lerps 1/2, 3/4; alpha = t3.a * v0.a). Taps: pow(s, K) four times with
//            K = pow(-1.1, 3) = -1.331, unclamped, over the 320x240 texel rectangle. Ends with
//            SetPlainTexturedPassStates 0x41270.
#include <math.h>
#include "render/water.h"
extern "C" void RwXbDrawWithState(int mode, int count, int verts, int stride);   // 0x001D7D50 (cdecl)

struct SScreenBlurVertex                // 0x34 bytes: D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX4
{
    float x, y, z, rhw;
    DWORD diffuse;
    float t[4][2];
};

static int Mvp_GmInt(int off) { return *(int *)((char *)&g_graphicsManager + off); }

// The safe-area rectangle both passes use (gm+0x9B0/+0x9B4 x margins, +0x9B8 y margin, the viewport
// Y +0x604 and Height +0x60C as unsigned, the screen width +0x3BC).
static void Mvp_BlurSafeRect(float r[4])
{
    r[0] = (float)Mvp_GmInt(0x9B0);
    r[1] = (float)(DWORD)Mvp_GmInt(0x604) + (float)Mvp_GmInt(0x9B8);
    r[2] = (float)Mvp_GmInt(0x3BC) - (float)Mvp_GmInt(0x9B4);
    r[3] = (float)(DWORD)Mvp_GmInt(0x60C) - (float)Mvp_GmInt(0x9B8);
}

static void Mvp_BlurVertex(SScreenBlurVertex *v, float x, float y, DWORD diffuse)
{
    v->x = x;
    v->y = y;
    v->z = 0.0f;
    v->rhw = 1.0f;
    v->diffuse = diffuse;
}

void Mvp_DrawScreenBlur_461C0(void *params)
{
    const float *p = (const float *)params;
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
        if (ax <= r[0]) ax = r[0];
        if (r[2] <= bx) bx = r[2];
        if (ay <= r[1]) ay = r[1];
        if (r[3] <= by) by = r[3];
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

void Mvp_DrawScreenBlur2_474D0(void *params)
{
    const float *p = (const float *)params;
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

// ---- 0x41480 / 0x41EC0: the per-frame speed blur (FeViewPassA/B; MVP drafts from the disassembly, mvp_loop41) ----
// FeViewDrawPasses 0x42AD0 runs them on frames where BlurSetup gives no zoom blur (the race, every frame).
// The record is g_currentView2 (0x4D6340 in the race): +0x00/+0x04 mask centre (0.5), +0x08/+0x0C mask size
// (~0.45), +0x10/+0x14 tap scale (0.985), +0x1C strength (1.0 in the race), +0x30 a byte that selects a
// one-quad variant (0 in the race; not drafted: both passes return), +0x40 the mask texture.
// Each pass draws two quads (top and bottom halves of the screen, split at the middle line), four taps
// shifted inward horizontally (and vertically at the outer edge), so the picture is smeared towards the
// centre more the nearer a pixel is to the screen edge.
//   A (rec in EBX): the current target -> gm+0x8A8 (320x240), SetWaterBlurPassStates 0x40F90, PS gm+0x474
//     (average of the taps; c0..c2 as 0x461C0), diffuse = strength<<24 | 0xFFFFFF. Taps 3/6/9 x rec+0x10 px
//     (the third vertical tap reuses 9 x rec+0x10, as the original does), shifted by 0.05*W*(rec+0 - 0.5).
//   B (rec in ESI): gm+0x8A8 -> the back buffer, ALPHABLEND on, SRCALPHA / INVSRCALPHA, PS gm+0x478
//     (rgb = taps, alpha = t3.a * v0.a): stages 0-2 = gm+0x8A8 with taps 6/12/18 x rec+0x10 texels plus
//     0.53125 (the D3D constant 0x35BEE0), stage 3 = the mask rec+0x40 in normalised coordinates
//     (u = 0.5 + (x - rec+0) / (2.5 * rec+8); v = 0.5 on the top quad and the middle line, 0.5 + (1 - rec+4)
//     / (2.5 * rec+0xC) on the bottom edge, as the original computes it). Ends with SetPlainTexturedPassStates.
struct CFeViewRecord;
void FeViewPassA(CFeViewRecord *rec);
void FeViewPassB(CFeViewRecord *rec);

static void Mvp_BlurTaps(SScreenBlurVertex *v, int k, float u, float vv)
{
    v->t[k][0] = u;
    v->t[k][1] = vv;
}

void FeViewPassA(CFeViewRecord *recp)
{
    const float *rec = (const float *)recp;
    char *gm = (char *)&g_graphicsManager;
    if (*((const unsigned char *)recp + 0x30))
        return;                                     // the one-quad variant (not used in the race)
    int w2 = Mvp_GmInt(0x4F8) / 2, h2 = Mvp_GmInt(0x4FC) / 2;
    float o1 = rec[4] * 3.0f, o3 = o1 * 3.0f, o2 = o1 * 2.0f;
    float p1 = (float)h2 / (float)w2 * rec[5] * 3.0f, p2 = p1 * 2.0f;
    float r[4];
    Mvp_BlurSafeRect(r);                            // x0 y0 x1 y1
    float ymid = (r[3] - r[1]) * 0.5f + (float)Mvp_GmInt(0x9B8);
    float sw = (float)Mvp_GmInt(0x3BC);
    float dx = 0.0f - (sw * 0.5f - sw * rec[0]) * 0.05f;
    DWORD diffuse = ((DWORD)(int)(rec[7] * 255.0f) << 24) | 0xFFFFFF;
    float lx[4] = { r[0] + dx, r[0] + dx + o1, r[0] + dx + o2, r[0] + dx + o3 };
    float rx[4] = { r[2] + dx, r[2] - o1 + dx, r[2] - o2 + dx, r[2] - o3 + dx };
    float ty[4] = { r[1], r[1] + p1, r[1] + p2, r[1] + o3 };
    float by[4] = { r[3], r[3] - p1, r[3] - p2, r[3] - o3 };
    float hw = (float)w2, hh = (float)h2, hm = hh * 0.5f;
    SScreenBlurVertex q[2][4];
    Mvp_BlurVertex(&q[0][0], 0.0f, 0.0f, diffuse);
    Mvp_BlurVertex(&q[0][1], hw, 0.0f, diffuse);
    Mvp_BlurVertex(&q[0][2], hw, hm, diffuse);
    Mvp_BlurVertex(&q[0][3], 0.0f, hm, diffuse);
    Mvp_BlurVertex(&q[1][0], 0.0f, hm, diffuse);
    Mvp_BlurVertex(&q[1][1], hw, hm, diffuse);
    Mvp_BlurVertex(&q[1][2], hw, hh, diffuse);
    Mvp_BlurVertex(&q[1][3], 0.0f, hh, diffuse);
    for (int k = 0; k < 4; k++) {
        Mvp_BlurTaps(&q[0][0], k, lx[k], ty[k]);
        Mvp_BlurTaps(&q[0][1], k, rx[k], ty[k]);
        Mvp_BlurTaps(&q[0][2], k, rx[k], ymid);
        Mvp_BlurTaps(&q[0][3], k, lx[k], ymid);
        Mvp_BlurTaps(&q[1][0], k, lx[k], ymid);
        Mvp_BlurTaps(&q[1][1], k, rx[k], ymid);
        Mvp_BlurTaps(&q[1][2], k, rx[k], by[k]);
        Mvp_BlurTaps(&q[1][3], k, lx[k], by[k]);
    }
    SetWaterBlurPassStates();
    static const float c[3][4] = { { 0.0f, 0.25f, 0.5f, 0.5f }, { 0.0f, 0.25f, 0.5f, 0.66f },
                                   { 0.0f, 0.25f, 0.5f, 0.75f } };
    D3DDevice_SetPixelShaderConstant(0, c[0], 1);
    D3DDevice_SetPixelShaderConstant(1, c[1], 1);
    D3DDevice_SetPixelShaderConstant(2, c[2], 1);
    D3DSurface *src = D3DDevice_GetRenderTarget2();
    D3DDevice_SetRenderTarget((D3DSurface *)(gm + 0x8A8), NULL);
    for (int s = 0; s < 4; s++)
        g_rwXbStageTexture[s] = src;
    RwXbDrawWithState(8, 4, (int)q[0], sizeof(SScreenBlurVertex));
    RwXbDrawWithState(8, 4, (int)q[1], sizeof(SScreenBlurVertex));
    D3DResource_Release(src);
}

void FeViewPassB(CFeViewRecord *recp)
{
    const float *rec = (const float *)recp;
    char *gm = (char *)&g_graphicsManager;
    if (*((const unsigned char *)recp + 0x30))
        return;                                     // the one-quad variant (not used in the race)
    int w2 = Mvp_GmInt(0x4F8) / 2, h2 = Mvp_GmInt(0x4FC) / 2;
    float hw = (float)w2, hh = (float)h2;
    float vpH = (float)(DWORD)Mvp_GmInt(0x60C), vpY = (float)(DWORD)Mvp_GmInt(0x604);
    float ymid = vpH * 0.5f + vpY;
    float mu = rec[2] * 2.5f, mv = rec[3] * 2.5f;
    DWORD diffuse = (DWORD)(int)(rec[7] * 255.0f) << 24;
    float dx = 0.0f - (hw * 0.5f - hw * rec[0]) * rec[4] * 0.05f;
    float q1 = hh / hw * rec[4] * 6.0f, q2 = q1 * 2.0f, q3 = q1 * 3.0f;
    float h1 = rec[4] * 6.0f, h2f = h1 * 2.0f, h3 = h1 * 3.0f;
    const float K = 0.53125f;                       // D3D constant 0x35BEE0
    float x0 = (float)Mvp_GmInt(0x9B0);
    float y0 = (float)Mvp_GmInt(0x9B8) + vpY;
    float x1 = (float)Mvp_GmInt(0x3BC) - (float)Mvp_GmInt(0x9B4);
    float y1 = vpH - (float)Mvp_GmInt(0x9B8);
    float iu = 1.0f / mu, u0 = 0.5f - iu * rec[0], u1 = u0 + iu;
    float iv = 1.0f / mv, vB = 0.5f - rec[1] * iv + iv;
    float lx[3] = { h1 + dx + K, h2f + dx + K, h3 + dx + K };
    float rx[3] = { hw - h1 + dx + K, hw - h2f + dx + K, hw - h3 + dx + K };
    float ty[3] = { q1, q2, q3 };
    float by[3] = { hh - q1, hh - q2, hh - q3 };
    float hm = hh * 0.5f;
    SScreenBlurVertex q[2][4];
    Mvp_BlurVertex(&q[0][0], x0, y0, diffuse);
    Mvp_BlurVertex(&q[0][1], x1, y0, diffuse);
    Mvp_BlurVertex(&q[0][2], x1, ymid, diffuse);
    Mvp_BlurVertex(&q[0][3], x0, ymid, diffuse);
    Mvp_BlurVertex(&q[1][0], x0, ymid, diffuse);
    Mvp_BlurVertex(&q[1][1], x1, ymid, diffuse);
    Mvp_BlurVertex(&q[1][2], x1, y1, diffuse);
    Mvp_BlurVertex(&q[1][3], x0, y1, diffuse);
    for (int k = 0; k < 3; k++) {
        Mvp_BlurTaps(&q[0][0], k, lx[k], ty[k]);
        Mvp_BlurTaps(&q[0][1], k, rx[k], ty[k]);
        Mvp_BlurTaps(&q[0][2], k, rx[k], hm);
        Mvp_BlurTaps(&q[0][3], k, lx[k], hm);
        Mvp_BlurTaps(&q[1][0], k, lx[k], hm);
        Mvp_BlurTaps(&q[1][1], k, rx[k], hm);
        Mvp_BlurTaps(&q[1][2], k, rx[k], by[k]);
        Mvp_BlurTaps(&q[1][3], k, lx[k], by[k]);
    }
    Mvp_BlurTaps(&q[0][0], 3, u0, 0.5f);
    Mvp_BlurTaps(&q[0][1], 3, u1, 0.5f);
    Mvp_BlurTaps(&q[0][2], 3, u1, 0.5f);
    Mvp_BlurTaps(&q[0][3], 3, u0, 0.5f);
    Mvp_BlurTaps(&q[1][0], 3, u0, 0.5f);
    Mvp_BlurTaps(&q[1][1], 3, u1, 0.5f);
    Mvp_BlurTaps(&q[1][2], 3, u1, vB);
    Mvp_BlurTaps(&q[1][3], 3, u0, vB);
    RwXbSetRenderState(0x3B, 1);                // RW cache slot 0x3B (ALPHABLENDENABLE)
    RwXbSetRenderState(0x3E, 0x302);            // SRCALPHA
    RwXbSetRenderState(0x3F, 0x303);            // INVSRCALPHA
    RwXbSetPixelShader(g_graphicsManager.m_screenBlurPS2);
    static const float c[2][4] = { { 0.0f, 0.25f, 0.5f, 0.5f }, { 0.0f, 0.25f, 0.5f, 0.75f } };
    D3DDevice_SetPixelShaderConstant(0, c[0], 1);
    D3DDevice_SetPixelShaderConstant(1, c[1], 1);
    RestoreBackBuffer(&g_graphicsManager);
    g_rwXbStageTexture[0] = gm + 0x8A8;
    g_rwXbStageTexture[1] = gm + 0x8A8;
    g_rwXbStageTexture[2] = gm + 0x8A8;
    g_rwXbStageTexture[3] = *(void **)((char *)recp + 0x40);
    RwXbDrawWithState(8, 4, (int)q[0], sizeof(SScreenBlurVertex));
    RwXbDrawWithState(8, 4, (int)q[1], sizeof(SScreenBlurVertex));
    SetPlainTexturedPassStates();
}
#endif  // B3_MVP
