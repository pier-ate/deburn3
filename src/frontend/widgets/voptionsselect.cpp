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

const float krBarGapShare  = 0.6f;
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
#include "frontend/screenmgr.h"         // g_frontEndShared
#include "frontend/felist.h"
#include "frontend/fecommon.h"
#include "frontend/barsprites.h"
#include "core/conv.h"
#include "frontend/feicons.h"
#include "cg1/fenode.h"
#include "frontend/scrollbar.h"           // CFeSprite, g_iconRects
#include "frontend/menudesc.h"
#include "render/graphicsmgr.h"


#include "core/vec2init.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
// krBarSpace is how much wider than its label the gap between the bar's two arrows is; krItemTextCentreX and
// krStartItemCentre are the left edge of a value box, not its middle.
static const float kOptionLabelX = 68.0f;       // 0x398DE0 the labels' column; must be named
const float krFlashTime      = 0.4f;
const float krValueInset30   = 30.0f;
const float krLabelHeight    = 40.0f;
const float krSlideShare   = 0.9f;
const float krSlideDistance  = 320.0f;
const float krHalf           = 0.5f;
const float krBarWidth   = 640.0f;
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
const float krItemOverlapB = krBarGapShare;                              // 0x00572094 0.6
extern const float krBarSpace = krItemOverlapB * 13.5f + kSelectBorder.x; // 0x00572034 10.1
const float krItemOptionTimeDefault = 1.0f - krSlideShare;            // 0x005720FC 0.1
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
        m_labels[i] = 0;
        m_boxes[i] = 0;
        m_values[i] = 0;
        m_levels[i] = 0;
        m_numbers[i] = 0;
    }
    m_leftArrow = 0;
    m_rightArrow = 0;
    m_bar = 0;
    m_valueClip = 0;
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

// FUNCTION: 0x000ef170 ?OpenList@CB3VOptionsSelectComponent@@QAE_NPBUSMenuHeader@@MPBUCOption@@@Z
// Opens the menu, centred on the height `centreY`: the node whose rectangle clips the values' texts (m_valueClip), the
// parent of all its sprites (m_root), the label and value of each row, and the bar of the selected row (m_bar).
bool CB3VOptionsSelectComponent::OpenList(const SMenuHeader *header, float centreY, const COption *body)
{
    m_active = true;
    m_0B = false;
    CGt2dFrame *root = (CGt2dFrame *)g_frontEndShared.m_spritePool.m_rootNode;
    int layer = m_layer;
    m_flashTime = -1.0f;
    m_list = (CFeListPos *)header;
    m_items = (COption *)body;
    m_shown = -1;
    float h = (float)header->numRows * 32.0f;
    m_top = centreY - h * 0.5f;
    m_valueClip = (CFeSpriteDef *)FeAddChildInline(root);
    FeResetRect(m_valueClip);
    FeSetPos(m_valueClip, krItemTextCentreX[0], m_top - 48.0f);
    FeSetSize(m_valueClip, kItemBoxSize.x - krBoxInset, h + 64.0f);
    g_frontEndShared.m_spritePool.m_layers[m_layer + 3].m_clipNode = (CGt2dFrame *)m_valueClip;
    m_root = (CFeSpriteDef *)FeAddChildInline(root);
    FeResetRect(m_root);
    if (m_list->count > 0) {
        const COption *item = body;
        int i = 0;
        do {
            m_labels[i] = g_frontEndShared.m_spritePool.Alloc((int)m_root, layer + 1);
            m_boxes[i] = 0;
            m_values[i] = 0;
            m_levels[i] = 0;
            if (item->kind != OPTION_ACTION) {
                if (item->kind == OPTION_RANGE && m_numbers[i] == 0) {
                    unsigned short *text = g_frontEndShared.m_strings.m_next;
                    g_frontEndShared.m_strings.m_next += 6;
                    m_numbers[i] = text;
                    *text = 0;
                }
                SetItem(i, false, krStartItemCentre);
            }
            LayoutLabel(i, *(const int *)&krFreshItemX, false);    // the x of the label, passed as an int
            i++;
            item++;
        } while (i < m_list->count);
    }
    m_bar = g_frontEndShared.m_spritePool.Alloc((int)m_root, layer);
    MoveBar(0.0f);
    return true;
}

// FUNCTION: 0x000ef450
// Lays out an item's label text at the column `xBits` (a float passed as an int) and shrinks it so that it fits before the
// value; if it would be lower than 18 it is laid out in the small font instead.
void CB3VOptionsSelectComponent::LayoutLabel(int item, int xBits, bool selected)
{
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(selected);
    CFont *font = g_graphicsManager.m_font;
    float y = (float)item * 32.0f + m_top;
    COption *it = &Items()[item];
    int style;
    if (it->disabled)
        style = 2;
    else
        style = (selected != 0);
    float maxW;
    if (it->kind == OPTION_ACTION)
        maxW = krItemTextCentreX[1] + kItemBoxSize.x - kOptionLabelX;
    else
        maxW = krItemTextCentreX[it->kind] - kOptionLabelX - 40.0f;
    float height;
    if (selected) {
        height = 40.0f;
        m_flashTime = 0.0f;
    } else {
        height = kThirty;
    }
    const unsigned short *text = it->label;
    float width = HudFontTextWidth(font, text);
    if (width * height > maxW)
        height = maxW / width;
    if (krSmallestHeight > height) {
        font = g_graphicsManager.m_fontSmall;
        if (selected) {
            height = 40.0f;
            m_flashTime = 0.0f;
        } else {
            height = kThirty;
        }
        text = it->label;
        width = HudFontTextWidth(font, text);
        if (width * height > maxW)
            height = maxW / width;
    }
    CFeSpriteDef *spr = m_labels[item];
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(*(float *)&xBits, y);
    spr->SetupFontText(height, font, &anchor, &pivot, &(&g_frontEndShared.colour)[style], text, DrawFeMenuText);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->drawParam = -1.0f;
}

#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0 (hud/hudwidget.h)
extern const unsigned short g_feEllipsis[];  // 0x00398E18 L"\x2026"

static inline const CVec4 *FeShade(int style) { return &((const CVec4 *)&g_frontEndShared)[style]; }
// Colours a sprite: grey when disabled, else `colour`. For 0xEFF90 it must be written as a default that is overridden, and
// the colours must be named members.
static __forceinline void SetShade(CFeSpriteDef *s, bool disabled, const CVec4 &colour)
{
    __m128 c = g_frontEndShared.m_dimmed.v;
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
// Shows `value` in row `item`, at the column `x`: the value box (m_boxes), then by kind (OPTION_) the text (of a Yes / No
// item 0 = Yes, 1 = No), or the bar and its level (m_values, m_levels; volume 0..20, balance -9..9). A long
// text is cut with an ellipsis in the item's `shortened`.
// The constants must be named here, at least six of them, and the pairs of the sprite calls must be shared as they are.
void CB3VOptionsSelectComponent::SetItem(int item, int value, float x)
{
    static const float kValueRowHeight = 32.0f;
    static const float kValueTextInset = 5.0f;
    static const float kVolumeFrameU = 0.9375f;     // the volume bar's frame in "volumebar"
    static const float kVolumeStepU = 0.046875f;    // one volume step, also the width of the balance mark
    static const float kVolumeBarHeight = 16.0f;
    static const float kBalanceFrameU = 0.890625f;  // the frame of the balance
    static const float kBalanceSteps = 9.0f;        // steps left of the middle
    static const float kValueTextMargin = 10.0f;
    CONV_STACK_THIS();
    CONV_STACK_ASM(item);
    CONV_STACK_ASM(value);
    float y = (float)item * kValueRowHeight;
    y += m_top;
    int layerLevel = m_layer + 4;
    int layerText = m_layer + 3;
    int layerBox = m_layer + 2;
    float pivX = 0.0f;
    CVec2 pos;                          // these four are shared by all sprite calls
    CVec2 uv1;
    CVec2 pivot;
    CVec2 uv0;
    float xr = x + kValueTextInset;
    if (m_boxes[item] == 0)
        m_boxes[item] = g_frontEndShared.m_spritePool.Alloc((int)m_root, layerBox);
    // the box behind the value; must stay two calls
    if (Items()[item].kind == OPTION_YES_NO) {
        pos.x = 0.0f;                   // the pivot
        pos.y = 0.5f;
        uv0.x = x;                      // the anchor
        uv0.y = y;
        m_boxes[item]->SetupText(&uv0, &pos, &kSwitchBoxSize, FEBOX_FILL | FEBOX_BEVEL, 0.0f);
    } else {
        uv0.x = 0.0f;                   // the pivot
        uv0.y = 0.5f;
        pos.x = x;
        pos.y = y;
        m_boxes[item]->SetupText(&pos, &uv0, &kItemBoxSize, FEBOX_FILL | FEBOX_BEVEL, 0.0f);
    }
    int style = Items()[item].disabled ? 2 : (m_shown == item);
    COption *it = &Items()[item];
    const unsigned short *text = 0;
    // the text of the value, or a bar. Must be tests one by one, not a switch, with the bar written out for both kinds
    unsigned char kind = it->kind;
    if (kind == OPTION_TEXT || kind == OPTION_FIELD) {
        text = it->text;
    } else if (kind == OPTION_TEXTS) {
        text = it->texts[value];
    } else if (kind == OPTION_CHOICE) {
        text = g_textBank->strings[it->textIds[value]];
    } else if (kind == OPTION_RANGE) {
        OptionValueDigits(m_numbers[item], value);
        text = m_numbers[item];
    } else if (kind == OPTION_YES_NO) {
        if (value == 0)
            text = g_textBank->strings[TEXT_ROW_YES];
        else
            text = g_textBank->strings[TEXT_ROW_NO];
        pivX = 0.5f;
        xr = kSwitchBoxSize.x * 0.5f + x;
    } else if (kind == OPTION_VOLUME) {
        if (m_values[item] == 0)
            m_values[item] = g_frontEndShared.m_spritePool.Alloc((int)m_root, layerText);
        {
            uv1.x = kVolumeFrameU;
            uv1.y = 1.0f;
            uv0.x = 0.0f;
            uv0.y = 0.5f;
            pivot.x = 0.0f;
            pivot.y = 0.5f;
            pos.x = xr;
            pos.y = y;
            ((CFeSprite *)m_values[item])->SetImage(&pos, &pivot, &kVolumeFrameSize, FeShade(style),
                                                      g_hudTextures->Find("volumebar"), &uv0, &uv1, 0);
        }
        if (m_levels[item] == 0)
            m_levels[item] = g_frontEndShared.m_spritePool.Alloc((int)m_root, layerLevel);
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
            ((CFeSprite *)m_levels[item])->SetImage(&pos, &pivot, &size, FeShade(style),
                                                      g_hudTextures->Find("volumebar"), &uv0, &uv1, 0);
        }
        return;
    } else if (kind == OPTION_BALANCE) {
        if (m_values[item] == 0)
            m_values[item] = g_frontEndShared.m_spritePool.Alloc((int)m_root, layerText);
        {
            uv1.x = kBalanceFrameU;
            uv1.y = 1.0f;
            uv0.x = 0.0f;
            uv0.y = 0.5f;
            pivot.x = 0.0f;
            pivot.y = 0.5f;
            pos.x = xr;
            pos.y = y;
            ((CFeSprite *)m_values[item])->SetImage(&pos, &pivot, &kVolumeFrameSize, FeShade(style),
                                                      g_hudTextures->Find("volumebar"), &uv0, &uv1, 0);
        }
        if (m_levels[item] == 0)
            m_levels[item] = g_frontEndShared.m_spritePool.Alloc((int)m_root, layerLevel);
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
            ((CFeSprite *)m_levels[item])->SetImage(&pos, &levelPivot, &kNotchSize, FeShade(style),
                                                      g_hudTextures->Find("volumebar"), &uv0, &uv1, 0);
        }
        return;
    }
    // a text too long for the box loses letters until it fits with the ellipsis
    if (text != 0 && *text != 0) {
        if (m_values[item] == 0)
            m_values[item] = g_frontEndShared.m_spritePool.Alloc((int)m_root, layerText);
        float avail = m_boxes[item]->size.x - kValueTextMargin;
        const unsigned short *own = Items()[item].shortened;
        float width;                    // one variable for the test and the loop
        if (own != 0 && (width = HudFontTextWidth(g_graphicsManager.m_fontSmall, text) * kValueTextSize) > avail) {
            WStrCopy((UTF16 *)own, (const UTF16 *)text);
            text = Items()[item].shortened;
            float ellipsisWidth = HudFontTextWidth(g_graphicsManager.m_fontSmall, g_feEllipsis) * kValueTextSize;
            int length = TextLen(text);
            width = HudFontTextWidth(g_graphicsManager.m_fontSmall, text) * kValueTextSize;
            while (length > 1 && ellipsisWidth + width > avail) {
                length--;
                ((UTF16 *)text)[length] = 0;
                width = HudFontTextWidth(g_graphicsManager.m_fontSmall, text) * kValueTextSize;
            }
            WStrCat((UTF16 *)text, (const UTF16 *)g_feEllipsis);
        }
        CVec2 textPivot(pivX, 0.5f);
        pos.x = xr;
        pos.y = y;
        m_values[item]->SetupFontText(kValueTextSize, g_graphicsManager.m_fontSmall, &pos, &textPivot, FeShade(style), text, (PFN_FeSpriteDraw)Draw2DTextB);
        return;
    }
    if (m_values[item] != 0) {
        g_frontEndShared.m_spritePool.Free(layerText, m_values[item]);
        m_values[item] = 0;
    }
}


// FUNCTION: 0x000efc60
// The arrows on both sides of the value of the selected row: they show when the value can be changed. The prompt bar is
// opened again with the matching prompt. Each arrow must have a block with pairs of its own.
void CB3VOptionsSelectComponent::UpdateArrows(int item, float x)
{
    COption *it = &Items()[item];
    unsigned char kind = it->kind;
    float y = (float)item * 32.0f + m_top;
    int layer = m_layer + 2;
    if ((kind == OPTION_TEXTS || kind == OPTION_CHOICE || kind == OPTION_RANGE || kind == OPTION_FIELD ||
         kind == OPTION_YES_NO || kind == OPTION_VOLUME || kind == OPTION_BALANCE) &&
        !it->disabled) {
        if (m_leftArrow == 0)
            m_leftArrow = g_frontEndShared.m_spritePool.Alloc((int)m_root, layer);
        if (m_rightArrow == 0)
            m_rightArrow = g_frontEndShared.m_spritePool.Alloc((int)m_root, layer);
        {
            CVec2 size(krArrowWidth, krArrowHeight);
            CVec2 pivot(1.0f, 0.5f);
            CVec2 pos(x - krArrowGap, y);
            ((CFeSprite *)m_leftArrow)->SetImage(&pos, &pivot, &size, &g_frontEndShared.m_selected, g_feSelectArrowTexture,
                                          &g_iconRects[19].uv0, &g_iconRects[19].uv1, 0);
        }
        {
            CVec2 size(krArrowWidth, krArrowHeight);
            CVec2 pivot(0.0f, 0.5f);
            CVec2 pos(((CFeSprite *)m_boxes[item])->size.x + x + krArrowGap, y);
            ((CFeSprite *)m_rightArrow)->SetImage(&pos, &pivot, &size, &g_frontEndShared.m_selected, g_feSelectArrowTexture,
                                          &g_iconRects[20].uv0, &g_iconRects[20].uv1, 0);
        }
        if (g_widgetMgr.m_prompts.m_active) {
            CFeWidget *w = &g_widgetMgr.m_prompts;
            unsigned __int64 flags = g_widgetMgr.m_prompts.m_prompts;
            w->Release();
            g_widgetMgr.m_prompts.Prepare(flags | HINT_CHANGE, PADARROW_ALL);
        } else {
            g_widgetMgr.m_prompts.Prepare(HINT_CHANGE, PADARROW_ALL);
        }
        m_arrowTime = 0.0f;
        m_arrowDirection = 1.0f;
    } else {
        if (m_leftArrow != 0) {
            g_frontEndShared.m_spritePool.Free(layer, m_leftArrow);
            m_leftArrow = 0;
        }
        if (m_rightArrow != 0) {
            g_frontEndShared.m_spritePool.Free(layer, m_rightArrow);
            m_rightArrow = 0;
        }
        if (g_widgetMgr.m_prompts.m_active) {
            CFeWidget *w = &g_widgetMgr.m_prompts;
            unsigned __int64 flags = g_widgetMgr.m_prompts.m_prompts;
            w->Release();
            g_widgetMgr.m_prompts.Prepare(flags | HINT_CHANGE, PADARROW_UP_DOWN);
        }
    }
}

// FUNCTION: 0x000efed0
// Puts the bar, two arrows that point at the label from both sides, on the selected row; with `t` (0..1) the gap between
// them goes from more than the screen to a little more than the label.
void CB3VOptionsSelectComponent::MoveBar(float t)
{
    int idx = m_list->pos;
    CFeSpriteDef *item = m_labels[idx];
    float endGap = item->size.x + krBarSpace;
    float startGap = krMenuTotalWidth + 136.0f;     // the screen and twice the labels' column
    t = (endGap - startGap) * t + startGap;         // from here on the gap itself
    float diff = t - endGap;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(diff * -0.5f, (float)idx * 32.0f + m_top);
    ((CFeSpriteSetup *)m_bar)->SetupBar(&anchor, &pivot, diff + krBarWidth, 68.0f, t, &g_frontEndShared.m_white);
}

// Sets a sprite's x through a copy of the whole pair. The sprite must be passed by reference, and the helpers below must
// read the lists again where they do.
static __forceinline void SetPosX(CFeSpriteDef *const &s, float x, CVec2 &p)
{
    p = s->pos;
    p.x = x;
    s->pos = p;
}

// Slides the value column of item i (value box, value text, volume level) at its column x plus the offset x0, on the way
// out (PHASE_FORWARD, PHASE_BACK). The selected item's arrows follow. The caller must pass the box.
static __forceinline void C4C8SlideValue(CB3VOptionsSelectComponent *w, CFeSpriteDef *box, int i, float x0, CVec2 &bp)
{
    const float &col = krItemTextCentreX[w->Items()[i].kind];     // must be a reference
    float x = col + x0;                 // must stand before the copy
    bp = box->pos;
    bp.x = x;
    box->pos = bp;
    if (w->m_list->pos == i)
        w->UpdateArrows(w->m_list->pos, x);
    CFeSpriteDef *val = w->m_values[i];
    if (val == 0)
        return;
    if (w->Items()[i].kind == OPTION_YES_NO)
        x = (kSwitchBoxSize.x * 0.5f + x) - val->size.x * 0.5f;
    else
        x = x + 5.0f;
    float y = val->pos.y;
    bp.x = x;
    bp.y = y;
    val->pos = bp;
    // must be a nested `if`, not an early return
    if (CFeSpriteDef *lvl = w->m_levels[i]) {
        if (w->Items()[i].kind == OPTION_BALANCE)
            bp.x += (float)w->Items()[i].count * krLevelSpacing;
        lvl->pos = bp;
    }
}

// Places the value column of item i at rest (PHASE_SHOWN).
static __forceinline void C4C8PlaceValue(CB3VOptionsSelectComponent *w, int i, CVec2 &bp)
{
    CFeSpriteDef *box = w->m_boxes[i];
    bp = box->pos;
    float x = krItemTextCentreX[w->Items()[i].kind];
    bp.x = x;
    box->pos = bp;
    CFeSpriteDef *val = w->m_values[i];
    if (val == 0)
        return;
    if (w->Items()[i].kind == OPTION_YES_NO)
        x = (kSwitchBoxSize.x * 0.5f + x) - w->m_values[i]->size.x * 0.5f;
    else
        x = x + 5.0f;
    float y = val->pos.y;
    bp.x = x;
    bp.y = y;
    val->pos = bp;
    CFeSpriteDef *lvl = w->m_levels[i];
    if (lvl == 0)
        return;
    if (w->Items()[i].kind == OPTION_BALANCE)
        bp.x += (float)w->Items()[i].count * krLevelSpacing;
    lvl->pos = bp;
}

// The same for the slide-in (PHASE_FADE_IN); here the offset must be added to the pair's x directly.
static __forceinline void C4C8SlideValueIn(CB3VOptionsSelectComponent *w, int i, float x0, CVec2 &bp)
{
    CFeSpriteDef *box = w->m_boxes[i];
    bp = box->pos;
    bp.x = krItemTextCentreX[w->Items()[i].kind] + x0;
    w->m_boxes[i]->pos = bp;       // must not be `box`
    if (w->m_list->pos == i)
        w->UpdateArrows(w->m_list->pos, bp.x);
    CFeSpriteDef *val = w->m_values[i];
    if (val == 0)
        return;
    float x = bp.x;
    if (w->Items()[i].kind == OPTION_YES_NO)
        x = (kSwitchBoxSize.x * 0.5f + x) - w->m_values[i]->size.x * 0.5f;
    else
        x += 5.0f;
    float y = w->m_values[i]->pos.y;
    bp.x = x;
    bp.y = y;
    val->pos = bp;
    CFeSpriteDef *lvl = w->m_levels[i];
    if (lvl == 0)
        return;
    if (w->Items()[i].kind == OPTION_BALANCE)
        bp.x = (float)w->Items()[i].count * krLevelSpacing + x;
    lvl->pos = bp;
}

// Moves the clip rectangle of the values with them.
static __forceinline void PlaceValueClip(CFeSpriteDef *clip, float x0, float top)
{
    clip->pos = CVec2(x0 + krItemTextCentreX[0], top - 48.0f);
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
    return w->m_list;
}

// Must stay a wrapper: a direct call from UpdateFrame changes the registers of FindSound (0x1C9E50).
static __forceinline void OptionsMoveCue()
{
    g_sfx.PlayVertical();
}

// FUNCTION: 0x000eff90 ?UpdateFrame@CB3VOptionsSelectComponent@@
// Slot 0, the per-frame update. The labels slide in from the left one after the other and the values from the right; while
// the menu is shown it follows the selection, lets the label flash (m_flashTime) and the arrows move (m_arrowTime,
// m_arrowDirection); at the end everything slides out, but forward the chosen label stays and fades.
// `tmp` must be one variable for the function; Items()[sel] must be read at every use; the order of the cases must stay.
void CB3VOptionsSelectComponent::UpdateFrame(int arg)
{
    float dt = *(float *)&arg;
    const int labelBits = 0x42880000;   // 68.0f, the label column, passed as an int
    int &sel = m_shown;
    int i;
    CVec2 tmp;
    switch (g_frontEndShared.m_phase) {
    case CFrontEndShared::PHASE_FADE_IN: {
        int n = ListOf(this)->count;
        float step = 0.9f / (float)n;
        float t = g_frontEndShared.m_progress;
        for (int i = 0; i < ListOf(this)->count; i++) {
            float x0 = (1.0f - t) * 320.0f;
            float off = (float)i * step;
            float own = ClampF(t, off, krItemOptionTimeDefault + off);     // the time of this row
            CFeSpriteDef *label = m_labels[i];
            SetPosX(label, kOptionLabelX - (1.0f - (own - off) * krOneOverRowWindow) * 320.0f, tmp);
            PlaceValueClip(m_valueClip, (1.0f - t) * 320.0f, m_top);
            if (m_boxes[i])
                C4C8SlideValueIn(this, i, x0, tmp);
        }
        MoveBar(t);
        return;
    }
    case CFrontEndShared::PHASE_SHOWN: {
        // another row was selected: the old one gets its usual colours and the new one the bright ones, the bar and the arrows
        if ((int)ListOf(this)->pos != sel) {
            OptionsMoveCue();
            if (sel < 0) {
                for (i = 0; i < ListOf(this)->count; i++) {
                    CFeSpriteDef *label = m_labels[i];
                    SetPosX(label, kOptionLabelX, tmp);
                    if (m_boxes[i])
                        C4C8PlaceValue(this, i, tmp);
                }
            } else {
                LayoutLabel(sel, labelBits, false);
            }
            {
                // the game runs this for sel == -1 too, and reads the entry before the list (0xF0372)
                CFeSpriteDef *value = m_values[sel];
                if (value && Items()[sel].kind != OPTION_VOLUME && Items()[sel].kind != OPTION_BALANCE)
                    SetShade(value, Items()[sel].disabled, g_frontEndShared.colour);
                CFeSpriteDef *level = m_levels[sel];
                if (level)
                    SetShade(level, Items()[sel].disabled, g_frontEndShared.colour);
            }
            sel = ListOf(this)->pos;
            CFeSpriteDef *value = m_values[sel];
            if (value && Items()[sel].kind != OPTION_VOLUME && Items()[sel].kind != OPTION_BALANCE)
                SetShade(value, Items()[sel].disabled, g_frontEndShared.m_selected);
            CFeSpriteDef *level = m_levels[sel];
            if (level)
                SetShade(level, Items()[sel].disabled, g_frontEndShared.m_white);
            LayoutLabel(sel, labelBits, true);
            UpdateArrows(sel, krItemTextCentreX[Items()[sel].kind]);
            MoveBar(1.0f);
        }
        // its label flashes once
        if (m_flashTime < 0.0f)
            return;
        AdvanceTimer(m_flashTime, dt);
        float flash = OptionsFlash(m_flashTime);
        m_labels[sel]->drawParam = flash;
        // the arrows move apart and together again
        CFeSpriteDef *left = m_leftArrow;
        if (left == 0)
            return;
        float time = m_arrowDirection * dt;
        time = time + m_arrowTime;
        m_arrowTime = time;
        if (time > 0.4f) {
            m_arrowTime = 0.4f;
            m_arrowDirection = m_arrowDirection * -1.0f;
        } else if (time < 0.0f) {
            m_arrowTime = 0.0f;
            m_arrowDirection = m_arrowDirection * -1.0f;
        }
        float step = dt * 2.5f;
        step *= m_arrowDirection;
        step *= 3.0f;
        left->pos = CVec2(left->pos.x - step, left->pos.y);
        CFeSpriteDef *right = m_rightArrow;
        right->pos = right->pos + CVec2(step, 0.0f);
        return;
    }
    case CFrontEndShared::PHASE_FORWARD:
    case CFrontEndShared::PHASE_BACK: {
        float t = g_frontEndShared.m_progress;
        int keep = g_frontEndShared.m_phase == CFrontEndShared::PHASE_FORWARD ? (int)ListOf(this)->pos : -1;
        // once: only the chosen label stays bright
        if (sel >= 0) {
            sel = -1;
            for (int i = 0; i < ListOf(this)->count; i++) {
                if (i == keep) {
                    LayoutLabel(i, labelBits, true);
                    m_labels[i]->drawParam = -1.0f;
                } else {
                    LayoutLabel(i, labelBits, false);
                }
            }
        }
        float flash, alpha;             // of the chosen label
        if (t < 0.5f) {
            alpha = t * 2.0f;
            flash = 1.0f - alpha;
        } else {
            alpha = 1.0f;
            flash = -1.0f;
        }
        float x0 = (1.0f - t) * 320.0f;
        CFeSpriteDef *clip = m_valueClip;
        // the offset must be written out here and in the loop; only labelX uses x0
        clip->pos = CVec2((1.0f - t) * 320.0f + krItemTextCentreX[0], m_top - 48.0f);
        float labelX = kOptionLabelX - x0;
        for (i = 0; i < ListOf(this)->count; i++) {
            CFeSpriteDef *box = m_boxes[i];
            if (box)
                C4C8SlideValue(this, box, i, (1.0f - t) * 320.0f, tmp);
            if (i != keep) {
                CFeSpriteDef *label = m_labels[i];
                SetPosX(label, labelX, tmp);
            }
        }
        if (keep >= 0) {
            CVec4 *colour = &m_labels[keep]->colour;
            CVec4 faded = *colour;
            faded.w = alpha;
            *colour = faded;
            // the flash value +0x2C, which must go through the sprite's draw data (+0x20)
            float *drawData = (float *)&m_labels[keep]->invSize;
            if (flash < 0.0f)
                drawData[3] = -1.0f;
            else
                drawData[3] = flash + 2.0f;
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
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_NONE || g_frontEndShared.m_phase == CFrontEndShared::PHASE_FORWARD || g_frontEndShared.m_phase == CFrontEndShared::PHASE_BACK) {
        for (int i = 0; i < 9; i++)
            m_numbers[i] = 0;
    }
    for (int i = 0; i < 9; i++) {
        if (m_labels[i]) {
            g_frontEndShared.m_spritePool.FreeInline(m_labels[i], layer1);
            m_labels[i] = 0;
        }
        if (m_boxes[i]) {
            g_frontEndShared.m_spritePool.FreeInline(m_boxes[i], layer2);
            m_boxes[i] = 0;
        }
        if (m_values[i]) {
            g_frontEndShared.m_spritePool.FreeInline(m_values[i], layer3);
            m_values[i] = 0;
        }
        if (m_levels[i]) {
            g_frontEndShared.m_spritePool.FreeInline(m_levels[i], layer4);
            m_levels[i] = 0;
        }
    }
    if (m_leftArrow) {
        g_frontEndShared.m_spritePool.FreeInline(m_leftArrow, layer2);
        m_leftArrow = 0;
    }
    if (m_rightArrow) {
        g_frontEndShared.m_spritePool.FreeInline(m_rightArrow, layer2);
        m_rightArrow = 0;
    }
    g_frontEndShared.m_spritePool.FreeInline(m_bar, layer);
    m_bar = 0;
    g_frontEndShared.m_spritePool.m_layers[m_layer + 3].m_clipNode = 0;
    FeFreeNodeInline((CGt2dFrame *)m_valueClip);
    m_valueClip = 0;
    FeFreeNodeInline((CGt2dFrame *)m_root);
    m_root = 0;
}

// FUNCTION: 0x000f0cb0
// Sets the value of an item of any kind (an index, a number ..), unless it is an action or a Yes / No item.
void CB3VOptionsSelectComponent::SetItemValue(int item, int value)
{
    unsigned char kind = Items()[item].kind;
    if (kind != OPTION_ACTION && kind != OPTION_YES_NO)
        SetItem(item, value, krItemTextCentreX[kind]);
}

// FUNCTION: 0x000f0cf0
// Sets a Yes / No item: true = Yes, which is value 0.
void CB3VOptionsSelectComponent::SetYesNo(int item, bool value)
{
    unsigned char kind = Items()[item].kind;
    int choice = 0;
    if (kind == OPTION_YES_NO) {
        if (!value)
            choice = 1;
        SetItem(item, choice,krItemTextCentreX[OPTION_YES_NO]);
    }
}

// FUNCTION: 0x000f0d30
// Shows an item as disabled (!on) and refreshes its colours.
void CB3VOptionsSelectComponent::SetItemEnabled(int item, bool on)
{
    Items()[item].disabled = !on;
    LayoutLabel(item, *(int *)m_labels[item], m_shown == item);
    CFeSpriteDef *value = m_values[item];
    if (value) {
        if ((&Items()[item])->kind != OPTION_VOLUME) {
            if ((&Items()[item])->kind != OPTION_BALANCE) {
                value->colour =((CVec4 *)& g_frontEndShared)[(&Items()[item])->disabled ? 2 : m_shown == item];
            }
        }
    }
    CFeSpriteDef *level = m_levels[item];
    if (level) {
        int shade;                      // index of a colour of g_frontEndShared; 0x11 = m_white
        if (Items()[item].disabled)
            shade = 2;
        else
            if (m_shown == item) {
                shade = 0x11;
            } else {
                shade = 0;
            }
        level->colour = ((CVec4 *)& g_frontEndShared)[shade];
    }
}

#include "core/startvalue.h"
#include "core/vec2init.h"
