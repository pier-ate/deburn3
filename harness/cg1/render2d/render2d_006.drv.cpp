// Harness driver for src/cg1/render2d/render2d_006.cpp.
#include "cg1/twod.h"
#include "rw/rwcore.h"
#include "frontend/feheap.h"
#include "core/vec4.h"
#include "common/pin.h"
#include "common/align.h"
#include "common/conv.h"
#include "render/eatrax.h"
#include "render/radialblur.h"
#include "frontend/feicons.h"
#include "cg1/fenode.h"
#include "cg1/spheretree.h"
#include "app/racetask.h"
#include "frontend/fecommon.h"

CFeTexDict g_feTexDict;
C2DTexture *g_2dTexture;
C2DTexture *g_2dBoundTexture;
unsigned int g_2dBatchCount;
// g_2dTexelBias: defined in src/cg1/render2d/render2d_006.cpp (tools/datadefs.py)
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
extern const unsigned long g_2dVSDecl[4] = {1, 2, 3, 4};
extern const unsigned long g_2dVSProgram[4] = {5, 6, 7, 8};
unsigned long g_2dVSHandle;

unsigned char g_d3dDirtyFlags;
unsigned g_d3dVSConstShadow[8];
unsigned g_2dVSConst[8];
int g_2dPrimTable[8][3];
int g_2dPrim;
struct C2DVertex { CVec2 pos, uv; unsigned colour, pad14; };
C2DVertex g_2dVerts[256];
// g_2dStateB: defined in src/cg1/render2d/render2d_006.cpp (tools/datadefs.py)
int g_2dStateATab0[4], g_2dStateATab1[4], g_2dStateBTab[4];
// esc62: sized past the highest index the src uses ([0x13 * 4]); at [16] the stores ran into the next globals and
// tools/datacheck.py read them as wrong-global operands
int g_blurSlotValue[0x100], g_blurSlotQueued[0x100], g_blurSlotCount[4], g_blurSlotList[0x400];
PFN_FeSpriteDraw g_2dRectDraw[4];

// 0x34F9A0 D3DDevice_SetVertexShaderConstantNotInlineFast (reg=ECX, data=EDX, count on the stack, ret 4)
void __fastcall D3D_SetVSConstNotInlineFast(int reg, const void *data, int count)
{
    g_sink = reg + (int)data + count;
    g_hook();
}
PIN_FUNC(D3D_SetVSConstNotInlineFast);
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
int Step2DPool(int acc, CFeHeapLayer *rec);
// 0x1C17F0: size=EAX, layers=ECX, view=EDX
int InitPoolView2D(int size, int layers, CSpriteView *view)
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
__declspec(noinline) void D3D_DestroyResource(D3DResource *res)
{
    DWORD type = res->Common & D3DCOMMON_TYPE_MASK;
    if (type != D3DCOMMON_TYPE_SURFACE || (int)res->Common < 0)
        g_d3dFree(res, 1);
    g_d3dFree(res, 2);
    if (type == D3DCOMMON_TYPE_SURFACE)
        g_d3dDestroySink = res->Data;
    g_d3dFree(res, 0x24800000);
}
int g_2dModeB;                           // 0x4A1B60
bool g_2dState8F;                        // 0x4A1B98 (render2d_007.cpp)
D3DVIEWPORT8 g_2dViewport;               // 0x4A1B7C
// 0x1C17A0: this=EDI
void CFeNodeOwner::SaveRect()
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
void CPool::Init(int size, int align, int count, const void *init, void *memory)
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
void CFeNode::FreeChildren() { g_sink <<= (int)this; g_hook(); }
// 0x1BEFF0: this=ESI
void CPool::RebuildFreeList()
{
    g_hook();
    g_sink = (int)m_block;
    m_count = m_stride;
}
void Flush2D();
PIN_FUNC(InitSpriteView);
CFeCamera g_feCamera;
int g_2dState;
int g_2dMode, g_2dModeTab0[8], g_2dModeTab1[8], g_2dModeTab2[8], g_2dModeTab3[8];
int g_rsQueuedTab[256], g_rsValueTab[256];
CVec2 g_2dCorners[508], g_2dUVs[508];
static void (*volatile g_primHook)();
int g_rsQueued, g_rsCount, g_rsList[64], g_rsValue;

// The game's callers hold aligned frames: provider helper, then the direct call.
static __declspec(noinline) void DrawRectsAligned(CVec4 *col, const CVec2 *origin, int count)
{
    ALIGN_PROVIDER();
    Draw2DRects((const C2DColour *)col, origin, g_2dCorners, count, g_2dUVs);
}

static __declspec(noinline) void FlatRectsAligned(const CVec2 *rects, const CVec4 *col, const CVec2 *origin, int count)
{
    ALIGN_PROVIDER();
    Draw2DFlatRects(rects, col, origin, count);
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
void DrawFeColouredQuad(const CVec2 *corners, const CVec2 *origin, int count, const CVec4 *colours);
static __declspec(noinline) void ColVertsAligned(const CVec2 *pts, const CVec4 *col, const CVec2 *origin, int count, const CVec2 *uvs)
{
    ALIGN_PROVIDER();
    Draw2DColouredVerts(pts, origin, count, uvs, col);
}
static __declspec(noinline) void QuadAligned(const CVec2 *pts, const CVec4 *col, const CVec2 *origin, int count)
{
    ALIGN_PROVIDER();
    DrawFeColouredQuad(pts, origin, count, col);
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

void *volatile harness_escape[] = { &g_feTexDict.m_layers, &g_2dTexture, &g_2dBoundTexture, &g_2dTexelBias };

extern "C" __declspec(dllexport) void HarnessEntry(int which, C2DTexture *tex, void *mem, short layer, float x, float y,
                                                   CSpriteView *view, int count, CVec4 *col, CFeSpriteDef *spr,
                                                   const CVec2 *v2, CFeHeapLayer *rec)
{
    switch (which) {
    case 0: Set2DTextureOutOfLine(tex); break;
    case 1: g_feTexDict.Free(layer, mem); break;
    case 2: Set2DTexelBias(x, y); break;
    case 3: Flush2D(); break;
    case 4: g_sink = (int)g_feTexDict.Alloc(count, layer); break;
    case 5: view->Render(layer, count); break;
    case 6: InitSpriteView(0xF0, count, view, layer, count, mem); break;
    case 7: Set2DStateA(count); break;
    case 8: Set2DStateB(count); break;
    case 9: g_sink = Apply2DPoolFlags(rec, count); break;
    case 10: g_sink = Pack2DColour(col); break;
    case 12: DrawRectsAligned(col, v2, count); break;
    case 14: g_feCamera.Setup(spr, v2, v2 + 2, col, v2 + 1); break;
    case 15: GradientAligned(col, spr, v2, col + 1, count); break;
    case 16: view->Reset(); break;
    case 17: g_feCamera.SetupScaled(spr, v2 + 2, col, v2, v2 + 3, v2 + 1); break;
    case 18: Set2DMode(count); break;
    case 20: HudBeginBatch(); break;
    case 19: Draw2DTriangles(count, col, v2, v2 + 1, v2 + 2); break;
    case 13: Set2DPrimitive(count); break;
    case 21: Set2DScissor(v2 + 1, v2); break;
    case 22: g_sink = Step2DPool(count, rec); break;
    case 25: TexStripAligned(g_2dCorners, col, v2, count, g_2dUVs); break;
    case 24: StripAligned(g_2dCorners, col, v2, count); break;
    case 27: ColVertsAligned(g_2dCorners, col, v2, count, g_2dUVs); break;
    case 26: QuadAligned(g_2dCorners, col, v2, count); break;
    case 23: FlatRectsAligned(g_2dCorners, col, v2, count); break;
    case 11: spr->SetupScaledRect(v2, v2 + 1, v2 + 2, (int)x, (int)y, count); break;
    }
}
