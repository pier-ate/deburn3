// CB3VOptionsSelectComponent (g_widgetMgr+0xB9C): the options menu of the settings, profile and online screens. Up to nine
// rows with a label on the left and a value on the right: a text, a number, Yes / No, or a volume or balance bar.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"

const float krRowOverlap  = 0.6f;
const float krArrowWidth  = 12.0f;
const float krArrowHeight = 21.0f;

#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/inobject.h"
#include "core/rdataconst.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"         // g_feFade
#include "frontend/felist.h"
#include "frontend/fecommon.h"
#include "net/fesprites.h"
#include "core/conv.h"
#include "frontend/feicons.h"
#include "cg1/fenode.h"
#include "frontend/scrollbar.h"           // CFeSprite, g_iconRects
#include "frontend/menudesc.h"
#include "render/graphicsmgr.h"


#include "core/vec2init.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
static const float kOptionLabelX = 68.0f;       // 0x398DE0 the labels' column; must be named
const float krFlashTime      = 0.4f;
const float krValueInset30   = 30.0f;
const float krLabelHeight    = 40.0f;
const float krSlideOverlap   = 0.9f;
const float krSlideDistance  = 320.0f;
const float krHalf           = 0.5f;
const float krBarEndOffset   = 640.0f;
static const float kValueTextSize = 26.0f;
const float krBoxInset       = 5.0f;
const float krSmallestHeight = 18.0f;
const float krArrowGap       = 5.0f;
const float krLeaveRate      = 3.0f;
const float krFlashEnd       = 0.4f;
extern const unsigned short g_feEllipsis[2] = { 0x2026, 0 };      // 0x00398E18

#include "core/startvalue.h"
const CVec2 kSelectBorder(2.0f, 2.0f);                                  // 0x00408A20
const float krReciprocalSelectTime = 1.0f / krFlashTime;                // 0x00572090 2.5
const float krItemOverlapB = krRowOverlap;                              // 0x00572094 0.6
extern const float krBarSpace = krItemOverlapB * 13.5f + kSelectBorder.x; // 0x00572034 10.1
const float krItemOptionTimeDefault = 1.0f - krSlideOverlap;            // 0x005720FC 0.1
const float krOneOverRowWindow = 1.0f / krItemOptionTimeDefault;        // 0x00572060 10
extern const float krFreshItemX = kOptionLabelX - krSlideDistance;      // 0x00572044 -252
extern const float krItemTextCentreX[9] = { krSlideDistance + 1.0f, krSlideDistance + 1.0f, krSlideDistance + 1.0f, krSlideDistance + 1.0f, krSlideDistance + 1.0f, krSlideDistance + 1.0f, krSlideDistance + 209.0f, krSlideDistance + 1.0f, krSlideDistance + 1.0f }; // 0x00572104 321 321 321 321 321 321 529 321 321 the value column per item type
const float krStartItemCentre = krItemTextCentreX[0] + 320.0f;          // 0x005720F0 641
const float krLevelPerStepValue = StartValue(248.0f / 20.0f);           // 0x005720D0 12.4 the frame's width in 20 steps
const float krLevelSpacing = StartValue(248.0f / 19.0f);                // 0x005720A4 13.0526
const CVec2 kItemBoxSize(256.0f, 24.0f);                                // 0x00408A28
const CVec2 kVolumeFrameSize(248.0f, 16.0f);                            // 0x00408A30
const CVec2 kNotchSize(krLevelSpacing, 16.0f);                          // 0x00408A38 13.0526
const CVec2 kSwitchBoxSize(48.0f, 24.0f);                               // 0x00408A40

// Never called: it only keeps constants in the file that the game's file has too. Several of them stand as plain
// numbers in the code below and must stay so.
inline float UnplacedConstants326(float r) { return r * krValueInset30 + r * krLabelHeight + r * krHalf + r * krLeaveRate + r * krFlashEnd + r * krPopupWidth; }

void DrawFeMenuText(CFeSpriteDef *spr, void *ctx);      // 0x000F29B0

// Frees a node's children, then the node itself from its parent's list.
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
        list->used = block->next ? block->next : 0;     // ONLY-MATCHING: the test changes nothing
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}


#include "cg1/wstring.h"
#include "core/textbank.h"
#include "track/texdict.h"
#include "frontend/fesprite.h"
#include "audio/sfxplayer.h"
#include "core/maths.h"                 // ClampF (the staggered slide-in clamp)

// FUNCTION: 0x000ef060
void CB3VOptionsSelectComponent::Init()
{
    Register();
    for (int i = 0; i < 9; i++) {
        m_lists[0][i] = 0;
        m_lists[1][i] = 0;
        m_lists[2][i] = 0;
        m_lists[3][i] = 0;
        m_extra[i] = 0;
    }
    m_leftArrow = 0;
    m_rightArrow = 0;
    m_bar = 0;
    m_valueNode = 0;
    m_root = 0;
}


// CGt2dFrame::AddChild (0x1C1530), inline: a new node under `parent`. FePopBlock must return an explicit 0 when there is
// no free block, and the sizes must go through a pointer.
static __forceinline CFeBlock *FePopBlock(CFeBlockList *kids)
{
    CFeBlock *block = kids->heap->freeList;
    if (!block)
        return 0;
    kids->heap->freeList = block->next;
    if (block->next)
        block->next->prev = 0;
    CFeBlock *u = kids->used;
    if (!u)
        block->next = u;
    else {
        block->next = u;
        u->prev = block;
    }
    kids->used = block;
    return block;
}
static __forceinline CGt2dFrame *FeAddChildInline(CGt2dFrame *parent)
{
    CFeBlock *block = FePopBlock(&parent->kids);
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    n->parent = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    CVec2 *sz = &n->size;
    sz->x = 1.0f;
    sz->y = 1.0f;
    block++;
    n = (CGt2dFrame *)block;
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
    CVec2 *sz = &n->size;
    sz->x = 1.0f;
    sz->y = 1.0f;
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

// FUNCTION: 0x000ef170 ?OpenList@CB3VOptionsSelectComponent@@QAE_NPBUSMenuHeader@@MPBUSMenuBody@@@Z
// Opens the menu, centred on the height `centreX`: the node of the value column (m_valueNode), the node of everything else (m_root),
// the label and value of each row, and the bar behind the selected row (m_bar).
bool CB3VOptionsSelectComponent::OpenList(const SMenuHeader *header, float centreX, const SMenuBody *body)
{
    m_active = true;
    m_0B = false;
    CGt2dFrame *root = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
    int layer = m_layer;
    Raw<float>(0xE0) = -1.0f;
    m_header = (int)header;
    m_body = (int)body;
    Raw<int>(0xDC) = -1;
    float h = (float)header->columns * 32.0f;
    Raw<float>(0xE4) = centreX - h * 0.5f;
    m_valueNode = (int)FeAddChildInline(root);
    FeResetRect((CFeSpriteDef *)m_valueNode);
    FeSetPos((CFeSpriteDef *)m_valueNode, krItemTextCentreX[0], Raw<float>(0xE4) - 48.0f);
    FeSetSize((CFeSpriteDef *)m_valueNode, kItemBoxSize.x - krBoxInset, h + 64.0f);
    g_feFade.m_texDict.m_layers[m_layer + 3].m_clipNode = m_valueNode;
    m_root = (int)FeAddChildInline(root);
    FeResetRect((CFeSpriteDef *)m_root);
    if (((SMenuHeader *)m_header)->columns > 0) {
        const SMenuBody *item = body;
        int i = 0;
        do {
            m_lists[0][i] = g_feFade.m_texDict.Alloc(m_root, layer + 1);
            m_lists[1][i] = 0;
            m_lists[2][i] = 0;
            m_lists[3][i] = 0;
            if (item->kind != 0) {
                if (item->kind == 5 && m_extra[i] == 0) {
                    unsigned short *text = g_feFade.m_strings.m_next;
                    g_feFade.m_strings.m_next += 6;
                    m_extra[i] = text;
                    *text = 0;
                }
                SetItem(i, false, krStartItemCentre);
            }
            LayoutLabel(i, *(const int *)&krFreshItemX, false);    // the x of the label, passed as an int
            i++;
            item++;
        } while (i < ((SMenuHeader *)m_header)->columns);
    }
    m_bar = (int)g_feFade.m_texDict.Alloc(m_root, layer);
    MoveBar(0.0f);
    return true;
}

// FUNCTION: 0x000ef450
// Lays out an item's label text (item = index, firstWord = the float x of the label anchor) and
// shrinks its height until it fits the item's column; falls back to the small font under 18.
void CB3VOptionsSelectComponent::LayoutLabel(int item, int firstWord, bool selected)
{
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(selected);
    CFont *font = g_graphicsManager.m_font;
    float y = (float)item * 32.0f + Raw<float>(0xE4);
    CItem4C8 *it = &Items()[item];
    int style;
    if (it->disabled)
        style = 2;
    else
        style = (selected != 0);
    float maxW;
    if (it->type == 0)
        maxW = krItemTextCentreX[1] + kItemBoxSize.x - kOptionLabelX;
    else
        maxW = krItemTextCentreX[it->type] - kOptionLabelX - 40.0f;
    float height;
    if (selected) {
        height = 40.0f;
        Raw<float>(0xE0) = 0.0f;
    } else {
        height = g_k3A7964;
    }
    const unsigned short *text = *(const unsigned short **)it;
    float w = HudFontTextWidth(font, text);
    if (w * height > maxW)
        height = maxW / w;
    if (krSmallestHeight > height) {
        font = g_graphicsManager.m_fontSmall;
        if (selected) {
            height = 40.0f;
            Raw<float>(0xE0) = 0.0f;
        } else {
            height = g_k3A7964;
        }
        text = *(const unsigned short **)it;
        w = HudFontTextWidth(font, text);
        if (w * height > maxW)
            height = maxW / w;
    }
    CFeSpriteDef *spr = (CFeSpriteDef *)m_lists[0][item];
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(*(float *)&firstWord, y);
    spr->SetupFontText(height, font, &anchor, &pivot, &(&g_feFade.colour)[style], text, DrawFeMenuText);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->m_2C = -1.0f;
}

#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0 (hud/hudwidget.h)
extern const unsigned short g_feEllipsis[];  // 0x00398E18 L"\x2026"

static inline const CVec4 *FeShade(int style) { return &((const CVec4 *)&g_feFade)[style]; }
// Colours a sprite: grey when disabled, else `colour`. For 0xEFF90 it must be written as a default that is overridden, and
// the colours must be named members.
static __forceinline void SetShade(CFeSpriteDef *s, bool disabled, const CVec4 &colour)
{
    __m128 c = g_feFade.m_highlight.v;
    if (!disabled)
        c = colour.v;
    s->colour.v = c;
}

// Must stay a wrapper: a direct call from SetItem changes the registers of IntToWStr.
static __forceinline void OptionValueDigits(UTF16 *p, unsigned n)
{
    IntToWStr(p, n, 1, 0);
}

// The length of a text.
static __forceinline int TextLen(const unsigned short *s)
{
    int n = 0;
    while (s[n] != 0)
        n++;
    return n;
}

// FUNCTION: 0x000ef600
// Shows `value` in row `item`, at the column `x`: the value box (m_lists[1]), then by type the text (1/2 a fixed string,
// 3 from a string table, 4 from a table of text ids, 5 a number, 6 0 = Yes / 1 = No), or the bar and its level
// (m_lists[2]/[3]; 7 volume 0..20, 8 balance -9..). A long text is cut with an ellipsis in the item's buffer at +4.
// The constants must be named here, at least six of them, and the pairs of the sprite calls must be shared as they are.
void CB3VOptionsSelectComponent::SetItem(int item, int value, float x)
{
    static const float kValueRowHeight = 32.0f;
    static const float kValueTextInset = 5.0f;
    static const float kVolumeFrameU = 0.9375f;     // the volume bar's frame in "volumebar"
    static const float kVolumeStepU = 0.046875f;    // one volume step, also the width of the balance mark
    static const float kVolumeBarHeight = 16.0f;
    static const float kBalanceFrameU = 0.890625f;  // the frame of type 8
    static const float kBalanceSteps = 9.0f;        // steps left of the middle
    static const float kValueTextMargin = 10.0f;
    CONV_STACK_THIS();
    CONV_STACK_ASM(item);
    CONV_STACK_ASM(value);
    float y = (float)item * kValueRowHeight;
    y += Raw<float>(0xE4);
    int layerLevel = m_layer + 4;
    int layerText = m_layer + 3;
    int layerBox = m_layer + 2;
    float pivX = 0.0f;
    CVec2 pos;                          // these four are shared by all sprite calls
    CVec2 uv1;
    CVec2 pivot;
    CVec2 uv0;
    float xr = x + kValueTextInset;
    if (m_lists[1][item] == 0)
        m_lists[1][item] = g_feFade.m_texDict.Alloc(m_root, layerBox);
    // must stay two calls
    if (Items()[item].type == 6) {
        pos.x = 0.0f;                   // the pivot
        pos.y = 0.5f;
        uv0.x = x;                      // the anchor
        uv0.y = y;
        ((CFeSpriteDef *)m_lists[1][item])->SetupText(&uv0, &pos, &kSwitchBoxSize, 5, 0.0f);
    } else {
        uv0.x = 0.0f;                   // the pivot
        uv0.y = 0.5f;
        pos.x = x;
        pos.y = y;
        ((CFeSpriteDef *)m_lists[1][item])->SetupText(&pos, &uv0, &kItemBoxSize, 5, 0.0f);
    }
    int style = Items()[item].disabled ? 2 : (Raw<int>(0xDC) == item);
    CItem4C8 *it = &Items()[item];
    const unsigned short *text = 0;
    // must be tests one by one, not a switch, with the bar written out for 7 and 8
    unsigned char type = it->type;
    if (type == 1 || type == 2) {
        text = *(const unsigned short **)((char *)it + 8);
    } else if (type == 3) {
        text = (*(const unsigned short ***)((char *)it + 8))[value];
    } else if (type == 4) {
        text = g_textBank->strings[(*(int **)((char *)it + 8))[value]];
    } else if (type == 5) {
        OptionValueDigits((UTF16 *)m_extra[item], value);
        text = (const unsigned short *)m_extra[item];
    } else if (type == 6) {
        if (value == 0)
            text = g_textBank->strings[0x698 / 4];
        else
            text = g_textBank->strings[0x69C / 4];
        pivX = 0.5f;
        xr = kSwitchBoxSize.x * 0.5f + x;
    } else if (type == 7) {
        if (m_lists[2][item] == 0)
            m_lists[2][item] = g_feFade.m_texDict.Alloc(m_root, layerText);
        {
            uv1.x = kVolumeFrameU;
            uv1.y = 1.0f;
            uv0.x = 0.0f;
            uv0.y = 0.5f;
            pivot.x = 0.0f;
            pivot.y = 0.5f;
            pos.x = xr;
            pos.y = y;
            ((CFeSprite *)m_lists[2][item])->SetImage(&pos, &pivot, &kVolumeFrameSize, FeShade(style),
                                                      g_hudTextures->Find("volumebar"), &uv0, &uv1, 0);
        }
        if (m_lists[3][item] == 0)
            m_lists[3][item] = g_feFade.m_texDict.Alloc(m_root, layerLevel);
        {
            float u = (float)value * kVolumeStepU;
            if (style == 1)
                style = 0x11;
            uv1.x = u;
            uv1.y = 0.5f;
            uv0.x = 0.0f;
            uv0.y = 0.0f;
            CVec2 size((float)value * krLevelPerStepValue, kVolumeBarHeight);
            pivot.x = 0.0f;
            pivot.y = 0.5f;
            pos.x = xr;
            pos.y = y;
            ((CFeSprite *)m_lists[3][item])->SetImage(&pos, &pivot, &size, FeShade(style),
                                                      g_hudTextures->Find("volumebar"), &uv0, &uv1, 0);
        }
        return;
    } else if (type == 8) {
        if (m_lists[2][item] == 0)
            m_lists[2][item] = g_feFade.m_texDict.Alloc(m_root, layerText);
        {
            uv1.x = kBalanceFrameU;
            uv1.y = 1.0f;
            uv0.x = 0.0f;
            uv0.y = 0.5f;
            pivot.x = 0.0f;
            pivot.y = 0.5f;
            pos.x = xr;
            pos.y = y;
            ((CFeSprite *)m_lists[2][item])->SetImage(&pos, &pivot, &kVolumeFrameSize, FeShade(style),
                                                      g_hudTextures->Find("volumebar"), &uv0, &uv1, 0);
        }
        if (m_lists[3][item] == 0)
            m_lists[3][item] = g_feFade.m_texDict.Alloc(m_root, layerLevel);
        if (style == 1)
            style = 0x11;
        {
            uv1.x = kVolumeStepU;
            uv1.y = 0.5f;
            uv0.x = 0.0f;
            uv0.y = 0.0f;
            CVec2 levelPivot(0.0f, 0.5f);
            pos.x = ((float)value + kBalanceSteps) * krLevelSpacing + xr;
            pos.y = y;
            ((CFeSprite *)m_lists[3][item])->SetImage(&pos, &levelPivot, &kNotchSize, FeShade(style),
                                                      g_hudTextures->Find("volumebar"), &uv0, &uv1, 0);
        }
        return;
    }
    if (text != 0 && *text != 0) {
        if (m_lists[2][item] == 0)
            m_lists[2][item] = g_feFade.m_texDict.Alloc(m_root, layerText);
        float avail = ((CFeSpriteDef *)m_lists[1][item])->size.x - kValueTextMargin;
        const unsigned short *own = *(const unsigned short **)((char *)&Items()[item] + 4);
        float w;                        // one variable for the test and the loop
        if (own != 0 && (w = HudFontTextWidth(g_graphicsManager.m_fontSmall, text) * kValueTextSize) > avail) {
            WStrCopy((UTF16 *)own, (const UTF16 *)text);
            text = *(const unsigned short **)((char *)&Items()[item] + 4);
            float ell = HudFontTextWidth(g_graphicsManager.m_fontSmall, g_feEllipsis) * kValueTextSize;
            int n = TextLen(text);
            w = HudFontTextWidth(g_graphicsManager.m_fontSmall, text) * kValueTextSize;
            while (n > 1 && ell + w > avail) {
                n--;
                ((UTF16 *)text)[n] = 0;
                w = HudFontTextWidth(g_graphicsManager.m_fontSmall, text) * kValueTextSize;
            }
            WStrCat((UTF16 *)text, (const UTF16 *)g_feEllipsis);
        }
        CVec2 textPivot(pivX, 0.5f);
        pos.x = xr;
        pos.y = y;
        ((CFeSpriteDef *)m_lists[2][item])->SetupFontText(kValueTextSize, g_graphicsManager.m_fontSmall, &pos, &textPivot, FeShade(style), text, (PFN_FeSpriteDraw)Draw2DTextB);
        return;
    }
    if (m_lists[2][item] != 0) {
        g_feFade.m_texDict.Free(layerText, m_lists[2][item]);
        m_lists[2][item] = 0;
    }
}


// FUNCTION: 0x000efc60
// The arrows on both sides of the value of the selected row: they show when the value can be changed. The prompt bar is
// opened again with the matching prompt. Each arrow must have a block with pairs of its own.
void CB3VOptionsSelectComponent::UpdateArrows(int item, float x)
{
    CItem4C8 *it = &Items()[item];
    unsigned char type = it->type;
    float y = (float)item * 32.0f + Raw<float>(0xE4);
    int layer = m_layer + 2;
    if ((type == 3 || type == 4 || type == 5 || type == 2 || type == 6 || type == 7 || type == 8) &&
        !it->disabled) {
        if (m_leftArrow == 0)
            m_leftArrow = (int)g_feFade.m_texDict.Alloc(m_root, layer);
        if (m_rightArrow == 0)
            m_rightArrow = (int)g_feFade.m_texDict.Alloc(m_root, layer);
        {
            CVec2 size(krArrowWidth, krArrowHeight);
            CVec2 pivot(1.0f, 0.5f);
            CVec2 pos(x - krArrowGap, y);
            ((CFeSprite *)m_leftArrow)->SetImage(&pos, &pivot, &size, &g_feFade.m_selected, g_feSelectArrowTexture,
                                          &g_iconRects[19].uv0, &g_iconRects[19].uv1, 0);
        }
        {
            CVec2 size(krArrowWidth, krArrowHeight);
            CVec2 pivot(0.0f, 0.5f);
            CVec2 pos(((CFeSprite *)m_lists[1][item])->size.x + x + krArrowGap, y);
            ((CFeSprite *)m_rightArrow)->SetImage(&pos, &pivot, &size, &g_feFade.m_selected, g_feSelectArrowTexture,
                                          &g_iconRects[20].uv0, &g_iconRects[20].uv1, 0);
        }
        if (g_widgetMgr.m_prompts.m_active) {
            CFeWidget *w = &g_widgetMgr.m_prompts;
            unsigned __int64 flags = w->Raw<unsigned __int64>(0x10);
            w->Release();
            g_widgetMgr.m_prompts.Prepare(flags | 0x100, 0xF);
        } else {
            g_widgetMgr.m_prompts.Prepare(0x100, 0xF);
        }
        Raw<float>(0xE8) = 0.0f;
        Raw<float>(0xEC) = 1.0f;
    } else {
        if (m_leftArrow != 0) {
            g_feFade.m_texDict.Free(layer, (void *)m_leftArrow);
            m_leftArrow = 0;
        }
        if (m_rightArrow != 0) {
            g_feFade.m_texDict.Free(layer, (void *)m_rightArrow);
            m_rightArrow = 0;
        }
        if (g_widgetMgr.m_prompts.m_active) {
            CFeWidget *w = &g_widgetMgr.m_prompts;
            unsigned __int64 flags = w->Raw<unsigned __int64>(0x10);
            w->Release();
            g_widgetMgr.m_prompts.Prepare(flags | 0x100, 3);
        }
    }
}

// FUNCTION: 0x000efed0
// Puts the bar behind the selected row; `t` (0..1) goes from full width to the width of the label.
void CB3VOptionsSelectComponent::MoveBar(float t)
{
    int idx = ((CFeListPos *)m_header)->pos;
    CFeSpriteDef *item = (CFeSpriteDef *)m_lists[0][idx];
    float top = item->size.x + krBarSpace;
    float base = krMenuTotalWidth + 136.0f;
    t = (top - base) * t + base;
    float diff = t - top;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(diff * -0.5f, (float)idx * 32.0f + Raw<float>(0xE4));
    ((CFeSpriteSetup *)m_bar)->SetupBar(&anchor, &pivot, diff + krBarEndOffset, 68.0f, t, &g_feFade.m_white);
}

// Sets a sprite's x through a copy of the whole pair. The sprite must be passed by reference, and the helpers below must
// read the lists again where they do.
static __forceinline void SetPosX(CFeSpriteDef *const &s, float x, CVec2 &p)
{
    p = s->pos;
    p.x = x;
    s->pos = p;
}

// Slides the value column of item i (value box, value text, volume level) at its column x plus the offset x0, for the
// phases 3 / 4. The selected item's arrows follow. The caller must pass the box.
static __forceinline void C4C8SlideValue(CB3VOptionsSelectComponent *w, CFeSpriteDef *box, int i, float x0, CVec2 &bp)
{
    const float &col = krItemTextCentreX[w->Items()[i].type];     // must be a reference
    float x = col + x0;                 // must stand before the copy
    bp = box->pos;
    bp.x = x;
    box->pos = bp;
    if (((CFeListPos *)w->m_header)->pos == i)
        w->UpdateArrows(((CFeListPos *)w->m_header)->pos, x);
    CFeSpriteDef *val = (CFeSpriteDef *)w->m_lists[2][i];
    if (val == 0)
        return;
    if (w->Items()[i].type == 6)
        x = (kSwitchBoxSize.x * 0.5f + x) - val->size.x * 0.5f;
    else
        x = x + 5.0f;
    float y = val->pos.y;
    bp.x = x;
    bp.y = y;
    val->pos = bp;
    // must be a nested `if`, not an early return
    if (CFeSpriteDef *lvl = (CFeSpriteDef *)w->m_lists[3][i]) {
        if (w->Items()[i].type == 8)
            bp.x += (float)((unsigned char *)&w->Items()[i])[0xC] * krLevelSpacing;
        lvl->pos = bp;
    }
}

// Places the value column of item i at rest (phase 5).
static __forceinline void C4C8PlaceValue(CB3VOptionsSelectComponent *w, int i, CVec2 &bp)
{
    CFeSpriteDef *box = (CFeSpriteDef *)w->m_lists[1][i];
    bp = box->pos;
    float x = krItemTextCentreX[w->Items()[i].type];
    bp.x = x;
    box->pos = bp;
    CFeSpriteDef *val = (CFeSpriteDef *)w->m_lists[2][i];
    if (val == 0)
        return;
    if (w->Items()[i].type == 6)
        x = (kSwitchBoxSize.x * 0.5f + x) - ((CFeSpriteDef *)w->m_lists[2][i])->size.x * 0.5f;
    else
        x = x + 5.0f;
    float y = val->pos.y;
    bp.x = x;
    bp.y = y;
    val->pos = bp;
    CFeSpriteDef *lvl = (CFeSpriteDef *)w->m_lists[3][i];
    if (lvl == 0)
        return;
    if (w->Items()[i].type == 8)
        bp.x += (float)((unsigned char *)&w->Items()[i])[0xC] * krLevelSpacing;
    lvl->pos = bp;
}

// The same for the slide-in (phase 2); here the offset must be added to the pair's x directly.
static __forceinline void C4C8SlideValueIn(CB3VOptionsSelectComponent *w, int i, float x0, CVec2 &bp)
{
    CFeSpriteDef *box = (CFeSpriteDef *)w->m_lists[1][i];
    bp = box->pos;
    bp.x = krItemTextCentreX[w->Items()[i].type] + x0;
    ((CFeSpriteDef *)w->m_lists[1][i])->pos = bp;       // must not be `box`
    if (((CFeListPos *)w->m_header)->pos == i)
        w->UpdateArrows(((CFeListPos *)w->m_header)->pos, bp.x);
    CFeSpriteDef *val = (CFeSpriteDef *)w->m_lists[2][i];
    if (val == 0)
        return;
    float x = bp.x;
    if (w->Items()[i].type == 6)
        x = (kSwitchBoxSize.x * 0.5f + x) - ((CFeSpriteDef *)w->m_lists[2][i])->size.x * 0.5f;
    else
        x += 5.0f;
    float y = ((CFeSpriteDef *)w->m_lists[2][i])->pos.y;
    bp.x = x;
    bp.y = y;
    val->pos = bp;
    CFeSpriteDef *lvl = (CFeSpriteDef *)w->m_lists[3][i];
    if (lvl == 0)
        return;
    if (w->Items()[i].type == 8)
        bp.x = (float)((unsigned char *)&w->Items()[i])[0xC] * krLevelSpacing + x;
    lvl->pos = bp;
}

static __forceinline void PlaceOptionsBar(CFeSpriteDef *bar, float x0, float y)
{
    bar->pos = CVec2(x0 + krItemTextCentreX[0], y - 48.0f);
}

// The label flash: `timer` counts up to 0.4 s; -1 switches the flash off.
static __forceinline float OptionsFlash(float timer)
{
    return timer < 0.4f ? timer * krReciprocalSelectTime : -1.0f;
}

static __forceinline void AdvanceTimer(float &timer, float dt)
{
    timer = dt + timer;
}

// The menu's cursor and count; must be read again at every use.
static __forceinline CFeListPos *ListOf(CB3VOptionsSelectComponent *w)
{
    return (CFeListPos *)w->m_header;
}

// Must stay a wrapper: a direct call from UpdateFrame changes the registers of FindSound (0x1C9E50).
static __forceinline void OptionsMoveCue()
{
    g_sfx.PlayVertical();
}

// FUNCTION: 0x000eff90 ?UpdateFrame@CB3VOptionsSelectComponent@@
// Slot 0, the per-frame update: phase 2 slides the labels in (staggered) and the
// value column from the right; phases 3/4 slide out (3 keeps the selected label and fades it); phase 5
// redraws the old and new selection when it changes, then runs the label flash (+0xE0) and the arrow bob
// (+0xE8/+0xEC).
// `tmp` must be one variable for the function; Items()[sel] must be read at every use; the order of the cases must stay.
void CB3VOptionsSelectComponent::UpdateFrame(int arg)
{
    float dt = *(float *)&arg;
    const int labelBits = 0x42880000;   // 68.0f, the label column, passed as an int
    int &sel = Raw<int>(0xDC);
    int i;
    CVec2 tmp;
    switch (g_feFade.m_phase) {
    case 2: {
        int n = ListOf(this)->count;
        float step = 0.9f / (float)n;
        float t = g_feFade.m_progress;
        for (int i = 0; i < ListOf(this)->count; i++) {
            float x0 = (1.0f - t) * 320.0f;
            float off = (float)i * step;
            float v = ClampF(t, off, krItemOptionTimeDefault + off);
            CFeSpriteDef *label = (CFeSpriteDef *)m_lists[0][i];
            SetPosX(label, kOptionLabelX - (1.0f - (v - off) * krOneOverRowWindow) * 320.0f, tmp);
            PlaceOptionsBar((CFeSpriteDef *)m_valueNode, (1.0f - t) * 320.0f, Raw<float>(0xE4));
            if (m_lists[1][i])
                C4C8SlideValueIn(this, i, x0, tmp);
        }
        MoveBar(t);
        return;
    }
    case 5: {
        if ((int)ListOf(this)->pos != sel) {
            OptionsMoveCue();
            if (sel < 0) {
                for (i = 0; i < ListOf(this)->count; i++) {
                    CFeSpriteDef *label = (CFeSpriteDef *)m_lists[0][i];
                    SetPosX(label, kOptionLabelX, tmp);
                    if (m_lists[1][i])
                        C4C8PlaceValue(this, i, tmp);
                }
            } else {
                LayoutLabel(sel, labelBits, false);
            }
            {
                // the game runs this for sel == -1 too, and reads the entry before the list (0xF0372)
                CFeSpriteDef *v = (CFeSpriteDef *)m_lists[2][sel];
                if (v && Items()[sel].type != 7 && Items()[sel].type != 8)
                    SetShade(v, Items()[sel].disabled, g_feFade.colour);
                CFeSpriteDef *l = (CFeSpriteDef *)m_lists[3][sel];
                if (l)
                    SetShade(l, Items()[sel].disabled, g_feFade.colour);
            }
            sel = ListOf(this)->pos;
            CFeSpriteDef *v = (CFeSpriteDef *)m_lists[2][sel];
            if (v && Items()[sel].type != 7 && Items()[sel].type != 8)
                SetShade(v, Items()[sel].disabled, g_feFade.m_selected);
            CFeSpriteDef *l = (CFeSpriteDef *)m_lists[3][sel];
            if (l)
                SetShade(l, Items()[sel].disabled, g_feFade.m_white);
            LayoutLabel(sel, labelBits, true);
            UpdateArrows(sel, krItemTextCentreX[Items()[sel].type]);
            MoveBar(1.0f);
        }
        if (Raw<float>(0xE0) < 0.0f)
            return;
        AdvanceTimer(Raw<float>(0xE0), dt);
        float f = OptionsFlash(Raw<float>(0xE0));
        ((CFeSpriteDef *)m_lists[0][sel])->m_2C = f;
        CFeSpriteDef *la = (CFeSpriteDef *)m_leftArrow;
        if (la == 0)
            return;
        float p = Raw<float>(0xEC) * dt;
        p = p + Raw<float>(0xE8);
        Raw<float>(0xE8) = p;
        if (p > 0.4f) {
            Raw<float>(0xE8) = 0.4f;
            Raw<float>(0xEC) = Raw<float>(0xEC) * -1.0f;
        } else if (p < 0.0f) {
            Raw<float>(0xE8) = 0.0f;
            Raw<float>(0xEC) = Raw<float>(0xEC) * -1.0f;
        }
        float d = dt * 2.5f;
        d *= Raw<float>(0xEC);
        d *= 3.0f;
        la->pos = CVec2(la->pos.x - d, la->pos.y);
        CFeSpriteDef *ra = (CFeSpriteDef *)m_rightArrow;
        ra->pos = ra->pos + CVec2(d, 0.0f);
        return;
    }
    case 3:
    case 4: {
        float t = g_feFade.m_progress;
        int keep = g_feFade.m_phase == 3 ? (int)ListOf(this)->pos : -1;
        if (sel >= 0) {
            sel = -1;
            for (int i = 0; i < ListOf(this)->count; i++) {
                if (i == keep) {
                    LayoutLabel(i, labelBits, true);
                    ((CFeSpriteDef *)m_lists[0][i])->m_2C = -1.0f;
                } else {
                    LayoutLabel(i, labelBits, false);
                }
            }
        }
        float a, b;
        if (t < 0.5f) {
            b = t * 2.0f;
            a = 1.0f - b;
        } else {
            b = 1.0f;
            a = -1.0f;
        }
        float x0 = (1.0f - t) * 320.0f;
        CFeSpriteDef *bar = (CFeSpriteDef *)m_valueNode;
        // the offset must be written out here and in the loop; only labelX uses x0
        bar->pos = CVec2((1.0f - t) * 320.0f + krItemTextCentreX[0], Raw<float>(0xE4) - 48.0f);
        float labelX = kOptionLabelX - x0;
        for (i = 0; i < ListOf(this)->count; i++) {
            CFeSpriteDef *box = (CFeSpriteDef *)m_lists[1][i];
            if (box)
                C4C8SlideValue(this, box, i, (1.0f - t) * 320.0f, tmp);
            if (i != keep) {
                CFeSpriteDef *label = (CFeSpriteDef *)m_lists[0][i];
                SetPosX(label, labelX, tmp);
            }
        }
        if (keep >= 0) {
            CVec4 *colour = &((CFeSpriteDef *)m_lists[0][keep])->colour;
            CVec4 c = *colour;
            c.w = b;
            *colour = c;
            // the flash value +0x2C, which must go through the sprite's draw data (+0x20)
            float *drawData = (float *)&((CFeSpriteDef *)m_lists[0][keep])->invSize;
            if (a < 0.0f)
                drawData[3] = -1.0f;
            else
                drawData[3] = a + 2.0f;
        }
        MoveBar(t);
        return;
    }
    default:
        return;
    }
}

// FUNCTION: 0x000f0910
// Virtual slot 1: closes the menu: frees every sprite it owns (the four item columns on layers +1..+4, the arrow
// sprites, the two nodes and the bar). Each layer must have a variable of its own.
void CB3VOptionsSelectComponent::Release()
{
    int layer = m_layer;
    m_active = false;
    int layer1 = layer + 1;
    int layer2 = layer + 2;
    int layer3 = layer + 3;
    int layer4 = layer + 4;
    if (g_feFade.m_phase == 6 || g_feFade.m_phase == 3 || g_feFade.m_phase == 4) {
        for (int i = 0; i < 9; i++)
            m_extra[i] = 0;
    }
    for (int i = 0; i < 9; i++) {
        if (m_lists[0][i]) {
            g_feFade.m_texDict.FreeInline(m_lists[0][i], layer1);
            m_lists[0][i] = 0;
        }
        if (m_lists[1][i]) {
            g_feFade.m_texDict.FreeInline(m_lists[1][i], layer2);
            m_lists[1][i] = 0;
        }
        if (m_lists[2][i]) {
            g_feFade.m_texDict.FreeInline(m_lists[2][i], layer3);
            m_lists[2][i] = 0;
        }
        if (m_lists[3][i]) {
            g_feFade.m_texDict.FreeInline(m_lists[3][i], layer4);
            m_lists[3][i] = 0;
        }
    }
    if (m_leftArrow) {
        g_feFade.m_texDict.FreeInline((void *)m_leftArrow, layer2);
        m_leftArrow = 0;
    }
    if (m_rightArrow) {
        g_feFade.m_texDict.FreeInline((void *)m_rightArrow, layer2);
        m_rightArrow = 0;
    }
    g_feFade.m_texDict.FreeInline((void *)m_bar, layer);
    m_bar = 0;
    g_feFade.m_texDict.m_layers[m_layer + 3].m_clipNode = 0;
    FeFreeNodeInline((CGt2dFrame *)m_valueNode);
    m_valueNode = 0;
    FeFreeNodeInline((CGt2dFrame *)m_root);
    m_root = 0;
}

// FUNCTION: 0x000f0cb0
// Sets the value of an item, unless it is an action (type 0) or a Yes / No item (type 6).
void CB3VOptionsSelectComponent::SetItemOn(int item, int on)
{
    unsigned char type = Items()[item].type;
    if (type != 0 && type != 6)
        SetItem(item, on, krItemTextCentreX[type]);
}

// FUNCTION: 0x000f0cf0
// Sets a Yes / No item (type 6): true = Yes, which is value 0.
void CB3VOptionsSelectComponent::SetSeparatorOn(int item, bool value)
{
    unsigned char type = Items()[item].type;
    int off = 0;
    if (type == 6) {
        if (!value)
            off = 1;
        SetItem(item, off, krItemTextCentreX[6]);
    }
}

// FUNCTION: 0x000f0d30
// Shows an item as disabled (!on) and refreshes its colours.
void CB3VOptionsSelectComponent::SetItemEnabled(int item, bool on)
{
    Items()[item].disabled = !on;
    LayoutLabel(item, *(int *)m_lists[0][item], Raw < int > (0xDC) == item);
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

#include "core/startvalue.h"
#include "core/vec2init.h"
