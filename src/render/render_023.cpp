// render_023 (config/tu_split.csv tu 86, 0x45EE0-0x48090, .CRT$XCU segment 80).
// Full-screen blur passes drawn from the frame-end path (0x1AE68E calls 0x461C0 with the blur
// parameters in EAX, then 0x474D0): four screen-aligned quads sampling the back buffer.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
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
#include "render/water.h"
extern "C" void RwXbDrawWithState(int mode, int count, int verts, int stride);   // 0x001D7D50 (cdecl)

struct SScreenBlurVertex                // 0x34 bytes: D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX4
{
    float x, y, z, rhw;
    DWORD diffuse;
    float t[4][2];
};

static __forceinline int Mvp_GmInt(int off) { return *(int *)((char *)&g_graphicsManager + off); }

static __forceinline void Mvp_BlurVertex(SScreenBlurVertex *v, float x, float y, DWORD diffuse)
{
    v->x = x;
    v->y = y;
    v->z = 0.0f;
    v->rhw = 1.0f;
    v->diffuse = diffuse;
}

// `a - b` built by its constructor: the result lands in its destination with no integer copy-out
// (the shared CVec2::operator- copies its named result out through EAX/ECX); esc475.
static __forceinline CVec2 BlurSub(const CVec2 &a, const CVec2 &b)
{
    return CVec2(a.x - b.x, a.y - b.y);
}

// One tap of the first pass: each corner of the safe rectangle r (left, top, right, bottom) is pulled
// towards the centre c by s, then clamped back inside r (MaxF/MinF, the game's inline-asm helpers).
static __forceinline void SetClampedBlurTap(SScreenBlurVertex *v, int i, const CVec2 &c, float l, float t,
                                            float r, float bt, const CVec2 &s)
{
    CVec2 a, b, d, e;
    a = BlurSub(c, (c - CVec2(l, t)) * s);
    b = BlurSub(c, (c - CVec2(r, t)) * s);
    d = BlurSub(c, (c - CVec2(r, bt)) * s);
    e = BlurSub(c, (c - CVec2(l, bt)) * s);
    v[0].t[i][0] = MaxF(a.x, l); v[0].t[i][1] = MaxF(a.y, t);
    v[1].t[i][0] = MinF(b.x, r); v[1].t[i][1] = MaxF(b.y, t);
    v[2].t[i][0] = MinF(d.x, r); v[2].t[i][1] = MinF(d.y, bt);
    v[3].t[i][0] = MaxF(e.x, l); v[3].t[i][1] = MinF(e.y, bt);
}

// FUNCTION: 0x000461c0 (NONMATCHING w32a 1329 -> 889, insn count now = the game's 893: the four corner CVec2 results are declared first and ASSIGNED (`CVec2 a, b, d, e; a = BlurSub(...)`), not initialised: the game copies each result through integer registers (the same rule as CMatrix products assigned to declared locals, 0x303D0); left: 532 stack-slot rows only (the game's CVec2 temporaries sit at [esp+0x30/0x34/0x48/0x4C], ours [esp+0x20/0x24/0x30/0x34]; s/left/top copies at 0x38..0x44 vs ours 0x78..0xB4), 84 moved; 0x474D0's SetBlurTap with the same assignment form: unchanged 398; w5b 1556 -> 1329: the clamped corner values are stored one by one straight into the vertex (`v[k].t[i][0] = MaxF(a.x, l)`), not written back into the CVec2 temporaries and copied through integer registers; the game still has ~96 more copies in the early taps (left/s kept in xmm6/xmm7/xmm4 there); esc495 1702 -> 1556: behaviour fix, the source surface is the back buffer (D3DDevice_GetBackBuffer2(0): device +0x1A14 with no null test, 0x47459), not GetRenderTarget2 (+0x1A04, null-tested); its AddRef keeps the count in EDI (`mov edi,[esi]; inc edi; mov [esi],edi`), so EDI is written and p now arrives in EAX copied to EDI (conv SAME, frame 0x184 = the game's); hw/hh computed first (the game's prologue order up to +0x53); c built as `c(p[4], p[5]); c.x *= w; c.y *= h` (1559 -> 1556); left: the first tap's operator scheduling (the game computes both components of `c - (l,t)` before `* s`, ours interleaves x/y) and the clamp/store order (621 moved); tried: `*(CVec2 *)&p[4] * CVec2(w, h)` and s as a CVec2 copy (1691); esc475 3015 -> ~1700: rewritten as 0x474D0's form (four unrolled CVec2 taps, BlurSub outer subtraction, 16-aligned stack constant arrays, safe rect as scalars in the game's order, hw/hh ints computed up front, c from re-read widths); left: p arrives in EDI directly here (game EAX copied to EDI, push esi/edi at entry), frame 0x178 vs 0x184, clamp/store scheduling (592 moved); tried: Mvp_BlurSafeRect array (1697, same))
// First speed-blur pass (EntityMgr_Prepare 0x1AE68E, params = the view's blur block in EAX): the
// current render target (the back buffer after the view composite) -> the half-size target
// gm+0x8A8 (no depth), SetScreenBlurStates, PS gm+0x474 (average of the four taps; lerps by
// c0.a/c1.a/c2.a = 1/2, 0.66, 3/4). Taps: the scale, then pow(s, -1.25) three times; each zoomed
// rectangle is clamped to the safe area (MaxF/MinF, the game's inline-asm helpers).
// The game builds every tap through CVec2 temporaries copied via integer registers.
void DrawScreenBlur(const float *p)
{
    char *gm = (char *)&g_graphicsManager;
    int hw = Mvp_GmInt(0x4F8) / 2, hh = Mvp_GmInt(0x4FC) / 2;
    // the safe area, in the game's order (right first; the y margin stays on the x87 stack)
    float right = (float)Mvp_GmInt(0x3BC) - (float)Mvp_GmInt(0x9B4);
    float left = (float)Mvp_GmInt(0x9B0);
    float ym = (float)Mvp_GmInt(0x9B8);
    float top = (float)(DWORD)Mvp_GmInt(0x604) + ym;
    float bottom = (float)(DWORD)Mvp_GmInt(0x60C) - ym;
    DWORD diffuse = (DWORD)(int)(p[8] * 255.0f) << 24;
    CVec2 c(p[4], p[5]);
    CVec2 s(p[6], p[7]);
    c.x *= (float)Mvp_GmInt(0x4F8);
    c.y *= (float)Mvp_GmInt(0x4FC);
    SScreenBlurVertex v[4];
    SetClampedBlurTap(v, 0, c, left, top, right, bottom, s);
    s.x = pow(s.x, -1.25f);
    s.y = pow(s.y, -1.25f);
    SetClampedBlurTap(v, 1, c, left, top, right, bottom, s);
    s.x = pow(s.x, -1.25f);
    s.y = pow(s.y, -1.25f);
    SetClampedBlurTap(v, 2, c, left, top, right, bottom, s);
    s.x = pow(s.x, -1.25f);
    s.y = pow(s.y, -1.25f);
    SetClampedBlurTap(v, 3, c, left, top, right, bottom, s);
    Mvp_BlurVertex(&v[0], 0.0f, 0.0f, diffuse);
    Mvp_BlurVertex(&v[1], (float)hw, 0.0f, diffuse);
    Mvp_BlurVertex(&v[2], (float)hw, (float)hh, diffuse);
    Mvp_BlurVertex(&v[3], 0.0f, (float)hh, diffuse);
    SetScreenBlurStates();
    // built on the stack (0x473B2..0x47420), not .rdata tables
    __declspec(align(16)) float c0[4] = { 0.0f, 0.25f, 0.5f, 0.5f };
    __declspec(align(16)) float c1[4] = { 0.0f, 0.25f, 0.5f, 0.66f };
    __declspec(align(16)) float c2[4] = { 0.0f, 0.25f, 0.5f, 0.75f };
    D3DDevice_SetPixelShaderConstant(0, c0, 1);
    D3DDevice_SetPixelShaderConstant(1, c1, 1);
    D3DDevice_SetPixelShaderConstant(2, c2, 1);
    // the back buffer (device +0x1A14, no null test: 0x47453), not GetRenderTarget2's +0x1A04 (esc495)
    D3DSurface *src = D3DDevice_GetBackBuffer2(0);
    D3DDevice_SetRenderTarget((D3DSurface *)(gm + 0x8A8), NULL);
    for (int s = 0; s < 4; s++)
        g_rwXbStageTexture[s] = src;
    RwXbDrawWithState(8, 4, (int)v, sizeof(SScreenBlurVertex));
    D3DResource_Release(src);
}

static inline float TapPow(float x, long double y) { return (float)pow((long double)x, y); }
// One tap of the second pass: s = pow(s, k) per axis, then each corner of the texel rectangle is
// pulled towards the centre c by s (c - (c - corner) * s), all through CVec2 temporaries.
static __forceinline void SetBlurTap(SScreenBlurVertex *v, int i, const CVec2 &c, float hw, float hh,
                                     CVec2 &s, long double k)
{
    s.x = TapPow(s.x, k);
    s.y = TapPow(s.y, k);
    CVec2 a = BlurSub(c, (c - CVec2(0.0f, 0.0f)) * s);
    CVec2 b = BlurSub(c, (c - CVec2(hw, 0.0f)) * s);
    CVec2 d = BlurSub(c, (c - CVec2(hw, hh)) * s);
    CVec2 e = BlurSub(c, (c - CVec2(0.0f, hh)) * s);
    *(CVec2 *)v[0].t[i] = a;
    *(CVec2 *)v[1].t[i] = b;
    *(CVec2 *)v[2].t[i] = d;
    *(CVec2 *)v[3].t[i] = e;
}

// FUNCTION: 0x000474d0 (NONMATCHING 398; f23a: the late x87 store after _CIpow is not a source form found so far: our `fstp` stays directly behind the call in every variant (k / hw / hh / diffuse as arguments of a forceinline body in four orders 398-456, `const double` / assigned / `long double` k 398, pow through a static inline float or double wrapper 398, the tap as a macro with no reference parameters 398, sx/sy float locals 509; /G5, /G7, /Ox change nothing there); the same late store is the "pow tail" left in 0x15E550 (game 0x15E680: two unrelated movss loads, then `fstp [esp+0x18]`) and in 0x461C0, so one cause for three functions, docs/research/batches/f23a.md; w5b 524 -> 398: the safe rect is no longer built as an array first; v[0] and v[1] are written before `bottom` is formed (the game's order: ym stays on the x87 stack, `fadd st(1)` / `fsub st(1)`), c = (p[4], p[5]) then `c.x *= hw; c.y *= hh`; insn count 615 = the game's; left: the game spills the x87 call results late (k after _ftol2, s.y after the c/s loads of each tap), 116 moved rows; tried: diffuse first (456), s as one ctor (821), scalar t stores (1098), rect loads before tap 4 (462), docs/research/batches/w5b.md; esc475 2046 -> 524: four unrolled taps of CVec2 code; the OUTER `c - m` of each corner is built by a ctor-return subtraction (BlurSub: the result lands in its slot with no integer copy-out, the shared operator- copies out) and the corner results are CVec2 locals copied into the vertices after all four; shader constants are 16-aligned stack arrays (the `and esp,-16`); hw/hh are float scalars, not a CVec2; left: the safe-rect block (the game keeps the y margin fild on the x87 stack for both r1 and r3 and stores x0 at the end), some c/s load order in the prologue, 4 regalloc; tried: named-r operator- (1117), direct `*(CVec2*)v.t = ..` stores (1050), s before c (527 -> 524))
// Second speed-blur pass (EntityMgr_Prepare 0x1AE693, params = the view's blur block in EDI): the
// half-size target gm+0x8A8 -> the back buffer, SRCALPHA / INVSRCALPHA, PS gm+0x478. Taps: pow(s, K)
// four times with K = pow(-1.1, 3) = -1.331, unclamped, over the 320x240 texel rectangle.
void DrawScreenBlur2(const float *p)
{
    char *gm = (char *)&g_graphicsManager;
    long double k = pow((long double)-1.1f, (long double)3.0);
    float hw = (float)(Mvp_GmInt(0x4F8) / 2), hh = (float)(Mvp_GmInt(0x4FC) / 2);
    DWORD diffuse = (DWORD)(int)(p[8] * 255.0f) << 24;
    CVec2 s(p[6], p[7]);
    CVec2 c(p[4], p[5]);
    c.x *= hw;
    c.y *= hh;
    SScreenBlurVertex v[4];
    SetBlurTap(v, 0, c, hw, hh, s, k);
    SetBlurTap(v, 1, c, hw, hh, s, k);
    SetBlurTap(v, 2, c, hw, hh, s, k);
    SetBlurTap(v, 3, c, hw, hh, s, k);
    float ym = (float)Mvp_GmInt(0x9B8);
    float left = (float)Mvp_GmInt(0x9B0);
    float top = (float)(DWORD)Mvp_GmInt(0x604) + ym;
    Mvp_BlurVertex(&v[0], left, top, diffuse);
    float right = (float)Mvp_GmInt(0x3BC) - (float)Mvp_GmInt(0x9B4);
    Mvp_BlurVertex(&v[1], right, top, diffuse);
    float bottom = (float)(DWORD)Mvp_GmInt(0x60C) - ym;
    Mvp_BlurVertex(&v[2], right, bottom, diffuse);
    Mvp_BlurVertex(&v[3], left, bottom, diffuse);
    RwXbSetRenderState(0x3E, 0x302);            // RW cache slot 0x3E (SRCBLEND) = SRCALPHA
    RwXbSetRenderState(0x3F, 0x303);            // RW cache slot 0x3F (DESTBLEND) = INVSRCALPHA
    RwXbSetPixelShader(g_graphicsManager.m_screenBlurPS2);
    // built on the stack (0x47FE2..0x48034), not .rdata tables
    __declspec(align(16)) float c0[4] = { 0.0f, 0.25f, 0.5f, 0.5f };
    __declspec(align(16)) float c1[4] = { 0.0f, 0.25f, 0.5f, 0.75f };
    D3DDevice_SetPixelShaderConstant(0, c0, 1);
    D3DDevice_SetPixelShaderConstant(1, c1, 1);
    RestoreBackBuffer(&g_graphicsManager);
    for (int s = 0; s < 4; s++)
        g_rwXbStageTexture[s] = gm + 0x8A8;
    RwXbDrawWithState(8, 4, (int)v, sizeof(SScreenBlurVertex));
    SetPlainTexturedPassStates();
}

// FeViewPassA 0x41480 and FeViewPassB 0x41EC0 (the speed blur) are in src/render/water.cpp; the notes on
// the record layout and the two passes live there (the declarations that were here are in frontend/feview.h).
