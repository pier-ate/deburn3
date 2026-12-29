// Harness driver for src/cg1/render2d/batch2d.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
// (b4x: d3d8.h's inline SetVertexShaderConstant names ..Constant1 and ..Constant4 in arms that fold away)
#include "cg1/twod.h"
#include "rw/rwcore.h"
#include "frontend/feheap.h"
#include "core/vec4.h"
#include "common/pin.h"
#include "common/align.h"
#include "common/conv.h"
#include "render/eatrax.h"
#include "render/carmeshdraw.h"
#include "frontend/feicons.h"
#include "cg1/fenode.h"
#include "cg1/spheretree.h"
#include "app/racetask.h"
#include "frontend/fecommon.h"

CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
C2DTexture *g_2dTexture;
C2DTexture *g_2dBoundTexture;
unsigned int g_2dBatchCount;
// g_2dTexelBias: defined in src/cg1/render2d/batch2d.cpp (tools/datadefs.py)
static void (*volatile g_hook)();
static volatile int g_sink;
static void *volatile g_pal;
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_pal = palette;
    g_hook();
    return;
}
PIN_FUNC(D3DDevice_SetPalette);
// 0x34F440 D3DDevice_CreateVertexShader (stdcall, four stack arguments; non-LTCG library function)
static const void *volatile g_vsSink;
extern "C" long __stdcall D3DDevice_CreateVertexShader(const unsigned long *decl, const unsigned long *func, unsigned long *handle, unsigned long usage)
{
    g_vsSink = decl;
    g_vsSink = func;
    *handle = usage;
    g_hook();
    return 0;
}
PIN_FUNC(D3DDevice_CreateVertexShader);
extern const unsigned long g_2dVSDecl[];
extern unsigned long g_2dVSProgram[];
extern unsigned long g_2dVSHandle;

unsigned char g_d3dDirtyFlags;
unsigned g_d3dVSConstShadow[8];
extern unsigned g_2dVSConst[];
extern int g_2dPrim;
struct C2DVertex { CVec2 pos, uv; unsigned colour, pad14; };
C2DVertex g_2dVerts[256];
// g_2dTextureFilter: defined in src/cg1/render2d/batch2d.cpp (tools/datadefs.py)
extern int g_2dFilterTable[];  extern int g_2dAddressVTable[];  extern int g_2dAddressUTable[];
// esc62: sized past the highest index the src uses ([0x13 * 4]); at [16] the stores ran into the next globals and
// tools/datacheck.py read them as wrong-global operands
int g_stageStateValue[0x100], g_stageStateQueued[0x100], g_stageStateCount[4], g_stageStateList[0x400];

// 0x34F9A0 (reg=ECX, data=EDX, count on the stack, ret 4)
extern "C" void D3DFASTCALL D3DDevice_SetVertexShaderConstantNotInlineFast(INT reg, CONST void *data, DWORD count)
{
    g_sink = reg + (int)data + count;
    g_hook();
}
PIN_FUNC(D3DDevice_SetVertexShaderConstantNotInlineFast);
void *volatile g_escDirtyFlags = &g_d3dDirtyFlags;      // part of the device object: a store through D3D__pDevice may change it
// (b4x) d3d8ltcg's body, which LTCG expands at the calls: the shadow copy of the constants (D3D__Device + 8 bit 4, 0x35FDF8 + reg * 16)
extern "C" extern __forceinline void D3DFASTCALL D3DDevice_SetVertexShaderConstantNotInline(INT reg, CONST void *data, DWORD count)
{
    if (!(g_d3dDirtyFlags & 0x10))
        memcpy(g_d3dVSConstShadow + (reg - 0xBE) * 4, data, count * 4);
    D3DDevice_SetVertexShaderConstantNotInlineFast(reg, data, count);
}
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size)
{
    g_sink = mode + b + a + size;
    g_hook();
}
PIN_FUNC(RwXbDrawWithState);

// 0x34E1B0 D3DDevice_SetScissors (stdcall, three stack arguments; non-LTCG library function)
static const void *volatile g_scissorSink;
extern "C" void __stdcall D3DDevice_SetScissors(DWORD count, BOOL exclusive, const D3DRECT *rects)
{
    g_scissorSink = rects;
    g_hook();
    return;
}
PIN_FUNC(D3DDevice_SetScissors);
static volatile int g_ret;
void Set2DScissor(const CVec2 *lo, const CVec2 *hi);
int Apply2DPoolClip(int acc, CFeHeapLayer *rec);
// 0x1C17F0: size=EAX, layers=ECX, view=EDX; bytesLeft is never read (g20: as in the real body)
int InitPoolView2D(int size, int layers, CSpriteView *view, int bytesLeft)
{
    g_sink = size;
    g_sink = layers;
    g_sink = (int)view;
    g_hook();
    return ++g_ret;
}
// RenderWare (non-LTCG, cdecl): 0x1DABA0 / 0x1DABD0, one stack argument.
static volatile int g_sinkPS;
void RwXbSetVertexShader(RwUInt32 handle) { g_sink = handle; g_hook(); }
void RwXbSetPixelShader(RwUInt32 handle) { g_sinkPS = handle; g_hook(); }
PIN_FUNC(RwXbSetVertexShader);
PIN_FUNC(RwXbSetPixelShader);
// 0x34C750 D3D::DestroyResource (resource in EDI, held across its calls and used after them).
static void (*volatile g_d3dFree)(void *, DWORD);
volatile DWORD g_d3dDestroySink;
namespace D3D { void __stdcall DestroyResource(D3DResource *res); }   // as src/cg1/render2d/batch2d.cpp declares it
__declspec(noinline) void __stdcall D3D::DestroyResource(D3DResource *res)
{
    DWORD type = res->Common & D3DCOMMON_TYPE_MASK;
    if (type != D3DCOMMON_TYPE_SURFACE || (int)res->Common < 0)
        g_d3dFree(res, 1);
    g_d3dFree(res, 2);
    if (type == D3DCOMMON_TYPE_SURFACE)
        g_d3dDestroySink = res->Data;
    g_d3dFree(res, 0x24800000);
}
extern int g_2dScissorMode;                           // 0x4A1B60
bool g_2dZTest;                        // 0x4A1B98 (state2d.cpp)
extern D3DVIEWPORT8 g_2dViewport;
// 0x1C17A0: this=EDI
void CGt2dScene::SaveRect()
{
    int keep = g_ret;
    g_sink = (int)this;
    g_hook();
    g_sink = *(int *)this + keep;
    g_hook();
    g_sink = keep + (int)m_root;
    g_ret = keep;
    g_ret = keep + 1;
}
// 0x1BEF30: align=EAX, size=EBX, this=ESI, count/init/memory on the stack (ret 0xC)
void CPool::Init(int size, int align, int count, const void *init, void *memory, int memoryBytes)
{
    CONV_STACK(count);
    CONV_STACK(init);
    CONV_STACK(memory);
    g_sink = align;
    m_block = (SPoolNode *)memory;
    m_count = count;
    m_free = (SPoolNode *)init;
    int t = g_ret;
    g_hook();
    m_stride = size;
    m_align = t;
    g_hook();
    m_align = size;
    m_count = t;
    m_free = (SPoolNode *)this;
    m_block = (SPoolNode *)this;
    g_ret = t;
    m_stride = (int)this;
}
// 0x1C1740: this=ECX
void CGt2dFrame::FreeChildren() { g_sink <<= (int)this; g_hook(); }
// 0x1BEFF0: this=ESI
void CPool::RebuildFreeList()
{
    g_hook();
    g_sink = (int)m_block;
    m_count = m_stride;
}
void Flush2D();
// InitSpriteView 0x1C6660: not pinned (esc293): an LTCG-custom __stdcall(nodeCount, totalSize, ...), as in the
// final link (the old PIN_FUNC of the __fastcall form kept ECX/EDX here only; the final link dropped totalSize).
extern int g_2dModeTab3[];  extern int g_2dModeTab2[];  extern int g_2dModeTab1[];  extern int g_2dModeTab0[];  extern int g_2dMode;
int g_rsQueuedTab[256], g_rsValueTab[256];
S2dScratch g_2dScratch;                 // 0x0049FAD0 corners[508], 0x004A0AB0 uvs[508]
static void (*volatile g_primHook)();
int g_rsCount, g_rsList[64];  

// The game's callers hold aligned frames: provider helper, then the direct call.
static __declspec(noinline) void DrawRectsAligned(CVec4 *col, const CVec2 *origin, int count)
{
    ALIGN_PROVIDER();
    Draw2DRects((const C2DColour *)col, origin, g_2dCorners, count, g_2dUVs);
}

static __declspec(noinline) void FlatRectsAligned(const CVec2 *rects, const CVec4 *col, const CVec2 *origin, int count)
{
    ALIGN_PROVIDER();
    Draw2DFlatRects(col, origin, rects, count);
}

static __declspec(noinline) void GradientAligned(const CVec4 *c0, CFeSpriteDef *spr, const CVec2 *v2, const CVec4 *c1, int style)
{
    ALIGN_PROVIDER();
    SetupGradientRect(c0, spr, v2, v2 + 1, v2 + 2, c1, style);
}

void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count);   // esc99 order
// 0x1C7710 with origin declared before pts (pending the include/cg1/twod.h merge; see the src note).
void Draw2DTexturedStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count, const CVec2 *uvs);
static __declspec(noinline) void TexStripAligned(const CVec2 *pts, const CVec4 *col, const CVec2 *origin, int count, const CVec2 *uvs)
{
    ALIGN_PROVIDER();
    Draw2DTexturedStrip(col, origin, pts, count, uvs);
}
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours);
static __declspec(noinline) void ColVertsAligned(const CVec2 *pts, const CVec4 *col, const CVec2 *origin, int count, const CVec2 *uvs)
{
    ALIGN_PROVIDER();
    Draw2DColouredVerts(origin, pts, count, uvs, col);
}
static __declspec(noinline) void QuadAligned(const CVec2 *pts, const CVec4 *col, const CVec2 *origin, int count)
{
    ALIGN_PROVIDER();
    DrawFeColouredQuad(origin, pts, count, col);
}
static __declspec(noinline) void StripAligned(const CVec2 *pts, const CVec4 *col, const CVec2 *origin, int count)
{
    ALIGN_PROVIDER();
    Draw2DStrip(col, origin, pts, count);
}

// 0x1C7EC0 DrawFeColouredQuad is defined in src (p292_cg1).
void DrawFeTwoToneRect(CFeSpriteDef *spr, void *ctx);
// 0x1C6020 has no direct callers (stored as a draw callback): keep it alive.
void *volatile g_pinTwoTone = (void *)&DrawFeTwoToneRect;
void DrawFeTwoToneRectB(CFeSpriteDef *spr, void *ctx);
void Init2DState();
void *volatile g_pinInit2D = (void *)&Init2DState;
void *volatile g_pinTwoToneB = (void *)&DrawFeTwoToneRectB;

// Draw2DStrip's game sites (0xB5681, 0xCFA7C: pts a stack array, count 4 / 3; 0xC81BE: pts the global
// 0x49FB80, count 4) and Draw2DTexturedStrip's (0x4A332: stack arrays; 0x4E8E3: pts 0x49FAD0 global,
// uvs 0x4A0AB0 global): second driver sites with stack-local points and a constant count (esc156).
static __declspec(noinline) void StripLocalSite(const CVec4 *col, const CVec2 *origin, const CVec2 *src)
{
    ALIGN_PROVIDER();
    CVec2 pts[4];
    for (int i = 0; i < 4; i++)
        pts[i] = src[i];
    Draw2DStrip(col, origin, pts, 4);
}
static __declspec(noinline) void TexStripLocalSite(const CVec4 *col, const CVec2 *origin, const CVec2 *src)
{
    ALIGN_PROVIDER();
    CVec2 pts[4], uvs[4];
    for (int i = 0; i < 4; i++) {
        pts[i] = src[i];
        uvs[i] = src[i + 4];
    }
    Draw2DTexturedStrip(col, origin, pts, 4, uvs);
}

// CSpriteView::Render has three game sites, all Render(0, view->numPools): 0x16C6D (this=0x557A20, a
// global view), 0x2EBD1 and 0x536E8 (this=ESI). Two driver sites with firstPool = 0 (esc156).
CSpriteView g_renderSiteView;           // stands in for the global view at 0x557A20
static __declspec(noinline) void RenderSiteGlobal()
{
    g_renderSiteView.Render(0, g_renderSiteView.numPools);
}
static __declspec(noinline) void RenderSiteView(CSpriteView *view)
{
    view->Render(0, view->numPools);
}

// CFeSpritePool::Alloc has ~380 game sites: 0x163A5 (this=0x45BAD0 constant, layer 0, parent a global),
// 0x4C051/0x4D28E/0x4EE0B (this = lea [n*0x70 + base + 0x14], layer = movsx word +1, parent [x+8]).
static __declspec(noinline) void AllocSiteConst(int parent)
{
    g_sink = (int)g_frontEndShared.m_spritePool.Alloc(parent, 0);
}
static __declspec(noinline) void AllocSitePtr(CFeSpritePool *dict, const short *lay, int parent)
{
    g_sink = (int)dict->Alloc(parent, *lay + 1);
}

// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_2dBoundTexture
// esc329: re-escaped g_2dTexelBias (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape[] = { &g_frontEndShared.m_spritePool.m_layers, &g_2dTexture, &g_2dTexelBias };

extern "C" __declspec(dllexport) void HarnessEntry(int which, C2DTexture *tex, void *mem, short layer, float x, float y,
                                                   CSpriteView *view, int count, CVec4 *col, CFeSpriteDef *spr,
                                                   const CVec2 *v2, CFeHeapLayer *rec)
{
    switch (which) {
    case 0: Set2DTextureOutOfLine(tex); break;
    case 1: g_frontEndShared.m_spritePool.Free(layer, mem); break;
    case 2: Set2DTexelBias(x, y); break;
    case 3: Flush2D(); break;
    case 4: AllocSiteConst(count); AllocSitePtr((CFeSpritePool *)mem, &layer, count); break;
    case 5: RenderSiteGlobal(); RenderSiteView(view); break;
    case 6: InitSpriteView(count, 0xF0, view, layer, count, mem); break;
    case 7: Set2DTextureAddress(count); break;
    case 8: Set2DTextureFilter(count); break;
    case 9: g_sink = Apply2DPoolFlags(rec, count); break;
    case 10: g_sink = Pack2DColour(col); break;
    case 12: DrawRectsAligned(col, v2, count); break;
    case 14: SetupMovieSprite(spr, v2 + 2, col, v2 + 1, v2, &g_frontEnd.m_movie); break;
    case 15: GradientAligned(col, spr, v2, col + 1, count); break;
    case 16: view->Reset(); break;
    case 17: SetupMovieSpriteWithBorder(spr, v2 + 2, col, v2 + 1, v2, v2 + 3, &g_frontEnd.m_movie); break;
    case 18: Set2DMode(count); break;
    case 20: HudBeginBatch(); break;
    case 19: Draw2DTriangles(col, count, v2, v2 + 1, v2 + 2); break;
    case 13: Set2DPrimitive(count); break;
    case 21: Set2DScissor(v2 + 1, v2); break;
    case 22: g_sink = Apply2DPoolClip(count, rec); break;
    case 25: TexStripAligned(g_2dCorners, col, v2, count, g_2dUVs); TexStripLocalSite(col, v2, v2 + 2); break;
    case 24: StripAligned(g_2dCorners, col, v2, count); StripLocalSite(col, v2, v2 + 2); break;
    case 27: ColVertsAligned(g_2dCorners, col, v2, count, g_2dUVs); break;
    case 26: QuadAligned(g_2dCorners, col, v2, count); break;
    case 23: FlatRectsAligned(g_2dCorners, col, v2, count); break;
    case 11: spr->SetupTwoToneRect(v2, v2 + 1, v2 + 2, (int)x, (int)y, count); break;
    }
}
