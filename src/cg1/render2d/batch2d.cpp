// The bottom of the 2D library: rectangles, strips and triangles are collected in one vertex buffer and drawn when it is
// full or a state changes; also the 2D shader, blend modes, scissor and the pool of sprite blocks.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/smallranges.h"
#define TWOD_PLAIN_SCRATCH              // must stay: it decides where g_2dScratch lies in memory
#include "cg1/twod.h"
#undef TWOD_PLAIN_SCRATCH
#include "frontend/feheap.h"
#include "core/conv.h"
#include <string.h>
#include "core/ftoi.h"
#include "core/maths.h"          // MinF
#include "core/byval.h"          // Get
#include "core/vec4.h"
#include "vehicle/collisionhull.h"      // Vec4Min
#include "render/eatrax.h"              // CSpriteView
#include "render/carmeshdraw.h"         // g_blurSlot* (the render-state change queue)
#include "frontend/feicons.h"           // CFeSpriteDef
#include "cg1/fenode.h"                 // CGt2dScene
#include "cg1/spheretree.h"            // CPool
#include "app/racetask.h"               // Begin2D / End2D
#include "frontend/fecommon.h"
#include "frontend/feview.h"            // Set2DRenderStates
#include <xtl.h>
#include "rw/rwcore.h"                // RwXbSetVertexShader / RwXbSetPixelShader

// The file's own constant in front of its tables (0x003A7C10).
const float krColourScale = 255.0f;                                     // no reader found
inline float UnplacedConstants567(float r) { return r * krColourScale; }

// The 2D library's tables and state, defined at the end of the file.
extern unsigned      g_2dVSConst[8];            // 0x004A1AE0
extern const int     g_2dPrimTable[][3];        // 0x003A7C28
extern int           g_2dPrim;                  // 0x004A1AD0
extern struct C2DVertex g_2dVerts[];            // 0x00752F78
extern int           g_rsCount;                 // 0x0075DB60
extern int           g_rsList[];                // 0x0075DE20
extern int           g_rsQueuedTab[];           // 0x0075DB80 + id * 4
extern int           g_rsValueTab[];            // 0x0075D4A0 + id * 4
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50 (cdecl)

// Component-wise MinF (both vectors arrive by value: the game copies them to locals first).
static __forceinline CVec2 Vec2MinS(const CVec2 &v, const CVec2 &w)
{
    CONV_ALIGN16_OBJ();
    CVec2 a;
    a = CVec2(v.x, v.y);
    CVec2 m;
    m = CVec2(w.x, w.y);
    float x = MinF(a.x, m.x);
    float y = MinF(a.y, m.y);
    return CVec2(x, y);
}

// A vector limited to (hx, hy); it also forms prod.y = a.y * b.y first, because the game computes that product between
// the limits and the copy of src. The order of the parameters must stay.
static __forceinline CVec2 MinXYWithProductY(const CVec2 &src, float hy, float hx, CVec2 &prod, const CVec2 &a,
                                             const CVec2 &b)
{
    CONV_ALIGN16_OBJ();
    prod.y = a.y * b.y;
    CVec2 v;
    v = CVec2(src.x, src.y);
#if defined(_M_IX86)
    float x, y;
    {
        float t = v.x;
        __asm movss xmm0, t
        __asm minss xmm0, hx
        __asm movss x, xmm0
    }
    {
        float t = v.y;
        __asm movss xmm0, t
        __asm minss xmm0, hy
        __asm movss y, xmm0
    }
    return CVec2(x, y);
#else
    return CVec2(MinF(v.x, hx), MinF(v.y, hy));
#endif
}

// ---- 2D library internals -----------------------------------------------------------------
extern unsigned      g_2dVSConst[8];            // 0x004A1AE0
extern const int     g_2dPrimTable[][3];        // 0x003A7C28, 12 bytes per primitive kind
extern int           g_2dPrim;                  // 0x004A1AD0
extern struct C2DVertex g_2dVerts[];            // 0x00752F78
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50 (cdecl)
// ==== end datadefs ====

// The 2D vertex (24 bytes) as the rectangle batches write it.
struct C2DVertex
{
    CVec2    pos;
    CVec2    uv;
    unsigned colour;
    unsigned pad14;
};

enum { COLOUR_CHANNELS = D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE };   // D3DRS_COLORWRITEENABLE

// RenderWare's queue of changed render states (g_rwXbRenderState in rw/rwcore.h is the array of the values).
extern int g_rsCount;                   // 0x0075DB60
extern int g_rsList[];                  // 0x0075DE20
extern const int g_2dPrimTable[][3];          // 0x003A7C28

extern int g_rsQueuedTab[];             // 0x0075DB80 + id * 4
extern int g_rsValueTab[];              // 0x0075D4A0 + id * 4
extern int g_rsQueuedTab[];             // 0x0075DB80 + id * 4
extern int g_rsValueTab[];              // 0x0075D4A0 + id * 4
// 0x1C7EC0, further down: a strip of `count` corners with one colour per corner.
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours);

void Set2DMode(int mode);                       // 0x001C82E0 (mode=ESI)
void Set2DTextureAddress(int index);
void Set2DTextureFilter(int index);
void Set2DScissor(const CVec2 *lo, const CVec2 *hi);   // 0x001C8510 (hi=EAX, lo=ECX)
extern int            g_2dScissorMode;                // 0x004A1B60, E2DScissorMode
void Flush2D();
void Set2DScissor(const CVec2 *lo, const CVec2 *hi);
void Flush2D();

// Moves the first block of the list's heap free list to the front of its used list; 0 if the heap is empty.
// Both arms must store b->next themselves.
static inline CFeBlock *FeMoveBlock(CFeBlockList *list)
{
    CFeHeap *heap = list->heap;
    CFeBlock *b = heap->freeList;
    if (!b)
        return 0;
    heap->freeList = b->next;
    if (b->next)
        b->next->prev = 0;
    CFeBlock *used = list->used;
    if (!used) {
        b->next = used;
    } else {
        b->next = used;
        used->prev = b;
    }
    list->used = b;
    return b;
}
S2dScratch g_2dScratch;                                  // 0x0049FAD0 used in batch2d.cpp
CGtTexture *g_2dTexture;                                   // 0x004A1B78 (the same)





// FUNCTION: 0x001c6850 ?Alloc@CFeSpritePool@@QAEPAUCFeSpriteDef@@HH@Z
// Takes a free node from the layer's heap, puts it on the layer's used list and tags it with
// `parent` (+0x38 of the payload).
CFeSpriteDef *CFeSpritePool::Alloc(int parent, int layer)
{
    CONV_STACK(parent);
    // Equal arms: no instruction, no effect on the value; they give the game's base / index order in the two entry loads.
    CFeBlock *block = FeMoveBlock(&m_layers[layer ? layer : layer].blocks);
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)spr->nodeBytes = parent;
    return spr;
}

// FUNCTION: 0x001c68c0
// Returns a sprite block to its layer's heap. The parameter order (layer first) must stay.
void CFeSpritePool::Free(int layer, void *mem)
{
    CONV_STACK_THIS();
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &m_layers[layer].blocks;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

// FUNCTION: 0x001c6920
// Packs a 0..1 colour into 0xAARRGGBB.
unsigned Pack2DColour(const CVec4 *c)
{
    CVec4 s = *c * 255.0f;
    return ((((FloatToInt(s.w) << 8) | FloatToInt(s.x)) << 8 | FloatToInt(s.y)) << 8) | FloatToInt(s.z);
}

// The g_stageState* arrays are RenderWare's queue of changed texture stage states (carmeshdraw.cpp's SetCarStageState, expanded here for
// stage 0): state `id` of the stage is at g_stageStateQueued/Value[id * 4].
extern int g_2dTextureAddress;                  // 0x004A1B20
extern int g_2dAddressUTable[];            // 0x004A1B24
extern int g_2dAddressVTable[];            // 0x004A1B68
extern int g_2dTextureFilter;                  // 0x004A1B64
extern int g_2dFilterTable[];             // 0x004A1B54

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
int g_2dTextureFilter;                                          // 0x004a1b64
int g_2dTextureAddress;                                          // 0x004a1b20

// FUNCTION: 0x001c69c0
// Submits the queued 2D vertices and resets the batch.
void Flush2D()
{
    D3DDevice_SetVertexShaderConstant(94, g_2dVSConst, 2);      // expands to a copy of the values and a call of 0x34F9A0
    RwXbDrawWithState(g_2dPrimTable[g_2dPrim][0], g_2dBatchCount, (int)g_2dVerts, 0x18);
    g_2dBatchCount = 0;
}
void Set2DPrimitive(int prim);          // 0x001C6A20 (prim=ESI)

// FUNCTION: 0x001c6a20
// Selects the primitive kind (esi = prim), a row of g_2dPrimTable: flushes the batch, then flat or smooth shading and whether
// stage 0 multiplies the colour by the texture.
void Set2DPrimitive(int prim)
{
    if (prim != g_2dPrim) {
        if (g_2dBatchCount > 0)
            Flush2D();
        int a = g_2dPrimTable[prim][1];
        if (!g_rsQueuedTab[D3DRS_SHADEMODE]) {
            g_rsList[g_rsCount] = D3DRS_SHADEMODE;
            g_rsQueuedTab[D3DRS_SHADEMODE] = 1;
            g_rsCount++;
        }
        int b = g_2dPrimTable[prim][2];
        g_rsValueTab[D3DRS_SHADEMODE] = a;
        if (!g_stageStateQueued[D3DTSS_COLOROP * 4]) {
            g_stageStateQueued[D3DTSS_COLOROP * 4] = 1;
            g_stageStateList[g_stageStateCount[0] * 4] = D3DTSS_COLOROP;
            g_stageStateCount[0]++;
        }
        g_stageStateValue[D3DTSS_COLOROP * 4] = b;
        if (!g_stageStateQueued[D3DTSS_ALPHAOP * 4]) {
            g_stageStateQueued[D3DTSS_ALPHAOP * 4] = 1;
            g_stageStateList[g_stageStateCount[0] * 4] = D3DTSS_ALPHAOP;
            g_stageStateCount[0]++;
        }
        g_stageStateValue[D3DTSS_ALPHAOP * 4] = b;
        g_2dPrim = prim;
    }
}

// FUNCTION: 0x001c6af0
// The out-of-line copy of the header's Set2DTexture (texture in ESI).
void Set2DTextureOutOfLine(C2DTexture *tex)
{
    Set2DTexture(tex);
}

// The 2D library's mode / state tables (defined further down).
extern int g_2dMode;                    // 0x004A1B5C
extern int g_2dSourceBlends[];              // 0x004A1A90
extern int g_2dTargetBlends[];              // 0x004A1AB0
extern int g_2dBlendOps[];              // 0x004A1B00
extern int g_2dColourMasks[];              // 0x004A1B34
extern unsigned long g_2dVSHandle;      // 0x004A1B94
// 0x0034C750 `?DestroyResource@D3D@@YGXPAUD3DResource@@@Z` in d3d8ltcg.lib. It must be
// declared under the library's own name, or the linker does not find it.
namespace D3D { void __stdcall DestroyResource(D3DResource *res); }

// 0x004A1B5C.. : the 2D library's copies of the current state, reset by Begin2D.
extern int            g_2dMode;                 // 0x004A1B5C

// The 2D mode tables and the queued render-state arrays Set2DMode and Set2DPrimitive feed
// (one array each in the game, indexed by render-state id).
extern int g_2dMode;                    // 0x004A1B5C
extern int g_2dSourceBlends[];              // 0x004A1A90
extern int g_2dTargetBlends[];              // 0x004A1AB0
extern int g_2dBlendOps[];              // 0x004A1B00
extern int g_2dColourMasks[];              // 0x004A1B34
extern unsigned long       g_2dVSHandle;        // 0x004A1B94

// FUNCTION: 0x001c6b30
// Puts the device into the 2D library's state. The 2D vertex shader and no pixel shader, the index buffer released, the shader
// constants uploaded, then the queued states: diffuse colour and texture as the arguments for colour and alpha; the blend
// factors, blend operation and colour mask of g_2dMode; blending on; alpha test off; texture addressing by g_2dTextureAddress;
// the filter by g_2dTextureFilter, no mip maps; no z write; no stencil; no culling; the z test by g_2dZTest.
void Set2DRenderStates()
{
    g_2dTexture = NULL;
    RwXbSetVertexShader(g_2dVSHandle);
    RwXbSetPixelShader(0);
    SD3DDeviceIndices *dev = (SD3DDeviceIndices *)D3D__pDevice;
    D3DResource *res = (D3DResource *)dev->indexBuffer;
    if (res) {
        ((DWORD *)res)[2] = dev->time;
        res = (D3DResource *)dev->indexBuffer;
        if (!((res->Common -= 0x80000) & 0x78FFFF))
            D3D::DestroyResource(res);
    }
    dev->indexBuffer = NULL;
    D3DDevice_SetVertexShaderConstant(94, g_2dVSConst, 2);      // as in Flush2D
    if (!g_stageStateQueued[D3DTSS_COLORARG1 * 4]) {
        g_stageStateQueued[D3DTSS_COLORARG1 * 4] = 1;
        g_stageStateList[g_stageStateCount[0] * 4] = D3DTSS_COLORARG1;
        g_stageStateCount[0]++;
    }
    g_stageStateValue[D3DTSS_COLORARG1 * 4] = D3DTA_DIFFUSE;
    if (!g_stageStateQueued[D3DTSS_COLORARG2 * 4]) {
        g_stageStateQueued[D3DTSS_COLORARG2 * 4] = 1;
        g_stageStateList[g_stageStateCount[0] * 4] = D3DTSS_COLORARG2;
        g_stageStateCount[0]++;
    }
    g_stageStateValue[D3DTSS_COLORARG2 * 4] = D3DTA_TEXTURE;
    if (!g_stageStateQueued[D3DTSS_ALPHAARG1 * 4]) {
        g_stageStateQueued[D3DTSS_ALPHAARG1 * 4] = 1;
        g_stageStateList[g_stageStateCount[0] * 4] = D3DTSS_ALPHAARG1;
        g_stageStateCount[0]++;
    }
    g_stageStateValue[D3DTSS_ALPHAARG1 * 4] = D3DTA_DIFFUSE;
    if (!g_stageStateQueued[D3DTSS_ALPHAARG2 * 4]) {
        g_stageStateQueued[D3DTSS_ALPHAARG2 * 4] = 1;
        g_stageStateList[g_stageStateCount[0] * 4] = D3DTSS_ALPHAARG2;
        g_stageStateCount[0]++;
    }
    g_stageStateValue[D3DTSS_ALPHAARG2 * 4] = D3DTA_TEXTURE;
    int sourceBlend = g_2dSourceBlends[g_2dMode];
    if (!g_rsQueuedTab[D3DRS_SRCBLEND]) {
        g_rsList[g_rsCount] = D3DRS_SRCBLEND;
        g_rsQueuedTab[D3DRS_SRCBLEND] = 1;
        g_rsCount++;
    }
    g_rsValueTab[D3DRS_SRCBLEND] = sourceBlend;
    int targetBlend = g_2dTargetBlends[g_2dMode];
    if (!g_rsQueuedTab[D3DRS_DESTBLEND]) {
        g_rsList[g_rsCount] = D3DRS_DESTBLEND;
        g_rsQueuedTab[D3DRS_DESTBLEND] = 1;
        g_rsCount++;
    }
    g_rsValueTab[D3DRS_DESTBLEND] = targetBlend;
    int blendOp = g_2dBlendOps[g_2dMode];
    if (!g_rsQueuedTab[D3DRS_BLENDOP]) {
        g_rsList[g_rsCount] = D3DRS_BLENDOP;
        g_rsQueuedTab[D3DRS_BLENDOP] = 1;
        g_rsCount++;
    }
    g_rsValueTab[D3DRS_BLENDOP] = blendOp;
    int colourMask = g_2dColourMasks[g_2dMode];
    if (!g_rsQueuedTab[D3DRS_COLORWRITEENABLE]) {
        g_rsList[g_rsCount] = D3DRS_COLORWRITEENABLE;
        g_rsQueuedTab[D3DRS_COLORWRITEENABLE] = 1;
        g_rsCount++;
    }
    g_rsValueTab[D3DRS_COLORWRITEENABLE] = colourMask;
    if (!g_rsQueuedTab[D3DRS_ALPHABLENDENABLE]) {
        g_rsList[g_rsCount] = D3DRS_ALPHABLENDENABLE;
        g_rsQueuedTab[D3DRS_ALPHABLENDENABLE] = 1;
        g_rsCount++;
    }
    g_rsValueTab[D3DRS_ALPHABLENDENABLE] = 1;
    if (!g_rsQueuedTab[D3DRS_ALPHATESTENABLE]) {
        g_rsList[g_rsCount] = D3DRS_ALPHATESTENABLE;
        g_rsQueuedTab[D3DRS_ALPHATESTENABLE] = 1;
        g_rsCount++;
    }
    g_rsValueTab[D3DRS_ALPHATESTENABLE] = 0;
    int addressU = g_2dAddressUTable[g_2dTextureAddress];
    if (!g_stageStateQueued[D3DTSS_ADDRESSU * 4]) {
        g_stageStateQueued[D3DTSS_ADDRESSU * 4] = 1;
        g_stageStateList[g_stageStateCount[0] * 4] = D3DTSS_ADDRESSU;
        g_stageStateCount[0]++;
    }
    g_stageStateValue[D3DTSS_ADDRESSU * 4] = addressU;
    int addressV = g_2dAddressVTable[g_2dTextureAddress];
    if (!g_stageStateQueued[D3DTSS_ADDRESSV * 4]) {
        g_stageStateQueued[D3DTSS_ADDRESSV * 4] = 1;
        g_stageStateList[g_stageStateCount[0] * 4] = D3DTSS_ADDRESSV;
        g_stageStateCount[0]++;
    }
    g_stageStateValue[D3DTSS_ADDRESSV * 4] = addressV;
    int filter = g_2dFilterTable[g_2dTextureFilter];
    if (!g_stageStateQueued[D3DTSS_MAGFILTER * 4]) {
        g_stageStateQueued[D3DTSS_MAGFILTER * 4] = 1;
        g_stageStateList[g_stageStateCount[0] * 4] = D3DTSS_MAGFILTER;
        g_stageStateCount[0]++;
    }
    g_stageStateValue[D3DTSS_MAGFILTER * 4] = filter;
    if (!g_stageStateQueued[D3DTSS_MINFILTER * 4]) {
        g_stageStateQueued[D3DTSS_MINFILTER * 4] = 1;
        g_stageStateList[g_stageStateCount[0] * 4] = D3DTSS_MINFILTER;
        g_stageStateCount[0]++;
    }
    g_stageStateValue[D3DTSS_MINFILTER * 4] = filter;
    if (!g_stageStateQueued[D3DTSS_MIPFILTER * 4]) {
        g_stageStateQueued[D3DTSS_MIPFILTER * 4] = 1;
        g_stageStateList[g_stageStateCount[0] * 4] = D3DTSS_MIPFILTER;
        g_stageStateCount[0]++;
    }
    g_stageStateValue[D3DTSS_MIPFILTER * 4] = D3DTEXF_NONE;
    if (!g_rsQueuedTab[D3DRS_ZWRITEENABLE]) {
        g_rsList[g_rsCount] = D3DRS_ZWRITEENABLE;
        g_rsQueuedTab[D3DRS_ZWRITEENABLE] = 1;
        g_rsCount++;
    }
    g_rsValueTab[D3DRS_ZWRITEENABLE] = 0;
    if (!g_rsQueuedTab[D3DRS_STENCILENABLE]) {
        g_rsList[g_rsCount] = D3DRS_STENCILENABLE;
        g_rsQueuedTab[D3DRS_STENCILENABLE] = 1;
        g_rsCount++;
    }
    g_rsValueTab[D3DRS_STENCILENABLE] = 0;
    if (!g_rsQueuedTab[D3DRS_CULLMODE]) {
        g_rsList[g_rsCount] = D3DRS_CULLMODE;
        g_rsQueuedTab[D3DRS_CULLMODE] = 1;
        g_rsCount++;
    }
    g_rsValueTab[D3DRS_CULLMODE] = D3DCULL_NONE;
    if (g_2dZTest) {
        if (!g_rsQueuedTab[D3DRS_ZENABLE]) {
            g_rsList[g_rsCount] = D3DRS_ZENABLE;
            g_rsQueuedTab[D3DRS_ZENABLE] = 1;
            g_rsCount++;
        }
        g_rsValueTab[D3DRS_ZENABLE] = 1;
    } else {
        if (!g_rsQueuedTab[D3DRS_ZENABLE]) {
            g_rsList[g_rsCount] = D3DRS_ZENABLE;
            g_rsQueuedTab[D3DRS_ZENABLE] = 1;
            g_rsCount++;
        }
        g_rsValueTab[D3DRS_ZENABLE] = 0;
    }
}

// FUNCTION: 0x001c6f30
// Ends a 2D batch: queues the default states back (blending, colour mask, repeated and filtered textures, culling, z test, smooth
// shading) and switches the scissors off. The vertices still in the batch are not drawn: Flush2D goes first.
void End2D()
{
    if (!g_rsQueuedTab[D3DRS_SRCBLEND]) {
        g_rsList[g_rsCount] = D3DRS_SRCBLEND;
        g_rsQueuedTab[D3DRS_SRCBLEND] = 1;
        g_rsCount++;
    }
    g_rsValueTab[D3DRS_SRCBLEND] = D3DBLEND_SRCALPHA;
    if (!g_rsQueuedTab[D3DRS_DESTBLEND]) {
        g_rsList[g_rsCount] = D3DRS_DESTBLEND;
        g_rsQueuedTab[D3DRS_DESTBLEND] = 1;
        g_rsCount++;
    }
    g_rsValueTab[D3DRS_DESTBLEND] = D3DBLEND_INVSRCALPHA;
    if (!g_rsQueuedTab[D3DRS_BLENDOP]) {
        g_rsList[g_rsCount] = D3DRS_BLENDOP;
        g_rsQueuedTab[D3DRS_BLENDOP] = 1;
        g_rsCount++;
    }
    g_rsValueTab[D3DRS_BLENDOP] = D3DBLENDOP_ADD;
    if (!g_rsQueuedTab[D3DRS_COLORWRITEENABLE]) {
        g_rsList[g_rsCount] = D3DRS_COLORWRITEENABLE;
        g_rsQueuedTab[D3DRS_COLORWRITEENABLE] = 1;
        g_rsCount++;
    }
    g_rsValueTab[D3DRS_COLORWRITEENABLE] = COLOUR_CHANNELS;
    if (!g_stageStateQueued[D3DTSS_ADDRESSU * 4]) {
        g_stageStateQueued[D3DTSS_ADDRESSU * 4] = 1;
        g_stageStateList[g_stageStateCount[0] * 4] = D3DTSS_ADDRESSU;
        g_stageStateCount[0]++;
    }
    g_stageStateValue[D3DTSS_ADDRESSU * 4] = D3DTADDRESS_WRAP;
    if (!g_stageStateQueued[D3DTSS_ADDRESSV * 4]) {
        g_stageStateQueued[D3DTSS_ADDRESSV * 4] = 1;
        g_stageStateList[g_stageStateCount[0] * 4] = D3DTSS_ADDRESSV;
        g_stageStateCount[0]++;
    }
    g_stageStateValue[D3DTSS_ADDRESSV * 4] = D3DTADDRESS_WRAP;
    if (!g_stageStateQueued[D3DTSS_MAGFILTER * 4]) {
        g_stageStateQueued[D3DTSS_MAGFILTER * 4] = 1;
        g_stageStateList[g_stageStateCount[0] * 4] = D3DTSS_MAGFILTER;
        g_stageStateCount[0]++;
    }
    g_stageStateValue[D3DTSS_MAGFILTER * 4] = D3DTEXF_LINEAR;
    if (!g_stageStateQueued[D3DTSS_MINFILTER * 4]) {
        g_stageStateQueued[D3DTSS_MINFILTER * 4] = 1;
        g_stageStateList[g_stageStateCount[0] * 4] = D3DTSS_MINFILTER;
        g_stageStateCount[0]++;
    }
    g_stageStateValue[D3DTSS_MINFILTER * 4] = D3DTEXF_LINEAR;
    if (!g_stageStateQueued[D3DTSS_MIPFILTER * 4]) {
        g_stageStateQueued[D3DTSS_MIPFILTER * 4] = 1;
        g_stageStateList[g_stageStateCount[0] * 4] = D3DTSS_MIPFILTER;
        g_stageStateCount[0]++;
    }
    g_stageStateValue[D3DTSS_MIPFILTER * 4] = D3DTEXF_LINEAR;
    if (!g_rsQueuedTab[D3DRS_CULLMODE]) {
        g_rsList[g_rsCount] = D3DRS_CULLMODE;
        g_rsQueuedTab[D3DRS_CULLMODE] = 1;
        g_rsCount++;
    }
    g_rsValueTab[D3DRS_CULLMODE] = D3DCULL_CCW;
    if (!g_rsQueuedTab[D3DRS_ZENABLE]) {
        g_rsList[g_rsCount] = D3DRS_ZENABLE;
        g_rsQueuedTab[D3DRS_ZENABLE] = 1;
        g_rsCount++;
    }
    g_rsValueTab[D3DRS_ZENABLE] = 0x1;
    if (!g_rsQueuedTab[D3DRS_SHADEMODE]) {
        g_rsList[g_rsCount] = D3DRS_SHADEMODE;
        g_rsQueuedTab[D3DRS_SHADEMODE] = 1;
        g_rsCount++;
    }
    g_rsValueTab[D3DRS_SHADEMODE] = D3DSHADE_GOURAUD;
    D3DDevice_SetScissors(0, FALSE, NULL);
}

// The 2D library's vertex shader (declaration at 0x3A7C14, microcode at 0x3F7B18) and its handle (0x4A1B94).
extern const unsigned long g_2dVSDecl[];        // 0x003A7C14
// The microcode is a plain array in .data: its header word 0x2078 | 6 << 16 says six instructions, so 25 words. The position is that of
// the vertex, in pixels, plus the x and y of constant 95; its depth comes from the z and w of the same constant. Texture coordinates and
// colour go through as they are.
unsigned long g_2dVSProgram[1 + 6 * 4] = {               // 0x003F7B18
    0x00062078, 0x00000000, 0x0077E01A, 0x08361068, 0x3070E800, 0x00000000, 0x0637E01B, 0x0C3613FC, 0x30181800,
    0x00000000, 0x004740AA, 0xC554186C, 0x20702800, 0x00000000, 0x008760AA, 0xC400286C, 0x30702800, 0x00000000,
    0x0020021B, 0x0836106C, 0x2070F848, 0x00000000, 0x0020041B, 0x0836106C, 0x2070F819,
};

// FUNCTION: 0x001c7150
// Creates the 2D vertex shader and fills the 2D library's render-state tables with their defaults
// (blending and colour mask by 2D mode, texture filter by g_2dTextureFilter, texture addressing by g_2dTextureAddress).
void Init2DState()
{
    D3DDevice_CreateVertexShader(g_2dVSDecl, g_2dVSProgram, &g_2dVSHandle, 0);
    // The batch resets must come first: the zeros are stored in this order (0x4A1B9C, 0x4A1B78, then the tables).
    g_2dBatchCount = 0;
    g_2dTexture = 0;
    g_2dPrim = 10;
    // The modes: 0 blended by the source's alpha, 1 added, 2 subtracted, 3 opaque; 4 to 6 as 0 to 2 but with the alpha that is
    // already in the target; 7 opaque, into the target's alpha only.
    g_2dSourceBlends[0] = D3DBLEND_SRCALPHA; g_2dSourceBlends[1] = D3DBLEND_SRCALPHA;
    g_2dSourceBlends[2] = D3DBLEND_SRCALPHA; g_2dSourceBlends[3] = D3DBLEND_ONE;
    g_2dSourceBlends[4] = D3DBLEND_DESTALPHA; g_2dSourceBlends[5] = D3DBLEND_DESTALPHA;
    g_2dSourceBlends[6] = D3DBLEND_DESTALPHA; g_2dSourceBlends[7] = D3DBLEND_ONE;
    g_2dTargetBlends[0] = D3DBLEND_INVSRCALPHA; g_2dTargetBlends[1] = D3DBLEND_ONE;
    g_2dTargetBlends[2] = D3DBLEND_ONE; g_2dTargetBlends[3] = D3DBLEND_ZERO;
    g_2dTargetBlends[4] = D3DBLEND_INVDESTALPHA; g_2dTargetBlends[5] = D3DBLEND_ONE;
    g_2dTargetBlends[6] = D3DBLEND_ONE; g_2dTargetBlends[7] = D3DBLEND_ZERO;
    g_2dBlendOps[0] = D3DBLENDOP_ADD; g_2dBlendOps[1] = D3DBLENDOP_ADD;
    g_2dBlendOps[2] = D3DBLENDOP_REVSUBTRACT; g_2dBlendOps[3] = D3DBLENDOP_ADD;
    g_2dBlendOps[4] = D3DBLENDOP_ADD; g_2dBlendOps[5] = D3DBLENDOP_ADD;
    g_2dBlendOps[6] = D3DBLENDOP_REVSUBTRACT; g_2dBlendOps[7] = D3DBLENDOP_ADD;
    for (int i = 0; i < 7; i++)
        g_2dColourMasks[i] = COLOUR_CHANNELS;
    g_2dColourMasks[7] = D3DCOLORWRITEENABLE_ALPHA;
    g_2dFilterTable[0] = D3DTEXF_LINEAR;
    g_2dFilterTable[1] = D3DTEXF_POINT;
    // Where the texture is clamped: 0 in both directions, 1 in none (it repeats), 2 in u only, 3 in v only.
    g_2dAddressUTable[0] = D3DTADDRESS_CLAMP; g_2dAddressUTable[1] = D3DTADDRESS_WRAP;
    g_2dAddressUTable[2] = D3DTADDRESS_CLAMP; g_2dAddressUTable[3] = D3DTADDRESS_WRAP;
    g_2dAddressVTable[0] = D3DTADDRESS_CLAMP; g_2dAddressVTable[1] = D3DTADDRESS_WRAP;
    g_2dAddressVTable[2] = D3DTADDRESS_WRAP; g_2dAddressVTable[3] = D3DTADDRESS_CLAMP;
    float *vs = (float *)g_2dVSConst;
    for (int i = 0; i < 8; i++)
        vs[i] = 0.0f;
}
D3DVIEWPORT8 g_2dViewport;                               // 0x004A1B7C

// FUNCTION: 0x001c72f0
// Starts a 2D batch: resets the copies of the state (primitive 10 = none yet; the table has 0 to 9), reads the viewport (the size of
// the render target is asked for as well, but not used) and sets the shader constants: 94 is the scale from pixels to clip
// space (2/w, -2/h), which the shader does not use, 95 the place of the viewport and behind it z and w (Set2DDepth).
void Begin2D()
{
    g_2dBatchCount = 0;
    g_2dPrim = 10;
    g_2dMode = 0;
    g_2dTextureFilter = 0;
    g_2dTextureAddress = 1;
    g_2dZTest = false;
    g_2dScissorMode = SCISSORMODE_OFF;
    D3DSurface *target;
    D3DDevice_GetRenderTarget(&target);
    D3DSURFACE_DESC desc;
    target->GetDesc(&desc);
    target->Release();
    D3DDevice_GetViewport(&g_2dViewport);
    float *vs = (float *)g_2dVSConst;
    vs[0] = 2.0f / (float)g_2dViewport.Width;
    vs[1] = -2.0f / (float)g_2dViewport.Height;
    vs[4] = (float)g_2dViewport.X;
    vs[5] = (float)g_2dViewport.Y;
    Set2DRenderStates();
}

static __forceinline unsigned MinU(unsigned a, unsigned b);     // below, with Draw2DTriangles

// Unsigned minimum. HAND-ASM: the original has `sub` and `cmova` here (0x1C821B), and this compiler never makes a cmov
// from C++.
static __forceinline unsigned MinU(unsigned a, unsigned b)
{
#if defined(_M_IX86)
    unsigned r;
    __asm {
        mov eax, a
        mov ebx, eax
        sub eax, b
        cmova ebx, b
        mov r, ebx
    }
    return r;
#else
    return a < b ? a : b;
#endif
}

// FUNCTION: 0x001c7430
// Queues `count` axis-aligned textured rectangles, corners[2i]/[2i+1] offset by origin. g_2dBatchCount must be read at
// every use, and there must be one pointer per vertex.
void Draw2DRects(const C2DColour *colour, const CVec2 *origin, const CVec2 *corners, int count,
                 const CVec2 *uvs)
{
    if (g_2dScissorMode != SCISSORMODE_NOTHING) {
        unsigned argb = Pack2DColour((const CVec4 *)colour);
        Set2DPrimitive(0);
        // The room is computed once, so every later pass flushes first. A do-while, as in the game: with
        // count 0 it still writes the corners of one rectangle, but does not count them, so nothing is drawn.
        int n = MinU(count, (256 - g_2dBatchCount) >> 2);
        do {
            if (n <= 0) {
                Flush2D();
                n = MinU(count, 0x40);
            }
            C2DVertex *v = &g_2dVerts[g_2dBatchCount];
            count -= n;
            g_2dBatchCount += 4 * n;
            do {
                C2DVertex *v1 = v + 1;
                C2DVertex *v2 = v + 2;
                C2DVertex *v3 = v + 3;
                v->pos = *origin + *corners++;
                v->uv = *uvs++;
                v->colour = argb;
                v2->pos = *origin + *corners++;
                v2->uv = *uvs++;
                v2->colour = argb;
                v1->pos.Set(v->pos.x, v2->pos.y);
                v1->uv.Set(v->uv.x, v2->uv.y);
                v1->colour = argb;
                v3->pos.Set(v2->pos.x, v->pos.y);
                v3->uv.Set(v2->uv.x, v->uv.y);
                v3->colour = argb;
                v += 4;
                n--;
            } while (n > 0);
        } while (count > 0);
    }
}

// Queues `count` untextured axis-aligned rectangles, rects[2i]/[2i+1] offset by origin.
// FUNCTION: 0x001c75c0 Draw2DFlatRects
void Draw2DFlatRects(const CVec4 *colour, const CVec2 *origin, const CVec2 *rects, int count)
{
    // No CONV_STACK(origin) here: it would change every caller (0x18F060). The copies of `rects` must stay.
    // `org`, declared in front of them, keeps the origin the first operand of the sums.
    CONV_STACK(count);
    const CVec2 *org = origin;
    const CVec2 *rects_1 = rects;
    const CVec2 *rects_0 = rects_1;
    if (g_2dScissorMode != SCISSORMODE_NOTHING) {
        unsigned argb = Pack2DColour(colour);
        Set2DPrimitive(1);
        int n = MinU(count, (256 - g_2dBatchCount) >> 2);
        do {
            if (n <= 0) {
                Flush2D();
                n = MinU(count, 0x40);
            }
            C2DVertex *v = &g_2dVerts[g_2dBatchCount];
            count -= n;
            g_2dBatchCount += 4 * n;
            do {
                C2DVertex *v1 = v + 1;
                C2DVertex *v2 = v + 2;
                C2DVertex *v3 = v + 3;
                v->pos = *org + *rects_0++;
                v->colour = argb;
                v2->pos = *org + *rects_0++;
                v2->colour = argb;
                v1->pos.Set(v->pos.x, v2->pos.y);
                v1->colour = argb;
                v3->pos.Set(v2->pos.x, v->pos.y);
                v3->colour = argb;
                v += 4;
                n--;
            } while (n > 0);
        } while (count > 0);
    }
}

// FUNCTION: 0x001c7710
// The textured twin of Draw2DStrip (primitive 2): `count` points (pts[i] + origin) with their uvs and one
// packed colour; a strip already in the batch is joined by a degenerate pair, and a full batch is flushed
// with the last two vertices carried over. The parameter order and the pointer `prev` must stay.
void Draw2DTexturedStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count, const CVec2 *uvs)
{
    // No CONV_STACK here: it would change every caller (0x1C2210).
    if (g_2dScissorMode == SCISSORMODE_NOTHING)
        return;
    unsigned argb = Pack2DColour(colour);
    Set2DPrimitive(2);
    unsigned used = g_2dBatchCount;
    if (used > 0) {
        if (used > 0xFB) {
            Flush2D();
            used = g_2dBatchCount;
        } else {
            const C2DVertex *prev = &g_2dVerts[used - 1];
            g_2dVerts[used] = *prev;
            g_2dVerts[used + 1].pos = *origin + *pts;
            g_2dVerts[used + 1].uv = *uvs;
            g_2dVerts[used + 1].colour = argb;
            used += 2;
            g_2dBatchCount = used;
        }
    }
    int n = MinU(count, 256 - used);
    do {
        if (used >= 256) {
            Flush2D();
            n = MinU(count, 254);
            g_2dVerts[0] = g_2dVerts[254];
            g_2dVerts[1] = g_2dVerts[255];
            used = 2;
        }
        C2DVertex *v = &g_2dVerts[used];
        C2DVertex *end = v + n;
        do {
            v->pos = *origin + *pts;
            v->uv = *uvs;
            v->colour = argb;
            v++;
            pts++;
            uvs++;
        } while (v < end);
        used += n;
        g_2dBatchCount = used;
        count -= n;
    } while (count > 0);
}

// Pack2DColour as the loop of DrawFeColouredQuad has it inlined.
static __forceinline unsigned Pack2DColourInline(const CVec4 *c)
{
    CVec4 s = *c * 255.0f;
    return ((((FloatToInt(s.w) << 8) | FloatToInt(s.x)) << 8 | FloatToInt(s.y)) << 8) | FloatToInt(s.z);
}

// FUNCTION: 0x001c7960
// Appends a triangle strip of `count` points (pts[i] + origin) with a uv and one colour per point
// (colours[i]) to the batch, joined to a strip already in it like DrawFeColouredQuad (0x1C7EC0), but
// primitive 3 and with uvs. The parameter order must stay.
void Draw2DColouredVerts(const CVec2 *origin, const CVec2 *points, int count, const CVec2 *uvs, const CVec4 *colours)
{
    if (g_2dScissorMode != SCISSORMODE_NOTHING) {
        Set2DPrimitive(3);
        if (g_2dBatchCount > 0) {
            if (g_2dBatchCount > 0xFB) {
                Flush2D();
            } else {
                // Degenerate join with the previous strip: repeat the last vertex, then start at the first.
                unsigned used = g_2dBatchCount;
                const C2DVertex *prev = &g_2dVerts[used - 1];
                g_2dVerts[used] = *prev;
                g_2dVerts[used + 1].pos = *origin + *points;
                g_2dVerts[used + 1].uv = *uvs;
                g_2dVerts[used + 1].colour = Pack2DColour(colours);
                g_2dBatchCount += 2;
            }
        }
        int chunk = MinU(count, 256 - g_2dBatchCount);
        do {
            if (256 <= g_2dBatchCount) {
                Flush2D();
                chunk = MinU(count, 254);
                // Carry the last two vertices over so the strip continues.
                g_2dVerts[0] = g_2dVerts[254];
                g_2dVerts[1] = g_2dVerts[255];
                g_2dBatchCount = 2;
            }
            C2DVertex *vert = &g_2dVerts[g_2dBatchCount];
            C2DVertex *chunkEnd = vert + chunk;
            do {
                vert->pos = *origin + *points;
                vert->uv = *uvs;
                vert->colour = Pack2DColourInline(colours);
                points++;
                uvs++;
                colours++;
                vert++;
            } while (vert < chunkEnd);
            g_2dBatchCount += chunk;
            count -= chunk;
        } while (count > 0);
    }
}

// FUNCTION: 0x001c7c90
// Appends a triangle strip of `count` points (pts[i] + origin, one packed colour). A strip already in the
// batch is joined by a degenerate pair (the last vertex is repeated, then the first new one is written
// twice); the batch is flushed when its 256-vertex buffer fills and the last two vertices are carried over.
void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count)
{
    // no CONV_STACK(origin), as in Draw2DFlatRects
    CONV_STACK(count);
    if (g_2dScissorMode == SCISSORMODE_NOTHING)
        return;
    unsigned argb = Pack2DColour(colour);
    Set2DPrimitive(4);
    unsigned used = g_2dBatchCount;
    if (used > 0) {
        if (used > 0xFB) {
            Flush2D();
            used = g_2dBatchCount;
        } else {
            const C2DVertex *prev = &g_2dVerts[used - 1];   // must be read through a pointer of its own
            g_2dVerts[used] = *prev;
            g_2dVerts[used + 1].pos = *origin + *pts;
            g_2dVerts[used + 1].colour = argb;
            used += 2;
            g_2dBatchCount = used;
        }
    }
    int n = MinU(count, 256 - used);
    do {
        if (used >= 256) {
            Flush2D();
            n = MinU(count, 254);
            g_2dVerts[0] = g_2dVerts[254];
            g_2dVerts[1] = g_2dVerts[255];
            used = 2;
        }
        C2DVertex *v = &g_2dVerts[used];
        C2DVertex *end = v + n;
        do {
            v->pos = *origin + *pts;
            v->colour = argb;
            v++;
            pts++;
        } while (v < end);
        used += n;
        g_2dBatchCount = used;
        count -= n;
    } while (count > 0);
}

// FUNCTION: 0x001c7ec0
// Appends a triangle strip of `count` points (corners[i] + origin) with one colour per point (colours[i]) to
// the batch, joined to a strip already in it like Draw2DStrip (0x1C7C90). The order of the three increments and the
// reads of g_2dBatchCount must stay.
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours)
{
    if (g_2dScissorMode == SCISSORMODE_NOTHING)
        return;
    Set2DPrimitive(5);
    unsigned used = g_2dBatchCount;
    if (used > 0) {
        if (used > 0xFB) {
            Flush2D();
            used = g_2dBatchCount;
        } else {
            const C2DVertex *prev = &g_2dVerts[used - 1];
            g_2dVerts[used] = *prev;
            g_2dVerts[used + 1].pos = *origin + *corners;
            g_2dVerts[used + 1].colour = Pack2DColour(colours);
            g_2dBatchCount += 2;
        }
    }
    int n = MinU(count, 256 - g_2dBatchCount);
    do {
        if (g_2dBatchCount >= 256) {
            Flush2D();
            n = MinU(count, 254);
            g_2dVerts[0] = g_2dVerts[254];
            g_2dVerts[1] = g_2dVerts[255];
            g_2dBatchCount = 2;
        }
        C2DVertex *v = &g_2dVerts[g_2dBatchCount];
        C2DVertex *end = v + n;
        do {
            v->pos = *origin + *corners;
            v->colour = Pack2DColourInline(colours);
            corners++;
            colours++;
            v++;
        } while (v < end);
        g_2dBatchCount += n;
        count -= n;
    } while (count > 0);
}

// FUNCTION: 0x001c81c0
// Queues `tris` triangles (3 * tris vertices): position = origin + pts[i], uv = uvs[i], one packed colour;
// the batch is flushed when its 255-vertex buffer fills. The order of the three increments must stay.
void Draw2DTriangles(const CVec4 *colour, int tris, const CVec2 *origin, const CVec2 *pts, const CVec2 *uvs)
{
    CONV_STACK(pts);                    // none for origin: it would change DrawBoostBarShatter 0x48C00
    CONV_STACK(uvs);
    int remaining = tris * 3;
    if (g_2dScissorMode == SCISSORMODE_NOTHING)
        return;
    unsigned argb = Pack2DColour(colour);
    Set2DPrimitive(6);
    if (g_2dBatchCount > 0 && g_2dBatchCount > 0xFD)
        Flush2D();
    unsigned used = g_2dBatchCount;
    int n = MinU(remaining, 255 - used);
    do {
        if (used >= 255) {
            Flush2D();
            n = MinU(remaining, 255);
            used = 0;
        }
        // A do-while: a call with no triangles still writes one vertex, as in the game.
        C2DVertex *v = &g_2dVerts[used];
        C2DVertex *end = v + n;
        do {
            v->pos = *origin + *pts;
            v->uv = *uvs;
            v->colour = argb;
            pts++;
            uvs++;
            v++;
        } while (v < end);
        used += n;
        g_2dBatchCount = used;
        remaining -= n;
    } while (remaining > 0);
}

// FUNCTION: 0x001c82e0
// Selects 2D mode (esi = mode; see Init2DState): queues the mode's blend factors, blend operation and colour mask.
void Set2DMode(int mode)
{
    if (mode != g_2dMode) {
        if (g_2dBatchCount > 0)
            Flush2D();
        int sourceBlend = g_2dSourceBlends[mode];
        if (!g_rsQueuedTab[D3DRS_SRCBLEND]) {
            g_rsList[g_rsCount] = D3DRS_SRCBLEND;
            g_rsQueuedTab[D3DRS_SRCBLEND] = 1;
            g_rsCount++;
        }
        g_rsValueTab[D3DRS_SRCBLEND] = sourceBlend;
        int targetBlend = g_2dTargetBlends[mode];
        if (!g_rsQueuedTab[D3DRS_DESTBLEND]) {
            g_rsList[g_rsCount] = D3DRS_DESTBLEND;
            g_rsQueuedTab[D3DRS_DESTBLEND] = 1;
            g_rsCount++;
        }
        g_rsValueTab[D3DRS_DESTBLEND] = targetBlend;
        int blendOp = g_2dBlendOps[mode];
        if (!g_rsQueuedTab[D3DRS_BLENDOP]) {
            g_rsList[g_rsCount] = D3DRS_BLENDOP;
            g_rsQueuedTab[D3DRS_BLENDOP] = 1;
            g_rsCount++;
        }
        g_rsValueTab[D3DRS_BLENDOP] = blendOp;
        int colourMask = g_2dColourMasks[mode];
        if (!g_rsQueuedTab[D3DRS_COLORWRITEENABLE]) {
            g_rsList[g_rsCount] = D3DRS_COLORWRITEENABLE;
            g_rsQueuedTab[D3DRS_COLORWRITEENABLE] = 1;
            g_rsCount++;
        }
        g_rsValueTab[D3DRS_COLORWRITEENABLE] = colourMask;

        g_2dMode = mode;
    }
}

// FUNCTION: 0x001c83d0
// Selects the texture filter (esi = index: 0 linear, 1 nearest point) for magnifying and minifying.
void Set2DTextureFilter(int index)
{
    if (index != g_2dTextureFilter) {
        if (g_2dBatchCount > 0)
            Flush2D();
        int v = g_2dFilterTable[index];
        if (!g_stageStateQueued[D3DTSS_MAGFILTER * 4]) {
            g_stageStateQueued[D3DTSS_MAGFILTER * 4] = 1;
            g_stageStateList[g_stageStateCount[0] * 4] = D3DTSS_MAGFILTER;
            g_stageStateCount[0]++;
        }
        g_stageStateValue[D3DTSS_MAGFILTER * 4] = v;
        if (!g_stageStateQueued[D3DTSS_MINFILTER * 4]) {
            g_stageStateQueued[D3DTSS_MINFILTER * 4] = 1;
            g_stageStateList[g_stageStateCount[0] * 4] = D3DTSS_MINFILTER;
            g_stageStateCount[0]++;
        }
        g_stageStateValue[D3DTSS_MINFILTER * 4] = v;
        g_2dTextureFilter = index;
    }
}

// FUNCTION: 0x001c8470
// Selects the texture addressing (esi = index: 0 clamped, 1 repeated, 2 clamped in u only, 3 in v only).
void Set2DTextureAddress(int index)
{
    if (index != g_2dTextureAddress) {
        if (g_2dBatchCount > 0)
            Flush2D();
        int v0 = g_2dAddressUTable[index];
        if (!g_stageStateQueued[D3DTSS_ADDRESSU * 4]) {
            g_stageStateQueued[D3DTSS_ADDRESSU * 4] = 1;
            g_stageStateList[g_stageStateCount[0] * 4] = D3DTSS_ADDRESSU;
            g_stageStateCount[0]++;
        }
        g_stageStateValue[D3DTSS_ADDRESSU * 4] = v0;
        int v1 = g_2dAddressVTable[index];
        if (!g_stageStateQueued[D3DTSS_ADDRESSV * 4]) {
            g_stageStateQueued[D3DTSS_ADDRESSV * 4] = 1;
            g_stageStateList[g_stageStateCount[0] * 4] = D3DTSS_ADDRESSV;
            g_stageStateCount[0]++;
        }
        g_stageStateValue[D3DTSS_ADDRESSV * 4] = v1;
        g_2dTextureAddress = index;
    }
}

// Sets the scissor rectangle from the (lo, hi) corners, clipped to the viewport; an empty or
// off-screen rectangle disables drawing (SCISSORMODE_NOTHING).
// FUNCTION: 0x001c8510
void Set2DScissor(const CVec2 *lo, const CVec2 *hi)
{
    if (g_2dBatchCount > 0)
        Flush2D();
    int x0 = (int)(lo->x + 0.5f);
    int x1 = (int)(hi->x - 0.5f);
    int y0 = (int)(lo->y + 0.5f);
    int y1 = (int)(hi->y - 0.5f);
    // The clipped edges start as the viewport's (0, 0, width, height) and take the corner where it lies inside. The
    // tests, clamps and sums must read the viewport itself, not the edges, and the order of the edges must stay.
    int bottom = g_2dViewport.Height;
    int right = g_2dViewport.Width;
    int left = 0;
    int top = 0;
    if (x0 < (int)g_2dViewport.Width && x1 > 0 && y0 < (int)g_2dViewport.Height && y1 > 0) {
        if (x0 >= 0)
            left = x0;
        if (x1 <= (int)g_2dViewport.Width)
            right = x1;
        if (y0 >= 0)
            top = y0;
        if (y1 <= (int)g_2dViewport.Height)
            bottom = y1;
        if (left != right && top != bottom) {
            D3DRECT r;
            r.x1 = g_2dViewport.X + left;
            r.x2 = g_2dViewport.X + right;
            r.y1 = g_2dViewport.Y + top;
            r.y2 = g_2dViewport.Y + bottom;
            D3DDevice_SetScissors(1, FALSE, &r);
            g_2dScissorMode = SCISSORMODE_SET;
            return;
        }
        g_2dScissorMode = SCISSORMODE_NOTHING;
        D3DDevice_SetScissors(0, FALSE, NULL);
        return;
    }
    D3DDevice_SetScissors(0, FALSE, NULL);
    g_2dScissorMode = SCISSORMODE_NOTHING;
}

// ==== data this file owns (values and order from the XBE) ====
extern const unsigned long g_2dVSDecl[5] = { 0x20000000, 0x40220000, 0x40220001, 0x40400002, 0xffffffff }; // 0x003A7C14
// Per primitive kind: D3DPT_ (8 quads, 6 strip, 5 triangles), D3DSHADE_ (7424 flat, 7425 smooth), D3DTOP_ (4 times the texture,
// 2 the colour alone).
extern const int g_2dPrimTable[10][3] = {                // 0x003A7C28
    { 8, 7424, 4 }, { 8, 7424, 2 }, { 6, 7424, 4 }, { 6, 7425, 4 }, { 6, 7424, 2 }, { 6, 7425, 2 }, { 5, 7424, 4 },
    { 5, 7425, 4 }, { 5, 7424, 2 }, { 5, 7425, 2 },
};
int g_2dSourceBlends[8];                                     // 0x004A1A90
int g_2dTargetBlends[8];                                     // 0x004A1AB0
int g_2dPrim;                                            // 0x004A1AD0
unsigned g_2dVSConst[8];                                 // 0x004A1AE0
int g_2dBlendOps[8];                                     // 0x004A1B00
int g_2dAddressUTable[4];                                   // 0x004A1B24
int g_2dColourMasks[8];                                     // 0x004A1B34
int g_2dFilterTable[2];                                    // 0x004A1B54
int g_2dMode;                                            // 0x004A1B5C
int g_2dScissorMode;                                           // 0x004A1B60
int g_2dAddressVTable[4];                                   // 0x004A1B68
unsigned long g_2dVSHandle;                              // 0x004A1B94
int g_unknown4A1AD4[3];                                  // 0x004A1AD4 nothing touches them
// ==== end of data ====
