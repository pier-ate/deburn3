// Front-end widget C_vt_003AB488 (config/tu_split.csv tu 282, 0xB5770-0xB5D80, .CRT$XCU segment
// 267: headers H1 H2 H3 H5 H4 H6). (W4D)
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/fetally.h"
#include "frontend/fesprite.h"
#include "frontend/fecommon.h"
#include "cg1/fenode.h"
#include "track/texdict.h"
#include "hud/hudwidget.h"              // g_hudTextures
#include "core/vec2.h"
#include "core/conv.h"

extern const char *g_tallyTextureNames[8];      // 0x003EB120 (.data: the HUD_crash_* texture names)

// Takes a block from the list's heap free list and links it in front of the used blocks.
static __forceinline CFeBlock *FeTakeBlock(CFeBlockList *list)
{
    CFeBlock *block = list->heap->freeList;
    if (!block)
        return 0;
    list->heap->freeList = block->next;
    if (block->next)
        block->next->prev = 0;
    CFeBlock *u = list->used;
    if (!u)
        block->next = u;
    else {
        block->next = u;
        u->prev = block;
    }
    list->used = block;
    return block;
}
// A heap block holding a frame: the block header, then the CGt2dFrame payload at +0x08 (its parent at
// block + 0x50). The payload is not a CGt2dFrame member here: CVec4's 16-byte alignment would move it to +0x10.
struct CFeFrameBlock
{
    CFeBlock    hdr;                    // +0x00
    char        m_08[0x50 - 0x08];      // +0x08 CGt2dFrame pos .. kids
    CGt2dFrame *parent;                 // +0x50 = CGt2dFrame::parent (+0x48) of the payload
};
typedef char CheckOffset_CFeFrameBlock_parent[offsetof(CFeFrameBlock, parent) == 8 + offsetof(CGt2dFrame, parent) ? 1 : -1];

// 0x1C1530 CGt2dFrame::AddChild inlined into the widget.
static __forceinline CGt2dFrame *FeAddChildInline(CGt2dFrame *parent)
{
    CFeBlock *block = FeTakeBlock(&parent->kids);
    // the parent store through the block (n->parent at block + 0x50) comes first in the game (esc254 from ddc)
    ((CFeFrameBlock *)block)->parent = parent;
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}
static __forceinline void FeSetPos(CGt2dFrame *n, float x, float y)
{
    CVec2 p(x, y);
    n->pos = p;
}
static __forceinline void FeSetSize(CGt2dFrame *n, float x, float y)
{
    CVec2 s(x, y);
    n->size = s;
}

// Frees a node's children, then the node itself from its parent's list (FeFreeRootSprite's body).
static __forceinline void FeFreeNodeInline(CGt2dFrame *node)
{
    node->FreeChildren();
    CFeBlock *block = (CFeBlock *)node - 1;
    CFeBlockList *list = &node->parent->kids;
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

// The heap's block release (0x1C68C0's body).
static __forceinline void FreeBlockAt(CFeHeapLayer *layers, void *mem, int layer)
{
    CFeBlock *block = (CFeBlock *)((char *)mem - 8);
    CFeBlockList *list = &layers[layer].blocks;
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

// The row sprites' release: the same body, with the block header reached as `mem - 8` on an integer.
static __forceinline void FreeRowSprite(CFeSprite *&slot, int layer)
{
    FreeBlockAt(g_feTexDict.m_layers, slot, layer);
    slot = 0;
}

// FUNCTION: 0x000b5770 ?Open@C_vt_003AB488@@QAE_NXZ (NONMATCHING best 23 (esc254 from ddc, was 92): the index texture loop, the row clear indexed from +0xC4/+0xCC reusing `layer` as the inner counter, m_layer read after the flag stores, n0 reused for the third node, and the inlined AddChild's parent store through the block (+0x50) fixed the frame and loops; left only scheduling: the parent store lands before `add eax,8` (game: right after, as [n+0x48]; a typed/n-based store goes after pos.x/y, 30) and the 320.0 load order; tried before: inline AddChild with block local, early-return FeTakeBlock, pointer-walk texture loops, cc[row-2] pointer-IV row clear; esc304: n->parent first through n (30: lands after pos.y like the out-of-line AddChild 0x1C1530), block store after pos.y (59: n gets its own register); score 23)
// Builds the tally widget: the tally sub-object, three nodes (root at (320,170) scaled 0.8 and two
// markers at (35,344) and (565,344)), the eight HUD_crash_* textures, and clears the sprite rows.
bool C_vt_003AB488::Open()
{
    char *self = (char *)this;
    int row;
    m_active = true;
    m_0B = false;
    int layer = m_layer;
    ((CFeTallyObj *)&m_tally)->Init(&g_feTexDict, layer + 1, layer);
    CGt2dFrame *root = (CGt2dFrame *)g_feTexDict.m_textureId;
    CGt2dFrame *n0 = FeAddChildInline(root);
    *(CGt2dFrame **)(self + 0x70) = n0;
    FeSetPos(n0, 320.0f, 170.0f);
    FeSetSize(*(CGt2dFrame **)(self + 0x70), 0.8f, 0.8f);
    CGt2dFrame *n1 = FeAddChildInline(root);
    *(CGt2dFrame **)(self + 0x74) = n1;
    FeSetPos(n1, 35.0f, 344.0f);
    FeSetSize(*(CGt2dFrame **)(self + 0x74), 1.0f, 1.0f);
    *(CGt2dFrame **)(self + 0x78) = n0 = FeAddChildInline(root);
    FeSetPos(n0, 565.0f, 344.0f);
    FeSetSize(*(CGt2dFrame **)(self + 0x78), 1.0f, 1.0f);
    for (int i = 0; i < 8; i++)
        ((CTexture **)(self + 0xA4))[i] = g_hudTextures->Find(g_tallyTextureNames[i]);
    for (row = 0; row < 2; row++) {
        ((int *)(self + 0xC4))[row] = 0;
        ((int *)(self + 0xCC))[row] = 0;
        for (layer = 0; layer < 5; layer++)
            m_rows[row][layer] = 0;
    }
    *(float *)(self + 0xD4) = 0.0f;
    *(int *)(self + 0xDC) = -1;
    return true;
}

// FUNCTION: 0x000b5a40
// The `push ebp; and esp,-8; push ecx` frame: a deleted CVec2 (CONV_ALIGN_OBJ) in a virtual that calls the
// aligned-entry 0xB7E60 (esc34).
// Slot 0: update the tally and advance the clock of every row sprite.
void C_vt_003AB488::Slot0(int arg)
{
    CONV_ALIGN_OBJ();
    float dt = *(float *)&arg;
    m_tally.Update(dt);
    for (int row = 0; row < 2; row++) {
        for (int i = 0; i < 5; i++) {
            CFeSprite *spr = m_rows[row][i];
            if (spr)
                spr->time += dt;
        }
    }
}

// FUNCTION: 0x000b5ae0 ?Release@C_vt_003AB488@@UAEXXZ (NONMATCHING only register choice: game keeps the heap pointer chain in ECX/EDX swapped in the node unlink and in the row sprites' [layers + layer*16 + 4] address (ecx=layer<<4, edx=layers); structure, `sub eax,8` header step and the loop all match; tried: FreeBlockAt/FreeInline/(int)mem-8 row helpers, block-before-list order, integer SIB arithmetic, sv48_10: FreeRows' matched FreeBlockAt row form (same 11), freeList head local (same), list-before-block in the node free (31), indexed node read (29), row pointer local (42); suspect: whole-function ECX/EDX colouring tie, not a source shape; best score 11)
// Widget slot 1: frees the root node, the two marker nodes, both rows of sprites and the tally.
// esc326 class: register tie (ECX/EDX swapped across the list unlinks, one SIB order); skip class.
void C_vt_003AB488::Release()
{
    char *self = (char *)this;
    int layer = m_layer;
    FeFreeRootSprite(*(CFeSpriteDef **)(self + 0x70));
    CGt2dFrame **nodes = (CGt2dFrame **)(self + 0x74);
    for (int row = 0; row < 2; row++, nodes++) {
        FeFreeNodeInline(*nodes);
        if (m_rows[row][0]) { FreeRowSprite(m_rows[row][0], layer); }
        if (m_rows[row][1]) { FreeRowSprite(m_rows[row][1], layer); }
        if (m_rows[row][2]) { FreeRowSprite(m_rows[row][2], layer); }
        if (m_rows[row][3]) { FreeRowSprite(m_rows[row][3], layer); }
        if (m_rows[row][4]) { FreeRowSprite(m_rows[row][4], layer); }
    }
    CFeTallyObj *t = (CFeTallyObj *)&m_tally;
    if (t->m_0c) {
        FreeBlockAt(t->m_dict->m_layers, t->m_0c, t->m_layerA);
        t->m_0c = 0;
    }
    t->FreeSprites();
    t->FreeAll();
    m_active = false;
}
