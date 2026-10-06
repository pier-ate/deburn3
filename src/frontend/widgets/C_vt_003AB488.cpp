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
// 0x1C1530 CFeNode::AddChild inlined into the widget.
static __forceinline CFeNode *FeAddChildInline(CFeNode *parent)
{
    CFeBlock *block = FeTakeBlock(&parent->kids);
    CFeNode *n = (CFeNode *)(block + 1);
    n->parent = parent;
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
static __forceinline void FeSetPos(CFeNode *n, float x, float y)
{
    CVec2 p(x, y);
    n->pos = p;
}
static __forceinline void FeSetSize(CFeNode *n, float x, float y)
{
    CVec2 s(x, y);
    n->size = s;
}

// Frees a node's children, then the node itself from its parent's list (FeFreeRootSprite's body).
static __forceinline void FeFreeNodeInline(CFeNode *node)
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
    CFeBlock *block = (CFeBlock *)((int)slot - 8);
    CFeBlockList *list = (CFeBlockList *)((layer << 4) + (int)g_feHeapLayers + 4);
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
    slot = 0;
}

// FUNCTION: 0x000b5770 ?Open@C_vt_003AB488@@QAE_NXZ (NONMATCHING inlined AddChild stores parent after pos x/y (game: parent first), xmm constant load order, texture loop merges dest/name into one IV (game keeps a spilled dest pointer, frame 8 vs 0x10), and loop-entry pad (game jmps over a longer pad); the rest incl. the null-block `xor eax,eax; jmp` shape (FeTakeBlock with `return 0`) and the row-clearing loop matches; tried: inline AddChild with block local, early-return FeTakeBlock, index/pointer-walk texture loops, cc[row-2] pointer-IV row clear)
// Builds the tally widget: the tally sub-object, three nodes (root at (320,170) scaled 0.8 and two
// markers at (35,344) and (565,344)), the eight HUD_crash_* textures, and clears the sprite rows.
bool C_vt_003AB488::Open()
{
    char *self = (char *)this;
    int layer = m_layer;
    m_active = true;
    m_0B = false;
    ((CFeTallyObj *)&m_tally)->Init(&g_feTexDict, layer + 1, layer);
    CFeNode *root = (CFeNode *)g_feTextureId;
    CFeNode *n0 = FeAddChildInline(root);
    *(CFeNode **)(self + 0x70) = n0;
    FeSetPos(n0, 320.0f, 170.0f);
    FeSetSize(*(CFeNode **)(self + 0x70), 0.8f, 0.8f);
    CFeNode *n1 = FeAddChildInline(root);
    *(CFeNode **)(self + 0x74) = n1;
    FeSetPos(n1, 35.0f, 344.0f);
    FeSetSize(*(CFeNode **)(self + 0x74), 1.0f, 1.0f);
    CFeNode *n2 = FeAddChildInline(root);
    *(CFeNode **)(self + 0x78) = n2;
    FeSetPos(n2, 565.0f, 344.0f);
    FeSetSize(*(CFeNode **)(self + 0x78), 1.0f, 1.0f);
    CTexture **textures = (CTexture **)(self + 0xA4);
    const char **name = g_tallyTextureNames;
    do {
        *textures++ = g_hudTextures->Find(*name++);
    } while ((int)name < (int)(g_tallyTextureNames + 8));
    int *cc = (int *)(self + 0xCC);
    for (int row = 0; row < 2; row++, cc++) {
        cc[-2] = 0;
        cc[0] = 0;
        for (int i = 0; i < 5; i++)
            m_rows[row][i] = 0;
    }
    *(float *)(self + 0xD4) = 0.0f;
    *(int *)(self + 0xDC) = -1;
    return true;
}

// FUNCTION: 0x000b5a40 (NONMATCHING the game's frame is `push ebp; and esp,-8; push ecx` because the callee 0xB7E60 has an 8-aligned frame without `and esp`, so Slot0 realigns and pads; the loop body and registers are identical; needs the real 0xB7E60 (widgets_002) in the harness; tried: a CVec2 local and two aligned callers in the stand-in)
// Slot 0: update the tally and advance the clock of every row sprite.
void C_vt_003AB488::Slot0(int arg)
{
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

// FUNCTION: 0x000b5ae0 ?Release@C_vt_003AB488@@UAEXXZ (NONMATCHING only register choice: game keeps the heap pointer chain in ECX/EDX swapped in the node unlink and in the row sprites' [layers + layer*16 + 4] address (ecx=layer<<4, edx=layers); structure, `sub eax,8` header step and the loop all match; tried: FreeBlockAt/FreeInline/(int)mem-8 row helpers, block-before-list order, integer SIB arithmetic)
// Widget slot 1: frees the root node, the two marker nodes, both rows of sprites and the tally.
void C_vt_003AB488::Release()
{
    char *self = (char *)this;
    int layer = m_layer;
    FeFreeRootSprite(*(CFeSpriteDef **)(self + 0x70));
    CFeNode **nodes = (CFeNode **)(self + 0x74);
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
