// Front-end widget C_vt_003AB4C8 (config/tu_split.csv tu 331, 0xEF060-0xF0E70, g_widgetMgr+0xB9C):
// the options-style menu with up to 9 items per column. Init (0xEF060) heads the TU (moved from
// C_vt_003AB528.cpp by consolidation4); the virtuals (0xEFF90/0xF0910) and SetItem (0xEF600) aren't decompiled yet.
// (p12_fe)
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"         // g_feFade
#include "frontend/felist.h"
#include "frontend/fecommon.h"
#include "net/fesprites.h"
#include "core/conv.h"
#include "frontend/feicons.h"
#include "cg1/fenode.h"
#include "frontend/C_vt_003AB5D8.h"       // CFeSprite, g_feIconUVs
#include "frontend/menudesc.h"

extern float g_fe_572104[];             // 0x00572104 the scale per item type
extern CFont *g_fontSmall;              // 0x004D6188
extern float g_fe_408A28;               // 0x00408A28 (256.0)

void DrawFeMenuText(CFeSpriteDef *spr, void *ctx);      // 0x000F29B0
extern float g_fe_572034;               // 0x00572034
extern float g_fe_572070;               // 0x00572070

// The start of C_vt_003AB558's layout (include/frontend/widgetmgr.h; the rest is in
// src/frontend/widgets/C_vt_003AB558.cpp).
struct C558Init
{
    char  m_00[0x14];
    void *sprites[2][9];                // +0x14
    char  m_5C[0xC4 - 0x5C];
    float m_C4;                         // +0xC4
};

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

// FUNCTION: 0x000f0910 (NONMATCHING structure, branches, every free sequence and the FreeChildren calls agree; game keeps this=EDI and layer=EBP (layer+1/+3/+4 as explicit lea ebp+k then shl, not folded into the displacement), ours this=EBP, layer=ESI/EDI with the +k folded into the displacement; tried: plain layer locals, named layer2 = layer + 2)
// Virtual slot 1: frees every sprite the menu owns (the four item columns on layers +1..+4, the arrow
// sprites, the two label nodes and the bar), unregisters the widget and clears its layer.
void C_vt_003AB4C8::Release()
{
    int layer = m_layer;
    int layer2 = layer + 2;
    m_active = false;
    if (g_feScreenPhase == 6 || g_feScreenPhase == 3 || g_feScreenPhase == 4) {
        for (int i = 0; i < 9; i++)
            m_extra[i] = 0;
    }
    for (int i = 0; i < 9; i++) {
        if (m_lists[0][i]) {
            g_feTexDict.FreeInline(m_lists[0][i], layer + 1);
            m_lists[0][i] = 0;
        }
        if (m_lists[1][i]) {
            g_feTexDict.FreeInline(m_lists[1][i], layer2);
            m_lists[1][i] = 0;
        }
        if (m_lists[2][i]) {
            g_feTexDict.FreeInline(m_lists[2][i], layer + 3);
            m_lists[2][i] = 0;
        }
        if (m_lists[3][i]) {
            g_feTexDict.FreeInline(m_lists[3][i], layer + 4);
            m_lists[3][i] = 0;
        }
    }
    if (m_A4) {
        g_feTexDict.FreeInline((void *)m_A4, layer2);
        m_A4 = 0;
    }
    if (m_A8) {
        g_feTexDict.FreeInline((void *)m_A8, layer2);
        m_A8 = 0;
    }
    g_feTexDict.FreeInline((void *)m_D0, layer);
    m_D0 = 0;
    g_feHeapLayers[m_layer + 3].m_0C = 0;
    FeFreeNodeInline((CFeNode *)m_D4);
    m_D4 = 0;
    FeFreeNodeInline((CFeNode *)m_D8);
    m_D8 = 0;
}

// FUNCTION: 0x000ef060
void C_vt_003AB4C8::Init()
{
    Register();
    for (int i = 0; i < 9; i++) {
        m_lists[0][i] = 0;
        m_lists[1][i] = 0;
        m_lists[2][i] = 0;
        m_lists[3][i] = 0;
        m_extra[i] = 0;
    }
    m_A4 = 0;
    m_A8 = 0;
    m_D0 = 0;
    m_D4 = 0;
    m_D8 = 0;
}

extern CVec4 g_feColourSelected;        // 0x00557890 (g_feFade+0x10)
extern CTexture *g_feTexture4646C8;     // 0x004646C8 the front end's arrow/icon texture

// FUNCTION: 0x000efc60 (NONMATCHING structure, branches, both SetImage/Alloc/Free/D4700 sequences and conventions match; x arrives in XMM3 (game XMM5) because ours loads the 5.0/21.0/0.5 constants on demand (game hoists 1.0, 5.0, 12, 21, 0.5 into XMM0,6,2,3,4 before the first call and keeps them for the second) and the frame is 0x28 against 0x20; tried: all CVec2 locals before the Allocs, both positions before the first call, named 0.5 local)
// Selector arrows of an item (this=ESI, item on the stack, x=XMM5): a selectable, enabled item
// gets a left arrow at x - 5 and a right arrow behind its first label (right of the label's
// width); anything else frees both. The 0xD80 widget is re-opened with the 0x100 flag.
void C_vt_003AB4C8::Func_EFC60(int item, float x)
{
    int layer = m_layer + 2;
    CItem4C8 *it = &Items()[item];
    unsigned char type = it->type;
    float y = (float)item * 32.0f + Raw<float>(0xE4);
    if ((type == 3 || type == 4 || type == 5 || type == 2 || type == 6 || type == 7 || type == 8) &&
        !it->disabled) {
        if (m_A4 == 0)
            m_A4 = (int)g_feTexDict.Alloc(layer, m_D8);
        if (m_A8 == 0)
            m_A8 = (int)g_feTexDict.Alloc(layer, m_D8);
        CVec2 size(12.0f, 21.0f);
        CVec2 pivot(1.0f, 0.5f);
        CVec2 pos(x - 5.0f, y);
        ((CFeSprite *)m_A4)->SetImage(&pos, &pivot, &size, &g_feColourSelected, g_feTexture4646C8,
                                      &g_feIconUVs[19].uv0, &g_feIconUVs[19].uv1, 0);
        CVec2 pivot2(0.0f, 0.5f);
        CVec2 pos2(((CFeSprite *)m_lists[1][item])->size.x + x + 5.0f, y);
        ((CFeSprite *)m_A8)->SetImage(&pos2, &pivot2, &size, &g_feColourSelected, g_feTexture4646C8,
                                      &g_feIconUVs[20].uv0, &g_feIconUVs[20].uv1, 0);
        if (g_widgetMgr.m_w0D80.m_active) {
            CFeWidget *w = &g_widgetMgr.m_w0D80;
            int a = w->Raw<int>(0x10);
            int b = w->Raw<int>(0x14);
            w->Release();
            g_widgetMgr.m_w0D80.Func_D4700(a | 0x100, b, 0xF);
        } else {
            g_widgetMgr.m_w0D80.Func_D4700(0x100, 0, 0xF);
        }
        Raw<float>(0xE8) = 0.0f;
        Raw<float>(0xEC) = 1.0f;
    } else {
        if (m_A4 != 0) {
            g_feTexDict.Free((void *)m_A4, layer);
            m_A4 = 0;
        }
        if (m_A8 != 0) {
            g_feTexDict.Free((void *)m_A8, layer);
            m_A8 = 0;
        }
        if (g_widgetMgr.m_w0D80.m_active) {
            CFeWidget *w = &g_widgetMgr.m_w0D80;
            int a = w->Raw<int>(0x10);
            int b = w->Raw<int>(0x14);
            w->Release();
            g_widgetMgr.m_w0D80.Func_D4700(a | 0x100, b, 3);
        }
    }
}

extern float g_fe_5720F0;               // 0x005720F0 (the scale a fresh item is set to)
extern int g_fe_572044;                 // 0x00572044 (the label anchor x of a fresh item, a float bit pattern)
extern unsigned short *g_feTextHeap;    // 0x00559278 front-end text heap (screens_C_vt_003ABF04.h)

// 0x1C1530 CFeNode::AddChild inlined into the widget (as in C_vt_003AB490.cpp).
static __forceinline CFeNode *FeAddChildInline(CFeNode *parent)
{
    CFeBlock *block = parent->kids.heap->freeList;
    if (block) {
        parent->kids.heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = parent->kids.used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        parent->kids.used = block;
    }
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
static __forceinline void FeResetRect(CFeSpriteDef *n)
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
static __forceinline void FeSetPos(CFeSpriteDef *n, float x, float y)
{
    CVec2 p(x, y);
    n->pos = p;
}
static __forceinline void FeSetSize(CFeSpriteDef *n, float x, float y)
{
    CVec2 p(x, y);
    n->size = p;
}

// FUNCTION: 0x000ef170 ?Func_EF170@C_vt_003AB4C8@@QAEXPBUSMenuHeader@@MPBUSMenuBody@@@Z (NONMATCHING the two inlined CFeNode::AddChild copies: the game branches `jne alloc; xor eax,eax; jmp stores` (null block materialised as 0) where ours jumps straight to the stores, which shifts every later offset; prologue order (movsx first, saved layer before the [esi+0xc] stores) now matches except the body load; also the game returns bool (mov al,1; header declares void, 10 callers ignore it); tried: layer read at the top, layer read late; AddChild copied from 0x1C1530 as in C_vt_003AB490.cpp)
// Opens the menu (this=ESI, header=EAX, centreX=XMM1, body on the stack): two root nodes under
// the front end's root (the item column frame at m_D4, the item parent at m_D8), a label sprite
// per column entry (SetItem / Func_EF450), the highlight bar (m_D0) and the bar's position.
void C_vt_003AB4C8::Func_EF170(const SMenuHeader *header, float centreX, const SMenuBody *body)
{
    int layer = m_layer;
    m_active = true;
    m_0B = false;
    CFeNode *root = (CFeNode *)g_feTextureId;
    Raw<float>(0xE0) = -1.0f;
    m_0C = (int)header;
    m_10 = (int)body;
    Raw<int>(0xDC) = -1;
    float h = (float)header->columns * 32.0f;
    Raw<float>(0xE4) = centreX - h * 0.5f;
    m_D4 = (int)FeAddChildInline(root);
    FeResetRect((CFeSpriteDef *)m_D4);
    FeSetPos((CFeSpriteDef *)m_D4, g_fe_572104[0], Raw<float>(0xE4) - 48.0f);
    FeSetSize((CFeSpriteDef *)m_D4, g_fe_408A28 - 5.0f, h + 64.0f);
    g_feHeapLayers[m_layer + 3].m_0C = m_D4;
    m_D8 = (int)FeAddChildInline(root);
    FeResetRect((CFeSpriteDef *)m_D8);
    if (((SMenuHeader *)m_0C)->columns > 0) {
        const SMenuBody *item = body;
        int i = 0;
        do {
            m_lists[0][i] = g_feTexDict.Alloc(layer + 1, m_D8);
            m_lists[1][i] = 0;
            m_lists[2][i] = 0;
            m_lists[3][i] = 0;
            if (item->kind != 0) {
                if (item->kind == 5 && m_extra[i] == 0) {
                    unsigned short *text = g_feTextHeap;
                    g_feTextHeap = text + 6;
                    m_extra[i] = text;
                    *text = 0;
                }
                SetItem(i, false, g_fe_5720F0);
            }
            Func_EF450(i, g_fe_572044, false);
            item++;
            i++;
        } while (i < ((SMenuHeader *)m_0C)->columns);
    }
    m_D0 = (int)g_feTexDict.Alloc(layer, m_D8);
    MoveBar(0.0f);
}

// FUNCTION: 0x000ef450
// Lays out an item's label text (item = index, firstWord = the float x of the label anchor) and
// shrinks its height until it fits the item's column; falls back to the small font under 18.
void C_vt_003AB4C8::Func_EF450(int item, int firstWord, bool selected)
{
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(selected);
    CFont *font = g_font;
    float y = (float)item * 32.0f + Raw<float>(0xE4);
    CItem4C8 *it = &Items()[item];
    int style;
    if (it->disabled)
        style = 2;
    else
        style = (selected != 0);
    float maxW;
    if (it->type == 0)
        maxW = g_fe_408A28 + g_fe_572104[1] - 68.0f;
    else
        maxW = g_fe_572104[it->type] - 68.0f - 40.0f;
    float height;
    if (selected) {
        height = 40.0f;
        Raw<float>(0xE0) = 0.0f;
    } else {
        height = 30.0f;
    }
    const unsigned short *text = *(const unsigned short **)it;
    float w = HudFontTextWidth(font, text);
    if (w * height > maxW)
        height = maxW / w;
    if (18.0f > height) {
        font = g_fontSmall;
        if (selected) {
            height = 40.0f;
            Raw<float>(0xE0) = 0.0f;
        } else {
            height = 30.0f;
        }
        text = *(const unsigned short **)it;
        w = HudFontTextWidth(font, text);
        if (w * height > maxW)
            height = maxW / w;
    }
    CFeSpriteDef *spr = (CFeSpriteDef *)m_lists[0][item];
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(*(float *)&firstWord, y);
    spr->SetupFontText(font, &anchor, &pivot, &(&g_feFade.colour)[style], text, DrawFeMenuText, height);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->m_2C = -1.0f;
}

// FUNCTION: 0x000efed0
void C_vt_003AB4C8::MoveBar(float t)
{
    int idx = ((CFeListPos *)m_0C)->pos;
    CFeSpriteDef *item = (CFeSpriteDef *)m_lists[0][idx];
    float top = item->size.x + g_fe_572034;
    float base = g_fe_572070 + 136.0f;
    t = (top - base) * t + base;
    float diff = t - top;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(diff * -0.5f, (float)idx * 32.0f + Raw<float>(0xE4));
    ((CFeSpriteSetup *)m_D0)->SetupBar(&anchor, &pivot, 68.0f, t, (const CVec4 *)g_feCameraTarget,
                                       diff + 640.0f);
}

// FUNCTION: 0x000f0cb0
// Switches an item on or off, unless it is an action or a separator.
void C_vt_003AB4C8::SetItemOn(int item, bool on)
{
    unsigned char type = Items()[item].type;
    if (type != 0 && type != 6)
        SetItem(item, on, g_fe_572104[type]);
}

// FUNCTION: 0x000f0cf0
void C_vt_003AB4C8::SetSeparatorOn(int item, bool value)
{
    unsigned char type = Items()[item].type;
    int off = 0;
    if (type == 6) {
        if (!value)
            off = 1;
        SetItem(item, *(bool *)&off, g_fe_572104[6]);   // the int 0/1 is passed as is (no setne)
    }
}

// FUNCTION: 0x000f0d30
// Shows an item as disabled (!on) and refreshes its colours.
void C_vt_003AB4C8::SetItemEnabled(bool on, int item)
{
    Items()[item].disabled = !on;
    Func_EF450(item, *(int *)m_lists[0][item], Raw < int > (0xDC) == item);
    CFeSpriteDef *label = (CFeSpriteDef *)m_lists[2][item];
    if (label) {
        if ((&Items()[item])->type != 7) {
            if ((&Items()[item])->type != 8) {
                label->colour = ((CVec4 *)& g_feFade)[(&Items()[item])->disabled ? 2 : Raw < int > (0xDC) == item];
            }
        }
    }
    CFeSpriteDef *value = (CFeSpriteDef *)m_lists[3][item];
    if (value) {
        int shade;
        if (Items()[item].disabled)
            shade = 2;
        else
            if (Raw < int > (0xDC) == item) {
                shade = 0x11;
            } else {
                shade = 0;
            }
        value->colour = ((CVec4 *)& g_feFade)[shade];
    }
}

// FUNCTION: 0x000f0df0
void C_vt_003AB558::Init()
{
    Register(4);
    C558Init *d = (C558Init *)this;
    for (int i = 0; i < 9; i++) {
        d->sprites[0][i] = 0;
        d->sprites[1][i] = 0;
    }
    d->m_C4 = -1.0f;
}
