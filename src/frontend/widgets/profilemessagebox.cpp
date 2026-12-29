// CB3ProfileMessageBoxComponent (g_widgetMgr+0x68F0): the front end's message box, with up to five choices. It is also the list
// of the three save slots, with the statistics of the profile in the chosen one.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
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

const float krBarGapShare = 0.6f;

#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "core/rdataconst.h"
#include <stdio.h>
#include "frontend/widgetmgr.h"
#include "audio/sfxplayer.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "frontend/barsprites.h"
#include "core/textbank.h"
#include "game/savegame.h"
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "cg1/raceclock.h"              // CDateTime
#include "game/b3game.h"                 // g_game.input
#include "core/conv.h"
#include "gamemodes/savestate.h"      // g_saveDevice
#include "score/crashmessage.h"          // FormatInt
#include "cg1/fenode.h"                  // HudFontTextWidth
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
// krBoxInnerMargin is the margin inside the box, krAnswerSlideShare the time an answer takes to slide in (a share of the whole
// slide) and krAnswerSlideRate one over it, krBarGapExtra how much wider than its label the gap between the bar's two arrows is.
const float krBoxMargin     = 16.0f;
const float krStatTextInset  = 30.0f;
const float krStatLineGap    = 2.0f;
const float krSlideShare     = 0.6f;
const float krStatPanelWidth = 400.0f;
const float krHalfPivot      = 0.5f;
const float krStatTextSize   = 24.0f;

const CVec2 kUpperBoxPosition(64.0f, 112.0f);                           // 0x00407C50
const CVec2 kUpperBoxSize(513.0f, 241.0f);                              // 0x00407C58
const CVec2 kUpperBoxCentre(320.0f, 240.0f);                            // 0x00407C60
const CVec2 kScreenCentre(320.0f, 240.0f);                              // 0x00407C68
const float krMessageTotalWidth = kUpperBoxSize.x - krBoxMargin * 2.0f; // 0x00571074 481
const float krBoxInnerMargin = krBoxMargin;                                // 0x005710B8 16
extern const float krAnswerSlideShare = 1.0f - krBarGapShare;               // 0x00571124 0.4
extern const float krAnswerSlideRate = 1.0f / krAnswerSlideShare;           // 0x005710F0 2.5
const float krSaveLabelShare = krBarGapShare;                         // 0x005710C0 0.6
CVec2 kPromptPadding(4.0f, 4.0f);                                       // 0x00407C70
const CVec2 kPromptIconSize(42.0f, 32.0f);                              // 0x00407C78
const float krBarGapExtra = krSaveLabelShare * 40.0f + kPromptPadding.x; // 0x00571118 28
const int kStatSize = (int)(krStatTextSize + krStatLineGap);            // 0x005710B0 26
const CVec2 kStatLabelPivot(0.0f, 0.5f);                                // 0x00407C80
const CVec2 kStatValuePivot(1.0f, 0.5f);                                // 0x00407C88

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants309(float r) { return r * krStatTextInset + r * krSlideShare + r * krStatPanelWidth + r * krHalfPivot + r * krMenuGapX + r * krPopupWidth; }

void DrawFeMenuText(CFeSpriteDef *spr, void *ctx);      // 0x000F29B0
int  NewestSaveSlot();                  // 0x000D29C0

#include "core/vec2init.h"

// A UTF-16 argument for WStrFormat: either a caller's string or a decimal number (0xD2B90, 0xD2A90).
struct SWStrArg
{
    UTF16        buf[30];
    const UTF16 *text;

    explicit SWStrArg(unsigned value)
    {
        char tmp[0x20];
        text = 0;
        sprintf(tmp, "%u", value);
        Utf8ToUnicode(tmp, buf, 30);
    }
    const UTF16 *Get() { return text ? text : buf; }
};

#include "profile/calculateddata.h"

// FUNCTION: 0x000d0860 ?OpenTextId@CB3ProfileMessageBoxComponent@@
// Opens the box with the text of an id; the rest as in Open.
void CB3ProfileMessageBoxComponent::OpenTextId(int textId, int mode, int sel, bool flag, bool otherTexture)
{
    const unsigned short *text = g_textBank->strings[textId];       // must be a local, with the CONV_STACK
    CONV_STACK(text);
    Open(flag, mode, text, sel, otherTexture);
}

// Must stay a wrapper: a direct call from Open changes the registers of WStrFormat (0x1B2FF0).
static __forceinline int MsgBoxFillItems(CB3ProfileMessageBoxComponent *box, unsigned sel)
{
    return box->FillItems(sel);
}

static __forceinline void MsgBoxItemLabel(CB3ProfileMessageBoxComponent *self, bool flag, int index, float x);
static __forceinline void MsgBoxSelBar(CB3ProfileMessageBoxComponent *self, float t);

// Inline copies of CFeSpritePool::Alloc (0x1C6850) and CFeSpriteDef::SetupFontText (0x1C1B20). Open must use them for
// its items and the bar, and call the real Alloc for the first two sprites.
static __forceinline CFeBlock *MsgBoxMoveBlock(CFeBlockList *list)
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

static __forceinline CFeSpriteDef *MsgBoxAlloc(int parent, int layer)
{
    CFeBlock *block = MsgBoxMoveBlock(&g_frontEndShared.m_spritePool.m_layers[layer].blocks);
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    spr->node = (CGt2dFrame *)parent;
    return spr;
}

static __forceinline void MsgBoxFontText(CFeSpriteDef *spr, CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                                         const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw,
                                         float height)
{
    float width = HudFontTextWidth(font, text);         // at a height of 1
    // the font and the text must go through one pointer, the other two through one of their own
    void **slots = (void **)&spr->invSize;
    float *invWidth = (float *)&spr->drawData;
    PFN_FeSpriteDraw *drawSlot = &spr->draw;
    slots[0] = font;
    slots[1] = (void *)text;
    float shownWidth = width * height;
    *invWidth = 1.0f / width;
    CVec2 size(shownWidth, height);
    CVec2 off(*pivot * CVec2(shownWidth, height));
    spr->pos = *anchor - off;
    spr->size = size;
    spr->colour = *colour;
    *drawSlot = draw;
}

// The bodies of LayoutLabel (0xD1830) and MoveBar (0xD1930) once more, inline, for Open. Both must stand twice in
// this file: the functions can't call these helpers.
static __forceinline void MsgBoxItemLabel(CB3ProfileMessageBoxComponent *self, bool flag, int index, float x)
{
    float y = self->m_panel->pos.y + self->m_itemsTop + 15.0f;
    y += (float)index * 32.0f;
    int style = (flag != 0);
    if (self->m_showGreyed && self->m_items[index].disabled)
        style = 2;
    float height;
    if (flag) {
        self->m_pulseTime = 0.0f;
        height = krMenuGapY;
    } else {
        height = kThirty;
    }
    CFeSpriteDef *spr = self->m_labels[index];
    CVec2 pivot(0.5f, 0.5f);
    CVec2 anchor(x, y);
    MsgBoxFontText(spr, g_graphicsManager.m_font, &anchor, &pivot, &(&g_frontEndShared.colour)[style],
                   self->m_items[index].text, DrawFeMenuText, height);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->drawParam = -1.0f;
}

static __forceinline void MsgBoxSelBar(CB3ProfileMessageBoxComponent *self, float t)
{
    CFeSpriteDef *sel = self->m_labels[self->m_list.pos];
    float gap = ((sel->size.x + krBarGapExtra) - krMenuTotalWidth) * t + krMenuTotalWidth;
    CVec2 pivot(0.0f, 0.5f);
    float y = self->m_panel->pos.y + self->m_itemsTop + 15.0f;
    y += (float)self->m_list.pos * 32.0f;
    CVec2 anchor(0.0f, y);
    ((CFeSpriteSetup *)self->m_bar)->SetupBar(&anchor, &pivot, krMenuTotalWidth, ((krMenuTotalWidth - gap) + krBarGapExtra * 0.5f) * 0.5f, gap, &g_frontEndShared.m_white);
}

// FUNCTION: 0x000d0890 ?Open@CB3ProfileMessageBoxComponent@@
// Opens the box; `mode` is a PROFILEBOX_ (widgetmgr.h), `sel` the choice under the cursor at first, `flag` makes greyed
// choices look greyed. `otherTexture` gives the panel the other corner textures.
bool CB3ProfileMessageBoxComponent::Open(bool flag, int mode, const unsigned short *text, int sel, bool otherTexture)
{
    CONV_STACK(mode);
    CONV_STACK(text);
    CONV_STACK(sel);
    CONV_STACK(otherTexture);
    m_active = true;
    m_0B = false;
    int parent = g_frontEndShared.m_spritePool.m_rootNode;
    int panelFlags = FEPANEL_BOX;
    m_mode = (char)mode;
    m_showGreyed = flag;
    m_itemsTop = 0.0f;
    m_panel = g_frontEndShared.m_spritePool.Alloc(parent, m_layer);
    if (m_mode != PROFILEBOX_PROFILE_MENU)
        m_text = g_frontEndShared.m_spritePool.Alloc(parent, m_layer + 1);
    if (m_mode == PROFILEBOX_SAVE_SLOTS) {
        unsigned short *buffer = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x20;
        m_textBuffer = buffer;
    }
    m_textParams.offset = CVec2(0.0f, 0.0f);
    m_textParams.font = g_graphicsManager.m_font;
    m_textParams.lineGap = 1.0f;
    m_textParams.size = kThirty;
    m_textParams.firstLine = -1;
    m_textParams.lastLine = -1;
    for (int i = 0; i < 5; i++)
        m_labels[i] = 0;
    // The answers decide how high the panel is.
    int count = MsgBoxFillItems(this, (unsigned)sel);
    m_shownItem = -1;
    m_pulseTime = -1.0f;
    CVec2 size;
    size = PanelSize(text, count);
    if (otherTexture)
        panelFlags = FEPANEL_BOX | FEPANEL_OTHER_TEX;
    CVec2 pivot(0.5f, 0.5f);
    ((CFeSpriteSetup *)m_panel)->SetupPanelEx(&kScreenCentre, &pivot, &size, panelFlags, 0);
    for (int i = 0; i < count; i++) {
        m_labels[i] = MsgBoxAlloc(parent, m_layer + 1);
        MsgBoxItemLabel(this, false, i, 320.0f);
    }
    // Above them the text, or the statistics of the save slot; behind the chosen one the bar.
    if (m_mode != PROFILEBOX_PROFILE_MENU) {
        if (m_mode != PROFILEBOX_SAVE_SLOTS) {
            CVec2 tpivot;                   // the order of these four must stay
            tpivot.y = 0.0f;
            CVec2 tpos;
            tpivot.x = 0.5f;
            tpos.x = 320.0f;
            tpos.y = m_panel->pos.y + krBoxInnerMargin;
            m_text->SetupTextBox(krMessageTotalWidth, &tpos, &tpivot, &g_frontEndShared, text, &m_textParams, 3, 0);
        }
    }
    if (m_mode == PROFILEBOX_SAVE_SLOTS)
        ShowSaveSlot(m_saveSlot);
    m_bar = 0;
    if (count > 0) {
        m_bar = MsgBoxAlloc(parent, m_layer + 1);
        MsgBoxSelBar(this, 0.0f);
    }
    return true;
}

// The selected label's pulse: `timer` counts up to 0.4 s; -1 switches it off.
static __forceinline float MsgBoxPulse(float timer)
{
    return timer < 0.4f ? timer * krInvFontScaleY : -1.0f;
}

// Centres an item label on x = 320 (p: the caller's position temporary).
static __forceinline void MsgBoxCentreX(CFeSpriteDef *s, CVec2 &p)
{
    p = s->pos;
    p.x = 320.0f - s->size.x * 0.5f;
    s->pos = p;
}

// FUNCTION: 0x000d0d80 ?UpdateFrame@CB3ProfileMessageBoxComponent@@UAEXH@Z
// Per frame (dt on the stack). While the screen fades in the items slide in from the left one after another, the bar
// follows. On the way out (once) every label is laid out again; in the second half of the fade the items fade, except that
// on the way forward the selected one stays bright and pulses. In between a cursor move (and the first frame) re-lays the old
// and new labels and plays the move sound, and the selected label pulses for 0.4 s.
// `i` must be one variable for all but the first case, and `t` one per case.
void CB3ProfileMessageBoxComponent::UpdateFrame(int arg)
{
    float dt = *(float *)&arg;
    if (!m_mode)
        return;
    const int n = m_list.count;
    if (n == 0)
        return;
    int i;
    CVec2 p;
    switch (g_frontEndShared.m_phase) {
    case CFrontEndShared::PHASE_FADE_IN: {
        float step = 0.6f / (float)n;
        float t = g_frontEndShared.m_progress;
        for (int i = 0; i < n; i++) {
            float slide = krAnswerSlideShare;
            float rate = krAnswerSlideRate;
            float start = (float)i * step;
            float at = ClampF(t, start, start + slide);
            CFeSpriteDef *spr = m_labels[i];
            p = spr->pos;
            p.x = (320.0f - (1.0f - (at - start) * rate) * 400.0f) - spr->size.x * 0.5f;
            spr->pos = p;
        }
        MoveBar(t);
        return;
    }
    case CFrontEndShared::PHASE_SHOWN: {
        int cur = m_list.pos;
        if (cur != m_shownItem) {
            if (m_shownItem < 0) {
                for (i = 0; i < n; i++)
                    MsgBoxCentreX(m_labels[i], p);
            } else {
                LayoutLabel(false, m_shownItem, 320.0f);
            }
            g_sfx.PlayVertical();
            m_shownItem = m_list.pos;
            LayoutLabel(true, m_shownItem, 320.0f);
            MoveBar(1.0f);
        }
        if (m_pulseTime < 0.0f)
            return;
        m_pulseTime += dt;
        float pulse = MsgBoxPulse(m_pulseTime);
        m_labels[m_shownItem]->drawParam = pulse;
        return;
    }
    case CFrontEndShared::PHASE_FORWARD:
    case CFrontEndShared::PHASE_BACK: {
        float t = g_frontEndShared.m_progress;
        int sel = g_frontEndShared.m_phase == CFrontEndShared::PHASE_FORWARD ? (int)m_list.pos : -1;
        if (m_shownItem >= 0) {
            m_shownItem = -1;
            for (i = 0; i < n; i++) {
                if (i == sel) {
                    LayoutLabel(true, i, 320.0f);
                    m_labels[i]->drawParam = -1.0f;
                } else {
                    LayoutLabel(false, i, 320.0f);
                }
            }
        }
        float pulse, alpha;
        if (t < 0.5f) {
            alpha = t * 2.0f;
            pulse = 1.0f - alpha;
        } else {
            alpha = 1.0f;
            pulse = -1.0f;
        }
        for (i = 0; i < n; i++) {
            if (i == sel) {
                // the pulse value +0x2C, which must go through the label's draw data (+0x20)
                float *drawData = (float *)&m_labels[i]->invSize;
                if (pulse < 0.0f)
                    drawData[3] = -1.0f;
                else
                    drawData[3] = pulse + 2.0f;
            } else {
                CVec4 colour = m_labels[i]->colour;
                if (m_showGreyed && m_items[i].disabled)
                    colour = g_frontEndShared.m_dimmed;
                colour.w = alpha;
                m_labels[i]->colour = colour;
            }
        }
        MoveBar(t);
        return;
    }
    default:
        return;
    }
}

// FUNCTION: 0x000d1440 ?Release@CB3ProfileMessageBoxComponent@@UAEXXZ
// Slot 1: closes the box: gives its sprites back, and closes the table of the statistics.
void CB3ProfileMessageBoxComponent::Release()
{
    CONV_ALIGN_NEED();
    m_active = false;
    g_frontEndShared.m_spritePool.Free(m_layer, m_panel);
    if (m_mode != PROFILEBOX_PROFILE_MENU)
        g_frontEndShared.m_spritePool.Free(m_layer + 1, m_text);
    if (m_bar) {
        g_frontEndShared.m_spritePool.Free(m_layer + 1, m_bar);
        m_bar = 0;
    }
    if (m_labels[0]) {
        g_frontEndShared.m_spritePool.FreeInline(m_labels[0], m_layer + 1);
        m_labels[0] = 0;
    }
    if (m_labels[1]) {
        g_frontEndShared.m_spritePool.FreeInline(m_labels[1], m_layer + 1);
        m_labels[1] = 0;
    }
    if (m_labels[2]) {
        g_frontEndShared.m_spritePool.FreeInline(m_labels[2], m_layer + 1);
        m_labels[2] = 0;
    }
    if (m_labels[3]) {
        g_frontEndShared.m_spritePool.FreeInline(m_labels[3], m_layer + 1);
        m_labels[3] = 0;
    }
    if (m_labels[4]) {
        g_frontEndShared.m_spritePool.FreeInline(m_labels[4], m_layer + 1);
        m_labels[4] = 0;
    }
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    m_panel = 0;
    m_text = 0;
}

// FUNCTION: 0x000d1660
// The input step of the box for player `pad`: up/down move the cursor (in the list of save slots the statistics follow).
// Returns the answer, a PROFILEANSWER_; a greyed save slot gives none. `accept`: MenuAccept answers instead of MenuSelect.
int CB3ProfileMessageBoxComponent::GetAnswer(int pad, bool accept)
{
    char player = (char)pad;
    if (!m_active || !m_mode)
        return PROFILEANSWER_NONE;
    unsigned short &cur = m_list.pos;
    if (g_game.input.MenuUp(player) && cur != 0) {
        cur = cur - 1;
    } else if (g_game.input.MenuDown(player) && cur + 1 < m_list.count) {
        cur = cur + 1;
    } else {
        if (g_game.input.MenuBack(player))
            return PROFILEANSWER_BACK;
        bool chosen;
        if (!accept)
            chosen = g_game.input.MenuSelect(player);
        else
            chosen = g_game.input.MenuAccept(player);
        if (!chosen)
            return PROFILEANSWER_NONE;
        int idx = cur;
        switch (m_mode) {
        // `idx` is the place in the list, from the top.
        case PROFILEBOX_YES_NO:
            switch (idx) {
            case ITEM_YES: return PROFILEANSWER_YES;
            case ITEM_NO:  return PROFILEANSWER_NO;
            }
            break;
        case PROFILEBOX_CONTINUE:
            if (idx == ITEM_CONTINUE)
                return PROFILEANSWER_CONTINUE;
            break;
        case PROFILEBOX_CONTINUE_RETRY:
            switch (idx) {
            case ITEM_CONTINUE: return PROFILEANSWER_CONTINUE;
            case ITEM_RETRY:    return PROFILEANSWER_RETRY;
            }
            break;
        case PROFILEBOX_LOAD_NEW:
            switch (idx) {
            case ITEM_LOAD: return PROFILEANSWER_LOAD;
            case ITEM_NEW:  return PROFILEANSWER_NEW;
            }
            break;
        case PROFILEBOX_PROFILE_MENU:
            switch (idx) {
            case ITEM_MENU_LOAD:     return PROFILEANSWER_LOAD;
            case ITEM_MENU_SAVE:     return PROFILEANSWER_SAVE;
            case ITEM_MENU_AUTOSAVE: return PROFILEANSWER_AUTOSAVE;
            case ITEM_MENU_NEW:      return PROFILEANSWER_MENU_NEW;
            }
            break;
        case PROFILEBOX_SAVE_SLOTS:
            if (m_items[idx].disabled)
                break;
            switch (idx) {
            case ITEM_SLOT_1: return PROFILEANSWER_SLOT_1;
            case ITEM_SLOT_2: return PROFILEANSWER_SLOT_2;
            case ITEM_SLOT_3: return PROFILEANSWER_SLOT_3;
            }
            break;
        }
        return PROFILEANSWER_NONE;
    }
    if (m_mode == PROFILEBOX_SAVE_SLOTS)
        ShowSaveSlot(cur);
    return PROFILEANSWER_NONE;
}

// FUNCTION: 0x000d1830
// Lays out the label of item `index`, centred on `x`; `flag` = it is the selected one: bigger, and its pulse starts.
// Must stay written out, though it is the body of MsgBoxItemLabel.
void CB3ProfileMessageBoxComponent::LayoutLabel(bool flag, int index, float x)
{
    float y = m_panel->pos.y + m_itemsTop + 15.0f;
    y += (float)index * 32.0f;
    int style = (flag != 0);
    if (m_showGreyed && m_items[index].disabled)
        style = 2;
    float height;
    if (flag) {
        m_pulseTime = 0.0f;
        height = 40.0f;
    } else {
        height = kThirty;
    }
    CFeSpriteDef *spr = m_labels[index];
    CVec2 pivot(0.5f, 0.5f);
    CVec2 anchor(x, y);
    spr->SetupFontText(height, g_graphicsManager.m_font, &anchor, &pivot, &(&g_frontEndShared.colour)[style], m_items[index].text, DrawFeMenuText);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->drawParam = -1.0f;
}

// FUNCTION: 0x000d1930
// Puts the bar, two arrows that point at the label from both sides, on the selected item; with `t` (0..1) the gap between
// them goes from the width of the screen to a little more than the label. Must stay written out, though it is the body of
// MsgBoxSelBar.
void CB3ProfileMessageBoxComponent::MoveBar(float t)
{
    CFeSpriteDef *sel = m_labels[m_list.pos];
    float gap = ((sel->size.x + krBarGapExtra) - krMenuTotalWidth) * t + krMenuTotalWidth;
    CVec2 pivot(0.0f, 0.5f);
    float y = m_panel->pos.y + m_itemsTop + 15.0f;
    y += (float)m_list.pos * 32.0f;
    CVec2 anchor(0.0f, y);
    ((CFeSpriteSetup *)m_bar)->SetupBar(&anchor, &pivot, krMenuTotalWidth, ((krMenuTotalWidth - gap) + krBarGapExtra * 0.5f) * 0.5f, gap, &g_frontEndShared.m_white);
}

static __forceinline void SetListPos(CFeListPos &list, int cur, int count)
{
    list.count = (unsigned short)count;
    list.pos = (unsigned short)cur;
}

// FUNCTION: 0x000d19f0 ?FillItems@CB3ProfileMessageBoxComponent@@QAEHI@Z
// Fills m_items for the box's mode: the button labels,
// or, for the list of save slots, one entry per slot. Returns the item count (0 when the
// box has only a text); the initial selection `sel` is clamped to the item count and stored in m_list.
// In the list of save slots the cursor starts on the newest save; damaged slots are greyed, on the first screen (loading) empty ones too,
// on the others (saving) empty ones that don't fit on the hard disk. The label must be formatted in every arm.
int CB3ProfileMessageBoxComponent::FillItems(unsigned sel)
{
    CONV_STACK_THIS();
    int count = 1;
    int cur = 0;
    int n;
    int i = 0;
    switch (m_mode) {
    case PROFILEBOX_YES_NO:
        count = 2;
        cur = 1;
        if (sel <= 1)
            cur = sel;
        m_items[0].text = g_textBank->strings[TEXT_YES];
        m_items[0].disabled = false;
        m_items[0].isNew = false;
        m_items[1].text = g_textBank->strings[TEXT_NO];
        m_items[1].disabled = false;
        m_items[1].isNew = false;
        break;
    case PROFILEBOX_CONTINUE:
        m_items[0].text = g_textBank->strings[TEXT_BOX_CONTINUE];
        m_items[0].disabled = false;
        m_items[0].isNew = false;
        break;
    case PROFILEBOX_CONTINUE_RETRY:
        count = 2;
        cur = 1;
        if (sel <= 1)
            cur = sel;
        m_items[0].text = g_textBank->strings[TEXT_BOX_CONTINUE];
        m_items[0].disabled = false;
        m_items[0].isNew = false;
        m_items[1].text = g_textBank->strings[TEXT_BOX_RETRY];
        m_items[1].disabled = false;
        m_items[1].isNew = false;
        break;
    // On the start-up screen "load" is greyed when there is no save.
    case PROFILEBOX_LOAD_NEW:
        count = 2;
        cur = 1;
        if (sel <= 1)
            cur = sel;
        if (g_frontEndShared.m_screen == &g_screenMgr.m_bootMemoryCard) {
            int saves = g_saveDevice.CountSaves(0);
            m_items[0].text = g_textBank->strings[TEXT_LOAD_PROFILE];
            m_items[0].disabled = !saves;
            m_items[0].isNew = false;
            if (!saves)
                cur = 1;
        } else {
            m_items[0].text = g_textBank->strings[TEXT_LOAD_PROFILE];
            m_items[0].disabled = false;
            m_items[0].isNew = false;
        }
        m_items[1].text = g_textBank->strings[TEXT_NEW_PROFILE];
        m_items[1].disabled = false;
        m_items[1].isNew = false;
        break;
    case PROFILEBOX_PROFILE_MENU:
        count = 4;
        cur = 3;
        if (sel <= 3)
            cur = sel;
        m_items[0].text = g_textBank->strings[TEXT_LOAD_PROFILE];
        m_items[0].disabled = false;
        m_items[0].isNew = false;
        m_items[1].text = g_textBank->strings[TEXT_SAVE_PROFILE];
        m_items[1].disabled = false;
        m_items[1].isNew = false;
        if (((const char *)&g_options)[0x3F])       // g_options.autosave; must stay a store per arm
            m_items[2].text = g_textBank->strings[TEXT_AUTOSAVE_ON];
        else
            m_items[2].text = g_textBank->strings[TEXT_AUTOSAVE_OFF];
        m_items[2].disabled = false;
        m_items[2].isNew = false;
        m_items[3].text = g_textBank->strings[TEXT_NEW_PROFILE];
        m_items[3].disabled = false;
        m_items[3].isNew = false;
        break;
    case PROFILEBOX_SAVE_SLOTS: {
        count = 3;
        cur = m_saveSlot = NewestSaveSlot();
        const SProfileRecord *profiles[kNumSaveSlots];
        if (g_frontEndShared.m_screen == &g_screenMgr.m_myBurnoutProfileLoad) {
            for (i = 0; i < kNumSaveSlots; i++) {
                CMenuItem &item = m_items[i];
                UTF16 *label = m_slotNames[i];
                bool greyed;
                SSaveSlot &slot = g_saveGame.m_slots[i];
                profiles[i] = &slot.profile;
                if (slot.profile.empty) {
                    greyed = true;
                    n = i + 1;
                    FormatInt(&n, label, g_textBank->strings[TEXT_PROFILE_NUMBER]);
                } else if (g_saveGame.Validate(i) == SLOTCHECK_DAMAGED) {
                    WStrCopy(label, g_textBank->strings[TEXT_UNUSABLE]);
                    greyed = true;
                } else {
                    greyed = slot.profile.empty != 0;
                    n = i + 1;
                    FormatInt(&n, label, g_textBank->strings[TEXT_PROFILE_NUMBER]);
                }
                item.text = label;
                item.disabled = greyed;
                item.isNew = false;
            }
        } else if (g_frontEndShared.m_screen == &g_screenMgr.m_myBurnoutProfileSave || g_frontEndShared.m_screen == &g_screenMgr.m_myBurnoutProfileCreateNew) {
            for (i = 0; i < kNumSaveSlots; i++) {
                SSaveSlot &slot = g_saveGame.m_slots[i];
                profiles[i] = &slot.profile;
                CMenuItem &item = m_items[i];
                UTF16 *label = m_slotNames[i];
                bool greyed = false;
                if (slot.profile.empty) {       // this arm must stay first
                    if (g_saveDevice.m_freeClusters < g_saveJob.m_clustersNeeded) {
                        WStrCopy(label, g_textBank->strings[TEXT_UNUSABLE]);
                        greyed = true;
                    } else {
                        int n = i + 1;
                        FormatInt(&n, label, g_textBank->strings[TEXT_PROFILE_NUMBER]);
                    }
                } else if (g_saveGame.Validate(i) == SLOTCHECK_DAMAGED) {
                    WStrCopy(label, g_textBank->strings[TEXT_UNUSABLE]);
                    greyed = true;
                } else {
                    greyed = slot.profile.empty != 0;
                    int n = i + 1;
                    FormatInt(&n, label, g_textBank->strings[TEXT_PROFILE_NUMBER]);
                }
                item.text = label;
                item.disabled = greyed;
                item.isNew = false;
            }
        }
        break;
    }
    }
    SetListPos(m_list, cur, count);
    return m_mode ? count : 0;
}

// FUNCTION: 0x000d1e10 ?PanelSize@CB3ProfileMessageBoxComponent@@QAE?AUCVec2@@PBGH@Z
// The size of the panel for `n` items: the text is laid out once to learn its height, and the place where the items begin
// is kept in m_itemsTop. ONLY-MATCHING: the parentheses, the split sums and `boxOff`.
CVec2 CB3ProfileMessageBoxComponent::PanelSize(const unsigned short *text, int n)
{
    CONV_STACK(n);
    CVec2 result;
    result.x = kUpperBoxSize.x;
    float y;
    unsigned long boxOff;               // must be declared here
    switch (m_mode) {
    // only the text
    case PROFILEBOX_TEXT: {
        CVec4 colour;
        colour.x = 0.0f; colour.y = 0.0f; colour.z = 0.0f; colour.w = 0.0f;
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos(0.0f, 0.0f);
        boxOff = 0x8C;
        m_text->SetupTextBox(krMessageTotalWidth, &pos, &pivot, (const CFrontEndShared *)&colour, text, &m_textParams, 3, 0);
        y = (krBoxInnerMargin * 2.0f) + Raw<CFeSpriteDef *>(boxOff)->size.y;
        m_itemsTop = y;
        break;
    }
    // only items: the selected one 40 high, the others 30 with a gap of 2
    case PROFILEBOX_PROFILE_MENU: {
        m_itemsTop = y = krBoxInnerMargin;     // must be one statement
        float others = (float)(n - 1);
        y += 40.0f;
        y += others * kThirty;
        y += others * 2.0f;
        break;
    }
    // the five lines of the statistics, then the items
    case PROFILEBOX_SAVE_SLOTS: {
        float itemsTop = (krBoxInnerMargin * 2.0f);
        itemsTop += 5 * kStatSize;
        float others = (float)(n - 1);
        y = krBoxInnerMargin + 40.0f;
        y += others * kThirty;
        y += others * 2.0f;
        y += itemsTop;
        m_itemsTop = itemsTop;
        break;
    }
    // the text, then the items
    default: {
        CVec4 colour;
        colour.x = 0.0f; colour.y = 0.0f; colour.z = 0.0f; colour.w = 0.0f;
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos(0.0f, 0.0f);
        m_text->SetupTextBox(krMessageTotalWidth, &pos, &pivot, (const CFrontEndShared *)&colour, text, &m_textParams, 3, 0);
        float itemsTop = (krBoxInnerMargin * 2.0f) + m_text->size.y;
        y = krBoxInnerMargin + 40.0f;
        y += (n - 1) * kThirty;
        y += 2.0f * (n - 1);
        y += itemsTop;
        m_itemsTop = itemsTop;
        break;
    }
    }
    result.y = y + 1.0f;
    return result;
}
void FormatThreeNumbers(const unsigned *a, UTF16 *dst, const UTF16 *fmt, const unsigned *b, const unsigned *c);
void FormatTwoNumbers(const unsigned *a, UTF16 *dst, const UTF16 *fmt, const unsigned *b);

struct CFeIconXform;
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);   // 0x001C3750
void FeGetCellTextSize(CVec2 *out, int unused, CFeStyledCell *cell);                                                              // 0x001C4750

struct SPlainVec2 { float x, y; };      // a CVec2 without the 8-byte alignment
struct SPlainVec4 { float x, y, z, w; };        // and a CVec4 without its alignment

// These three must stay wrappers: direct calls from ShowSaveSlot change the registers of WStrFormat and IntToWStr.
static __forceinline void FormatThreeNumbersW(const unsigned *a, UTF16 *dst, const UTF16 *fmt, const unsigned *b,
                                              const unsigned *c)
{
    FormatThreeNumbers(a, dst, fmt, b, c);
}

static __forceinline void FormatTwoNumbersW(const unsigned *a, UTF16 *dst, const UTF16 *fmt, const unsigned *b)
{
    FormatTwoNumbers(a, dst, fmt, b);
}

static __forceinline void MsgBoxDigits(UTF16 *p, unsigned n, UTF16 sep)
{
    IntToWStr(p, n, 1, sep);
}

// Inline copies of CFeSpritePool::Alloc (0x1C6850), CFeSpriteSetup::SetupPanelEx (0xFAD30) and CB3TableComponent::Prepare
// (0xED090) for ShowSaveSlot. The layer must be passed as a pointer.
static __forceinline CFeSpriteDef *AllocInline(int parent, CFeHeapLayer *layer)
{
    CFeBlock *block = MsgBoxMoveBlock(&layer->blocks);
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    spr->node = (CGt2dFrame *)parent;
    return spr;
}

static __forceinline void SetupPanelExInline(CFeSpriteSetup *p, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                                             int flags, int wideFrame)
{
    CVec2 *inv = &p->invSize;           // +0x20..+0x2C must go through one pointer
    *inv = CVec2(1.0f / size->x, 1.0f / size->y);
    ((int *)inv)[2] = flags;            // drawData
    ((int *)inv)[3] = wideFrame;        // drawParam
    p->pos = *anchor - *pivot * *size;
    p->size = *size;
    p->colour = g_frontEndShared.m_white;
    p->draw = DrawFePanelEx;
}

static __forceinline void PrepareTableInline(CB3TableComponent &t, bool panel, const CVec2 *anchor, const CVec2 *pivot,
                                             const CVec2 *size, const void *data, bool panelFitsText)
{
    t.m_active = true;
    t.m_0B = false;
    t.m_flags = panel ? CB3TableComponent::PANEL : 0;
    if (panelFitsText)
        t.m_flags |= CB3TableComponent::PANEL_FITS_TEXT;
    t.m_headingPanel = 0;
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    CFeSpriteDef *text = AllocInline(root, g_frontEndShared.m_spritePool.m_layers + t.m_layer + 1);
    t.m_text = text;
    text->SetupGrid(data, anchor, &g_frontEndShared.m_black, pivot, size);
    if (t.m_flags & CB3TableComponent::PANEL) {
        CFeSpriteSetup *back = (CFeSpriteSetup *)AllocInline(root, g_frontEndShared.m_spritePool.m_layers + t.m_layer);
        t.m_panel = back;
        if (t.m_flags & CB3TableComponent::PANEL_FITS_TEXT)
            SetupPanelExInline(back, anchor, pivot, &t.m_text->size, FEPANEL_SMALL_BOX, 0);
        else
            SetupPanelExInline(back, anchor, pivot, size, FEPANEL_SMALL_BOX, 0);
    }
}

// FUNCTION: 0x000d2020
// Shows save slot `pos` above the list: for an empty or damaged slot, or one there is no room for, just a line that says so
// (texts "Empty", "Unusable Burnout 3 Profile", "Not enough free blocks to save new profile"); otherwise the profile's
// name, date of save, playing time, events unlocked and gold medals, in a table (g_widgetMgr.m_table).
void CB3ProfileMessageBoxComponent::ShowSaveSlot(int pos)
{
    SPlainVec4 hidden = { 0.0f, 0.0f, 0.0f, 0.0f };
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    // `rec` must be set after the call above (0xD206A)
    CVec4 selected;
    selected.v = g_frontEndShared.m_selected.v;
    SProfileRecord *rec = &g_saveGame.m_slots[pos].profile;
#define D2020_CENTRE_Y (m_itemsTop * 0.5f + m_panel->pos.y)

    // The line of text in the box. Must stay a macro, and the pairs must not be CVec2.
#define D2020_MESSAGE(fade, id)                                                                                    \
    do {                                                                                                           \
        SPlainVec2 pivot = { 0.5f, 0.5f };                                                                         \
        SPlainVec2 at = { 320.0f, D2020_CENTRE_Y };                                                                \
        m_text->SetupTextBox(krMessageTotalWidth, (const CVec2 *)&at, (const CVec2 *)&pivot, (fade),   \
                                                g_textBank->strings[id], &m_textParams, 3, 0);                \
    } while (0)
    if (g_frontEndShared.m_screen == &g_screenMgr.m_myBurnoutProfileLoad) {
        if (rec->empty) {
            D2020_MESSAGE(&g_frontEndShared, TEXT_EMPTY_SLOT);
            return;
        }
        if (g_saveGame.Validate(pos) == SLOTCHECK_DAMAGED) {
            D2020_MESSAGE(&g_frontEndShared, TEXT_UNUSABLE_PROFILE);
            return;
        }
    } else if (g_frontEndShared.m_screen == &g_screenMgr.m_myBurnoutProfileSave || g_frontEndShared.m_screen == &g_screenMgr.m_myBurnoutProfileCreateNew) {
        if (rec->empty) {
            if (g_saveDevice.m_freeClusters < g_saveJob.m_clustersNeeded)
                D2020_MESSAGE(&g_frontEndShared, TEXT_NO_ROOM_FOR_PROFILE);
            else
                D2020_MESSAGE(&g_frontEndShared, TEXT_EMPTY_SLOT);
            return;
        }
        if (g_saveGame.Validate(pos) == SLOTCHECK_DAMAGED) {
            D2020_MESSAGE(&g_frontEndShared, TEXT_UNUSABLE_PROFILE);
            return;
        }
    }

    // Statistics: the message line is made invisible (all its colours are 0), then comes the table.
    D2020_MESSAGE((const CFrontEndShared *)&hidden, TEXT_EMPTY_SLOT);
    m_grid.rowMetrics = m_rowMetrics;
    m_grid.colMetrics = m_colMetrics;
    m_grid.cells = m_gridCells[0];
    m_grid.textBuffer = m_textBuffer;
    m_grid.maxSize = CVec2(-1.0f, -1.0f);
    m_grid.rows = 5;
    m_grid.cols = 2;

    CDateTime date;
    unsigned stamp = rec->timestamp;
    // ONLY-MATCHING: two equal choices
    date.FromSeconds(stamp ? stamp : stamp);
    date.ToLocalTime();

    float rowHeight = (float)kStatSize;
    // The {gap, size, flexible} of each row and column. The loops must walk a pointer to `size`.
    float *line = &m_rowMetrics[0].size;
    for (int n = 5; n > 0; n--) {
        line[-1] = 0.0f;
        line[0] = rowHeight;
        *(char *)&line[1] = 0;
        line += 3;
    }
    float *column = &m_colMetrics[0].size;
    for (int m = 0; m < 2; m++) {
        column[-1] = 0.0f;
        column[0] = 200.0f;
        *(char *)&column[1] = 0;
        column += 3;
    }

    m_labelTexts[0] = g_textBank->strings[TEXT_PROFILE_NAME];
    m_labelTexts[1] = g_textBank->strings[TEXT_PROFILE_DATE];
    m_labelTexts[2] = g_textBank->strings[TEXT_PROFILE_PLAYING_TIME];
    m_labelTexts[3] = g_textBank->strings[TEXT_STAT_EVENTS_UNLOCKED];
    m_labelTexts[4] = g_textBank->strings[TEXT_PROFILE_GOLD_MEDALS];

    // Name; date of save as month/day/year.
    m_valueTexts[0] = rec->name;
    unsigned month = date.m_month;
    unsigned day = date.m_day;
    unsigned year = date.m_year;
    UTF16 *dateText = m_dateText;
    FormatThreeNumbersW(&month, dateText, g_textBank->strings[TEXT_DATE_FORMAT], &day, &year);
    m_valueTexts[1] = dateText;

    // Playing time as hours and minutes, singular or plural. Must stay one call per form.
    unsigned seconds = (unsigned)rec->playTime;
    unsigned hours = seconds / 3600;
    unsigned minutes = (seconds % 3600) / 60;
    UTF16 *timeText = m_timeText;
    if (hours == 1) {
        if (minutes == 1)
            FormatTwoNumbersW(&hours, timeText, g_textBank->strings[TEXT_HOUR_MIN], &minutes);
        else
            FormatTwoNumbersW(&hours, timeText, g_textBank->strings[TEXT_HOUR_MINS], &minutes);
    } else {
        if (minutes == 1)
            FormatTwoNumbersW(&hours, timeText, g_textBank->strings[TEXT_HOURS_MIN], &minutes);
        else
            FormatTwoNumbersW(&hours, timeText, g_textBank->strings[TEXT_HOURS_MINS], &minutes);
    }
    m_valueTexts[2] = timeText;

    // Events unlocked and gold medals come from the live tables of the applied profile.
    ApplyProfile(rec);
    int events = g_calculatedData.NumAllEventsUnlocked();
    UTF16 *out = m_eventsText;
    if (events < 0) {
        events = -events;
        *out++ = g_minusSign;
    }
    MsgBoxDigits(out, events, g_thousandSep);
    m_valueTexts[3] = m_eventsText;
    int medals = g_calculatedData.m_numGold;
    out = m_medalsText;
    if (medals < 0) {
        medals = -medals;
        *out++ = g_minusSign;
    }
    MsgBoxDigits(out, medals, 0);          // the game passes 0 here (no thousands separator for the medal count)
    m_valueTexts[4] = m_medalsText;

    // Five label/value cell pairs and their draw records. The colours must be written through
    // pointers.
    for (int i = 0; i < 5; i++) {
        m_cells[0][i].pivot = kStatLabelPivot;
        CVec4 *labelColour = &m_cells[0][i].colour;
        labelColour->v = selected.v;
        m_cells[0][i].text = m_labelTexts[i];
        m_cells[0][i].height = 24.0f;
        m_cells[0][i].font = g_graphicsManager.m_font;
        m_cells[0][i].style = 0;
        m_cells[1][i].pivot = kStatValuePivot;
        CVec4 *valueColour = &m_cells[1][i].colour;
        valueColour->v = selected.v;
        m_cells[1][i].text = m_valueTexts[i];
        m_cells[1][i].height = 24.0f;
        m_cells[1][i].font = g_graphicsManager.m_font;
        m_cells[1][i].style = 0;
        m_gridCells[i][0].draw = (void *)DrawFeCellFitB;
        m_gridCells[i][0].measure = (void *)FeGetCellTextSize;
        m_gridCells[i][0].data = &m_cells[0][i];
        m_gridCells[i][1].draw = (void *)DrawFeCellFitB;
        m_gridCells[i][1].measure = (void *)FeGetCellTextSize;
        m_gridCells[i][1].data = &m_cells[1][i];
    }

    // The table: 400 x (5 rows), centred in the room above the items. It gets no panel of its own.
    SPlainVec2 size = { 400.0f, (float)(kStatSize * 5) };
    SPlainVec2 pivot = { 0.5f, 0.5f };
    SPlainVec2 anchor = { 320.0f, D2020_CENTRE_Y };
    PrepareTableInline(g_widgetMgr.m_table, false, (const CVec2 *)&anchor, (const CVec2 *)&pivot, (const CVec2 *)&size,
                       &m_grid, true);
    g_widgetMgr.m_table.FitToText();
}

// The later of two used slots, the lower one on a tie.
static __forceinline int NewerSlot(const unsigned *stamp, int a, int b)
{
    if (stamp[b] > stamp[a])
        return b;
    return a;
}

// FUNCTION: 0x000d29c0 ?NewestSaveSlot@@
// Which of the three save slots holds the newest profile; on a tie the lower one, 0 when none is in use.
// Every arm must return its own result.
int NewestSaveSlot()
{
    bool     empty[kNumSaveSlots];
    unsigned stamp[kNumSaveSlots];
    for (int i = 0; i < kNumSaveSlots; i++) {
        empty[i] = !!g_saveGame.m_slots[i].profile.empty;
        stamp[i] = g_saveGame.m_slots[i].profile.timestamp;
    }
    if (empty[0]) {
        if (empty[1]) {
            if (empty[2])
                return 0;
            return 2;
        }
        if (empty[2])
            return 1;
        return stamp[2] > stamp[1] ? 2 : 1;
    }
    if (empty[1]) {
        if (empty[2])
            return 0;
        return stamp[0] < stamp[2] ? 2 : 0;
    }
    if (empty[2])
        return NewerSlot(stamp, 0, 1);
    if (stamp[2] > stamp[1])
        return stamp[0] < stamp[2] ? 2 : 0;
    return NewerSlot(stamp, 0, 1);
}

// FUNCTION: 0x000d2a90 ?FormatThreeNumbers@@
void FormatThreeNumbers(const unsigned *a, UTF16 *dst, const UTF16 *fmt, const unsigned *b,
                        const unsigned *c)
{
    SWStrArg sa(*a);
    SWStrArg sb(*b);
    SWStrArg sc(*c);
    WStrFormat(dst, fmt, sa.Get(), sb.Get(), sc.Get(), 0);
}

// FUNCTION: 0x000d2b90 ?FormatTwoNumbers@@
void FormatTwoNumbers(const unsigned *a, UTF16 *dst, const UTF16 *fmt, const unsigned *b)
{
    SWStrArg sa(*a);
    SWStrArg sb(*b);
    WStrFormat(dst, fmt, sa.Get(), sb.Get(), 0, 0);
}
#undef D2020_CENTRE_Y

#include "core/startvalue.h"
#include "core/vec2init.h"
