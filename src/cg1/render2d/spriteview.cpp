// Sprite views: pools of 2D sprites in layers, set up in one block of memory and drawn layer by layer, and two draw
// callbacks for two-tone rectangles.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/smallranges.h"
#include "core/consts/unitscale.h"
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

struct SFeRect { CVec2 pos; CVec2 size; CVec4 colour; };      // the resolved rectangle handed to a draw callback
typedef void (*PFN_FeRectDraw)(SFeRect *rect, void *ctx);
// 0x1C7EC0 (batch2d.cpp): a strip of `count` corners with one colour per corner.
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours);

// 1/255, filled at start-up (0x2CC0B0, in row 579's file), so it is read as a variable, not folded.
extern float g_2dByteScale;         // 0x00752F74

static __forceinline CVec4 FeBytesToVec4(const unsigned char *b)
{
    CVec4 v;
    v.x = (float)b[0];
    v.y = (float)b[1];
    v.z = (float)b[2];
    v.w = (float)b[3];
    return v;
}
void HudEndBatch();
void HudBeginBatch();

// FUNCTION: 0x001c6020
// Draw callback of a two-tone rectangle: ctx holds two RGBA byte colours; the left corner pair gets the
// first, the right pair the second, both multiplied by the sprite's colour.
void DrawFeTwoToneRect(CFeSpriteDef *spr, void *ctx)
{
    const unsigned char *bytes = (const unsigned char *)ctx;
    CVec4 left = FeBytesToVec4(bytes);
    CVec4 right = FeBytesToVec4(bytes + 4);
    CVec4 cols[4];
    cols[0] = left * spr->colour * g_2dByteScale;
    cols[1] = cols[0];
    cols[2] = right * spr->colour * g_2dByteScale;
    cols[3] = cols[2];
    CVec2 q[4];
    q[0] = spr->pos;
    q[3] = spr->size + spr->pos;
    q[1].x = q[0].x;
    q[1].y = q[3].y;
    q[2].x = q[3].x;
    q[2].y = q[0].y;
    CVec2 origin(0.0f, 0.0f);
    DrawFeColouredQuad(&origin, q, 4, cols);
}

// FUNCTION: 0x001c61a0
// The same two-tone rectangle with the colours interleaved (left, right, left, right per corner order).
// cols[2]/[3] must be copied from cols[0]/[1].
void DrawFeTwoToneRectB(CFeSpriteDef *spr, void *ctx)
{
    const unsigned char *bytes = (const unsigned char *)ctx;
    CVec4 left = FeBytesToVec4(bytes);
    CVec4 right = FeBytesToVec4(bytes + 4);
    CVec4 cols[4];
    cols[0] = left * spr->colour * g_2dByteScale;
    cols[1] = right * spr->colour * g_2dByteScale;
    cols[2] = cols[0];
    cols[3] = cols[1];
    CVec2 q[4];
    q[0] = spr->pos;
    q[3] = spr->size + spr->pos;
    q[1].x = q[0].x;
    q[1].y = q[3].y;
    q[2].x = q[3].x;
    q[2].y = q[0].y;
    CVec2 origin(0.0f, 0.0f);
    DrawFeColouredQuad(&origin, q, 4, cols);
}

void Set2DMode(int mode);                       // 0x001C82E0 (mode=ESI)
void Set2DStateA(int index);
void Set2DStateB(int index);

// FUNCTION: 0x001c6320
// Applies the changed bits of a pool record's flags to the 2D state; returns the new flags.
unsigned Apply2DPoolFlags(CFeHeapLayer *rec, unsigned prev)
{
    unsigned diff = rec->mode ^ prev;
    if (diff & 0x66) {
        int mode;
        switch (rec->mode & 0x26) {
        case 2:    mode = 1; break;
        case 4:    mode = 2; break;
        case 0x20: mode = 3; break;
        default:   mode = 0; break;
        }
        Set2DMode(mode);
    }
    if (diff & 0x48) {
        if (rec->mode & 8)
            Set2DStateB(1);
        else
            Set2DStateB(0);
    }
    if (diff & 0x50) {
        if (rec->mode & 0x10)
            Set2DStateA(1);
        else
            Set2DStateA(0);
    }
    return rec->mode;
}

int  Step2DPool(int acc, CFeHeapLayer *rec);    // 0x001C63A0 (acc=EAX, rec=ESI)
void Set2DScissor(const CVec2 *lo, const CVec2 *hi);   // 0x001C8510 (hi=EAX, lo=ECX)
extern int            g_2dModeB;                // 0x004A1B60

// Layer clip node: pos at +0x20, size at +0x28.
struct SClipNode { char pad[0x20]; CVec2 pos; CVec2 size; };
// Component-wise min/max of two points. Both components must go into locals first, x before y.
static inline CVec2 ClipMin(const CVec2 &a, const CVec2 &b)
{
    float x = MinF(a.x, b.x);
    float y = MinF(a.y, b.y);
    return CVec2(x, y);
}
static inline CVec2 ClipMax(const CVec2 &a, const CVec2 &b)
{
    float x = MaxF(a.x, b.x);
    float y = MaxF(a.y, b.y);
    return CVec2(x, y);
}
void Flush2D();
void Set2DScissor(const CVec2 *lo, const CVec2 *hi);
// FUNCTION: 0x001c63a0
// Applies the layer's clip rectangle (rec->m_clipNode) as the scissor when it differs from the previous
// layer's (acc); returns the layer's clip. rec->m_clipNode must be read again at every use.
int Step2DPool(int acc, CFeHeapLayer *rec)
{
    if (rec->m_clipNode != acc) {
        if (rec->m_clipNode) {
            CVec2 end = ((SClipNode *)rec->m_clipNode)->pos + ((SClipNode *)rec->m_clipNode)->size;
            CVec2 lo, hi;
            lo = ClipMin(((SClipNode *)rec->m_clipNode)->pos, end);
            hi = ClipMax(((SClipNode *)rec->m_clipNode)->pos, end);
            Set2DScissor(&lo, &hi);
        } else if (g_2dModeB) {
            if (g_2dBatchCount > 0)
                Flush2D();
            D3DDevice_SetScissors(0, FALSE, NULL);
            g_2dModeB = 0;
        }
    }
    return rec->m_clipNode;
}
void Draw2DPool(CFeHeapLayer *rec);             // 0x001C6500 (rec=EAX)

// FUNCTION: 0x001c6500
// Draws every sprite node of a pool record: the node's rectangle and colour are resolved against its
// parent's saved rectangle (pos * size + origin, colour * colour clamped to white) into a local
// sprite and handed to the node's draw callback together with the node's own draw data (+0x28).
// Node layout: block link (8 bytes), pos +0x08, size +0x10, colour +0x18, draw data +0x28,
// parent +0x40, callback +0x44.
void Draw2DPool(CFeHeapLayer *rec)
{
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    CFeBlock *node = rec->blocks.used;
    if (node) {
        CVec4 tint;
        do {
            // The parent must be read through its own cast of the block, before `s` exists.
            const CGt2dFrame *parent = *(CGt2dFrame **)((CFeSpriteDef *)(node + 1))->nodeBytes;
            CFeSpriteDef *s = (CFeSpriteDef *)(node + 1);       // behind the 8-byte block link
            SFeRect spr;
            CVec2 scaled = s->pos * parent->savedSize;
            spr.pos = scaled + parent->savedPos;
            spr.size = s->size * parent->savedSize;
            tint = s->colour * parent->savedColour;
            spr.colour = Vec4Min(tint, white);
            ((PFN_FeRectDraw)s->draw)(&spr, &s->invSize);
            node = node->next;
        } while (node);
    }
}

int InitPoolView2D(int size, int layers, CSpriteView *view, int bytesLeft);   // 0x001C17F0 (does not read bytesLeft)

// FUNCTION: 0x001c6660
// Sets up a sprite view: `numPools` 16-byte pool records at `mem`, then the node pool behind
// them (nodeCount 0x50-byte nodes, 16-byte aligned), then the root node.
// ONLY-MATCHING: CPool::Init and InitPoolView2D are also given the number of bytes left, which neither reads, and both
// sizes must be computed before the first store.
void __stdcall InitSpriteView(int nodeCount, int totalSize, CSpriteView *view, int numPools, int layers,
                              void *mem)
{
    CONV_STACK_ASM(mem);
    int poolBytes = (numPools * 16 + 15) & ~15;
    int nodeBytes = (nodeCount * 0x50 + 0x1F) & ~15;
    view->numPools = numPools;
    char *poolEnd = (char *)mem + poolBytes;
    int rest = totalSize - poolBytes;
    view->pools = mem;
    CPool *pool = (CPool *)((char *)view + 0x18);   // the view's node pool
    pool->Init(0x40, 16, nodeCount, 0, poolEnd, rest);
    InitPoolView2D((int)(poolEnd + nodeBytes), layers, view, rest - nodeBytes);
    for (int i = 0; i < numPools; i++) {
        CFeHeapLayer *rec = (CFeHeapLayer *)view->pools + i;
        rec->mode = 0;
        rec->m_clipNode = 0;
        CFeBlockList *list = &rec->blocks;
        list->heap = (CFeHeap *)pool;
        list->used = 0;
    }
}

// pos (0,0), size (1,1), colour white: the layout at +0x00 and again at +0x20 of a node.
static __forceinline void ResetNodeRect(CGt2dFrame *n)
{
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
}

// FUNCTION: 0x001c66f0
// Releases everything the view drew: each pool record's used blocks go back to the free list, the
// root node's children are freed and its rectangle reset, and both node pools are re-chained.
void CSpriteView::Reset()
{
    for (int i = 0; i < numPools; i++) {
        CFeHeapLayer *rec = (CFeHeapLayer *)pools + i;
        rec->mode = 0;
        rec->m_clipNode = 0;
        CFeBlockList *list = &rec->blocks;
        if (list->used) {
            CFeBlock *used = list->used;
            CFeBlock *tail = used;
            while (tail->next)
                tail = tail->next;
            CFeBlock *free = list->heap->freeList;
            tail->next = free;
            if (free)
                free->prev = tail;
            list->heap->freeList = used;
            list->used = 0;
        }
    }
    ((CGt2dFrame *)root)->FreeChildren();
    ResetNodeRect((CGt2dFrame *)root);
    ResetNodeRect((CGt2dFrame *)((char *)root + 0x20));    // the saved copy of the rectangle
    ((CPool *)this)->RebuildFreeList();
    ((CPool *)((char *)this + 0x18))->RebuildFreeList();
}
void Flush2D();

// FUNCTION: 0x001c67d0
// Draws `count` pool records of the view, starting at `firstPool`.
void CSpriteView::Render(int firstPool, int count)
{
    ((CGt2dScene *)this)->SaveRect();
    unsigned flags = 0x40;
    int acc = 0;
    HudBeginBatch();
    CFeHeapLayer *rec = (CFeHeapLayer *)pools + firstPool;
    for (; count != 0; count--, rec++) {
        if (!(rec->mode & 1) && rec->blocks.used) {
            flags = Apply2DPoolFlags(rec, flags);
            acc = Step2DPool(acc, rec);
            Draw2DPool(rec);
        }
    }
    if (g_2dBatchCount > 0)
        Flush2D();
    HudEndBatch();
}
extern int g_2dModeB;
