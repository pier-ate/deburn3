// The zoom blur over the whole screen, drawn last, over the finished picture of a view (called at 0x1AE68E): the picture goes into a half-size target
// as the average of four zoomed copies, and from there, as a mix of three more zooms of that, back over the screen.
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
#include "render/blurview.h"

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
#include "render/viewrender.h"
extern "C" void RwXbDrawWithState(int mode, int count, int verts, int stride);   // 0x001D7D50 (cdecl)

struct SScreenBlurVertex                // 0x34 bytes: D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX4
{
    float x, y, z, rhw;
    DWORD diffuse;
    float t[4][2];
};

static __forceinline void SetBlurVertex(SScreenBlurVertex *v, float x, float y, DWORD diffuse)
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

// One tap of the first pass: the rectangle left, top, right, bottom (the safe area) scaled about the centre and clamped to itself.
// Every other tap has a scale above 1, which the clamp then undoes at the edges.
// The four corners are the caller's. They must stay parameters: one set for all taps.
static __forceinline void SetClampedBlurTap(SScreenBlurVertex *v, int i, const CVec2 &centre, float left, float top,
                                            float right, float bottom, const CVec2 &scale,
                                            CVec2 &topLeft, CVec2 &topRight, CVec2 &bottomRight, CVec2 &bottomLeft)
{
    topLeft = BlurSub(centre, (centre - CVec2(left, top)) * scale);
    topRight = BlurSub(centre, (centre - CVec2(right, top)) * scale);
    bottomRight = BlurSub(centre, (centre - CVec2(right, bottom)) * scale);
    bottomLeft = BlurSub(centre, (centre - CVec2(left, bottom)) * scale);
    v[0].t[i][0] = MaxF(topLeft.x, left); v[0].t[i][1] = MaxF(topLeft.y, top);
    v[1].t[i][0] = MinF(topRight.x, right); v[1].t[i][1] = MaxF(topRight.y, top);
    v[2].t[i][0] = MinF(bottomRight.x, right); v[2].t[i][1] = MinF(bottomRight.y, bottom);
    v[3].t[i][0] = MaxF(bottomLeft.x, left); v[3].t[i][1] = MinF(bottomLeft.y, bottom);
}

// FUNCTION: 0x000461c0
// First pass: the back buffer -> the half-size target m_blurSurfaces[1]. The pixel shader m_screenBlurPS (g_psScreenBlurDef)
// averages the four taps: half of 0 and 1, then 0.66 of that and 0.34 of 2, then 3/4 of that and 1/4 of 3; the shares are the
// last numbers of c0, c1 and c2. Taps: the scale, then pow(s, -1.25) three times, so that they zoom in and out in turn and
// a little more each time; each zoomed rectangle is clamped to the safe area.
void DrawScreenBlur(const SBlurParams *blur)
{
    int hw = g_graphicsManager.m_blurSourceWidth / 2, hh = g_graphicsManager.m_blurSourceHeight / 2;
    // the safe area; right must stay first
    float right = (float)g_graphicsManager.m_displayWidth - (float)g_graphicsManager.m_safeAreaRight;
    float left = (float)g_graphicsManager.m_safeAreaLeft;
    float ym = (float)g_graphicsManager.m_safeAreaTop;
    float top = (float)g_graphicsManager.m_viewport[1] + ym;
    float bottom = (float)g_graphicsManager.m_viewport[3] - ym;
    BLOCK_BORDER(safeArea);             // ONLY-MATCHING: keeps the arithmetic of the taps from moving up
    DWORD diffuse = (DWORD)(int)(blur->strength * 255.0f) << 24;
    CVec2 size((float)g_graphicsManager.m_blurSourceWidth, (float)g_graphicsManager.m_blurSourceHeight);
    CVec2 c(blur->centre.x, blur->centre.y);
    CVec2 s(blur->scaleX, blur->scaleY);
    c.x *= size.x;
    c.y *= size.y;
    SScreenBlurVertex v[4];
    CVec2 topLeft, topRight, bottomRight, bottomLeft;       // must stay one set for all four taps
    SetClampedBlurTap(v, 0, c, left, top, right, bottom, s, topLeft, topRight, bottomRight, bottomLeft);
    s.x = powf(s.x, -1.25f);
    s.y = powf(s.y, -1.25f);
    SetClampedBlurTap(v, 1, c, left, top, right, bottom, s, topLeft, topRight, bottomRight, bottomLeft);
    s.x = powf(s.x, -1.25f);
    s.y = powf(s.y, -1.25f);
    SetClampedBlurTap(v, 2, c, left, top, right, bottom, s, topLeft, topRight, bottomRight, bottomLeft);
    s.x = powf(s.x, -1.25f);
    s.y = powf(s.y, -1.25f);
    SetClampedBlurTap(v, 3, c, left, top, right, bottom, s, topLeft, topRight, bottomRight, bottomLeft);
    SetBlurVertex(&v[0], 0.0f, 0.0f, diffuse);
    SetBlurVertex(&v[1], (float)hw, 0.0f, diffuse);
    SetBlurVertex(&v[2], (float)hw, (float)hh, diffuse);
    SetBlurVertex(&v[3], 0.0f, (float)hh, diffuse);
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
    RwXbDrawWithState(D3DPT_QUADLIST, 4, (int)v, sizeof(SScreenBlurVertex));
#pragma inline_depth(0)                 // must stay: the game calls the library's function here, it does not expand it
    D3DResource_Release(src);
#pragma inline_depth()
}

// One tap of the second pass: s = powf(s, k) per axis, then the texel rectangle is
// scaled by s about the centre c (c - (c - corner) * s), all through CVec2 temporaries.
static __forceinline void SetBlurTap(SScreenBlurVertex *v, int i, const CVec2 &c, float hw, float hh,
                                     CVec2 &s, double k)
{
    s.x = powf(s.x, k);                 // must stay powf, and k a double
    s.y = powf(s.y, k);
    CVec2 topLeft = BlurSub(c, (c - CVec2(0.0f, 0.0f)) * s);
    CVec2 topRight = BlurSub(c, (c - CVec2(hw, 0.0f)) * s);
    CVec2 bottomRight = BlurSub(c, (c - CVec2(hw, hh)) * s);
    CVec2 bottomLeft = BlurSub(c, (c - CVec2(0.0f, hh)) * s);
    *(CVec2 *)v[0].t[i] = topLeft;
    *(CVec2 *)v[1].t[i] = topRight;
    *(CVec2 *)v[2].t[i] = bottomRight;
    *(CVec2 *)v[3].t[i] = bottomLeft;
}

// FUNCTION: 0x000474d0
// Second pass (called at 0x1AE693, with the same settings): the half-size picture of the first pass -> over the back buffer,
// blended by the strength. The pixel shader m_screenBlurPS2 (g_psScreenBlur2Def) mixes the colours of taps 0 to 2: half of 0
// and 1, then 3/4 of that and 1/4 of 2 (the last numbers of c0 and c1). Of tap 3 it takes only the alpha, times the diffuse alpha
// (in the other speed blur, SpeedBlurPassB in viewrender.cpp, stage 3 is a mask).
// Taps: pow(s, k) four times, k = pow(-1.1, 3) = -1.331, not clamped, over the 320x240 texel rectangle.
void DrawScreenBlur2(const SBlurParams *blur)
{
    double k = powf(-1.1f, 3.0f);
    float hw = (float)(g_graphicsManager.m_blurSourceWidth / 2), hh = (float)(g_graphicsManager.m_blurSourceHeight / 2);
    DWORD diffuse = (DWORD)(int)(blur->strength * 255.0f) << 24;    // black, the strength in the alpha
    CVec2 c(blur->centre.x, blur->centre.y);
    CVec2 s(blur->scaleX, blur->scaleY);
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
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    RwXbSetPixelShader(g_graphicsManager.m_screenBlurPS2);
    // must stay on the stack, not constant tables
    __declspec(align(16)) float c0[4] = { 0.0f, 0.25f, 0.5f, 0.5f };
    __declspec(align(16)) float c1[4] = { 0.0f, 0.25f, 0.5f, 0.75f };
    D3DDevice_SetPixelShaderConstant(0, c0, 1);
    D3DDevice_SetPixelShaderConstant(1, c1, 1);
    RestoreBackBuffer(&g_graphicsManager);
    for (int s = 0; s < 4; s++)
        g_rwXbStageTexture[s] = g_graphicsManager.m_blurSurfaces[1];
    RwXbDrawWithState(D3DPT_QUADLIST, 4, (int)v, sizeof(SScreenBlurVertex));
    EndScreenBlurStates();
}

// The other speed blur, SpeedBlurPassA 0x41480 and SpeedBlurPassB 0x41EC0, is in src/render/viewrender.cpp.
