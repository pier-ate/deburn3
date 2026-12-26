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
#include "core/assign.h"                // AssignRef (esc631/esc636)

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
// 0x1C1530 CGt2dFrame::AddChild inlined into the widget.
static __forceinline CGt2dFrame *FeAddChildInline(CGt2dFrame *parent)
{
    CFeBlock *block = FeTakeBlock(&parent->kids);
    // the parent store comes first in the game, right after `add eax,8` (as [n+0x48]); a named slot gives that
    // (esc612: 23 -> 6; the block-relative store (esc254) went before the add, a plain n->parent after pos.y)
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    CGt2dFrame **par = &n->parent;
    *par = parent;
    n->pos.x = 0.0f;
    // matching (esc636, the esc631/esc633 dead-tuple lever): the discarded reference result of AssignRef is still a
    // tuple when the block is scheduled; it raises this 0.0f store's height, so the `xorps` that makes the zero is
    // scheduled before Open's 320.0 load as in the game (6 -> MATCH; same on any of the later size/colour stores,
    // none on pos.x or the parent store)
    AssignRef(n->pos.y, 0.0f);
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}
// The CVec2 is an expression temporary, not a named local (f38x): a named 8-aligned local makes Open a function
// its aligned caller (C_vt_003AC0A4::Slot0 0x72CC0) aligns for, so in the whole-program link Open lost its own
// `and esp,-8` and gave CFeTallyObj::Init 0xB79A0 an aligned entry too; a temporary is aligned on the frame but
// asks nothing of the callers (the game realigns in both).
static __forceinline void FeSetPos(CGt2dFrame *n, float x, float y)
{
    n->pos = CVec2(x, y);
}
static __forceinline void FeSetSize(CGt2dFrame *n, float x, float y)
{
    n->size = CVec2(x, y);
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
        list->used = block->next ? block->next : 0;     // i4w: the null test sets the ECX / EDX order of the push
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
    FreeBlockAt(g_feFade.m_texDict.m_layers, slot, layer);
    slot = 0;
}

// FUNCTION: 0x000b5770 ?Open@C_vt_003AB488@@QAE_NXZ
// esc636 6 -> MATCH: AssignRef on FeAddChildInline's pos.y zero store moves the xorps above the 320.0 load.
// f38x whole-program MATCH (was 114 in the link: no `and esp,-8`, locals off EBP): FeSetPos / FeSetSize build
// their CVec2 as a temporary (see there), and CFeTallyObj::Init 0xB79A0 does the same; relink f38x_final +2, 0 lost.
// History (esc612 23 -> 6: FeAddChildInline's parent store
// through a named slot (`CGt2dFrame **par = &n->parent; *par = parent;` before the pos stores) lands right after
// `add eax,8` like the game's; left: the 320.0 load is hoisted above the xorps (game: after it); FeSetPos through a
// CVec2 pointer 80. Earlier: best 23 (esc254 from ddc, was 92): the index texture loop, the row clear indexed from +0xC4/+0xCC reusing `layer` as the inner counter, m_layer read after the flag stores, n0 reused for the third node, and the inlined AddChild's parent store through the block (+0x50) fixed the frame and loops; left only scheduling: the parent store lands before `add eax,8` (game: right after, as [n+0x48]; a typed/n-based store goes after pos.x/y, 30) and the 320.0 load order; tried before: inline AddChild with block local, early-return FeTakeBlock, pointer-walk texture loops, cc[row-2] pointer-IV row clear; esc304: n->parent first through n (30: lands after pos.y like the out-of-line AddChild 0x1C1530), block store after pos.y (59: n gets its own register); score 23)
// Builds the tally widget: the tally sub-object, three nodes (root at (320,170) scaled 0.8 and two
// markers at (35,344) and (565,344)), the eight HUD_crash_* textures, and clears the sprite rows.
bool C_vt_003AB488::Open()
{
    char *self = (char *)this;
    int row;
    m_active = true;
    m_0B = false;
    int layer = m_layer;
    ((CFeTallyObj *)&m_tally)->Init(&g_feFade.m_texDict, layer + 1, layer);
    CGt2dFrame *root = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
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

// FUNCTION: 0x000b5ae0 ?Release@C_vt_003AB488@@UAEXXZ (i4w 11 -> MATCH: the null test in FeFreeNodeInline's unlink, `nodes++, row++`. Older: only register choice: game keeps the heap pointer chain in ECX/EDX swapped in the node unlink and in the row sprites' [layers + layer*16 + 4] address (ecx=layer<<4, edx=layers); structure, `sub eax,8` header step and the loop all match; tried: FreeBlockAt/FreeInline/(int)mem-8 row helpers, block-before-list order, integer SIB arithmetic, sv48_10: FreeRows' matched FreeBlockAt row form (same 11), freeList head local (same), list-before-block in the node free (31), indexed node read (29), row pointer local (42); suspect: whole-function ECX/EDX colouring tie, not a source shape; best score 11)
// Widget slot 1: frees the root node, the two marker nodes, both rows of sprites and the tally.
// esc326 class: register tie (ECX/EDX swapped across the list unlinks, one SIB order); skip class.
// w20c (still 11): twin 0xB69E0 FreeRows is already ported (sv48_10); the two diff blocks are the same list->heap
// ECX/EDX tie as 0xC3620 plus the row address's ecx/edx and the loop counter's ecx/edx: one colouring decision.
void C_vt_003AB488::Release()
{
    char *self = (char *)this;
    int layer = m_layer;
    FeFreeRootSprite(*(CFeSpriteDef **)(self + 0x70));
    CGt2dFrame **nodes = (CGt2dFrame **)(self + 0x74);
    for (int row = 0; row < 2; nodes++, row++) {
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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
const char *g_tallyTextureNames[8] = {                   // 0x003EB120
    "HUD_crash_score01", "HUD_crash_score02", "HUD_crash_score03", "HUD_crash_breaker", "HUD_crash_x2", "HUD_crash_x4",
    "HUD_crash_skull", "HUD_crash_stealer",
};
// ==== end of data ====
