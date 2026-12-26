// render_023 (config/tu_split.csv tu 86, 0x45EE0-0x48090, .CRT$XCU segment 80).
// Full-screen blur passes drawn from the frame-end path (0x1AE68E calls 0x461C0 with the blur
// parameters in EAX, then 0x474D0): four screen-aligned quads sampling the back buffer.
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
#include "core/consts/oldnames.h"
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
// a, b, d, e are the caller's four corner locals, one set shared by all taps (f28a: a set per tap, as
// locals here, costs four sets of stack homes and the game's frame layout).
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

// FUNCTION: 0x000461c0 (m13r: matches in the whole-program link too with inline_depth(0) on the last call; m12r 59 -> 0: `left` read right after `right`, and a block border between the safe area and the alpha conversion; the border elsewhere in the head 16-280; before that: m9r, 13 forms:`left` read right after `right` is the likelier source although it scores 128: all 893 instructions, registers and slots are then the game's, only stores and loads of the taps stand 1-6 rows off, first `mov [esp+0x88],eax` (b.x) at 0x4640B; read back through volatile behind it 42-44 (one instruction too many); m4b unchanged, 34 forms: `left` read right after `right` gives the game's registers and slots but another schedule, 128;m1b unchanged: the volatile read-back in the call of one tap or of all four 151-966, before c 44. l1b:59 holds; `left` read early and read back through a volatile read 42 (one instruction too many: no match, not kept), the edges as CVec2 pairs, a struct or an array 161-196. h9b 128 -> 59: `left` read after the screen size (the clamps written one per line change nothing), which gives the game's schedule in all four taps. Left: the game reads it right after `right` and stores it, then reloads it into XMM6 (that place scores 128), and with it XMM5 / XMM6 and the spill slots 0xa0..0xb4. ~1,300 climber builds: a rectangle struct, CVec2 pairs or an array for the four edges 105, products through helpers, other pow forms, no better. f29a 128 holds (docs/research/batches/f29a.md; specs build/agent_f29a/bl1.py, bl2.py): the rows are the same in the w41 whole-program link, so the order is not a harness artifact (the link scores 233 because it expands D3DResource_Release inline at the end, 23 instructions, where the game and the harness call it). Reading of the rows: in tap 1 the copy-out store of the SECOND corner (`mov [esp+0x88],eax` = b.x) sits after the third corner's first product in the game, as a.x does after the second corner's, ours emits it right after the block of home spills at +0x202..+0x220; in taps 2-4 the s.x load (XMM5) and the corner copy-out stores trade places with the next corner's first temporary by 1-3 rows, in both directions. Same code (128): the two pows through float locals in a block, a `BlurScaleStep(CVec2 &s)` helper, a..e declared before `v`, in reverse or one per line with s before c, the safe rectangle passed as `const float &`, `s * (c - corner)`. Worse: the clamp stores as four x then four y (321), `c - BlurSub(c, corner) * s` (1243), a constructor-return product helper (1270). f28a 737 -> 128, the frame is the game's: (1) ONE set of corner locals `CVec2 a, b, d, e` for all four taps, declared in this function and handed to the tap helper by reference (737/720 -> 128): with a set per tap (the helper's own locals, four inlined copies) VC keeps four sets of homes, and the stack packer then has no room to put the fourth tap's temporaries into the dead c / s slots as the game does ([esp+0x40/0x44/0x38] from +0x653 on); s and c then sort with the CVec2 temporaries below the constant arrays. The form of c / s never mattered (same code: inlined-helper locals, per-tap copies, `CVec2 &s` with the pow inside a helper, CVec2(sx, sy) temporaries, block scopes, a..e in blocks or named per tap). (2) the screen size as a CVec2 (`CVec2 size((float)w, (float)h); c.x *= size.x;`): the game converts both first and multiplies p[4] / p[5] in place (737 -> 720; float locals, ints, `c.x = c.x * w`, the product in c's constructor: no change or worse). Left 128: scheduling only (893 instructions, every slot equal): the integer home stores of a / b (`mov [esp+0x88],eax` 6 rows later in the game), the s.x reload after the pow calls (the game loads it after the first temporary copy starts) and the same two shifts in taps 2-4. Same code (128): `a = c - (c - CVec2(l, t)) * s` through CVec2::operator-, corner CVec2 locals, a..e declared in reverse, the tap written out four times; worse: a `CVec2 q[4]` array (471), two shared locals reused for d / e (1217), each corner clamped before the next is built (1417). f25a 751 -> 737: `powf(s.x, -1.25f)`, math.h's inline powf called directly as in 0x474D0 (f24a 889 -> 751 with the float `pow` overload: the s.y `fstp` after the reloads); left: stack slots only, same 893 instructions. Slot tables (tools/slotrefs.py, build/agent_f25a/g461.slots / o461.slots): the game packs s ([esp+0x38/0x3C]) and c (0x40/0x44) among the CVec2 temporaries BELOW the three 16-aligned shader-constant arrays, sorted by reference count per CVec2 pair (181, 130, 52, 58, s 44, c 44, 38); ours sorts s (0x78/0x7C) and c (0xB0/0xB4) with the float scalars above the arrays and has five temporary pairs where the game has four plus one single. Tried, all 737: constant arrays assigned element by element, s declared before c, the four vertices written field by field; CVec2 cannot be passed by value (C2719, aligned type). w32a 1329 -> 889, insn count = the game's 893:the four corner CVec2 results are declared first and ASSIGNED (`CVec2 a, b, d, e; a = BlurSub(...)`), not initialised: the game copies each result through integer registers (the same rule as CMatrix products assigned to declared locals, 0x303D0); left: 532 stack-slot rows only (the game's CVec2 temporaries sit at [esp+0x30/0x34/0x48/0x4C], ours [esp+0x20/0x24/0x30/0x34]; s/left/top copies at 0x38..0x44 vs ours 0x78..0xB4), 84 moved; 0x474D0's SetBlurTap with the same assignment form: unchanged 398; w5b 1556 -> 1329: the clamped corner values are stored one by one straight into the vertex (`v[k].t[i][0] = MaxF(a.x, l)`), not written back into the CVec2 temporaries and copied through integer registers; the game still has ~96 more copies in the early taps (left/s kept in xmm6/xmm7/xmm4 there); esc495 1702 -> 1556: behaviour fix, the source surface is the back buffer (D3DDevice_GetBackBuffer2(0): device +0x1A14 with no null test, 0x47459), not GetRenderTarget2 (+0x1A04, null-tested); its AddRef keeps the count in EDI (`mov edi,[esi]; inc edi; mov [esi],edi`), so EDI is written and p now arrives in EAX copied to EDI (conv SAME, frame 0x184 = the game's); hw/hh computed first (the game's prologue order up to +0x53); c built as `c(p[4], p[5]); c.x *= w; c.y *= h` (1559 -> 1556); left: the first tap's operator scheduling (the game computes both components of `c - (l,t)` before `* s`, ours interleaves x/y) and the clamp/store order (621 moved); tried: `*(CVec2 *)&p[4] * CVec2(w, h)` and s as a CVec2 copy (1691); esc475 3015 -> ~1700: rewritten as 0x474D0's form (four unrolled CVec2 taps, BlurSub outer subtraction, 16-aligned stack constant arrays, safe rect as scalars in the game's order, hw/hh ints computed up front, c from re-read widths); left: p arrives in EDI directly here (game EAX copied to EDI, push esi/edi at entry), frame 0x178 vs 0x184, clamp/store scheduling (592 moved); tried: Mvp_BlurSafeRect array (1697, same))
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
    BLOCK_BORDER(safeArea);             // only form found that keeps the tap arithmetic from moving up (m12r)
    DWORD diffuse = (DWORD)(int)(p[8] * 255.0f) << 24;
    CVec2 size((float)Mvp_GmInt(0x4F8), (float)Mvp_GmInt(0x4FC));
    CVec2 c(p[4], p[5]);
    CVec2 s(p[6], p[7]);
    c.x *= size.x;
    c.y *= size.y;
    SScreenBlurVertex v[4];
    CVec2 a, b, d, e;                   // the four corners, ONE set for all four taps (f28a)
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
#pragma inline_depth(0)                 // the game calls the library's function here; the whole-program link would expand it (m13r)
    D3DResource_Release(src);
#pragma inline_depth()
}

// One tap of the second pass: s = powf(s, k) per axis, then each corner of the texel rectangle is
// pulled towards the centre c by s (c - (c - corner) * s), all through CVec2 temporaries.
static __forceinline void SetBlurTap(SScreenBlurVertex *v, int i, const CVec2 &c, float hw, float hh,
                                     CVec2 &s, double k)
{
    s.x = powf(s.x, k);                 // math.h's inline powf (f25a); k stays a double (fld qword)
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
// What the match needed (f25a, docs/research/batches/f25a.md): math.h's inline `powf` called directly with a
// double k (`double k = powf(-1.1f, 3.0f)`: k's `fstp qword` lands after _ftol2, each tap's s.y `fstp` after
// the reloads; the float `pow` overload is one inline level more and differs), the four vertices written
// field by field with the y expression in place (x is stored before y's unsigned-conversion branch), and c
// declared before s with `c.x *= hw` after both. Corner results are CVec2 locals built by BlurSub (esc475).
// Second speed-blur pass (EntityMgr_Prepare 0x1AE693, params = the view's blur block in EDI): the
// half-size target gm+0x8A8 -> the back buffer, SRCALPHA / INVSRCALPHA, PS gm+0x478. Taps: pow(s, K)
// four times with K = pow(-1.1, 3) = -1.331, unclamped, over the 320x240 texel rectangle.
void DrawScreenBlur2(const float *p)
{
    char *gm = (char *)&g_graphicsManager;
    double k = powf(-1.1f, 3.0f);
    float hw = (float)(Mvp_GmInt(0x4F8) / 2), hh = (float)(Mvp_GmInt(0x4FC) / 2);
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
    // the safe rectangle, each corner written field by field: x is stored before the y expression's
    // unsigned conversion branch (0x47E9x, 0x47F17), which named left/top/right/bottom locals sink (f25a)
    float ym = (float)Mvp_GmInt(0x9B8);
    v[0].x = (float)Mvp_GmInt(0x9B0);
    v[0].y = (float)(DWORD)Mvp_GmInt(0x604) + ym;
    v[0].z = 0.0f;
    v[0].rhw = 1.0f;
    v[0].diffuse = diffuse;
    v[1].x = (float)Mvp_GmInt(0x3BC) - (float)Mvp_GmInt(0x9B4);
    v[1].y = (float)(DWORD)Mvp_GmInt(0x604) + ym;
    v[1].z = 0.0f;
    v[1].rhw = 1.0f;
    v[1].diffuse = diffuse;
    v[2].x = (float)Mvp_GmInt(0x3BC) - (float)Mvp_GmInt(0x9B4);
    v[2].y = (float)(DWORD)Mvp_GmInt(0x60C) - ym;
    v[2].z = 0.0f;
    v[2].rhw = 1.0f;
    v[2].diffuse = diffuse;
    v[3].x = (float)Mvp_GmInt(0x9B0);
    v[3].y = (float)(DWORD)Mvp_GmInt(0x60C) - ym;
    v[3].z = 0.0f;
    v[3].rhw = 1.0f;
    v[3].diffuse = diffuse;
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
