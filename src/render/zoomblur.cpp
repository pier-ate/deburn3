// The zoom blur over the whole screen, drawn behind a view (called at 0x1AE68E): the picture goes into a half-size target
// as the average of four zoomed copies, and from there, zoomed four times more, back over the screen.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/screen.h"
#include <xtl.h>
#include "rw/rwcore.h"
#include "render/graphicsmgr.h"
#include "core/maths.h"
#include "core/vec2.h"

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
#include "core/conv.h"                  // BLOCK_BORDER
#include "render/water.h"
extern "C" void RwXbDrawWithState(int mode, int count, int verts, int stride);   // 0x001D7D50 (cdecl)

struct SScreenBlurVertex                // 0x34 bytes: D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX4
{
    float x, y, z, rhw;
    DWORD diffuse;
    float t[4][2];
};

static __forceinline void Mvp_BlurVertex(SScreenBlurVertex *v, float x, float y, DWORD diffuse)
{
    v->x = x;
    v->y = y;
    v->z = 0.0f;
    v->rhw = 1.0f;
    v->diffuse = diffuse;
}

// `a - b`. Must stay beside CVec2::operator-, which compiles to other code.
static __forceinline CVec2 BlurSub(const CVec2 &a, const CVec2 &b)
{
    return CVec2(a.x - b.x, a.y - b.y);
}

// One tap of the first pass: each corner of the safe rectangle r (left, top, right, bottom) is pulled
// towards the centre c by s, then clamped back inside r.
// a, b, d, e are the caller's four corners. They must stay parameters: one set for all taps.
static __forceinline void SetClampedBlurTap(SScreenBlurVertex *v, int i, const CVec2 &c, float l, float t,
                                            float r, float bt, const CVec2 &s,
                                            CVec2 &a, CVec2 &b, CVec2 &d, CVec2 &e)
{
    a = BlurSub(c, (c - CVec2(l, t)) * s);
    b = BlurSub(c, (c - CVec2(r, t)) * s);
    d = BlurSub(c, (c - CVec2(r, bt)) * s);
    e = BlurSub(c, (c - CVec2(l, bt)) * s);
    v[0].t[i][0] = MaxF(a.x, l); v[0].t[i][1] = MaxF(a.y, t);
    v[1].t[i][0] = MinF(b.x, r); v[1].t[i][1] = MaxF(b.y, t);
    v[2].t[i][0] = MinF(d.x, r); v[2].t[i][1] = MinF(d.y, bt);
    v[3].t[i][0] = MaxF(e.x, l); v[3].t[i][1] = MinF(e.y, bt);
}

// FUNCTION: 0x000461c0
// First blur pass (p = the view's blur block: +0x10 centre, +0x18 scale, +0x20 alpha): the back buffer -> the half-size
// target gm+0x8A8, pixel shader gm+0x474 (average of the four taps: lerps by c0.a/c1.a/c2.a = 1/2, 0.66, 3/4). Taps: the
// scale, then pow(s, -1.25) three times; each zoomed rectangle is clamped to the safe area.
void DrawScreenBlur(const float *p)
{
    int hw = g_graphicsManager.m_blurSourceWidth / 2, hh = g_graphicsManager.m_blurSourceHeight / 2;
    // the safe area; right must stay first
    float right = (float)g_graphicsManager.m_displayWidth - (float)g_graphicsManager.m_safeAreaRight;
    float left = (float)g_graphicsManager.m_safeAreaLeft;
    float ym = (float)g_graphicsManager.m_safeAreaTop;
    float top = (float)g_graphicsManager.m_viewport[1] + ym;
    float bottom = (float)g_graphicsManager.m_viewport[3] - ym;
    BLOCK_BORDER(safeArea);             // ONLY-MATCHING: keeps the arithmetic of the taps from moving up
    DWORD diffuse = (DWORD)(int)(p[8] * 255.0f) << 24;
    CVec2 size((float)g_graphicsManager.m_blurSourceWidth, (float)g_graphicsManager.m_blurSourceHeight);
    CVec2 c(p[4], p[5]);
    CVec2 s(p[6], p[7]);
    c.x *= size.x;
    c.y *= size.y;
    SScreenBlurVertex v[4];
    CVec2 a, b, d, e;                   // the four corners; must stay one set for all four taps
    SetClampedBlurTap(v, 0, c, left, top, right, bottom, s, a, b, d, e);
    s.x = powf(s.x, -1.25f);
    s.y = powf(s.y, -1.25f);
    SetClampedBlurTap(v, 1, c, left, top, right, bottom, s, a, b, d, e);
    s.x = powf(s.x, -1.25f);
    s.y = powf(s.y, -1.25f);
    SetClampedBlurTap(v, 2, c, left, top, right, bottom, s, a, b, d, e);
    s.x = powf(s.x, -1.25f);
    s.y = powf(s.y, -1.25f);
    SetClampedBlurTap(v, 3, c, left, top, right, bottom, s, a, b, d, e);
    Mvp_BlurVertex(&v[0], 0.0f, 0.0f, diffuse);
    Mvp_BlurVertex(&v[1], (float)hw, 0.0f, diffuse);
    Mvp_BlurVertex(&v[2], (float)hw, (float)hh, diffuse);
    Mvp_BlurVertex(&v[3], 0.0f, (float)hh, diffuse);
    SetScreenBlurStates();
    // must stay on the stack, not constant tables
    __declspec(align(16)) float c0[4] = { 0.0f, 0.25f, 0.5f, 0.5f };
    __declspec(align(16)) float c1[4] = { 0.0f, 0.25f, 0.5f, 0.66f };
    __declspec(align(16)) float c2[4] = { 0.0f, 0.25f, 0.5f, 0.75f };
    D3DDevice_SetPixelShaderConstant(0, c0, 1);
    D3DDevice_SetPixelShaderConstant(1, c1, 1);
    D3DDevice_SetPixelShaderConstant(2, c2, 1);
    D3DSurface *src = D3DDevice_GetBackBuffer2(0);
    D3DDevice_SetRenderTarget((D3DSurface *)g_graphicsManager.m_blurSurfaces[1], NULL);
    for (int s = 0; s < 4; s++)
        g_rwXbStageTexture[s] = src;
    RwXbDrawWithState(8, 4, (int)v, sizeof(SScreenBlurVertex));
#pragma inline_depth(0)                 // must stay: the game calls the library's function here, it does not expand it
    D3DResource_Release(src);
#pragma inline_depth()
}

// One tap of the second pass: s = powf(s, k) per axis, then each corner of the texel rectangle is
// pulled towards the centre c by s (c - (c - corner) * s), all through CVec2 temporaries.
static __forceinline void SetBlurTap(SScreenBlurVertex *v, int i, const CVec2 &c, float hw, float hh,
                                     CVec2 &s, double k)
{
    s.x = powf(s.x, k);                 // must stay powf, and k a double
    s.y = powf(s.y, k);
    CVec2 a = BlurSub(c, (c - CVec2(0.0f, 0.0f)) * s);
    CVec2 b = BlurSub(c, (c - CVec2(hw, 0.0f)) * s);
    CVec2 d = BlurSub(c, (c - CVec2(hw, hh)) * s);
    CVec2 e = BlurSub(c, (c - CVec2(0.0f, hh)) * s);
    *(CVec2 *)v[0].t[i] = a;
    *(CVec2 *)v[1].t[i] = b;
    *(CVec2 *)v[2].t[i] = d;
    *(CVec2 *)v[3].t[i] = e;
}

// FUNCTION: 0x000474d0
// Second blur pass (called at 0x1AE693, with the same block): the
// half-size target gm+0x8A8 -> the back buffer, SRCALPHA / INVSRCALPHA, PS gm+0x478. Taps: pow(s, K)
// four times with K = pow(-1.1, 3) = -1.331, unclamped, over the 320x240 texel rectangle.
void DrawScreenBlur2(const float *p)
{
    double k = powf(-1.1f, 3.0f);
    float hw = (float)(g_graphicsManager.m_blurSourceWidth / 2), hh = (float)(g_graphicsManager.m_blurSourceHeight / 2);
    DWORD diffuse = (DWORD)(int)(p[8] * 255.0f) << 24;
    CVec2 c(p[4], p[5]);
    CVec2 s(p[6], p[7]);
    c.x *= hw;
    c.y *= hh;
    SScreenBlurVertex v[4];
    SetBlurTap(v, 0, c, hw, hh, s, k);
    SetBlurTap(v, 1, c, hw, hh, s, k);
    SetBlurTap(v, 2, c, hw, hh, s, k);
    SetBlurTap(v, 3, c, hw, hh, s, k);
    // the safe rectangle; must stay written out field by field, without locals for its edges
    float ym = (float)g_graphicsManager.m_safeAreaTop;
    v[0].x = (float)g_graphicsManager.m_safeAreaLeft;
    v[0].y = (float)g_graphicsManager.m_viewport[1] + ym;
    v[0].z = 0.0f;
    v[0].rhw = 1.0f;
    v[0].diffuse = diffuse;
    v[1].x = (float)g_graphicsManager.m_displayWidth - (float)g_graphicsManager.m_safeAreaRight;
    v[1].y = (float)g_graphicsManager.m_viewport[1] + ym;
    v[1].z = 0.0f;
    v[1].rhw = 1.0f;
    v[1].diffuse = diffuse;
    v[2].x = (float)g_graphicsManager.m_displayWidth - (float)g_graphicsManager.m_safeAreaRight;
    v[2].y = (float)g_graphicsManager.m_viewport[3] - ym;
    v[2].z = 0.0f;
    v[2].rhw = 1.0f;
    v[2].diffuse = diffuse;
    v[3].x = (float)g_graphicsManager.m_safeAreaLeft;
    v[3].y = (float)g_graphicsManager.m_viewport[3] - ym;
    v[3].z = 0.0f;
    v[3].rhw = 1.0f;
    v[3].diffuse = diffuse;
    RwXbSetRenderState(0x3E, 0x302);            // RW cache slot 0x3E (SRCBLEND) = SRCALPHA
    RwXbSetRenderState(0x3F, 0x303);            // RW cache slot 0x3F (DESTBLEND) = INVSRCALPHA
    RwXbSetPixelShader(g_graphicsManager.m_screenBlurPS2);
    // must stay on the stack, not constant tables
    __declspec(align(16)) float c0[4] = { 0.0f, 0.25f, 0.5f, 0.5f };
    __declspec(align(16)) float c1[4] = { 0.0f, 0.25f, 0.5f, 0.75f };
    D3DDevice_SetPixelShaderConstant(0, c0, 1);
    D3DDevice_SetPixelShaderConstant(1, c1, 1);
    RestoreBackBuffer(&g_graphicsManager);
    for (int s = 0; s < 4; s++)
        g_rwXbStageTexture[s] = g_graphicsManager.m_blurSurfaces[1];
    RwXbDrawWithState(8, 4, (int)v, sizeof(SScreenBlurVertex));
    SetPlainTexturedPassStates();
}

// The other speed blur, FeViewPassA 0x41480 and FeViewPassB 0x41EC0, is in src/render/water.cpp.
