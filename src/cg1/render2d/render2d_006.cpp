// 2D/UI rendering library: texture binding, sprite-pool free and render state setters,
// config/tu_split.csv tu 548 (0x1C57C0-0x1C8690). Only the small functions are decompiled so far.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/smallranges.h"
#include "cg1/twod.h"
#include "frontend/feheap.h"
#include "core/conv.h"
#include <string.h>
#include "core/ftoi.h"
#include "core/maths.h"          // MinF
#include "core/byval.h"          // Get
#include "core/vec4.h"
#include "vehicle/collisionhull.h"      // Vec4Min
#include "render/eatrax.h"              // CSpriteView
#include "render/radialblur.h"          // g_blurSlot* (the render-state change queue)
#include "frontend/feicons.h"           // CFeSpriteDef
#include "cg1/fenode.h"                 // CFeNodeOwner
#include "cg1/spheretree.h"            // CPool
#include "app/racetask.h"               // HudBeginBatch / HudEndBatch
#include "frontend/fecommon.h"          // CFeCamera
#include "frontend/feview.h"            // Present2D
#include <xtl.h>
#include "rw/rwcore.h"                // RwXbSetVertexShader / RwXbSetPixelShader

// The file's own constant in front of its tables (row 567 of config/xcu/header_profiles.csv; 0x003A7C10).
const float krColourScale = 255.0f;                                     // no reader found
inline float UnplacedConstants567(float r) { return r * krColourScale; }

// The 2D library's helpers as the camera sprite draw expands them (forward copies of the declarations below).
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

// A vector limited to (hx, hy). i5p: the assembler reads the two limits from their own parameter slots, so the same
// 1.0f is stored twice as in the game (MinF copies the limit to one more slot).
// m5c: it also forms prod.y = a.y * b.y first: the game computes that product between the two limits (hx is set first,
// so it is the last parameter) and the copy of src.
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

// ---- 2D library internals (names are placeholders) ----------------------------------------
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

// The render-state queue the primitive switch feeds (placeholder names; 0x42 is the queued state id).
extern int g_rsCount;                   // 0x0075DB60
extern int g_rsList[];                  // 0x0075DE20
extern const int g_2dPrimTable[][3];          // 0x003A7C28

extern int g_rsQueuedTab[];             // 0x0075DB80 + id * 4
extern int g_rsValueTab[];              // 0x0075D4A0 + id * 4
extern int g_rsQueuedTab[];             // 0x0075DB80 + id * 4
extern int g_rsValueTab[];              // 0x0075D4A0 + id * 4
// 0x1C7EC0 (not decompiled; defined as a stand-in in the harness): four corners (EAX), an origin, the
// count and one colour per corner on the stack.
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours);

void Set2DMode(int mode);                       // 0x001C82E0 (mode=ESI)
void Set2DStateA(int index);
void Set2DStateB(int index);
void Set2DScissor(const CVec2 *lo, const CVec2 *hi);   // 0x001C8510 (hi=EAX, lo=ECX)
extern int            g_2dModeB;                // 0x004A1B60
void Flush2D();
void Set2DScissor(const CVec2 *lo, const CVec2 *hi);
void Flush2D();

// Moves the first block of the list's heap free list to the front of its used list; 0 if the heap is empty.
// esc69: an inline helper with an early `return 0` gives the game's empty-heap-first layout and its three
// tail copies; the `!used` arm first (each arm storing b->next) gives its two link tails.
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



// FUNCTION: 0x001c6850 ?Alloc@CFeTexDict@@QAEPAUCFeSpriteDef@@HH@Z (MATCH m4v 2 -> 0: equal arms on the index (below); the
// parameter order is right as declared, whatever the notes from here on suspect. History: h15d 2 unchanged, 12 more forms of the index. esc69: 2 lines, only the SIB order of the two entry loads ([edx+eax+4], game [eax+edx+4]); tried for it: int address arithmetic, a layers local, (m_layers+layer), the helper taking (layer, layers) or (heap, list), CONV_STACK last or absent: all 2. Before esc69: the original puts the empty-free-list return first and keeps the heap in ECX, the list in EDX; tried: null early return, if(block) wrapper with/without else on used, spr computed early/late, heap/list declaration order; esc33: `if (!block) {} else`, swapped inner arms, `block->next = list->used; if (list->used) ..` link form, list/heap order: all 32 lines (canonicalised); an early `if (!block) return ..` gets the null path first but folds the store to [0x40]: the game tail-duplicated the spr tail into 3 copies after address folding; esc68: `CFeBlock *used = list->used; block->next = used; if (used) used->prev = block;` gets the game's entry loads and link stores (31 lines, SIB order [edx+eax] vs [eax+edx] left), but not the null-path-first layout; goto, if(!block){}else, local-class Pop/Push helpers (not inlined), (m_layers+layer), no CONV_STACK (same convention) all 31-33; sv39_03: `&m_layers->blocks + layer*16` char arithmetic, a `CFeHeapLayer *l` local, `(unsigned)layer` index: all still 2; the helper written out in the body with an if(b) wrapper: 69; sv63_04: `layer*16 + 4 + (char *)m_layers`, `(char *)(layer*16) + (int)m_layers`, `layer[m_layers]`, a `CFeHeapLayer &` local, an `off` local, int (*)[4] cast: all 2 (canonicalised). Suspect: the declaration order, as for Free 0x1C68C0 (esc46_sib: (mem, layer) gave the swapped lea, (layer, mem) the game's): the call sites push parent before setting EAX=layer, which by R9 fits `Alloc(int layer, int parent)`; untested, needs the declaration and ~384 call sites changed; esc156: two driver sites like the game's (constant this + layer 0, pointer this + `*lay + 1`): unchanged; 2026-10-18 attempt log (build/attempts/0x1c6850 attempts 15/16): `Alloc(int layer, int parent)` with a `list` local scored MATCH in this harness (a definition-only swap: the same mangled name, the driver unchanged, so not behaviour-faithful as it stands), so the declaration order is the cause: tree-wide merge item; esc237: CONV_STACK_ASM(parent) 2; esc561 (all 2): offsets/stride/shift/index zero/the m_layers field offset through int locals (the 0xED960 lever), esc560's always-true `&list` / `&l` tests (return, both arms, `layer >= 0 &&`), 600 s permuter --gen mix; esc621: esc270's AllocNode(layer, parent) + forceinline wrapper again MATCH here but 0xEE710/0xE3F20 stay lost with every wrapper/direct mix (reverted); an inline impl taking (layer, parent) inside this (parent, layer) body, layer/parent locals, CONV_STACK inner/absent: all 2 (ltcg-matching.md "esc621"); f2d (all 2): in-place `l = m_layers; l += layer`, `(&m_layers->blocks)[layer * 2]`, a list pointer advanced by `layer * 16` bytes, an `index` copy declared first, `layer <<= 4` / `layer *= 16; layer += (int)m_layers` in place; best score 2)
// Takes a free node from the layer's heap, puts it on the layer's used list and tags it with
// `parent` (+0x38 of the payload).
CFeSpriteDef *CFeTexDict::Alloc(int parent, int layer)
{
    CONV_STACK(parent);
    // Equal arms: no instruction, no effect on the value; they give the game's base / index order in the two entry loads.
    CFeBlock *block = FeMoveBlock(&m_layers[layer ? layer : layer].blocks);
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)spr->m_38 = parent;
    return spr;
}

// FUNCTION: 0x001c68c0
// The original declares it `Free(int layer, void *mem)` (like Alloc(parent, layer)); with (mem, layer) the lea was
// [edx+ecx+4] instead of the game's [ecx+edx+4] (esc46_sib, research/esc46_sib/freeorder.cpp; applied in esc47_freeorder).
// FeFree: returns a sprite block to its layer's heap. The game compiles this `inline` (LTCG
// inlines it into several widgets); written out of line here so the file stands alone.
void CFeTexDict::Free(int layer, void *mem)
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

// The 2D library's render-state change queue is radialblur.cpp's BlurSlotSet (slot 0), inlined here;
// ids 0, 1, 3, 4 are at g_blurSlotQueued/Value[id * 4].
extern int g_2dStateA;                  // 0x004A1B20
extern int g_2dStateATab0[];            // 0x004A1B24
extern int g_2dStateATab1[];            // 0x004A1B68
extern int g_2dStateB;                  // 0x004A1B64
extern int g_2dStateBTab[];             // 0x004A1B54

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
int g_2dStateB;                                          // 0x004a1b64
int g_2dStateA;                                          // 0x004a1b20

// FUNCTION: 0x001c69c0
// Submits the queued 2D vertices and resets the batch.
void Flush2D()
{
    D3DDevice_SetVertexShaderConstant(94, g_2dVSConst, 2);      // (b4x) d3d8ltcg's body expands here: shadow copy, then 0x34F9A0
    RwXbDrawWithState(g_2dPrimTable[g_2dPrim][0], g_2dBatchCount, (int)g_2dVerts, 0x18);
    g_2dBatchCount = 0;
}
void Set2DPrimitive(int prim);          // 0x001C6A20 (prim=ESI)

// FUNCTION: 0x001c6a20
// Selects the primitive kind (esi = prim): flushes the batch and queues the render states.
void Set2DPrimitive(int prim)
{
    if (prim != g_2dPrim) {
        if (g_2dBatchCount > 0)
            Flush2D();
        int a = g_2dPrimTable[prim][1];
        if (!g_rsQueuedTab[0x42]) {
            g_rsList[g_rsCount] = 0x42;
            g_rsQueuedTab[0x42] = 1;
            g_rsCount++;
        }
        int b = g_2dPrimTable[prim][2];
        g_rsValueTab[0x42] = a;
        if (!g_blurSlotQueued[48]) {
            g_blurSlotQueued[48] = 1;
            g_blurSlotList[g_blurSlotCount[0] * 4] = 0xc;
            g_blurSlotCount[0]++;
        }
        g_blurSlotValue[48] = b;
        if (!g_blurSlotQueued[64]) {
            g_blurSlotQueued[64] = 1;
            g_blurSlotList[g_blurSlotCount[0] * 4] = 0x10;
            g_blurSlotCount[0]++;
        }
        g_blurSlotValue[64] = b;
        g_2dPrim = prim;
    }
}

// FUNCTION: 0x001c6af0
// The out-of-line copy of the header's Set2DTexture (texture in ESI).
void Set2DTextureOutOfLine(C2DTexture *tex)
{
    Set2DTexture(tex);
}

// The 2D library's mode / state tables (placeholder names; defined further down).
extern int g_2dMode;                    // 0x004A1B5C
extern int g_2dModeTab0[];              // 0x004A1A90
extern int g_2dModeTab1[];              // 0x004A1AB0
extern int g_2dModeTab2[];              // 0x004A1B00
extern int g_2dModeTab3[];              // 0x004A1B34
extern unsigned long g_2dVSHandle;      // 0x004A1B94
// 0x0034C750 `?DestroyResource@D3D@@YGXPAUD3DResource@@@Z` in d3d8ltcg.lib (resource=EDI under LTCG). Declared by
// its library name (f41b): a plain `D3D_DestroyResource` is unresolved in the whole-program link, an opaque cdecl
// call (`push eax; call; add esp,4`, Present2D link 46 -> 0).
namespace D3D { void __stdcall DestroyResource(D3DResource *res); }

// 0x004A1B5C.. : the 2D library's current-state mirrors, reset by HudBeginBatch (placeholder names).
extern int            g_2dMode;                 // 0x004A1B5C

// The 2D mode tables (placeholder names) and the queued render-state arrays Set2DMode and Set2DPrimitive feed
// (one array each in the game, indexed by render-state id).
extern int g_2dMode;                    // 0x004A1B5C
extern int g_2dModeTab0[];              // 0x004A1A90
extern int g_2dModeTab1[];              // 0x004A1AB0
extern int g_2dModeTab2[];              // 0x004A1B00
extern int g_2dModeTab3[];              // 0x004A1B34
extern unsigned long       g_2dVSHandle;        // 0x004A1B94

// FUNCTION: 0x001c6b30
// Puts the device into the 2D library's state: the 2D vertex shader and no pixel shader, the index
// buffer released, the shader constants uploaded, and the queued render states (blur slots 0xE, 0xF,
// 0x12, 0x13, the mode's table values, ids 0x3B, 0x3C, the state-A/B tables, 0x40, 0x90, 0x93, 0x8F).
void Present2D()
{
    g_2dTexture = NULL;
    RwXbSetVertexShader(g_2dVSHandle);
    RwXbSetPixelShader(0);
    char *dev = (char *)D3D__pDevice;
    D3DResource *res = *(D3DResource **)(dev + 0xF98);
    if (res) {
        ((DWORD *)res)[2] = *(DWORD *)(dev + 0x2C);
        res = *(D3DResource **)(dev + 0xF98);
        if (!((res->Common -= 0x80000) & 0x78FFFF))
            D3D::DestroyResource(res);
    }
    *(D3DResource **)(dev + 0xF98) = NULL;
    D3DDevice_SetVertexShaderConstant(94, g_2dVSConst, 2);      // (b4x) as in Flush2D; the MATCH_VOLATILE of the hand-written copy is gone
    if (!g_blurSlotQueued[0xE * 4]) {
        g_blurSlotQueued[0xE * 4] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 0xE;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[0xE * 4] = 0;
    if (!g_blurSlotQueued[0xF * 4]) {
        g_blurSlotQueued[0xF * 4] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 0xF;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[0xF * 4] = 2;
    if (!g_blurSlotQueued[0x12 * 4]) {
        g_blurSlotQueued[0x12 * 4] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 0x12;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[0x12 * 4] = 0;
    if (!g_blurSlotQueued[0x13 * 4]) {
        g_blurSlotQueued[0x13 * 4] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 0x13;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[0x13 * 4] = 2;
    int v0 = g_2dModeTab0[g_2dMode];
    if (!g_rsQueuedTab[0x3E]) {
        g_rsList[g_rsCount] = 0x3E;
        g_rsQueuedTab[0x3E] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x3E] = v0;
    int v1 = g_2dModeTab1[g_2dMode];
    if (!g_rsQueuedTab[0x3F]) {
        g_rsList[g_rsCount] = 0x3F;
        g_rsQueuedTab[0x3F] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x3F] = v1;
    int v2 = g_2dModeTab2[g_2dMode];
    if (!g_rsQueuedTab[0x4A]) {
        g_rsList[g_rsCount] = 0x4A;
        g_rsQueuedTab[0x4A] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x4A] = v2;
    int v3 = g_2dModeTab3[g_2dMode];
    if (!g_rsQueuedTab[0x43]) {
        g_rsList[g_rsCount] = 0x43;
        g_rsQueuedTab[0x43] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x43] = v3;
    if (!g_rsQueuedTab[0x3B]) {
        g_rsList[g_rsCount] = 0x3B;
        g_rsQueuedTab[0x3B] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x3B] = 1;
    if (!g_rsQueuedTab[0x3C]) {
        g_rsList[g_rsCount] = 0x3C;
        g_rsQueuedTab[0x3C] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x3C] = 0;
    int a = g_2dStateATab0[g_2dStateA];
    if (!g_blurSlotQueued[0]) {
        g_blurSlotQueued[0] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 0;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[0] = a;
    int a1 = g_2dStateATab1[g_2dStateA];
    if (!g_blurSlotQueued[4]) {
        g_blurSlotQueued[4] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 1;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[4] = a1;
    int b = g_2dStateBTab[g_2dStateB];
    if (!g_blurSlotQueued[12]) {
        g_blurSlotQueued[12] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 3;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[12] = b;
    if (!g_blurSlotQueued[16]) {
        g_blurSlotQueued[16] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 4;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[16] = b;
    if (!g_blurSlotQueued[20]) {
        g_blurSlotQueued[20] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 5;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[20] = 0;
    if (!g_rsQueuedTab[0x40]) {
        g_rsList[g_rsCount] = 0x40;
        g_rsQueuedTab[0x40] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x40] = 0;
    if (!g_rsQueuedTab[0x90]) {
        g_rsList[g_rsCount] = 0x90;
        g_rsQueuedTab[0x90] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x90] = 0;
    if (!g_rsQueuedTab[0x93]) {
        g_rsList[g_rsCount] = 0x93;
        g_rsQueuedTab[0x93] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x93] = 0;
    if (g_2dState8F) {
        if (!g_rsQueuedTab[0x8F]) {
            g_rsList[g_rsCount] = 0x8F;
            g_rsQueuedTab[0x8F] = 1;
            g_rsCount++;
        }
        g_rsValueTab[0x8F] = 1;
    } else {
        if (!g_rsQueuedTab[0x8F]) {
            g_rsList[g_rsCount] = 0x8F;
            g_rsQueuedTab[0x8F] = 1;
            g_rsCount++;
        }
        g_rsValueTab[0x8F] = 0;
    }
}

// FUNCTION: 0x001c6f30
// Ends a 2D batch: queues the default render states back (ids 0x3E, 0x3F, 0x4A, 0x43, blur slots 0, 1, 3, 4, 5,
// ids 0x93, 0x8F, 0x42) and clears the scissors.
void HudEndBatch()
{
    if (!g_rsQueuedTab[0x3e]) {
        g_rsList[g_rsCount] = 0x3e;
        g_rsQueuedTab[0x3e] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x3e] = 0x302;
    if (!g_rsQueuedTab[0x3f]) {
        g_rsList[g_rsCount] = 0x3f;
        g_rsQueuedTab[0x3f] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x3f] = 0x303;
    if (!g_rsQueuedTab[0x4a]) {
        g_rsList[g_rsCount] = 0x4a;
        g_rsQueuedTab[0x4a] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x4a] = 0x8006;
    if (!g_rsQueuedTab[0x43]) {
        g_rsList[g_rsCount] = 0x43;
        g_rsQueuedTab[0x43] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x43] = 0x10101;
    if (!g_blurSlotQueued[0]) {
        g_blurSlotQueued[0] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 0;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[0] = 1;
    if (!g_blurSlotQueued[4]) {
        g_blurSlotQueued[4] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 1;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[4] = 1;
    if (!g_blurSlotQueued[12]) {
        g_blurSlotQueued[12] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 3;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[12] = 2;
    if (!g_blurSlotQueued[16]) {
        g_blurSlotQueued[16] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 4;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[16] = 2;
    if (!g_blurSlotQueued[20]) {
        g_blurSlotQueued[20] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 5;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[20] = 2;
    if (!g_rsQueuedTab[0x93]) {
        g_rsList[g_rsCount] = 0x93;
        g_rsQueuedTab[0x93] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x93] = 0x901;
    if (!g_rsQueuedTab[0x8f]) {
        g_rsList[g_rsCount] = 0x8f;
        g_rsQueuedTab[0x8f] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x8f] = 0x1;
    if (!g_rsQueuedTab[0x42]) {
        g_rsList[g_rsCount] = 0x42;
        g_rsQueuedTab[0x42] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x42] = 0x1d01;
    D3DDevice_SetScissors(0, FALSE, NULL);
}

// The 2D library's vertex shader (declaration at 0x3A7C14, microcode at 0x3F7B18) and its handle (0x4A1B94).
extern const unsigned long g_2dVSDecl[];        // 0x003A7C14
// The microcode is a plain array in .data: its header word 0x2078 | 6 << 16 says six instructions, so 25 words (q22x).
unsigned long g_2dVSProgram[1 + 6 * 4] = {               // 0x003F7B18
    0x00062078, 0x00000000, 0x0077E01A, 0x08361068, 0x3070E800, 0x00000000, 0x0637E01B, 0x0C3613FC, 0x30181800,
    0x00000000, 0x004740AA, 0xC554186C, 0x20702800, 0x00000000, 0x008760AA, 0xC400286C, 0x30702800, 0x00000000,
    0x0020021B, 0x0836106C, 0x2070F848, 0x00000000, 0x0020041B, 0x0836106C, 0x2070F819,
};

// FUNCTION: 0x001c7150
// Creates the 2D vertex shader and fills the 2D library's render-state tables with their defaults
// (blend factors, texture-filter flags, ...; the value tables are indexed by mode / primitive / state id).
void Init2DState()
{
    D3DDevice_CreateVertexShader(g_2dVSDecl, g_2dVSProgram, &g_2dVSHandle, 0);
    // esc62: the batch resets come first; the zero stores are emitted in source order (the game stores
    // 0x4A1B9C, 0x4A1B78, then g_2dModeTab1[3]/[7]), which the address-masking harness could not see.
    g_2dBatchCount = 0;
    g_2dTexture = 0;
    g_2dPrim = 10;
    g_2dModeTab0[0] = 0x302; g_2dModeTab0[1] = 0x302; g_2dModeTab0[2] = 0x302; g_2dModeTab0[3] = 1;
    g_2dModeTab0[4] = 0x304; g_2dModeTab0[5] = 0x304; g_2dModeTab0[6] = 0x304; g_2dModeTab0[7] = 1;
    g_2dModeTab1[0] = 0x303; g_2dModeTab1[1] = 1;     g_2dModeTab1[2] = 1;     g_2dModeTab1[3] = 0;
    g_2dModeTab1[4] = 0x305; g_2dModeTab1[5] = 1;     g_2dModeTab1[6] = 1;     g_2dModeTab1[7] = 0;
    g_2dModeTab2[0] = 0x8006; g_2dModeTab2[1] = 0x8006; g_2dModeTab2[2] = 0x800B; g_2dModeTab2[3] = 0x8006;
    g_2dModeTab2[4] = 0x8006; g_2dModeTab2[5] = 0x8006; g_2dModeTab2[6] = 0x800B; g_2dModeTab2[7] = 0x8006;
    for (int i = 0; i < 7; i++)
        g_2dModeTab3[i] = 0x10101;
    g_2dModeTab3[7] = 0x1000000;
    g_2dStateBTab[0] = 2;
    g_2dStateBTab[1] = 1;
    g_2dStateATab0[0] = 3; g_2dStateATab0[1] = 1; g_2dStateATab0[2] = 3; g_2dStateATab0[3] = 1;
    g_2dStateATab1[0] = 3; g_2dStateATab1[1] = 1; g_2dStateATab1[2] = 1; g_2dStateATab1[3] = 3;
    float *vs = (float *)g_2dVSConst;
    for (int i = 0; i < 8; i++)
        vs[i] = 0.0f;
}
D3DVIEWPORT8 g_2dViewport;                               // 0x004A1B7C

// FUNCTION: 0x001c72f0
// esc205: the last diff (device pointer in ECX, game EAX) was the harness's GetViewport stand-in reading the device
// global inline; the stand-in now copies the d3d8 body's `pDevice` local (harness/cg1/render2d/render2d_006.d3d.cpp).
// Starts a 2D batch: resets the state mirrors, reads the viewport and derives the vertex shader's
// pixel-to-clip scale (2/w, -2/h) and offset (x, y); Present2D then uploads them.
void HudBeginBatch()
{
    g_2dBatchCount = 0;
    g_2dPrim = 10;
    g_2dMode = 0;
    g_2dStateB = 0;
    g_2dStateA = 1;
    g_2dState8F = false;
    g_2dModeB = 0;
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
    Present2D();
}

static __forceinline unsigned MinU(unsigned a, unsigned b);     // below, with Draw2DTriangles

// Unsigned minimum as an inline-asm helper (operands in memory, as the original's spilled locals show).
// HAND-ASM: 0x1C821B `mov ebx,eax; sub eax,[ebp-8]; cmova ebx,[ebp-8]` with the dead difference;
// VC 7.1 never emits cmov (an unsigned ?: is cmp/jb, esc18 t1.cpp f_minu).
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

// FUNCTION: 0x001c7430 (h6d 83 -> MATCH: g_2dBatchCount read at every use, no `used` local; one pointer per vertex; the two built corners through CVec2::Set. History: the original addresses vertex 0 pos through EDX and the other fields through a second pointer EAX = v+0x54 and keeps the origin in ESI, uvs on the stack; mine uses one base register and keeps argb in EDI; tried: scalar stores, CVec2 temps for all corners, CVec2(x,y) temps for v1/v3 (worse), field copies for v1/v3, aligned provider helper in the driver; esc99: declared (colour, origin, corners, count, uvs) as the callers show, 209 -> 204; esc422: rewritten in Draw2DFlatRects' shape (the game computes room ONCE before a do-while, later passes flush; MinU; `*corners++`/`*uvs++`; second pointer w = v + 2; each v[1]/v[3] corner as `x = ..; y = ..; dst.x = x; dst.y = y;` so the y halves go through XMM0): 204 -> 83; w = v + 3 83, no w 121, count -= n before v 85; left: the batch count in EDX/EAX (game ESI) with the reload after the loop-top test (game: entry `jmp` past the reload, see 0x1C75C0's esc340 note) and the second base at v+0x40 (game v+0x54) shifting every displacement; best score 83)
// Queues `count` axis-aligned textured rectangles, corners[2i]/[2i+1] offset by origin.
// Declaration order (colour, origin, corners, count, uvs) as Draw2DTexturedStrip's (esc99, R9).
void Draw2DRects(const C2DColour *colour, const CVec2 *origin, const CVec2 *corners, int count,
                 const CVec2 *uvs)
{
    if (g_2dModeB != 2) {
        unsigned argb = Pack2DColour((const CVec4 *)colour);
        Set2DPrimitive(0);
        // esc422: the room is computed once, so every later pass flushes first; a do-while, so count <= 0 still
        // queues one rectangle, as in the game.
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
// FUNCTION: 0x001c75c0 Draw2DFlatRects (h6d 44 -> MATCH, as Draw2DRects 0x1C7430: no `used` local, one pointer per vertex, CVec2::Set. History: esc528 52 -> 44: w->colour stored after w->pos (the game's store order); left: the entry jmp / used in EDX (esc340) and v->pos.y copied into w[1].pos.y through XMM0 in the game (ours an int copy; tried: no y0 local, y0 declared at the loop top, y0 read before w[1].pos.x, CVec2 ctor for w[1].pos); prologue to the first MinU matches; the original enters the loop head by jmp with the batch count in EDX, n in ESI and writes vertices through two pointers (v and v+0x34) with ebx = origin; mine hoists the first n test and uses one base; tried: while-count loop, used-local with reload in loop, pointer-walk rects++; esc237: scored 94; v[1]/v[3] corners as `CVec2(x, y)` constructors 124 (the game copies the x halves as ints and the y halves through XMM0), reload at the loop bottom 97, CONV_STACK_ASM pins 94; esc265 (ddc's body): the rects pointer through two chained local copies (without them 65), w = v + 2 as the second base, y halves read into floats before the corner stores, `if (g_2dModeB != 2) {...}` 94 -> 52; left: loop-head jmp/batch count in EDX, the count store and two corner stores scheduled differently; esc340: the game's entry `jmp` skips the loop-top reload of g_2dBatchCount because the entry read is already in EDX (partial redundancy on the entry edge), so the do { used = g_2dBatchCount; ... } form is right and the cause is `used` in EAX (ours) vs EDX; tried: for(;;) with `if (count <= 0) break; used = g_2dBatchCount;` at the bottom (51, no jmp, reload not rotated), count -= n before v (55), no entry `used` local (52), `used += 4 * n; g_2dBatchCount = used;` (52); best score 52)
void Draw2DFlatRects(const CVec4 *colour, const CVec2 *origin, const CVec2 *rects, int count)
{
    // m46x: no CONV_STACK(origin): it made every caller's origin escape (0x18F060); 32 harness users keep all scores without it.
    // `org`, met in front of the two rects copies, keeps the origin the first operand of the sums (13 rows with `origin` itself).
    CONV_STACK(count);
    const CVec2 *org = origin;
    const CVec2 *rects_1 = rects;
    const CVec2 *rects_0 = rects_1;
    if (g_2dModeB != 2) {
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
// The addss operand order follows the parameter DECLARATION order, not the source expression: with origin
// declared before pts (register params may sit anywhere) x adds origin first and y pts first, as in the game
// (17 -> 6). esc237: the join's carry-over copy reads through a named `prev` pointer, as in Draw2DStrip
// 0x1C7C90 (6 -> MATCH; the direct `g_2dVerts[used] = g_2dVerts[used - 1]` hoisted the last [+0x14] load).
// The textured twin of Draw2DStrip (primitive 2): `count` points (pts[i] + origin) with their uvs and one
// packed colour; a strip already in the batch is joined by a degenerate pair, and a full batch is flushed
// with the last two vertices carried over. eax=pts, ecx=colour (to Pack2DColour), the rest on the stack.
void Draw2DTexturedStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count, const CVec2 *uvs)
{
    // h1g: no CONV_STACK pins here: they made every caller's CVec2 temporaries escape (0x1C2210 53 -> MATCH without).
    if (g_2dModeB == 2)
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
// ddc port: the parameter order is (origin, points, ...): LTCG passes the second one in EAX and only this order gives the pos adds' origin-first
// operand order. The declaration in cg1/twod.h and all callers use this order.
// (formerly NONMATCHING prologue, n computation, 255 splat and the loop body (inline pack, uv in ESI, colours via [ebp+0x14]) match; the game places the join block between the n computation and the loop head (first iteration `jmp`s past a loop-top batch-count reload) while ours puts the join after the loop and falls into the head, plus the join/pos addss operand order (origin-first x); tried: DrawFeColouredQuad shape (0x1C7EC0 lays out correctly), reload used at loop top (worse, ecx->eax), uv/pos/colour statement order, increment order; esc237: scored 359 (the join placed after the loop moves 65 rows); the join copy through a named `prev` pointer (Draw2DStrip's fix): unchanged; best score 359)
// Appends a triangle strip of `count` points (pts[i] + origin) with a uv and one colour per point
// (colours[i]) to the batch, joined to a strip already in it like DrawFeColouredQuad (0x1C7EC0), but
// primitive 3 and with uvs. eax=pts; origin, count, uvs and colours on the stack.
void Draw2DColouredVerts(const CVec2 *origin, const CVec2 *points, int count, const CVec2 *uvs, const CVec4 *colours)
{
    if (g_2dModeB != 2) {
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
// esc237: the join's carry-over copy reads the last vertex through a named pointer (`prev`): copying
// `g_2dVerts[used] = g_2dVerts[used - 1]` directly let the scheduler hoist the last [+0x14] load above the
// [+0x10] store (6); through `*prev` it keeps load/store pairs in order as the game does (memcpy, `*d = d[-1]`: 6).
// Appends a triangle strip of `count` points (pts[i] + origin, one packed colour). A strip already in the
// batch is joined by a degenerate pair (the last vertex is repeated, then the first new one is written
// twice); the batch is flushed when its 256-vertex buffer fills and the last two vertices are carried over.
// eax=pts, ecx=colour (to Pack2DColour), origin and count on the stack.
// Declaration order (colour, origin, pts, count): all 4 game call sites set up EAX (pts) before ECX (esc99, R9).
void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count)
{
    // m46x: no CONV_STACK(origin), as in Draw2DFlatRects
    CONV_STACK(count);
    if (g_2dModeB == 2)
        return;
    unsigned argb = Pack2DColour(colour);
    Set2DPrimitive(4);
    unsigned used = g_2dBatchCount;
    if (used > 0) {
        if (used > 0xFB) {
            Flush2D();
            used = g_2dBatchCount;
        } else {
            const C2DVertex *prev = &g_2dVerts[used - 1];   // esc237: a named source pointer (see the note)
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
// f2d 2 -> MATCH: increments in the order corners++, colours++, v++ (as the matched twin 0x1C7960 ends with
// colours++, vert++): the stack-homed colours pointer's add is then emitted first, then v, then corners.
// (formerly NONMATCHING esc334: 45 -> 2: no `used` local after the join: the loop-top test, the vertex pointer and the first n all read g_2dBatchCount (the game's reloads at the loop top and after `= 2` in the flush arm; a `used` kept for the end of the loop or for n gives 114). Left: the scheduler emits `add esi,0x10` (colours) before `add edx,0x18` (v); colours++ before v++, in the call, in the loop condition or as a comma list moves colours to EBX (10-11). Older notes: prologue, join, flush and loop shape match (inline pack in the loop, out-of-line Pack2DColour in the join, 255 splat hoisted); differs only in: addss operand order of pos (game origin-first x/pts-first y in the loop, origin-first in the join), the 6-dword vertex copy scheduling (game load/store pairs), the join stores the colour before reloading the batch count, and the game keeps `mov [g_2dBatchCount],2; mov ecx,[g_2dBatchCount]` where ours forwards the constant; tried: local `used` throughout (spills across Pack2DColour), global-only batch count, mixed local+reload; esc237: scored 72; the join copy through a named `prev` pointer (Draw2DStrip's fix) 72 -> 60; declaring (origin, corners, count, colours) gives the game's origin-first addss and 60 -> 54 with both in-TU callers kept, but every caller in other TUs (render_010, C_vt_003AB490, widgets_001, net_002, net_004, radialblur) must swap with it: merge item, not applied; the game reads g_2dBatchCount at the loop top (back edge reloads, flush path reloads after `= 2`): loop-top `used = g_2dBatchCount` / `if (g_2dBatchCount >= 256)` forms get the reloads but put used in EAX (123-130), `g_2dBatchCount = 2` before the copies 127-128, a `d` pointer for the joined vertex 60 (the colour store still lets the count load pass it); esc265: join `*origin + *corners`, colours++ before corners++, count -= n before the reload: 54 -> 45 (from ddc; ddc's 34 reads `used = g_2dBatchCount` BEFORE `g_2dBatchCount = 2` in the flush arm, i.e. used = the post-flush count instead of 2: a behaviour bug, not ported); best score 45; esc561 (current score 2, add esi/add edx order): `while (++v < end)` 10, corners++ first 11, `*corners++` in the sum 13, count -= n before the batch add 16, colour store first 328; esc659: an `int i` for loop over v[i] 430, an unsigned do-while over v[i] 56, the packed colour through a local with colours++ before its store 56, `for (; v < end; v++, corners++)` 436, `const CVec4 &c = *colours++` first 37, `C2DVertex *w = v++` 285)
// Appends a triangle strip of `count` points (corners[i] + origin) with one colour per point (colours[i]) to
// the batch, joined to a strip already in it like Draw2DStrip (0x1C7C90). eax=corners; origin, count and
// colours on the stack.
// w20b (twin 0x1C7960, score 2 unchanged; twin's own increment order points, uvs, colours, vert is not what the game emits either:
// ebx, edx, edi, esi): the colour pointer is a stack parameter, loaded into ESI only for `add esi,0x10` at the loop tail.
// Tried: colours++ / corners++ / v++ (10, colours moves to EBX), corners++ / v++ / colours++ (11), `const CVec4 *c = colours++`
// before the pack (26). Left: `add edx,0x18` before `add esi,0x10`.
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours)
{
    if (g_2dModeB == 2)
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

// FUNCTION: 0x001c81c0 (h6d 10 -> MATCH: g_2dBatchCount tested directly and `used` read once after the flush, with the do-while; History: esc205:the inner loop as `for (v = .., *end = v + n; v < end; v++, pts++, uvs++)` gives every register the game's (used ESI, end EDX, temp EBX): 21 -> 12, but adds the entry test `cmp eax,edx; jae` (the game enters a do-while by jmp) and still advances v before uvs; the same body as a do-while (block-scope, function-scope or comma-declared v/end, for(;;)+break) keeps the rotated EDX/EBX/ESI homes (21); index loop 45, `*uvs++` 44, uvs-first increments 38-44; before: ternary/C/asm MinU, for vs do-while; esc237: the game's increment order is uvs, v, pts (`add ecx,8; add eax,0x18; add edi,8`): `for (..; uvs++, v++, pts++)` 38, do-while with that order 44, CONV_STACK_ASM pins 38; esc283: do-while with increments pts, v, uvs (or a comma `while (v++, pts++, uvs++, v < end)`) has no structural difference left (21: only the used/end/temp rotation ESI/EDX/EBX -> EDX/EBX/ESI plus the uvs/v increment order), uvs, v, pts order 44, end = &g_2dVerts[used + n] 56, used += n before the loop 62; the inline-asm MinU likely drives the homes; note the game's do-while writes one vertex when tris is 0, the for loop does not (behaviour edge case); f7c 12 -> 10: increments in the order pts, uvs, v (f2d's rule from 0x1C7EC0: the stack-homed pointer's add is emitted first when it is written second) give the game's `add ecx,8; add eax,0x18; add edi,8`; only the for loop's entry test `cmp eax,edx; jae` is left. The same order as a do-while (the game's structure, no entry test) scores 19 = only the ESI/EDX/EBX rotation; do-while forms that keep it: __assume(v < end) before a for, while(true)+break, end = &v[n] / byte arithmetic, g_2dVerts + used, uv copied by fields, `end > v`, g_2dBatchCount = used + n first; worse: remaining -= n first 26, colour store first 103, end = v + n - 1 with v++ in the test 44, a counted do-while 85, an index do-while 64, end declared before v 47; `__assume(n > 0)` keeps the entry test; best score 10)
// Queues `tris` triangles (3 * tris vertices): position = origin + pts[i], uv = uvs[i], one packed colour;
// the batch is flushed when its 255-vertex buffer fills. eax=tris, ecx=colour, the rest on the stack.
void Draw2DTriangles(const CVec4 *colour, int tris, const CVec2 *origin, const CVec2 *pts, const CVec2 *uvs)
{
    CONV_STACK(pts);                    // (origin is on the stack without a pin; with one BoostFlameEdge 0x48C00's local escapes, i7t)
    CONV_STACK(uvs);
    int remaining = tris * 3;
    if (g_2dModeB == 2)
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
// Selects 2D mode (esi = mode): queues render states 0x3E, 0x3F, 0x4A and 0x43 with the mode's table values.
void Set2DMode(int mode)
{
    if (mode != g_2dMode) {
        if (g_2dBatchCount > 0)
            Flush2D();
        int v0 = g_2dModeTab0[mode];
        if (!g_rsQueuedTab[0x3E]) {
            g_rsList[g_rsCount] = 0x3E;
            g_rsQueuedTab[0x3E] = 1;
            g_rsCount++;
        }
        g_rsValueTab[0x3E] = v0;
        int v1 = g_2dModeTab1[mode];
        if (!g_rsQueuedTab[0x3F]) {
            g_rsList[g_rsCount] = 0x3F;
            g_rsQueuedTab[0x3F] = 1;
            g_rsCount++;
        }
        g_rsValueTab[0x3F] = v1;
        int v2 = g_2dModeTab2[mode];
        if (!g_rsQueuedTab[0x4A]) {
            g_rsList[g_rsCount] = 0x4A;
            g_rsQueuedTab[0x4A] = 1;
            g_rsCount++;
        }
        g_rsValueTab[0x4A] = v2;
        int v3 = g_2dModeTab3[mode];
        if (!g_rsQueuedTab[0x43]) {
            g_rsList[g_rsCount] = 0x43;
            g_rsQueuedTab[0x43] = 1;
            g_rsCount++;
        }
        g_rsValueTab[0x43] = v3;

        g_2dMode = mode;
    }
}

// FUNCTION: 0x001c83d0
// Selects state set B (esi = index): queues render states 3 and 4 with the same value.
void Set2DStateB(int index)
{
    if (index != g_2dStateB) {
        if (g_2dBatchCount > 0)
            Flush2D();
        int v = g_2dStateBTab[index];
        if (!g_blurSlotQueued[12]) {
            g_blurSlotQueued[12] = 1;
            g_blurSlotList[g_blurSlotCount[0] * 4] = 3;
            g_blurSlotCount[0]++;
        }
        g_blurSlotValue[12] = v;
        if (!g_blurSlotQueued[16]) {
            g_blurSlotQueued[16] = 1;
            g_blurSlotList[g_blurSlotCount[0] * 4] = 4;
            g_blurSlotCount[0]++;
        }
        g_blurSlotValue[16] = v;
        g_2dStateB = index;
    }
}

// FUNCTION: 0x001c8470
// Selects state set A (esi = index): queues render states 0 and 1.
void Set2DStateA(int index)
{
    if (index != g_2dStateA) {
        if (g_2dBatchCount > 0)
            Flush2D();
        int v0 = g_2dStateATab0[index];
        if (!g_blurSlotQueued[0]) {
            g_blurSlotQueued[0] = 1;
            g_blurSlotList[g_blurSlotCount[0] * 4] = 0;
            g_blurSlotCount[0]++;
        }
        g_blurSlotValue[0] = v0;
        int v1 = g_2dStateATab1[index];
        if (!g_blurSlotQueued[4]) {
            g_blurSlotQueued[4] = 1;
            g_blurSlotList[g_blurSlotCount[0] * 4] = 1;
            g_blurSlotCount[0]++;
        }
        g_blurSlotValue[4] = v1;
        g_2dStateA = index;
    }
}

// Sets the scissor rectangle from the (lo, hi) corners, clipped to the viewport; an empty or
// off-screen rectangle disables drawing (mode 2). hi=EAX, lo=ECX.
// m58x 11 -> MATCH (27 builds), plain C++. The 11 form (m14v, m15v, t7x, t8x) made the game's stack slots with a memset zero, escapes, a volatile
// read, equal arms and BLOCK_BORDER; only `mov eax,esi` in front of the bottom clamp was missing. That copy is a second read of the viewport's
// Height, joined with the first one, and it could not appear there: an asm label counts as a write to every global, so the read behind it stayed
// `cmp ebp,[..]` (13-28). Without the label the copy came at once (49, all tricks still in place), and with the viewport read at every test, clamp
// and sum no trick is needed: edges in the order right, bottom, top, left 26, bottom, right, left, top 0. One read per value in the tests: 92.
// FUNCTION: 0x001c8510 (m58x MATCH; history: 11; older notes start at 71; m9v unchanged, 19 forms, 69-123. m6c unchanged, 47 forms: 46 at 98/98 instructions, frame agrees, not kept (volatile): y0, y1 and
// left's zero volatile fields of one struct, Height read (volatile) between the two stores, y1 re-read into a local in the test, D3DRECT
// declared first, CONV_ALIGN_NEED dropped. Left there: x1 in ECX (game EDX), left's cmovl (a branch), a copy of Height before bottom's cmovle. m3c 71 unchanged, 34 forms: edges as struct / array / constructor 72-132; `left = x0; if (x0 < 0) left = 0` with volatile y0 / y1 66 at 98/98 instructions. m1c 71 unchanged, 20 forms: y0 / y1 written by volatile stores with the clamps in the game's order (left, right, top, bottom) 56, both spilled as in the game; left's zero in memory too gives 62 and 8 more frame bytes; not kept, volatile without a match. h15d 78 -> 71: the clamps against `top` / `left`, the bottom through MinIR, x1 before y is read
// (~300 forms climbed). Left: eight values live, the game spills y0, y1 and left's zero. h13d 88 -> 78: the order of the edges and clamps climbed, ~470 forms (the mode store stays after
// SetScissors as in the game, 0x1C8602). h6d (88 kept): a climb over 500 forms gives 84 at best, by dropping CONV_ALIGN_NEED(), which the
// game's aligned entry contradicts: not kept. h3g (88 unchanged): 9 Min / Max / ternary spellings of the clamps 109-148. esc163: CONV_ALIGN_NEED() gives the game's aligned entry (all four pushes at entry; 120 -> 108): the game caller Step2DPool 0x1C63A0 is ebp8 and aligns for it, but neither callee (Flush2D MIS, D3DDevice_SetScissors MIS) is W. Left: the original spills y0/y1 to [esp+0x10/0x14] and a zero to [esp+0x18] (`cmovl ebx,[esp+0x18]`, x0 in EAX, x1 in EDX, top's zero hoisted as `xor edi,edi`) while mine keeps them in EBX/EDI/ESI/EBP and clamps left with jge/xor; tried: ternary clamps, MaxI/MinI helpers, const-reference max/min helpers (156), if-assign clamps with a zero local, swapped decl (lo,hi) for the EAX/ECX roles, hi-first evaluation order, vpH loaded before vpW (no change); esc237: the game's frame is exactly y0, y1, a zero and the D3DRECT (0x1C bytes) and it sets up `xor edi,edi` (top) and the memory zero before the first test: `zero`/`top` declared before the if 108-113, `left = x0 < zero ? zero : x0` 140; esc385: rect stores in the game's x1, x2, y1, y2 order 115, `volatile int zero` 123; best score 108; f12c 108 -> 88: the four clipped edges declared BEFORE the visibility test as the viewport's own edges (`bottom = Height, right = Width, left = 0, top = 0`) and each replaced by the corner inside its own `if`: right/top/bottom are then cmov'd in place on the viewport / zero registers as in the game (`cmovle ecx,edx`, `cmovge edi,eax`, `cmovle esi,ebp`). Left: the game keeps y0, y1 and left's zero in MEMORY ([esp+0x10/0x14/0x18]) while EBX/EBP are still free, and clamps left as `mov ebx,eax; cmovl ebx,[esp+0x18]`; ours keeps them in registers (two `xor`s). Tried f12c: `left = x0; if (x0 < 0) left = zero` with a zero local (109), `left = x0 < 0 ? left : x0` (88), rect stores x1, x2, y1, y2 (99), X/Y operands swapped (88), vpW/vpH locals beside right/bottom (98), in-place clamps of x0..y1 (138), const-reference MaxRef/MinRef helpers again (152-160, frame 0x34))
void Set2DScissor(const CVec2 *lo, const CVec2 *hi)
{
    if (g_2dBatchCount > 0)
        Flush2D();
    int x0 = (int)(lo->x + 0.5f);
    int x1 = (int)(hi->x - 0.5f);
    int y0 = (int)(lo->y + 0.5f);
    int y1 = (int)(hi->y - 0.5f);
    // The clipped edges start as the viewport's (0, 0, width, height) and take the corner where it lies inside. (m58x) The
    // tests, clamps and sums read the viewport itself, not the edges: those reads are values of their own, which push y0, y1
    // and left's zero out of the registers as in the game.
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
            g_2dModeB = 1;
            return;
        }
        g_2dModeB = 2;
        D3DDevice_SetScissors(0, FALSE, NULL);
        return;
    }
    D3DDevice_SetScissors(0, FALSE, NULL);
    g_2dModeB = 2;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const unsigned long g_2dVSDecl[5] = { 0x20000000, 0x40220000, 0x40220001, 0x40400002, 0xffffffff }; // 0x003A7C14
extern const int g_2dPrimTable[10][3] = {                // 0x003A7C28
    { 8, 7424, 4 }, { 8, 7424, 2 }, { 6, 7424, 4 }, { 6, 7425, 4 }, { 6, 7424, 2 }, { 6, 7425, 2 }, { 5, 7424, 4 },
    { 5, 7425, 4 }, { 5, 7424, 2 }, { 5, 7425, 2 },
};
int g_2dModeTab0[8];                                     // 0x004A1A90
int g_2dModeTab1[8];                                     // 0x004A1AB0
int g_2dPrim;                                            // 0x004A1AD0
unsigned g_2dVSConst[8];                                 // 0x004A1AE0
int g_2dModeTab2[8];                                     // 0x004A1B00
int g_2dStateATab0[4];                                   // 0x004A1B24
int g_2dModeTab3[8];                                     // 0x004A1B34
int g_2dStateBTab[2];                                    // 0x004A1B54
int g_2dMode;                                            // 0x004A1B5C
int g_2dModeB;                                           // 0x004A1B60
int g_2dStateATab1[4];                                   // 0x004A1B68
unsigned long g_2dVSHandle;                              // 0x004A1B94
// ==== end of data ====
