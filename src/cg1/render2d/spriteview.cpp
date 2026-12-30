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
#include "render/carmeshdraw.h"         // g_blurSlot* (the render-state change queue)
#include "frontend/feicons.h"           // CFeSpriteDef
#include "cg1/fenode.h"                 // CGt2dScene
#include "cg1/spheretree.h"            // CPool
#include "app/racetask.h"               // Begin2D / End2D
#include "frontend/fecommon.h"
#include "frontend/feview.h"            // Set2DRenderStates
#include <xtl.h>
#include "rw/rwcore.h"                // RwXbSetVertexShader / RwXbSetPixelShader

struct SFeRect { CVec2 pos; CVec2 size; CVec4 colour; };      // the resolved rectangle handed to a draw callback
typedef void (*PFN_FeRectDraw)(SFeRect *rect, void *ctx);
// 0x1C7EC0 (batch2d.cpp): a strip of `count` corners with one colour per corner.
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours);

// 1/255, filled at start-up (0x2CC0B0, cg1/audio/soundbank.cpp), so it is read as a variable, not folded.
extern float g_2dByteScale;         // 0x00752F74

// CFeHeapLayer::mode: how a layer is drawn. Without a bit for the blending it is blended by its alpha.
enum
{
    LAYERFLAG_HIDDEN       = 1,
    LAYERFLAG_ADD          = 2,         // added to the picture
    LAYERFLAG_SUBTRACT     = 4,         // subtracted from it
    LAYERFLAG_POINT_FILTER = 8,         // textures without a filter
    LAYERFLAG_REPEAT       = 0x10,      // textures repeat, else they are clamped
    LAYERFLAG_OPAQUE       = 0x20,
    LAYERFLAG_FIRST        = 0x40       // not of a layer: in the "previous flags" of the first one, so that every state is set
};

static __forceinline CVec4 FeBytesToVec4(const unsigned char *b)
{
    CVec4 v;
    v.x = (float)b[0];
    v.y = (float)b[1];
    v.z = (float)b[2];
    v.w = (float)b[3];
    return v;
}
void End2D();
void Begin2D();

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
// The same two-tone rectangle, but the first colour is at the top and the second at the bottom.
// cols[2]/[3] must be copied from cols[0]/[1].
void DrawFeTwoToneRectB(CFeSpriteDef *spr, void *ctx)
{
    const unsigned char *bytes = (const unsigned char *)ctx;
    CVec4 top = FeBytesToVec4(bytes);
    CVec4 bottom = FeBytesToVec4(bytes + 4);
    CVec4 cols[4];
    cols[0] = top * spr->colour * g_2dByteScale;
    cols[1] = bottom * spr->colour * g_2dByteScale;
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
void Set2DTextureAddress(int index);
void Set2DTextureFilter(int index);

// FUNCTION: 0x001c6320
// Applies the changed bits of a layer's flags to the 2D state (blend mode, texture filter, texture addressing); returns the new
// flags.
unsigned Apply2DPoolFlags(CFeHeapLayer *rec, unsigned prev)
{
    unsigned diff = rec->mode ^ prev;
    if (diff & (LAYERFLAG_FIRST | LAYERFLAG_OPAQUE | LAYERFLAG_SUBTRACT | LAYERFLAG_ADD)) {
        int mode;
        switch (rec->mode & (LAYERFLAG_OPAQUE | LAYERFLAG_SUBTRACT | LAYERFLAG_ADD)) {
        case LAYERFLAG_ADD:      mode = 1; break;
        case LAYERFLAG_SUBTRACT: mode = 2; break;
        case LAYERFLAG_OPAQUE:   mode = 3; break;
        default:                 mode = 0; break;
        }
        Set2DMode(mode);
    }
    if (diff & (LAYERFLAG_FIRST | LAYERFLAG_POINT_FILTER)) {
        if (rec->mode & LAYERFLAG_POINT_FILTER)
            Set2DTextureFilter(1);
        else
            Set2DTextureFilter(0);
    }
    if (diff & (LAYERFLAG_FIRST | LAYERFLAG_REPEAT)) {
        if (rec->mode & LAYERFLAG_REPEAT)
            Set2DTextureAddress(1);
        else
            Set2DTextureAddress(0);
    }
    return rec->mode;
}

int  Apply2DPoolClip(int prevClip, CFeHeapLayer *rec);    // 0x001C63A0 (prevClip=EAX, rec=ESI)
void Set2DScissor(const CVec2 *lo, const CVec2 *hi);   // 0x001C8510 (hi=EAX, lo=ECX)
extern int            g_2dScissorMode;                // 0x004A1B60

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
// layer's, or switches the scissor off; returns the layer's clip. rec->m_clipNode must be read again at every use.
int Apply2DPoolClip(int prevClip, CFeHeapLayer *rec)
{
    if ((int)rec->m_clipNode != prevClip) {
        if (rec->m_clipNode) {
            CVec2 end = rec->m_clipNode->worldPos + rec->m_clipNode->worldSize;
            CVec2 lo, hi;
            lo = ClipMin(rec->m_clipNode->worldPos, end);
            hi = ClipMax(rec->m_clipNode->worldPos, end);
            Set2DScissor(&lo, &hi);
        } else if (g_2dScissorMode != SCISSORMODE_OFF) {
            if (g_2dBatchCount > 0)
                Flush2D();
            D3DDevice_SetScissors(0, FALSE, NULL);
            g_2dScissorMode = SCISSORMODE_OFF;
        }
    }
    return (int)rec->m_clipNode;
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
            const CGt2dFrame *parent = ((CFeSpriteDef *)(node + 1))->node;
            CFeSpriteDef *s = (CFeSpriteDef *)(node + 1);       // behind the 8-byte block link
            SFeRect spr;
            CVec2 scaled = s->pos * parent->worldSize;
            spr.pos = scaled + parent->worldPos;
            spr.size = s->size * parent->worldSize;
            tint = s->colour * parent->worldColour;
            spr.colour = Vec4Min(tint, white);
            ((PFN_FeRectDraw)s->draw)(&spr, &s->invSize);
            node = node->next;
        } while (node);
    }
}

int InitPoolView2D(int rootAddress, int frameCount, CSpriteView *view, int bytesLeft);   // 0x001C17F0 (does not read bytesLeft)

// FUNCTION: 0x001c6660
// Sets up a sprite view: `numPools` layers (CFeHeapLayer, 16 bytes) at `mem`, then the one pool of sprites that all layers share
// (nodeCount sprites of 0x40 bytes, 0x50 with the pool's links and the alignment to 16), then the root node and `frameCount` more nodes.
// ONLY-MATCHING: CPool::Init and InitPoolView2D are also given the number of bytes left, which neither reads, and both
// sizes must be computed before the first store.
void __stdcall InitSpriteView(int nodeCount, int totalSize, CSpriteView *view, int numPools, int frameCount,
                              void *mem)
{
    CONV_STACK_ASM(mem);
    int poolBytes = (numPools * 16 + 15) & ~15;
    int nodeBytes = (nodeCount * 0x50 + 0x1F) & ~15;
    view->numPools = numPools;
    char *poolEnd = (char *)mem + poolBytes;
    int rest = totalSize - poolBytes;
    view->pools = mem;
    CPool *pool = (CPool *)view->blockPool;
    pool->Init(0x40, 16, nodeCount, 0, poolEnd, rest);
    InitPoolView2D((int)(poolEnd + nodeBytes), frameCount, view, rest - nodeBytes);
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
// Releases everything the view holds: each layer's used blocks go back to the free list, the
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
    ResetNodeRect((CGt2dFrame *)&((CGt2dFrame *)root)->worldPos);    // the saved copy of the rectangle
    ((CPool *)this)->RebuildFreeList();
    ((CPool *)blockPool)->RebuildFreeList();
}
void Flush2D();

// FUNCTION: 0x001c67d0
// Draws `count` pool records of the view, starting at `firstPool`.
void CSpriteView::Render(int firstPool, int count)
{
    ((CGt2dScene *)this)->SaveRect();
    unsigned flags = LAYERFLAG_FIRST;
    int clip = 0;
    Begin2D();
    CFeHeapLayer *rec = (CFeHeapLayer *)pools + firstPool;
    for (; count != 0; count--, rec++) {
        if (!(rec->mode & LAYERFLAG_HIDDEN) && rec->blocks.used) {
            flags = Apply2DPoolFlags(rec, flags);
            clip = Apply2DPoolClip(clip, rec);
            Draw2DPool(rec);
        }
    }
    if (g_2dBatchCount > 0)
        Flush2D();
    End2D();
}
extern int g_2dScissorMode;
