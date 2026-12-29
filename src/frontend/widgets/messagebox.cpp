// The message box of the menus (g_widgetMgr+0xE70): a panel with a text and none, one or two answers under it (Yes / No,
// OK, ...). MSGBOX_LANGUAGES is the choice of language: three rows of icons in place of the answers.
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

const float krPromptScale = 0.6f;

#include "core/consts/layout.h"
#include "core/inobject.h"
#include "core/rdataconst.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "frontend/barsprites.h"
#include "game/b3game.h"
#include "core/conv.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
const float krLabelInset    = 16.0f;
const float krLabelTextSize = 30.0f;
const float krIconGap       = 2.0f;
const float krLanguageIconGap        = 10.0f;
const float krSlideShare    = 0.9f;
const float krSlideDistance = 320.0f;
const float krHalfWay       = 0.5f;

const CVec2 kPromptBox[3] = { CVec2(64.0f, 112.0f), CVec2(513.0f, 241.0f), CVec2(320.0f, 240.0f) }; // 0x004077A0 position, size and text of the first layout (of the last only x is read)
const CVec2 kTallPromptBox[3] = { CVec2(64.0f, 80.0f), CVec2(513.0f, 321.0f), CVec2(320.0f, 240.0f) }; // 0x004077B8 the same for a text that needs more room
const float krMessageTotalWidth = kPromptBox[1].x - 32.0f;              // 0x00570C64 481
const CVec2 kBarBorder(4.0f, 4.0f);                                     // 0x004077D0
const CVec2 kPromptIconSize(42.0f, 32.0f);                              // 0x004077D8
const float krRowLength = 1.0f - krSlideShare;                          // 0x00570D04 0.1: the share of the opening in which one answer slides
const float krInvItemWindow = 1.0f / krRowLength;                       // 0x00570CD4 10
const float krPromptRatio = krPromptScale;                              // 0x00570CC4 0.6
const float krBarExtraWidthInPixels = krPromptRatio * 40.0f + kBarBorder.x; // 0x00570C8C 28

// Never called: it only keeps constants in the file that the game's file has too. Several of them stand as plain numbers
// in the code below and must stay so.
inline float UnplacedConstants304(float r) { return r * krLabelInset + r * krLabelTextSize + r * krIconGap + r * krSlideDistance + r * krHalfWay + r * krMenuGapX + r * krPopupWidth; }

// The texts of the answers, and the two answers of each kind of box (15 = none).
int g_buttonTextIds[15] = { TEXT_BOX_OK, TEXT_BOX_CANCEL, TEXT_BOX_RETRY, TEXT_CONTINUE, TEXT_BOX_YES, TEXT_BOX_NO, TEXT_NONE, TEXT_NONE, TEXT_NONE, TEXT_NONE, 0, 0, 0, 0, 0 }; // 0x003EBC5C
CPromptButtons g_promptButtons[10] = {                   // 0x003EBC98
    { 15, 15 }, { 15, 15 }, { 0, 15 }, { 1, 15 }, { 0, 1 }, { 2, 1 }, { 2, 3 }, { 4, 5 }, { 15, 15 }, { 13, 14 },
};
// Date and playing-time formats; nothing reads them.
wchar_t g_formatDate[] = L"%1/%2/%3";                    // 0x003EBCE8
wchar_t g_formatHourMin[] = L"%1 Hour %2 Min";           // 0x003EBCFC
wchar_t g_formatHourMins[] = L"%1 Hour %2 Mins";         // 0x003EBD1C
wchar_t g_formatHoursMin[] = L"%1 Hours %2 Min";         // 0x003EBD3C
wchar_t g_formatHoursMins[] = L"%1 Hours %2 Mins";       // 0x003EBD5C
wchar_t g_textMedalsAwarded[] = L"Medals Awarded";       // 0x003EBD80
extern UTF16 g_noTimeText[];
UTF16 g_noTimeText[2] = { '-', 0 };                          // 0x003EBDA0 a time that is not there (postevent.cpp)

// FUNCTION: 0x000cbde0
// Opens the box of kind `prompt` with `text` and the usual texts for its answers.
void CB3MessageBoxComponent::SetPrompt(int prompt, const unsigned short *text, int answer, bool keepPrompts)
{
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[prompt].first <= 9)
        button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[prompt].first]];
    if (g_promptButtons[prompt].second <= 9)
        button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[prompt].second]];
    SetPromptTexts(prompt, text, button1, button2, answer, keepPrompts);
}

// FUNCTION: 0x000cbe40 ?SetPromptTexts@CB3MessageBoxComponent@@QAE_NHPBG00H_N@Z
// Opens the box: lays panel, text and answers out (a second time in the taller panel when the text runs into them), and
// changes the button prompts at the bottom of the screen to those of the box; what they showed is kept for the close.
// `answer` (ANSWER_) is under the cursor at first. With `keepPrompts` the button prompts are left alone. The order of the
// stores must stay.
bool CB3MessageBoxComponent::SetPromptTexts(int prompt, const unsigned short *text,
                                   const unsigned short *button1, const unsigned short *button2,
                                   int answer, bool keepPrompts)
{
    CONV_STACK(prompt);
    CONV_STACK(text);
    CONV_STACK(button1);
    CONV_STACK(button2);
    CONV_STACK(answer);
    m_active = true;
    m_0B = false;
    m_keepPrompts = keepPrompts;
    int tex = g_frontEndShared.m_spritePool.m_rootNode;
    m_mode = (char)prompt;
    m_panel = g_frontEndShared.m_spritePool.Alloc(tex, m_layer);
    m_text = g_frontEndShared.m_spritePool.Alloc(tex, m_layer + 1);
    CVec4 aligned16;                    // ONLY-MATCHING: never read, gives the frame its alignment
    aligned16.v = _mm_setzero_ps();
    CVec2 zero(0.0f, 0.0f);
    CVec2 *offset = &m_textParams.offset;   // must go through a pointer
    *offset = zero;
    m_textParams.font = g_graphicsManager.m_font;
    m_textParams.firstLine = -1;
    m_textParams.lastLine = -1;
    m_textParams.lineGap = 1.0f;
    m_textParams.size = kThirty;
    // each must go through its own pointer
    CFeSpriteDef **labels = m_labels;
    labels[0] = 0;
    labels[1] = 0;
    CFeSpriteDef **icons = m_icons;
    icons[0] = 0;
    icons[1] = 0;
    icons[2] = 0;
    m_bar = 0;
    m_tall = false;
    LayoutPrompt(&kPromptBox[0].x, &kPromptBox[1].x, &kPromptBox[2].x, text, button1,
                 button2, answer);
    CFeSpriteDef *panel = m_panel;
    CFeSpriteDef *textBox = m_text;
    // the text box is above the panel, or reaches below the first answer or, without answers, below the panel
    if (panel->pos.y > textBox->pos.y ||
        (m_labels[0] && textBox->size.y + textBox->pos.y > m_labels[0]->pos.y) ||
        (!m_labels[0] && textBox->size.y + textBox->pos.y > panel->size.y + panel->pos.y)) {
        m_tall = true;
        LayoutPrompt(&kTallPromptBox[0].x, &kTallPromptBox[1].x, &kTallPromptBox[2].x, text, button1,
                     button2, answer);
    }
    int rows;
    char mode = m_mode;
    if (mode == MSGBOX_LANGUAGES)
        rows = 3;
    else if (g_promptButtons[mode].first != ANSWER_NONE)
        rows = m_list.count;
    else
        rows = 0;
    // the button prompts: "select" when there is something to choose, and up / down when there is more than one
    if (!m_keepPrompts) {
        CB3PromptsComponent &prompts = g_widgetMgr.m_prompts;
        CFeWidget *promptsBase = &prompts;
        // The choice by `rows` must be written out in both arms.
        if (prompts.m_active) {
            m_oldPrompts = prompts.m_prompts;
            m_oldArrows = prompts.m_dpadArrows;
            if (rows > 1) {
                if (prompts.m_active)
                    promptsBase->Release();
                prompts.Prepare(HINT_CHANGE | HINT_SELECT, PADARROW_UP_DOWN);
            } else if (rows == 1) {
                if (prompts.m_active)
                    promptsBase->Release();
                prompts.Prepare(HINT_SELECT, 0);
            } else {
                if (prompts.m_active)
                    promptsBase->Release();
                prompts.Prepare(0, 0);
            }
        } else {
            m_oldPrompts = 0;
            m_oldArrows = 0;
            if (rows > 1)
                prompts.Prepare(HINT_CHANGE | HINT_SELECT, PADARROW_UP_DOWN);
            else if (rows == 1)
                prompts.Prepare(HINT_SELECT, 0);
            else
                prompts.Prepare(0, 0);
        }
    }
    return true;
}

#define g_promptIconTex IN_OBJECT(g_carSlots, 0x5d4, CTexture *(*)[])  // 0x004645EC (one texture per row)

void DrawFeMenuText(CFeSpriteDef *spr, void *ctx);      // 0x000F29B0

static __forceinline void SetPromptRow(CMenuItem *row, const unsigned short *text)
{
    row->text = text;
    row->disabled = false;
    row->isNew = false;
}

// FUNCTION: 0x000cc080 ?LayoutPrompt@CB3MessageBoxComponent@@QAEXPBM00PBG11H@Z
// Lays the box out: the panel, the answers (for the choice of language the icons) in a column at its lower edge, and the text
// in the middle of the room above them. `corner` and `size` are those of the panel, `textPlace` the middle of the text, of
// which only x counts; each is {x, y}.
void CB3MessageBoxComponent::LayoutPrompt(const float *corner, const float *size, const float *textPlace,
                                 const unsigned short *text, const unsigned short *button1,
                                 const unsigned short *button2, int answer)
{
    CONV_STACK(corner);
    CONV_STACK(size);
    CONV_STACK(textPlace);
    CONV_STACK(text);
    CONV_STACK(button1);
    CONV_STACK(button2);
    CONV_STACK(answer);
    int tex = g_frontEndShared.m_spritePool.m_rootNode;
    int panelFlags = FEPANEL_BOX;
    if (m_mode != MSGBOX_TEXT_USUAL_PANEL && !m_keepPrompts)
        panelFlags = FEPANEL_BOX | FEPANEL_OTHER_TEX;
    CVec2 zero(0.0f, 0.0f);
    ((CFeSpriteSetup *)m_panel)->SetupPanelEx((const CVec2 *)corner, &zero, (const CVec2 *)size, panelFlags, 0);
    // the answers; the cursor starts on `answer`
    if (g_promptButtons[m_mode].first != ANSWER_NONE)
        SetPromptRow(&m_rows[0], button1);
    if (g_promptButtons[m_mode].second != ANSWER_NONE) {
        SetPromptRow(&m_rows[1], button2);
        if (answer == g_promptButtons[m_mode].second) {
            m_list.count = 2;
            m_list.pos = 1;
        } else {
            m_list.count = 2;
            m_list.pos = 0;
        }
    } else {
        m_list.count = 1;
        m_list.pos = 0;
    }
    m_shownRow = -1;
    {
        float *pulse = &m_pulseTime;        // must go through a pointer
        *pulse = -1.0f;
    }
    // ONLY-MATCHING: volatile
    float top = *(MATCH_VOLATILE const float *)&corner[1] + size[1];   // the lower edge of the panel
    char mode = m_mode;
    m_top = top;
    int rows;
    if (g_promptButtons[mode].first != ANSWER_NONE)
        rows = m_list.count;
    else
        rows = 0;
    // a sprite for each answer; the first stands so high that the middle of the last one is about 32 above the lower edge of the panel
    float extra;                        // the height of an answer
    if (mode == MSGBOX_LANGUAGES) {
        rows = 3;
        if (answer >= ANSWER_FIRST_LANGUAGE && answer <= 9)
            m_list.pos = (unsigned short)(answer - ANSWER_FIRST_LANGUAGE);
        else
            m_list.pos = 0;
        {
            unsigned short *count = &m_list.count;
            *count = (unsigned short)rows;
        }
        float iconH = kPromptIconSize.y;
        extra = iconH;
        m_top = m_top - 32.0f - (krLanguageIconGap + kPromptIconSize.y) * 2.0f;
        for (int i = 0; i < 3; i++) {
            if (!m_icons[i])
                m_icons[i] = g_frontEndShared.m_spritePool.Alloc(tex, m_layer + 1);
            PlaceIcon(i, 320.0f, false);
        }
    } else {
        extra = kThirty;
        m_top = m_top - 32.0f - ((float)rows - 1.0f) * 32.0f;
        for (int i = 0; i < rows; i++) {
            if (!m_labels[i])
                m_labels[i] = g_frontEndShared.m_spritePool.Alloc(tex, m_layer + 1);
            float rowY;
            if (m_mode == MSGBOX_LANGUAGES)
                rowY = (float)i * krMenuGapY;
            else
                rowY = (kPromptIconSize.y + 2.0f) * (float)i;
            CVec4 pts;                  // {pivot, position}; must be one variable
            pts.x = 0.5f;
            pts.y = 0.5f;
            pts.z = 320.0f;
            pts.w = rowY + m_top;
            CVec2 *pivot = (CVec2 *)&pts.x;
            CVec2 *rowPos = (CVec2 *)&pts.z;
            CFeSpriteDef *spr = m_labels[i];
            spr->SetupFontText(kThirty, g_graphicsManager.m_font, rowPos, pivot, &g_frontEndShared.colour, m_rows[i].text, DrawFeMenuText);
            CVec2 ts(1.0f / spr->size.x, 1.0f / spr->size.y);
            spr->textScale = *(CFeTextScale *)&ts;
            spr->drawParam = -1.0f;
        }
    }
    if (m_mode == MSGBOX_TEXT || m_mode == MSGBOX_TEXT_USUAL_PANEL)
        extra = 0.0f;
    // the bar behind the answer under the cursor, then the text in the room that is left
    m_bar = 0;
    if (rows > 0) {
        m_bar =g_frontEndShared.m_spritePool.Alloc(tex, m_layer + 1);
        MoveBar(0.0f);
    }
    CVec4 title;                        // {position, pivot}; must be one variable
    title.z = 0.5f;
    title.w = 0.5f;
    title.x = textPlace[0];
    title.y = (m_top - extra * 0.5f - corner[1]) * 0.5f + corner[1];
    m_text->SetupTextBox(krMessageTotalWidth, (CVec2 *)&title.x, (CVec2 *)&title.z, &g_frontEndShared, text,
                         &m_textParams, 0x67, 0);
}

// The sounds of a choice and of a move of the cursor. Must stay wrappers: direct calls from UpdateFrame change the registers of
// FindSound (0x1C9E50).
static __forceinline void RowSelectCue()
{
    g_sfx.PlaySelect();
}
static __forceinline void RowMoveCue()
{
    g_sfx.PlayVertical();
}

// The pulse of the label under the cursor: `timer` counts up to 0.4 s; -1 switches it off.
static __forceinline float HoldFlash(float timer)
{
    return timer < 0.4f ? timer * krInvFontScaleY : -1.0f;
}

// What is left (1..0) of a row's slide at clamped time c, for a window that opens at `start`.
static __forceinline float RowSlideLeft(float c, float start)
{
    float done = (c - start) * krInvItemWindow;
    return 1.0f - done;
}

#define ROW_SPRITE(i) (m_mode == MSGBOX_LANGUAGES ? m_icons[i] : m_labels[i])

// FUNCTION: 0x000cc440 ?UpdateFrame@CB3MessageBoxComponent@@UAEXH@Z
// Moves the box on by one frame: while the menu opens the answers slide in one after another, while it closes
// they fade and the chosen one flashes, and in between the bar follows the cursor and the answer under it pulses.
// The mode must be read anew at every use, and the order of the cases must stay.
void CB3MessageBoxComponent::UpdateFrame(int arg)
{
    CVec2 tmp;          // must be one variable for the function
    int rowCount = 0;
    if (g_promptButtons[m_mode].first != ANSWER_NONE)
        rowCount = m_list.count;
    else if (m_mode == MSGBOX_LANGUAGES)
        rowCount = 3;
    if (rowCount == 0)
        return;
    switch (g_frontEndShared.m_phase) {
    case CFrontEndShared::PHASE_FADE_IN: {
        float step = 0.9f / (float)rowCount;
        float t = g_frontEndShared.m_progress;
        for (int i = 0; i < rowCount; i++) {
            float start = (float)i * step;
            float c = ClampF(t, start, krRowLength + start);
            float left = RowSlideLeft(c, start);
            CFeSpriteDef *row = ROW_SPRITE(i);
            tmp = row->pos;
            tmp.x = 320.0f - left * 320.0f - row->size.x * 0.5f;
            row->pos = tmp;
        }
        MoveBar(t);
        return;
    }
    case CFrontEndShared::PHASE_SHOWN: {
        // the cursor has moved: the old answer goes back to its plain look, the new one gets the bar
        if ((int)m_list.pos != m_shownRow) {
            int oldRow = m_shownRow;
            if (oldRow < 0) {
                for (int i = 0; i < rowCount; i++) {
                    CFeSpriteDef *row = ROW_SPRITE(i);
                    tmp = row->pos;
                    tmp.x = 320.0f - row->size.x * 0.5f;
                    row->pos = tmp;
                }
            } else if (m_mode == MSGBOX_LANGUAGES) {
                PlaceIcon(oldRow, 320.0f, false);
            } else {
                PlaceLabel(oldRow, 320.0f, false);
            }
            RowMoveCue();
            m_shownRow = m_list.pos;
            if (m_mode == MSGBOX_LANGUAGES)
                PlaceIcon(m_shownRow, 320.0f, true);
            else
                PlaceLabel(m_shownRow, 320.0f, true);
            MoveBar(1.0f);
        }
        if (m_pulseTime < 0.0f)
            return;
        if (m_mode == MSGBOX_LANGUAGES)
            return;
        // The pulse timer must be stepped as the second half of a pair.
        CVec2 *pulse = (CVec2 *)&m_pad58;
        pulse->y = *(float *)&arg + pulse->y;
        m_labels[m_shownRow]->drawParam = HoldFlash(pulse->y);
        return;
    }
    case CFrontEndShared::PHASE_FORWARD:
    case CFrontEndShared::PHASE_BACK: {
        float left = g_frontEndShared.m_progress;
        int chosen = g_frontEndShared.m_phase == CFrontEndShared::PHASE_FORWARD ? (int)m_list.pos : -1;
        if (m_shownRow >= 0) {
            m_shownRow = -1;
            RowSelectCue();
            for (int i = 0; i < rowCount; i++) {
                if (m_mode == MSGBOX_LANGUAGES) {
                    // PlaceIcon does not read its last argument, but both calls must stay
                    if (i == chosen)
                        PlaceIcon(i, 320.0f, true);
                    else
                        PlaceIcon(i, 320.0f, false);
                } else if (i == chosen) {
                    PlaceLabel(i, 320.0f, true);
                    m_labels[i]->drawParam = -1.0f;
                } else {
                    PlaceLabel(i, 320.0f, false);
                }
            }
        }
        // the others fade in the second half of the way out
        float alpha, flash;
        if (left < 0.5f) {
            alpha = left * 2.0f;
            flash = 1.0f - alpha;
        } else {
            flash = -1.0f;
            alpha = 1.0f;
        }
        for (int i = 0; i < rowCount; i++) {
            if (i == chosen) {
                if (m_mode != MSGBOX_LANGUAGES) {
                    // the flash value drawParam, which must be reached from +0x20
                    float *drawData = (float *)&m_labels[i]->invSize;
                    if (flash < 0.0f)
                        drawData[3] = -1.0f;
                    else
                        drawData[3] = flash + 2.0f;
                }
            } else if (m_mode == MSGBOX_LANGUAGES) {
                CVec4 *colour = &m_icons[i]->colour;
                CVec4 col = *colour;
                col.w = alpha;
                *colour = col;
            } else {
                CVec4 *colour = &m_labels[i]->colour;
                CVec4 col = *colour;
                col.w = alpha;
                *colour = col;
            }
        }
        MoveBar(left);
        return;
    }
    }
}

// CB3PromptsComponent::SetPrompts (0xD5DA0), inline: shows other button prompts.
static __forceinline void ReopenPrompts(CB3PromptsComponent *w, unsigned __int64 flags, int c)
{
    if (w->m_active)
        ((CFeWidget *)w)->Release();
    w->Prepare(flags, c);
}

// CFeSpritePool::FreeInline for DoRelease, with the null passed in (`nil` is always 0).
static __forceinline void FreePromptSprite(CFeSpritePool &dict, void *mem, int layer, int nil)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &dict.m_layers[layer].blocks;
    if ((int)block->next != nil)
        block->next->prev = block->prev;
    if ((int)block->prev != nil) {
        block->prev->next = block->next;
        block->prev = (CFeBlock *)nil;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    if ((int)block->next != nil)
        block->next->prev = block;
    list->heap->freeList = block;
}

// FUNCTION: 0x000ccc90 ?DoRelease@CB3MessageBoxComponent@@QAEXXZ
// Slot 1 (Release): closes the box: frees its sprites and gives the button prompts back what they showed before.
void CB3MessageBoxComponent::DoRelease()
{
    m_active = false;
    g_frontEndShared.m_spritePool.Free(m_layer, m_panel);
    g_frontEndShared.m_spritePool.Free(m_layer + 1, m_text);
    int nil;                                // always 0
    memset(&nil, 0, sizeof(nil));           // ONLY-MATCHING: a zero the compiler does not see as a constant
    if ((int)m_bar != nil) {
        g_frontEndShared.m_spritePool.Free(m_layer + 1, m_bar);
        m_bar = (CFeSpriteDef *)nil;
    }
    // ONLY-MATCHING: equal arms, here and in the next loop
    for (int i = 0; i < 2; i++) {
        if ((int)((int)this > 0 ? m_labels[i] : m_labels[i]) != nil) {
            FreePromptSprite(g_frontEndShared.m_spritePool, m_labels[i], m_layer + 1, nil);
            m_labels[i] = (CFeSpriteDef *)nil;
        }
    }
    for (int j = 0; j < 3; j++) {
        if ((int)((int)this > 0 ? m_icons[j] : m_icons[j]) != nil) {
            FreePromptSprite(g_frontEndShared.m_spritePool, m_icons[j], m_layer + 1, nil);
            m_icons[j] = (CFeSpriteDef *)nil;
        }
    }
    m_panel = (CFeSpriteDef *)nil;
    m_text = (CFeSpriteDef *)nil;
    if (!m_keepPrompts && g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN) {
        CB3PromptsComponent &prompts = g_widgetMgr.m_prompts;
        if (m_oldPrompts == 0 && m_oldArrows == nil) {
            if (prompts.m_active)
                prompts.CB3PromptsComponent::Release();
        } else {
            ReopenPrompts(&prompts, m_oldPrompts, m_oldArrows);
        }
    }
}

// FUNCTION: 0x000ccf00
// Places answer `index` around x: 40 high in the second colour when it is `underCursor`, else 30.
void CB3MessageBoxComponent::PlaceLabel(int index, float x, bool underCursor)
{
    float y;
    if (m_mode == MSGBOX_LANGUAGES)
        y = (float)index * 40.0f + m_top;
    else
        y = (kPromptIconSize.y + 2.0f) * (float)index + m_top;
    float height;
    int colour;                         // from g_frontEndShared.colour on
    if (underCursor) {
        colour = 1;
        m_pulseTime = 0.0f;
        height = 40.0f;
    } else {
        height = kThirty;
        colour = 0;
    }
    CFeSpriteDef *spr = m_labels[index];
    CVec2 pivot(0.5f, 0.5f);
    CVec2 anchor(x, y);
    spr->SetupFontText(height, g_graphicsManager.m_font, &anchor, &pivot, &(&g_frontEndShared.colour)[colour], m_rows[index].text, DrawFeMenuText);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->drawParam = -1.0f;
}

// FUNCTION: 0x000ccff0
// Places icon `index` of the language choice around x; `held` is never read.
void CB3MessageBoxComponent::PlaceIcon(int index, float x, bool held)
{
    float y;
    if (m_mode == MSGBOX_LANGUAGES)
        y = (float)index * 40.0f + m_top;
    else
        y = (kPromptIconSize.y + 2.0f) * (float)index + m_top;
    CVec2 uv1(1.0f, 1.0f);
    CVec2 uv0(0.0f, 0.0f);
    CVec2 pivot(0.5f, 0.5f);
    CVec2 pos(x, y);
    ((CFeSprite *)m_icons[index])->SetImage(&pos, &pivot, &kPromptIconSize, &g_frontEndShared.m_white,
                                            g_promptIconTex[index], &uv0, &uv1, 0);
}

// FUNCTION: 0x000cd0a0
// Puts the highlight bar on the cursor row; `t` (0..1) closes its two arrows from the full width to the answer's width.
void CB3MessageBoxComponent::MoveBar(float t)
{
    int row = m_list.pos;
    char mode = m_mode;
    float half = 0.0f;
    CFeSpriteDef *spr;
    float barWidth;                     // at the end; from here on `t` is the present one
    if (mode == MSGBOX_LANGUAGES) {
        spr = m_icons[row];
        barWidth = spr->size.x + krBarExtraWidthInPixels;
    } else {
        spr = m_labels[row];
        barWidth = spr->size.x + krBarExtraWidthInPixels;
        half = krBarExtraWidthInPixels * 0.5f;
    }
    t = (barWidth - krMenuTotalWidth) * t + krMenuTotalWidth;
    CVec2 pivot(0.0f, 0.5f);
    float y;
    if (mode == MSGBOX_LANGUAGES)
        y = (float)row * 40.0f + m_top;
    else
        y = (kPromptIconSize.y + 2.0f) * (float)row + m_top;
    CVec2 anchor(0.0f, y);
    ((CFeSpriteSetup *)m_bar)->SetupBar(&anchor, &pivot, krMenuTotalWidth, ((krMenuTotalWidth - t) + half) * 0.5f, t, &g_frontEndShared.m_white);
}

// FUNCTION: 0x000cd190 ?SetText@CB3MessageBoxComponent@@QAEXPBG@Z
// Changes the text of the open box; it stays centred in the room above the answers.
void CB3MessageBoxComponent::SetText(const unsigned short *text)
{
    float h = 0.0f;                     // the height of an answer
    CFeSpriteDef *spr = m_text;
    if (!spr)
        return;
    char mode = m_mode;
    if (mode == MSGBOX_LANGUAGES)
        h = kPromptIconSize.y;
    else if (mode != MSGBOX_TEXT && mode != MSGBOX_TEXT_USUAL_PANEL)
        h = kThirty;
    if (m_tall) {
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos(kTallPromptBox[2].x, (m_top - h * 0.5f - kTallPromptBox[0].y) * 0.5f + kTallPromptBox[0].y);
        spr->SetupTextBox(krMessageTotalWidth, &pos, &pivot, &g_frontEndShared, text, &m_textParams, 3, 0);
    } else {
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos(kPromptBox[2].x, (m_top - h * 0.5f - kPromptBox[0].y) * 0.5f + kPromptBox[0].y);
        spr->SetupTextBox(krMessageTotalWidth, &pos, &pivot, &g_frontEndShared, text, &m_textParams, 3, 0);
    }
}

// FUNCTION: 0x000cd2a0
// Moves the cursor with up / down and returns the answer the player picks (ANSWER_).
int CB3MessageBoxComponent::Poll(char player, bool accept)
{
    CONV_STACK(player);
    if (!m_active)
        return ANSWER_NONE;
    if (g_game.input.MenuUp(player) && m_list.pos != 0) {
        m_list.pos = m_list.pos - 1;
        return ANSWER_NONE;
    }
    if (g_game.input.MenuDown(player) && m_list.pos + 1 < m_list.count) {
        m_list.pos = m_list.pos + 1;
        return ANSWER_NONE;
    }
    bool pressed;
    if (!accept)
        pressed = g_game.input.MenuSelect(player);
    else
        pressed = g_game.input.MenuAccept(player);
    if (!pressed)
        return ANSWER_NONE;
    char mode = m_mode;
    if (mode != MSGBOX_LANGUAGES)
        return (&g_promptButtons[mode].first)[m_list.pos];
    return m_list.pos + ANSWER_FIRST_LANGUAGE;
}

#ifdef B3_WHOLE_PROGRAM
// Slot 1 of vtable 0x3AB5A0 is 0xCCC90 itself: one function under two names.
#pragma comment(linker, "/alternatename:?Release@CB3MessageBoxComponent@@UAEXXZ=?DoRelease@CB3MessageBoxComponent@@QAEXXZ")
#endif

#include "core/startvalue.h"
