// The message box of the menus (g_widgetMgr+0xE70): a panel with a text and none, one or two answers under it (Yes / No,
// OK, ...). Mode 8 is the choice of language: three rows of icons in place of the answers.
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
#include "net/fesprites.h"
#include "game/raceobj.h"
#include "core/conv.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
const float krLabelInset    = 16.0f;
const float krLabelTextSize = 30.0f;
const float krIconGap       = 2.0f;
const float krBoxGap        = 10.0f;
const float krSlideShare    = 0.9f;
const float krSlideDistance = 320.0f;
const float krHalfWay       = 0.5f;

const CVec2 kPromptBox[3] = { CVec2(64.0f, 112.0f), CVec2(513.0f, 241.0f), CVec2(320.0f, 240.0f) }; // 0x004077A0 position, size and text of the first layout
const CVec2 kTallPromptBox[3] = { CVec2(64.0f, 80.0f), CVec2(513.0f, 321.0f), CVec2(320.0f, 240.0f) }; // 0x004077B8 the same when the rows overlap
const float krMessageTotalWidth = kPromptBox[1].x - 32.0f;              // 0x00570C64 481
const CVec2 kBarBorder(4.0f, 4.0f);                                     // 0x004077D0
const CVec2 kPromptIconSize(42.0f, 32.0f);                              // 0x004077D8
const float krRowLength = 1.0f - krSlideShare;                          // 0x00570D04 0.1
const float krInvItemWindow = 1.0f / krRowLength;                       // 0x00570CD4 10
const float krPromptRatio = krPromptScale;                              // 0x00570CC4 0.6
const float krBarExtraWidthInPixels = krPromptRatio * 40.0f + kBarBorder.x; // 0x00570C8C 28

// Never called: it only keeps constants in the file that the game's file has too. Several of them stand as plain numbers
// in the code below and must stay so.
inline float UnplacedConstants304(float r) { return r * krLabelInset + r * krLabelTextSize + r * krIconGap + r * krSlideDistance + r * krHalfWay + r * krMenuGapX + r * krPopupWidth; }

// The texts of the answers, and the two answers of each kind of box (15 = none).
int g_buttonTextIds[15] = { 425, 426, 429, 286, 427, 428, 3984, 3984, 3984, 3984, 0, 0, 0, 0, 0 }; // 0x003EBC5C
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
void CB3MessageBoxComponent::SetPrompt(int prompt, const unsigned short *text, int style, bool flag)
{
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[prompt].first <= 9)
        button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[prompt].first]];
    if (g_promptButtons[prompt].second <= 9)
        button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[prompt].second]];
    SetPromptTexts(prompt, text, button1, button2, style, flag);
}

// FUNCTION: 0x000cbe40 ?SetPromptTexts@CB3MessageBoxComponent@@QAE_NHPBG00H_N@Z
// Opens the box: lays panel, text and answers out (a second time in the taller panel when the text runs into them), and
// changes the button prompts at the bottom of the screen to those of the box; what they showed is kept for the close.
// `style` picks the answer under the cursor. With `flag` the button prompts are left alone. The order of the stores must stay.
bool CB3MessageBoxComponent::SetPromptTexts(int prompt, const unsigned short *text,
                                   const unsigned short *button1, const unsigned short *button2,
                                   int style, bool flag)
{
    CONV_STACK(prompt);
    CONV_STACK(text);
    CONV_STACK(button1);
    CONV_STACK(button2);
    CONV_STACK(style);
    m_active = true;
    m_0B = false;
    Raw<bool>(0x60) = flag;
    int tex = g_feFade.m_texDict.m_textureId;
    Raw<char>(0x94) = (char)prompt;
    Raw<CFeSpriteDef *>(0x80) = g_feFade.m_texDict.Alloc(tex, m_layer);
    Raw<CFeSpriteDef *>(0x84) = g_feFade.m_texDict.Alloc(tex, m_layer + 1);
    CVec4 aligned16;                    // ONLY-MATCHING: never read, gives the frame its alignment
    aligned16.v = _mm_setzero_ps();
    CVec2 zero(0.0f, 0.0f);
    CVec2 *p68 = &Raw<CVec2>(0x68);    // must go through a pointer
    *p68 = zero;
    Raw<CFont *>(0x78) = g_graphicsManager.m_font;
    Raw<short>(0x7C) = -1;
    Raw<short>(0x7E) = -1;
    Raw<float>(0x74) = 1.0f;
    Raw<float>(0x70) = g_k3A7964;
    // SPromptBarView's labels[2] and icons[3]; each must go through its own pointer
    CFeSpriteDef **labels = &Raw<CFeSpriteDef *>(0x20);
    labels[0] = 0;
    labels[1] = 0;
    CFeSpriteDef **icons = &Raw<CFeSpriteDef *>(0x28);
    icons[0] = 0;
    icons[1] = 0;
    icons[2] = 0;
    Raw<int>(0x44) = 0;
    Raw<bool>(0x95) = false;
    LayoutPrompt(&kPromptBox[0].x, &kPromptBox[1].x, &kPromptBox[2].x, text, button1,
                 button2, style);
    CFeSpriteDef *a = Raw<CFeSpriteDef *>(0x80);
    CFeSpriteDef *b = Raw<CFeSpriteDef *>(0x84);
    // the text box is above the panel, or reaches below the first answer or, without answers, below the panel
    if (a->pos.y > b->pos.y ||
        (Raw<CFeSpriteDef *>(0x20) && b->size.y + b->pos.y > Raw<CFeSpriteDef *>(0x20)->pos.y) ||
        (!Raw<CFeSpriteDef *>(0x20) && b->size.y + b->pos.y > a->size.y + a->pos.y)) {
        Raw<bool>(0x95) = true;
        LayoutPrompt(&kTallPromptBox[0].x, &kTallPromptBox[1].x, &kTallPromptBox[2].x, text, button1,
                     button2, style);
    }
    int rows;
    char mode = Raw<char>(0x94);
    if (mode == 8)
        rows = 3;
    else if (g_promptButtons[mode].first != 15)
        rows = Raw<unsigned short>(0x0E);
    else
        rows = 0;
    if (!Raw<bool>(0x60)) {
        CB3PromptsComponent &overlay = g_widgetMgr.m_prompts;
        CFeWidget *overlayBase = &overlay;
        // The choice by `rows` must be written out in both arms.
        if (overlay.m_active) {
            Raw<int>(0x88) = overlay.Raw<int>(0x10);
            Raw<int>(0x8C) = overlay.Raw<int>(0x14);
            Raw<int>(0x90) = overlay.Raw<int>(0x18);
            if (rows > 1) {
                if (overlay.m_active)
                    overlayBase->Release();
                overlay.Prepare(0x104, 3);
            } else if (rows == 1) {
                if (overlay.m_active)
                    overlayBase->Release();
                overlay.Prepare(4, 0);
            } else {
                if (overlay.m_active)
                    overlayBase->Release();
                overlay.Prepare(0, 0);
            }
        } else {
            Raw<int>(0x88) = 0;
            Raw<int>(0x8C) = 0;
            Raw<int>(0x90) = 0;
            if (rows > 1)
                overlay.Prepare(0x104, 3);
            else if (rows == 1)
                overlay.Prepare(4, 0);
            else
                overlay.Prepare(0, 0);
        }
    }
    return true;
}

#define g_promptIconTex IN_OBJECT(g_carSlots, 0x5d4, CTexture *(*)[])  // 0x004645EC (one texture per row)

void DrawFeMenuText(CFeSpriteDef *spr, void *ctx);      // 0x000F29B0


// The members of the box behind CFeWidget, which the header keeps as m_data[0x8c].
struct SPromptRow { const unsigned short *text; char a, b; short pad; };
struct SPromptBarView
{
    char            base[0x0C];
    short           cursor;             // 0x0C
    unsigned short  rowCount;           // 0x0E
    SPromptRow      rows[2];            // 0x10
    CFeSpriteDef   *labels[2];          // 0x20
    CFeSpriteDef   *icons[3];           // 0x28
    char            pad34[0x10];
    CFeSpriteDef   *bar;                // 0x44
    int             shownRow;
    char            pad4C[4];
    float           top;                // 0x50
    char            pad54[8];
    float           pulseTime;
    bool            flag60;
    char            pad61[7];
    char            textBuf[0x18];      // 0x68
    CFeSpriteSetup *setup;              // 0x80
    CFeSpriteDef   *textBox;            // 0x84
    char            pad88[0x0C];
    char            mode;               // 0x94
};

static __forceinline void SetPromptRow(SPromptRow *row, const unsigned short *text)
{
    row->text = text;
    row->a = 0;
    row->b = 0;
}

// FUNCTION: 0x000cc080 ?LayoutPrompt@CB3MessageBoxComponent@@QAEXPBM00PBG11H@Z
// Lays the box out: the panel, the answers (in mode 8 the icons) in a column at its lower edge, and the text in the middle
// of the room above them. boxA = corner of the panel, boxB = its size, boxC = where the text goes, each {x, y}.
void CB3MessageBoxComponent::LayoutPrompt(const float *boxA, const float *boxB, const float *boxC,
                                 const unsigned short *text, const unsigned short *button1,
                                 const unsigned short *button2, int style)
{
    CONV_STACK(boxA);
    CONV_STACK(boxB);
    CONV_STACK(boxC);
    CONV_STACK(text);
    CONV_STACK(button1);
    CONV_STACK(button2);
    CONV_STACK(style);
    SPromptBarView *v = (SPromptBarView *)this;
    int tex = g_feFade.m_texDict.m_textureId;
    int panelId = 0x1B;
    if (v->mode != 1 && !v->flag60)
        panelId = 0x11B;
    CVec2 zero(0.0f, 0.0f);
    v->setup->SetupPanelEx((const CVec2 *)boxA, &zero, (const CVec2 *)boxB, panelId, 0);
    if (g_promptButtons[v->mode].first != 0xF)
        SetPromptRow(&v->rows[0], button1);
    if (g_promptButtons[v->mode].second != 0xF) {
        SetPromptRow(&v->rows[1], button2);
        if (style == g_promptButtons[v->mode].second) {
            v->rowCount = 2;
            v->cursor = 1;
        } else {
            v->rowCount = 2;
            v->cursor = 0;
        }
    } else {
        v->rowCount = 1;
        v->cursor = 0;
    }
    v->shownRow = -1;
    {
        float *pulse = &v->pulseTime;        // must go through a pointer
        *pulse = -1.0f;
    }
    // ONLY-MATCHING: volatile
    float top = *(MATCH_VOLATILE const float *)&boxA[1] + boxB[1];
    char mode = v->mode;
    v->top = top;
    int rows;
    if (g_promptButtons[mode].first != 0xF)
        rows = v->rowCount;
    else
        rows = 0;
    float extra;
    if (mode == 8) {
        rows = 3;
        if (style >= 6 && style <= 9)
            v->cursor = (short)(style - 6);
        else
            v->cursor = 0;
        {
            unsigned short *count = &v->rowCount;
            *count = (unsigned short)rows;
        }
        float iconH = kPromptIconSize.y;
        extra = iconH;
        v->top = v->top - 32.0f - (krBoxGap + kPromptIconSize.y) * 2.0f;
        for (int i = 0; i < 3; i++) {
            if (!v->icons[i])
                v->icons[i] = g_feFade.m_texDict.Alloc(tex, m_layer + 1);
            PlaceIcon(i, 320.0f, false);
        }
    } else {
        extra = g_k3A7964;
        v->top = v->top - 32.0f - ((float)rows - 1.0f) * 32.0f;
        for (int i = 0; i < rows; i++) {
            if (!v->labels[i])
                v->labels[i] = g_feFade.m_texDict.Alloc(tex, m_layer + 1);
            float rowY;
            if (v->mode == 8)
                rowY = (float)i * krMenuGapY;
            else
                rowY = (kPromptIconSize.y + 2.0f) * (float)i;
            CVec4 pts;                  // {pivot, position}; must be one variable
            pts.x = 0.5f;
            pts.y = 0.5f;
            pts.z = 320.0f;
            pts.w = rowY + v->top;
            CVec2 *pivot = (CVec2 *)&pts.x;
            CVec2 *rowPos = (CVec2 *)&pts.z;
            CFeSpriteDef *spr = v->labels[i];
            spr->SetupFontText(g_k3A7964, g_graphicsManager.m_font, rowPos, pivot, &g_feFade.colour, v->rows[i].text, DrawFeMenuText);
            CVec2 ts(1.0f / spr->size.x, 1.0f / spr->size.y);
            spr->textScale = *(CFeTextScale *)&ts;
            spr->m_2C = -1.0f;
        }
    }
    if (v->mode == 0 || v->mode == 1)
        extra = 0.0f;
    v->bar = 0;
    if (rows > 0) {
        v->bar = g_feFade.m_texDict.Alloc(tex, m_layer + 1);
        MoveBar(0.0f);
    }
    CVec4 title;                        // {position, pivot}; must be one variable
    title.z = 0.5f;
    title.w = 0.5f;
    title.x = boxC[0];
    title.y = (v->top - extra * 0.5f - boxA[1]) * 0.5f + boxA[1];
    v->textBox->SetupTextBox(krMessageTotalWidth, (CVec2 *)&title.x, (CVec2 *)&title.z, &g_feFade, text,
                             v->textBuf, 0x67, 0);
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

// The chosen label's pulse: `timer` counts up to 0.4 s; -1 switches it off.
static __forceinline float HoldFlash(float timer)
{
    return timer < 0.4f ? timer * krInvFontScaleY : -1.0f;
}

// What is left (1..0) of a row's slide at clamped time c, for a window that starts at lo.
static __forceinline float RowSlideLeft(float c, float lo)
{
    float u = (c - lo) * krInvItemWindow;
    return 1.0f - u;
}

#define PROMPT_MODE Raw<char>(0x94)
#define ROW_SPRITE(i) \
    (PROMPT_MODE == 8 ? Raw<CFeSpriteDef *>(0x28 + (i) * 4) : Raw<CFeSpriteDef *>(0x20 + (i) * 4))

// FUNCTION: 0x000cc440 ?UpdateFrame@CB3MessageBoxComponent@@UAEXH@Z
// Moves the box on by one frame: while the menu opens (2) the answers slide in one after another, while it closes (3, 4)
// they fade and the chosen one flashes, and in between (5) the bar follows the cursor and the answer under it pulses.
// The mode must be read anew at every use, and the order of the cases must stay.
void CB3MessageBoxComponent::UpdateFrame(int arg)
{
    CVec2 tmp;          // must be one variable for the function
    int n = 0;
    if (g_promptButtons[PROMPT_MODE].first != 0xF)
        n = Raw<unsigned short>(0x0E);
    else if (PROMPT_MODE == 8)
        n = 3;
    if (n == 0)
        return;
    switch (g_feFade.m_phase) {
    case 2: {
        float step = 0.9f / (float)n;
        float t = g_feFade.m_progress;
        for (int i = 0; i < n; i++) {
            float lo = (float)i * step;
            float c = ClampF(t, lo, krRowLength + lo);
            float w = RowSlideLeft(c, lo);
            CFeSpriteDef *s = ROW_SPRITE(i);
            tmp = s->pos;
            tmp.x = 320.0f - w * 320.0f - s->size.x * 0.5f;
            s->pos = tmp;
        }
        MoveBar(t);
        return;
    }
    case 5: {
        if ((int)Raw<unsigned short>(0x0C) != Raw<int>(0x48)) {
            int cur = Raw<int>(0x48);
            if (cur < 0) {
                for (int i = 0; i < n; i++) {
                    CFeSpriteDef *s = ROW_SPRITE(i);
                    tmp = s->pos;
                    tmp.x = 320.0f - s->size.x * 0.5f;
                    s->pos = tmp;
                }
            } else if (PROMPT_MODE == 8) {
                PlaceIcon(cur, 320.0f, false);
            } else {
                PlaceLabel(cur, 320.0f, false);
            }
            RowMoveCue();
            Raw<int>(0x48) = Raw<unsigned short>(0x0C);
            if (PROMPT_MODE == 8)
                PlaceIcon(Raw<int>(0x48), 320.0f, true);
            else
                PlaceLabel(Raw<int>(0x48), 320.0f, true);
            MoveBar(1.0f);
        }
        if (Raw<float>(0x5C) < 0.0f)
            return;
        if (PROMPT_MODE == 8)
            return;
        // The pulse timer +0x5C; must be stepped as the second half of a pair at +0x58.
        CVec2 *pulse = &Raw<CVec2>(0x58);
        pulse->y = *(float *)&arg + pulse->y;
        Raw<CFeSpriteDef *>(0x20 + Raw<int>(0x48) * 4)->m_2C = HoldFlash(pulse->y);
        return;
    }
    case 3:
    case 4: {
        float t0 = g_feFade.m_progress;
        int hold = g_feFade.m_phase == 3 ? (int)Raw<unsigned short>(0x0C) : -1;
        if (Raw<int>(0x48) >= 0) {
            Raw<int>(0x48) = -1;
            RowSelectCue();
            for (int i = 0; i < n; i++) {
                if (PROMPT_MODE == 8) {
                    // PlaceIcon does not read its last argument, but both calls must stay
                    if (i == hold)
                        PlaceIcon(i, 320.0f, true);
                    else
                        PlaceIcon(i, 320.0f, false);
                } else if (i == hold) {
                    PlaceLabel(i, 320.0f, true);
                    Raw<CFeSpriteDef *>(0x20 + i * 4)->m_2C = -1.0f;
                } else {
                    PlaceLabel(i, 320.0f, false);
                }
            }
        }
        float alpha, holdv;
        if (t0 < 0.5f) {
            alpha = t0 * 2.0f;
            holdv = 1.0f - alpha;
        } else {
            holdv = -1.0f;
            alpha = 1.0f;
        }
        for (int i = 0; i < n; i++) {
            if (i == hold) {
                if (PROMPT_MODE != 8) {
                    // the flash value m_2C, which must be reached from +0x20
                    float *drawData = (float *)&Raw<CFeSpriteDef *>(0x20 + i * 4)->invSize;
                    if (holdv < 0.0f)
                        drawData[3] = -1.0f;
                    else
                        drawData[3] = holdv + 2.0f;
                }
            } else if (PROMPT_MODE == 8) {
                CVec4 *colour = &Raw<CFeSpriteDef *>(0x28 + i * 4)->colour;
                CVec4 col = *colour;
                col.w = alpha;
                *colour = col;
            } else {
                CVec4 *colour = &Raw<CFeSpriteDef *>(0x20 + i * 4)->colour;
                CVec4 col = *colour;
                col.w = alpha;
                *colour = col;
            }
        }
        MoveBar(t0);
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

// CFeTexDict::FreeInline for DoRelease, with the null passed in (`nil` is always 0).
static __forceinline void FreePromptSprite(CFeTexDict &dict, void *mem, int layer, int nil)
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
    SPromptBarView *v = (SPromptBarView *)this;
    m_active = false;
    g_feFade.m_texDict.Free(m_layer, v->setup);
    g_feFade.m_texDict.Free(m_layer + 1, v->textBox);
    int nil;                                // always 0
    memset(&nil, 0, sizeof(nil));           // ONLY-MATCHING: a zero the compiler does not see as a constant
    if ((int)v->bar != nil) {
        g_feFade.m_texDict.Free(m_layer + 1, v->bar);
        v->bar = (CFeSpriteDef *)nil;
    }
    // ONLY-MATCHING: equal arms, here and in the next loop
    for (int i = 0; i < 2; i++) {
        if ((int)((int)v > 0 ? v->labels[i] : v->labels[i]) != nil) {
            FreePromptSprite(g_feFade.m_texDict, v->labels[i], m_layer + 1, nil);
            v->labels[i] = (CFeSpriteDef *)nil;
        }
    }
    for (int j = 0; j < 3; j++) {
        if ((int)((int)v > 0 ? v->icons[j] : v->icons[j]) != nil) {
            FreePromptSprite(g_feFade.m_texDict, v->icons[j], m_layer + 1, nil);
            v->icons[j] = (CFeSpriteDef *)nil;
        }
    }
    v->setup = (CFeSpriteSetup *)nil;
    v->textBox = (CFeSpriteDef *)nil;
    if (!v->flag60 && g_feFade.m_phase == 5) {
        CB3PromptsComponent &overlay = g_widgetMgr.m_prompts;
        if (Raw<unsigned __int64>(0x88) == 0 && Raw<int>(0x90) == nil) {
            if (overlay.m_active)
                overlay.CB3PromptsComponent::Release();
        } else {
            ReopenPrompts(&overlay, Raw<unsigned __int64>(0x88), Raw<int>(0x90));
        }
    }
}

// FUNCTION: 0x000ccf00
// Places answer `index` around x: 40 high in the second colour when it is under the cursor (`flag`), else 30.
void CB3MessageBoxComponent::PlaceLabel(int index, float x, bool flag)
{
    float y;
    if (Raw<char>(0x94) == 8)
        y = (float)index * 40.0f + Raw<float>(0x50);
    else
        y = (kPromptIconSize.y + 2.0f) * (float)index + Raw<float>(0x50);
    float height;
    int style;
    if (flag) {
        style = 1;
        Raw<float>(0x5C) = 0.0f;
        height = 40.0f;
    } else {
        height = g_k3A7964;
        style = 0;
    }
    CFeSpriteDef *spr = Raw<CFeSpriteDef *>(0x20 + index * 4);
    CVec2 pivot(0.5f, 0.5f);
    CVec2 anchor(x, y);
    spr->SetupFontText(height, g_graphicsManager.m_font, &anchor, &pivot, &(&g_feFade.colour)[style], Raw<const unsigned short *>(0x10 + index * 8), DrawFeMenuText);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->m_2C = -1.0f;
}

// FUNCTION: 0x000ccff0
// Places icon `index` of the language choice around x; `held` is never read.
void CB3MessageBoxComponent::PlaceIcon(int index, float x, bool held)
{
    float y;
    if (Raw<char>(0x94) == 8)
        y = (float)index * 40.0f + Raw<float>(0x50);
    else
        y = (kPromptIconSize.y + 2.0f) * (float)index + Raw<float>(0x50);
    CVec2 uv1(1.0f, 1.0f);
    CVec2 uv0(0.0f, 0.0f);
    CVec2 pivot(0.5f, 0.5f);
    CVec2 pos(x, y);
    Raw<CFeSprite *>(0x28 + index * 4)->SetImage(&pos, &pivot, &kPromptIconSize,
                                                 &g_feFade.m_white,
                                                 g_promptIconTex[index], &uv0, &uv1, 0);
}

// FUNCTION: 0x000cd0a0
// Slides the highlight bar to the cursor row (t = 0..1 between the bar's edge and the row's width).
void CB3MessageBoxComponent::MoveBar(float t)
{
    int row = Raw<unsigned short>(0x0C);
    char mode = Raw<char>(0x94);
    float half = 0.0f;
    CFeSpriteDef *spr;
    float top;
    if (mode == 8) {
        spr = Raw<CFeSpriteDef *>(0x28 + row * 4);
        top = spr->size.x + krBarExtraWidthInPixels;
    } else {
        spr = Raw<CFeSpriteDef *>(0x20 + row * 4);
        top = spr->size.x + krBarExtraWidthInPixels;
        half = krBarExtraWidthInPixels * 0.5f;
    }
    t = (top - krMenuTotalWidth) * t + krMenuTotalWidth;
    CVec2 pivot(0.0f, 0.5f);
    float y;
    if (mode == 8)
        y = (float)row * 40.0f + Raw<float>(0x50);
    else
        y = (kPromptIconSize.y + 2.0f) * (float)row + Raw<float>(0x50);
    CVec2 anchor(0.0f, y);
    Raw<CFeSpriteSetup *>(0x44)->SetupBar(&anchor, &pivot, krMenuTotalWidth, ((krMenuTotalWidth - t) + half) * 0.5f, t, &g_feFade.m_white);
}

// FUNCTION: 0x000cd190 ?SetText@CB3MessageBoxComponent@@QAEXPBG@Z
// Changes the text of the open box; it stays centred in the room above the answers.
void CB3MessageBoxComponent::SetText(const unsigned short *text)
{
    float h = 0.0f;
    CFeSpriteDef *spr = Raw<CFeSpriteDef *>(0x84);
    if (!spr)
        return;
    char mode = Raw<char>(0x94);
    if (mode == 8)
        h = kPromptIconSize.y;
    else if (mode != 0 && mode != 1)
        h = g_k3A7964;
    if (Raw<bool>(0x95)) {
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos(kTallPromptBox[2].x, (Raw<float>(0x50) - h * 0.5f - kTallPromptBox[0].y) * 0.5f + kTallPromptBox[0].y);
        spr->SetupTextBox(krMessageTotalWidth, &pos, &pivot, &g_feFade, text, &Raw<char>(0x68), 3, 0);
    } else {
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos(kPromptBox[2].x, (Raw<float>(0x50) - h * 0.5f - kPromptBox[0].y) * 0.5f + kPromptBox[0].y);
        spr->SetupTextBox(krMessageTotalWidth, &pos, &pivot, &g_feFade, text, &Raw<char>(0x68), 3, 0);
    }
}

// FUNCTION: 0x000cd2a0
// Moves the cursor with up / down and returns the answer the player picks (15 = none yet; 6 to 8 = a language).
int CB3MessageBoxComponent::Poll(char player, bool accept)
{
    CONV_STACK(player);
    if (!m_active)
        return 15;
    if (g_game.input.MenuUp(player) && Raw<unsigned short>(0x0C) != 0) {
        Raw<unsigned short>(0x0C) = Raw<unsigned short>(0x0C) - 1;
        return 15;
    }
    if (g_game.input.MenuDown(player) && Raw<unsigned short>(0x0C) + 1 < Raw<unsigned short>(0x0E)) {
        Raw<unsigned short>(0x0C) = Raw<unsigned short>(0x0C) + 1;
        return 15;
    }
    bool pressed;
    if (!accept)
        pressed = g_game.input.MenuSelect(player);
    else
        pressed = g_game.input.MenuAccept(player);
    if (!pressed)
        return 15;
    char mode = Raw<char>(0x94);
    if (mode != 8)
        return (&g_promptButtons[mode].first)[Raw<unsigned short>(0x0C)];
    return Raw<unsigned short>(0x0C) + 6;
}

#ifdef B3_WHOLE_PROGRAM
// Slot 1 of vtable 0x3AB5A0 is 0xCCC90 itself: one function under two names.
#pragma comment(linker, "/alternatename:?Release@CB3MessageBoxComponent@@UAEXXZ=?DoRelease@CB3MessageBoxComponent@@QAEXXZ")
#endif

#include "core/startvalue.h"
