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

const float krTextLineScale = 0.6f;

#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "core/rdataconst.h"
#include <stdio.h>
#include "frontend/widgetmgr.h"
#include "audio/sfxplayer.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "net/fesprites.h"
#include "core/textbank.h"
#include "game/savegame.h"
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "cg1/raceclock.h"              // CDateTime
#include "game/raceobj.h"                // g_race.input
#include "core/conv.h"
#include "gamemodes/savestate.h"      // g_saveDevice
#include "score/scoremessage.h"          // FormatInt
#include "cg1/fenode.h"                  // HudFontTextWidth
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
const float krStatRowGap     = 16.0f;
const float krStatTextInset  = 30.0f;
const float krStatGapRows    = 2.0f;
const float krSlideShare     = 0.6f;
const float krStatPanelWidth = 400.0f;
const float krHalfPivot      = 0.5f;
const float krStatTextSize   = 24.0f;

const CVec2 kUpperBoxPosition(64.0f, 112.0f);                           // 0x00407C50
const CVec2 kUpperBoxSize(513.0f, 241.0f);                              // 0x00407C58
const CVec2 kUpperBoxCentre(320.0f, 240.0f);                            // 0x00407C60
const CVec2 kScreenCentre(320.0f, 240.0f);                              // 0x00407C68
const float krMessageTotalWidth = kUpperBoxSize.x - krStatRowGap * 2.0f; // 0x00571074 481
const float krBoxStatGap = krStatRowGap;                                // 0x005710B8 16
extern const float krOpenWindow = 1.0f - krTextLineScale;               // 0x00571124 0.4
extern const float krSlideRateInPixels = 1.0f / krOpenWindow;           // 0x005710F0 2.5
const float krSaveLabelShare = krTextLineScale;                         // 0x005710C0 0.6
CVec2 kPromptPadding(4.0f, 4.0f);                                       // 0x00407C70
const CVec2 kPromptIconSize(42.0f, 32.0f);                              // 0x00407C78
const float krBoxBarBoxHeightPixels = krSaveLabelShare * 40.0f + kPromptPadding.x; // 0x00571118 28
const int kStatSize = (int)(krStatTextSize + krStatGapRows);            // 0x005710B0 26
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

// One entry of the widget's item table (+0x10, 8 bytes each).
struct SMenuItem
{
    const unsigned short *text;
    bool                  highlighted;  // greyed: it can't be chosen
    bool                  m_05;
};
#include "profile/calculateddata.h"

// FUNCTION: 0x000d0860 ?OpenTextId@CB3ProfileMessageBoxComponent@@
// Opens the box with the text of an id; `a` is the mode, `b` the first choice (see Open).
void CB3ProfileMessageBoxComponent::OpenTextId(int textId, int a, int b, bool flag, bool c)
{
    const unsigned short *text = g_textBank->strings[textId];       // must be a local, with the CONV_STACK
    CONV_STACK(text);
    Open(flag, a, text, b, c);
}

// Must stay a wrapper: a direct call from Open changes the registers of WStrFormat (0x1B2FF0).
static __forceinline int MsgBoxFillItems(CB3ProfileMessageBoxComponent *box, unsigned sel)
{
    return box->FillItems(sel);
}

static __forceinline void MsgBoxItemLabel(CB3ProfileMessageBoxComponent *self, bool flag, int index, float x);
static __forceinline void MsgBoxSelBar(CB3ProfileMessageBoxComponent *self, float t);

// Inline copies of CFeTexDict::Alloc (0x1C6850) and CFeSpriteDef::SetupFontText (0x1C1B20). Open must use them for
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
    CFeBlock *block = MsgBoxMoveBlock(&g_feFade.m_texDict.m_layers[layer].blocks);
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)spr->m_38 = parent;
    return spr;
}

static __forceinline void MsgBoxFontText(CFeSpriteDef *spr, CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                                         const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw,
                                         float height)
{
    float w = HudFontTextWidth(font, text);
    // the font and the text must go through one pointer, the other two through one of their own
    void **slots = (void **)&spr->invSize;
    float *invWidth = (float *)&spr->m_28;
    PFN_FeSpriteDraw *drawSlot = &spr->draw;
    slots[0] = font;
    slots[1] = (void *)text;
    float sw = w * height;
    *invWidth = 1.0f / w;
    CVec2 sz(sw, height);
    CVec2 off(*pivot * CVec2(sw, height));
    spr->pos = *anchor - off;
    spr->size = sz;
    spr->colour = *colour;
    *drawSlot = draw;
}

// The bodies of LayoutLabel (0xD1830) and MoveBar (0xD1930) once more, inline, for Open. Both must stand twice in
// this file: the functions can't call these helpers.
static __forceinline void MsgBoxItemLabel(CB3ProfileMessageBoxComponent *self, bool flag, int index, float x)
{
    float y = self->Raw<CVec2 *>(0x88)->y + self->Raw<float>(0xF4) + 15.0f;
    y += (float)index * 32.0f;
    int style = (flag != 0);
    if (self->Raw<bool>(0x6C) && self->Raw<SMenuItem>(0x10 + index * 8).highlighted)
        style = 2;
    float height;
    if (flag) {
        self->Raw<float>(0x64) = 0.0f;
        height = krMenuGapY;
    } else {
        height = g_k3A7964;
    }
    CFeSpriteDef *spr = self->Raw<CFeSpriteDef *>(0x38 + index * 4);
    CVec2 pivot(0.5f, 0.5f);
    CVec2 anchor(x, y);
    MsgBoxFontText(spr, g_graphicsManager.m_font, &anchor, &pivot, &(&g_feFade.colour)[style],
                   self->Raw<SMenuItem>(0x10 + index * 8).text, DrawFeMenuText, height);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->m_2C = -1.0f;
}

static __forceinline void MsgBoxSelBar(CB3ProfileMessageBoxComponent *self, float t)
{
    CFeSpriteDef *sel = self->Raw<CFeSpriteDef *>(0x38 + self->Raw<unsigned short>(0x0C) * 4);
    float x = ((sel->size.x + krBoxBarBoxHeightPixels) - krMenuTotalWidth) * t + krMenuTotalWidth;
    CVec2 pivot(0.0f, 0.5f);
    float y = self->Raw<CVec2 *>(0x88)->y + self->Raw<float>(0xF4) + 15.0f;
    y += (float)self->Raw<unsigned short>(0x0C) * 32.0f;
    CVec2 anchor(0.0f, y);
    ((CFeSpriteSetup *)self->Raw<CFeSpriteDef *>(0x4C))->SetupBar(&anchor, &pivot, krMenuTotalWidth, ((krMenuTotalWidth - x) + krBoxBarBoxHeightPixels * 0.5f) * 0.5f, x, &g_feFade.m_white);
}

// FUNCTION: 0x000d0890 ?Open@CB3ProfileMessageBoxComponent@@
// Opens the box. Mode (+0x90): 0 = text only, 1 = YES / NO, 2 = CONTINUE, 3 = CONTINUE / RETRY, 4 = LOAD / NEW PROFILE,
// 5 = LOAD / SAVE / AUTOSAVE / NEW PROFILE without a text, 6 = the save slots. `sel` is the first choice, `flag` makes
// greyed choices look greyed. The panel goes to +0x88, the text to +0x8C, the labels to +0x38.., the bar to +0x4C.
bool CB3ProfileMessageBoxComponent::Open(bool flag, int mode, const unsigned short *text, int sel, bool wide)
{
    CONV_STACK(mode);
    CONV_STACK(text);
    CONV_STACK(sel);
    CONV_STACK(wide);
    m_active = true;
    m_0B = false;
    int parent = g_feFade.m_texDict.m_textureId;
    int panelFlags = 0x1B;
    Raw<char>(0x90) = (char)mode;
    Raw<bool>(0x6C) = flag;
    Raw<float>(0xF4) = 0.0f;
    Raw<CFeSpriteDef *>(0x88) = g_feFade.m_texDict.Alloc(parent, m_layer);
    if (Raw<char>(0x90) != 5)
        Raw<CFeSpriteDef *>(0x8C) = g_feFade.m_texDict.Alloc(parent, m_layer + 1);
    if (Raw<char>(0x90) == 6) {
        unsigned short *t = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x20;
        Raw<unsigned short *>(0x5DC) = t;
    }
    Raw<CVec2>(0x70) = CVec2(0.0f, 0.0f);
    Raw<CFont *>(0x80) = g_graphicsManager.m_font;
    Raw<float>(0x7C) = 1.0f;
    Raw<float>(0x78) = g_k3A7964;
    Raw<short>(0x84) = -1;
    Raw<short>(0x86) = -1;
    for (int i = 0; i < 5; i++)
        Raw<CFeSpriteDef *>(0x38 + i * 4) = 0;
    int count = MsgBoxFillItems(this, (unsigned)sel);
    Raw<int>(0x50) = -1;
    Raw<float>(0x64) = -1.0f;
    CVec2 size;
    size = PanelSize(text, count);
    if (wide)
        panelFlags = 0x11B;
    CVec2 pivot(0.5f, 0.5f);
    ((CFeSpriteSetup *)Raw<CFeSpriteDef *>(0x88))->SetupPanelEx(&kScreenCentre, &pivot, &size, panelFlags, 0);
    for (int i = 0; i < count; i++) {
        Raw<CFeSpriteDef *>(0x38 + i * 4) = MsgBoxAlloc(parent, m_layer + 1);
        MsgBoxItemLabel(this, false, i, 320.0f);
    }
    if (Raw<char>(0x90) != 5) {
        if (Raw<char>(0x90) != 6) {
            CVec2 tpivot;                   // the order of these four must stay
            tpivot.y = 0.0f;
            CVec2 tpos;
            tpivot.x = 0.5f;
            tpos.x = 320.0f;
            tpos.y = Raw<CFeSpriteDef *>(0x88)->pos.y + krBoxStatGap;
            Raw<CFeSpriteDef *>(0x8C)->SetupTextBox(krMessageTotalWidth, &tpos, &tpivot, &g_feFade, text, &Raw<char>(0x70), 3, 0);
        }
    }
    if (Raw<char>(0x90) == 6)
        ShowSaveSlot(Raw<int>(0x68));
    Raw<CFeSpriteDef *>(0x4C) = 0;
    if (count > 0) {
        Raw<CFeSpriteDef *>(0x4C) = MsgBoxAlloc(parent, m_layer + 1);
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
// Per frame (dt on the stack). Phase 2: the items slide in from the left one after another, the bar
// follows. Phases 3/4: (once) every label is laid out again with the selected one highlighted; the
// items fade with the transition and the selected one pulses. Phase 5: a cursor move re-lays the old and
// new labels (and plays the move sound), and the selected label pulses for 0.4 s.
// `i` must be one variable for cases 3 to 5, and `t` one per case.
void CB3ProfileMessageBoxComponent::UpdateFrame(int arg)
{
    float dt = *(float *)&arg;
    if (!Raw<char>(0x90))
        return;
    const int n = Raw<unsigned short>(0x0E);
    if (n == 0)
        return;
    int i;
    CVec2 p;
    switch (g_feFade.m_phase) {
    case 2: {
        float step = 0.6f / (float)n;
        float t = g_feFade.m_progress;
        for (int i = 0; i < n; i++) {
            float slide = krOpenWindow;
            float rate = krSlideRateInPixels;
            float start = (float)i * step;
            float v = ClampF(t, start, start + slide);
            CFeSpriteDef *spr = Raw<CFeSpriteDef *>(0x38 + i * 4);
            p = spr->pos;
            p.x = (320.0f - (1.0f - (v - start) * rate) * 400.0f) - spr->size.x * 0.5f;
            spr->pos = p;
        }
        MoveBar(t);
        return;
    }
    case 5: {
        int cur = Raw<unsigned short>(0x0C);
        if (cur != Raw<int>(0x50)) {
            if (Raw<int>(0x50) < 0) {
                for (i = 0; i < n; i++)
                    MsgBoxCentreX(Raw<CFeSpriteDef *>(0x38 + i * 4), p);
            } else {
                LayoutLabel(false, Raw<int>(0x50), 320.0f);
            }
            g_sfx.PlayVertical();
            Raw<int>(0x50) = Raw<unsigned short>(0x0C);
            LayoutLabel(true, Raw<int>(0x50), 320.0f);
            MoveBar(1.0f);
        }
        if (Raw<float>(0x64) < 0.0f)
            return;
        Raw<float>(0x64) += dt;
        float v = MsgBoxPulse(Raw<float>(0x64));
        Raw<CFeSpriteDef *>(0x38 + Raw<int>(0x50) * 4)->m_2C = v;
        return;
    }
    case 3:
    case 4: {
        float t = g_feFade.m_progress;
        int sel = g_feFade.m_phase == 3 ? (int)Raw<unsigned short>(0x0C) : -1;
        if (Raw<int>(0x50) >= 0) {
            Raw<int>(0x50) = -1;
            for (i = 0; i < n; i++) {
                if (i == sel) {
                    LayoutLabel(true, i, 320.0f);
                    Raw<CFeSpriteDef *>(0x38 + i * 4)->m_2C = -1.0f;
                } else {
                    LayoutLabel(false, i, 320.0f);
                }
            }
        }
        float pulse, a;
        if (t < 0.5f) {
            a = t * 2.0f;
            pulse = 1.0f - a;
        } else {
            a = 1.0f;
            pulse = -1.0f;
        }
        for (i = 0; i < n; i++) {
            if (i == sel) {
                // the pulse value +0x2C, which must go through the label's draw data (+0x20)
                float *drawData = (float *)&Raw<CFeSpriteDef *>(0x38 + i * 4)->invSize;
                if (pulse < 0.0f)
                    drawData[3] = -1.0f;
                else
                    drawData[3] = pulse + 2.0f;
            } else {
                CVec4 c = Raw<CFeSpriteDef *>(0x38 + i * 4)->colour;
                if (Raw<bool>(0x6C) && Raw<bool>(0x14 + i * 8))
                    c = g_feFade.m_highlight;
                c.w = a;
                Raw<CFeSpriteDef *>(0x38 + i * 4)->colour = c;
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
    g_feFade.m_texDict.Free(m_layer, Raw<void *>(0x88));
    if (Raw<char>(0x90) != 5)
        g_feFade.m_texDict.Free(m_layer + 1, Raw<void *>(0x8C));
    if (Raw<void *>(0x4C)) {
        g_feFade.m_texDict.Free(m_layer + 1, Raw<void *>(0x4C));
        Raw<void *>(0x4C) = 0;
    }
    if (Raw<void *>(0x38)) {
        g_feFade.m_texDict.FreeInline(Raw<void *>(0x38), m_layer + 1);
        Raw<void *>(0x38) = 0;
    }
    if (Raw<void *>(0x3C)) {
        g_feFade.m_texDict.FreeInline(Raw<void *>(0x3C), m_layer + 1);
        Raw<void *>(0x3C) = 0;
    }
    if (Raw<void *>(0x40)) {
        g_feFade.m_texDict.FreeInline(Raw<void *>(0x40), m_layer + 1);
        Raw<void *>(0x40) = 0;
    }
    if (Raw<void *>(0x44)) {
        g_feFade.m_texDict.FreeInline(Raw<void *>(0x44), m_layer + 1);
        Raw<void *>(0x44) = 0;
    }
    if (Raw<void *>(0x48)) {
        g_feFade.m_texDict.FreeInline(Raw<void *>(0x48), m_layer + 1);
        Raw<void *>(0x48) = 0;
    }
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    Raw<void *>(0x88) = 0;
    Raw<void *>(0x8C) = 0;
}

// FUNCTION: 0x000d1660
// The input step of the box for player `a`: up/down move the cursor (in mode 6 the statistics follow). Returns the answer:
// 0 YES, 1 NO, 2 CONTINUE, 3 RETRY, 4 LOAD, 5 NEW (mode 4), 6 SAVE, 7 AUTOSAVE, 8 NEW (mode 5), 9..11 a save slot that is
// not greyed, 12 back, 13 nothing yet. `b`: MenuAccept answers instead of MenuSelect.
int CB3ProfileMessageBoxComponent::GetAnswer(int a, bool b)
{
    char player = (char)a;
    if (!m_active || !Raw<char>(0x90))
        return 13;
    unsigned short &cur = Raw<unsigned short>(0xC);
    if (g_game.input.MenuUp(player) && cur != 0) {
        cur = cur - 1;
    } else if (g_game.input.MenuDown(player) && cur + 1 < Raw<unsigned short>(0xE)) {
        cur = cur + 1;
    } else {
        if (g_game.input.MenuBack(player))
            return 12;
        bool ok;
        if (!b)
            ok = g_game.input.MenuSelect(player);
        else
            ok = g_game.input.MenuAccept(player);
        if (!ok)
            return 13;
        int idx = cur;
        switch (Raw<signed char>(0x90)) {
        case 1:
            switch (idx) {
            case 0: return 0;
            case 1: return 1;
            }
            break;
        case 2:
            if (idx == 0)
                return 2;
            break;
        case 3:
            switch (idx) {
            case 0: return 2;
            case 1: return 3;
            }
            break;
        case 4:
            switch (idx) {
            case 0: return 4;
            case 1: return 5;
            }
            break;
        case 5:
            switch (idx) {
            case 0: return 4;
            case 1: return 6;
            case 2: return 7;
            case 3: return 8;
            }
            break;
        case 6:
            if (Raw<bool>(0x14 + idx * 8))
                break;
            switch (idx) {
            case 0: return 9;
            case 1: return 10;
            case 2: return 11;
            }
            break;
        }
        return 13;
    }
    if (Raw<signed char>(0x90) == 6)
        ShowSaveSlot(cur);
    return 13;
}

// FUNCTION: 0x000d1830
// Lays out the label of item `index`, centred on `x`; `flag` = it is the selected one: bigger, and its pulse starts.
// Must stay written out, though it is the body of MsgBoxItemLabel.
void CB3ProfileMessageBoxComponent::LayoutLabel(bool flag, int index, float x)
{
    float y = Raw<CVec2 *>(0x88)->y + Raw<float>(0xF4) + 15.0f;
    y += (float)index * 32.0f;
    int style = (flag != 0);
    if (Raw<bool>(0x6C) && Raw<SMenuItem>(0x10 + index * 8).highlighted)
        style = 2;
    float height;
    if (flag) {
        Raw<float>(0x64) = 0.0f;
        height = 40.0f;
    } else {
        height = g_k3A7964;
    }
    CFeSpriteDef *spr = Raw<CFeSpriteDef *>(0x38 + index * 4);
    CVec2 pivot(0.5f, 0.5f);
    CVec2 anchor(x, y);
    spr->SetupFontText(height, g_graphicsManager.m_font, &anchor, &pivot, &(&g_feFade.colour)[style], Raw<SMenuItem>(0x10 + index * 8).text, DrawFeMenuText);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->m_2C = -1.0f;
}

// FUNCTION: 0x000d1930
// Puts the bar behind the selected item; `t` (0..1) goes from full width to the width of the label.
// Must stay written out, though it is the body of MsgBoxSelBar.
void CB3ProfileMessageBoxComponent::MoveBar(float t)
{
    CFeSpriteDef *sel = Raw<CFeSpriteDef *>(0x38 + Raw<unsigned short>(0x0C) * 4);
    float x = ((sel->size.x + krBoxBarBoxHeightPixels) - krMenuTotalWidth) * t + krMenuTotalWidth;
    CVec2 pivot(0.0f, 0.5f);
    float y = Raw<CVec2 *>(0x88)->y + Raw<float>(0xF4) + 15.0f;
    y += (float)Raw<unsigned short>(0x0C) * 32.0f;
    CVec2 anchor(0.0f, y);
    ((CFeSpriteSetup *)Raw<CFeSpriteDef *>(0x4C))->SetupBar(&anchor, &pivot, krMenuTotalWidth, ((krMenuTotalWidth - x) + krBoxBarBoxHeightPixels * 0.5f) * 0.5f, x, &g_feFade.m_white);
}

// The list position pair {cursor, count}.
static __forceinline void SetListPos(unsigned short *pos, int cur, int count)
{
    pos[1] = (unsigned short)count;
    pos[0] = (unsigned short)cur;
}

// FUNCTION: 0x000d19f0 ?FillItems@CB3ProfileMessageBoxComponent@@QAEHI@Z
// Fills the item table (+0x10, 8 bytes per item) for the box's mode (+0x90): the button labels,
// or, for the save-slot lists (mode 6), one entry per slot. Returns the item count (0 when the
// widget has no mode); the initial selection `sel` is clamped to the item count and stored at +0x0C.
// In mode 6 the cursor starts on the newest save; damaged slots are greyed, on the first screen (loading) empty ones too,
// on the others (saving) empty ones that don't fit on the hard disk. The label must be formatted in every arm.
int CB3ProfileMessageBoxComponent::FillItems(unsigned sel)
{
    CONV_STACK_THIS();
    int count = 1;
    int cur = 0;
    int n;
    int i = 0;
    switch (Raw<char>(0x90)) {
    case 1:
        count = 2;
        cur = 1;
        if (sel <= 1)
            cur = sel;
        Raw<SMenuItem>(0x10).text = g_textBank->strings[0x680 / 4];
        Raw<SMenuItem>(0x10).highlighted = false;
        Raw<SMenuItem>(0x10).m_05 = false;
        Raw<SMenuItem>(0x18).text = g_textBank->strings[0x684 / 4];
        Raw<SMenuItem>(0x18).highlighted = false;
        Raw<SMenuItem>(0x18).m_05 = false;
        break;
    case 2:
        Raw<SMenuItem>(0x10).text = g_textBank->strings[0x6a0 / 4];
        Raw<SMenuItem>(0x10).highlighted = false;
        Raw<SMenuItem>(0x10).m_05 = false;
        break;
    case 3:
        count = 2;
        cur = 1;
        if (sel <= 1)
            cur = sel;
        Raw<SMenuItem>(0x10).text = g_textBank->strings[0x6a0 / 4];
        Raw<SMenuItem>(0x10).highlighted = false;
        Raw<SMenuItem>(0x10).m_05 = false;
        Raw<SMenuItem>(0x18).text = g_textBank->strings[0x6b4 / 4];
        Raw<SMenuItem>(0x18).highlighted = false;
        Raw<SMenuItem>(0x18).m_05 = false;
        break;
    case 4:
        count = 2;
        cur = 1;
        if (sel <= 1)
            cur = sel;
        if (g_feFade.m_screen == &g_screenMgr.m_bootMemoryCard) {
            int saves = g_saveDevice.CountSaves(0);
            Raw<SMenuItem>(0x10).text = g_textBank->strings[0x648 / 4];
            Raw<SMenuItem>(0x10).highlighted = !saves;
            Raw<SMenuItem>(0x10).m_05 = false;
            if (!saves)
                cur = 1;
        } else {
            Raw<SMenuItem>(0x10).text = g_textBank->strings[0x648 / 4];
            Raw<SMenuItem>(0x10).highlighted = false;
            Raw<SMenuItem>(0x10).m_05 = false;
        }
        Raw<SMenuItem>(0x18).text = g_textBank->strings[0x65c / 4];
        Raw<SMenuItem>(0x18).highlighted = false;
        Raw<SMenuItem>(0x18).m_05 = false;
        break;
    case 5:
        count = 4;
        cur = 3;
        if (sel <= 3)
            cur = sel;
        Raw<SMenuItem>(0x10).text = g_textBank->strings[0x648 / 4];
        Raw<SMenuItem>(0x10).highlighted = false;
        Raw<SMenuItem>(0x10).m_05 = false;
        Raw<SMenuItem>(0x18).text = g_textBank->strings[0x64c / 4];
        Raw<SMenuItem>(0x18).highlighted = false;
        Raw<SMenuItem>(0x18).m_05 = false;
        if (((const char *)&g_options)[0x3F])       // must stay a store per arm
            Raw<SMenuItem>(0x20).text = g_textBank->strings[0x654 / 4];
        else
            Raw<SMenuItem>(0x20).text = g_textBank->strings[0x658 / 4];
        Raw<SMenuItem>(0x20).highlighted = false;
        Raw<SMenuItem>(0x20).m_05 = false;
        Raw<SMenuItem>(0x28).text = g_textBank->strings[0x65c / 4];
        Raw<SMenuItem>(0x28).highlighted = false;
        Raw<SMenuItem>(0x28).m_05 = false;
        break;
    case 6: {
        count = 3;
        cur = Raw<int>(0x68) = NewestSaveSlot();
        const SProfileRecord *profiles[kNumSaveSlots];
        if (g_feFade.m_screen == &g_screenMgr.m_myBurnoutProfileLoad) {
            for (i = 0; i < kNumSaveSlots; i++) {
                SMenuItem &item = Raw<SMenuItem>(0x10 + i * 8);
                UTF16 *label = (UTF16 *)&Raw<char>(0x92 + i * 0x20);
                bool ok;
                SSaveSlot &slot = g_saveGame.m_slots[i];
                profiles[i] = &slot.profile;
                if (slot.profile.empty) {
                    ok = true;
                    n = i + 1;
                    FormatInt(&n, label, g_textBank->strings[0x2690 / 4]);
                } else if (g_saveGame.Validate(i) == 2) {
                    WStrCopy(label, g_textBank->strings[0x22bc / 4]);
                    ok = true;
                } else {
                    ok = slot.profile.empty != 0;
                    n = i + 1;
                    FormatInt(&n, label, g_textBank->strings[0x2690 / 4]);
                }
                item.text = label;
                item.highlighted = ok;
                item.m_05 = false;
            }
        } else if (g_feFade.m_screen == &g_screenMgr.m_myBurnoutProfileSave || g_feFade.m_screen == &g_screenMgr.m_myBurnoutProfileCreateNew) {
            for (i = 0; i < kNumSaveSlots; i++) {
                SSaveSlot &slot = g_saveGame.m_slots[i];
                profiles[i] = &slot.profile;
                SMenuItem &item = Raw<SMenuItem>(0x10 + i * 8);
                UTF16 *label = (UTF16 *)&Raw<char>(0x92 + i * 0x20);
                bool ok = false;
                if (slot.profile.empty) {       // this arm must stay first
                    if (g_saveDevice.m_freeClusters < g_saveJob.m_clustersNeeded) {
                        WStrCopy(label, g_textBank->strings[0x22bc / 4]);
                        ok = true;
                    } else {
                        int n = i + 1;
                        FormatInt(&n, label, g_textBank->strings[0x2690 / 4]);
                    }
                } else if (g_saveGame.Validate(i) == 2) {
                    WStrCopy(label, g_textBank->strings[0x22bc / 4]);
                    ok = true;
                } else {
                    ok = slot.profile.empty != 0;
                    int n = i + 1;
                    FormatInt(&n, label, g_textBank->strings[0x2690 / 4]);
                }
                item.text = label;
                item.highlighted = ok;
                item.m_05 = false;
            }
        }
        break;
    }
    }
    SetListPos(&Raw<unsigned short>(0x0C), cur, count);
    return Raw<char>(0x90) ? count : 0;
}

// FUNCTION: 0x000d1e10 ?PanelSize@CB3ProfileMessageBoxComponent@@QAE?AUCVec2@@PBGH@Z
// The size of the panel for `n` items: the text is laid out once to learn its height, and the place where the items begin
// is kept at +0xF4. ONLY-MATCHING: the parentheses, the split sums and `boxOff`.
CVec2 CB3ProfileMessageBoxComponent::PanelSize(const unsigned short *text, int n)
{
    CONV_STACK(n);
    CVec2 result;
    result.x = kUpperBoxSize.x;
    float y;
    unsigned long boxOff;               // must be declared here
    switch (Raw<char>(0x90)) {
    case 0: {
        CVec4 colour;
        colour.x = 0.0f; colour.y = 0.0f; colour.z = 0.0f; colour.w = 0.0f;
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos(0.0f, 0.0f);
        boxOff = 0x8C;
        Raw<CFeSpriteDef *>(0x8C)->SetupTextBox(krMessageTotalWidth, &pos, &pivot, (const CFeFade *)&colour, text, &Raw<char>(0x70), 3, 0);
        y = (krBoxStatGap * 2.0f) + Raw<CFeSpriteDef *>(boxOff)->size.y;
        Raw<float>(0xF4) = y;
        break;
    }
    case 5: {
        Raw<float>(0xF4) = y = krBoxStatGap;     // must be one statement
        float k = (float)(n - 1);
        y += 40.0f;
        y += k * g_k3A7964;
        y += k * 2.0f;
        break;
    }
    case 6: {
        float f = (krBoxStatGap * 2.0f);
        f += 5 * kStatSize;
        float k = (float)(n - 1);
        y = krBoxStatGap + 40.0f;
        y += k * g_k3A7964;
        y += k * 2.0f;
        y += f;
        Raw<float>(0xF4) = f;
        break;
    }
    default: {
        CVec4 colour;
        colour.x = 0.0f; colour.y = 0.0f; colour.z = 0.0f; colour.w = 0.0f;
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos(0.0f, 0.0f);
        Raw<CFeSpriteDef *>(0x8C)->SetupTextBox(krMessageTotalWidth, &pos, &pivot, (const CFeFade *)&colour, text, &Raw<char>(0x70), 3, 0);
        float f = (krBoxStatGap * 2.0f) + Raw<CFeSpriteDef *>(0x8C)->size.y;
        y = krBoxStatGap + 40.0f;
        y += (n - 1) * g_k3A7964;
        y += 2.0f * (n - 1);
        y += f;
        Raw<float>(0xF4) = f;
        break;
    }
    }
    result.y = y + 1.0f;
    return result;
}
void FormatThreeNumbers(const unsigned *a, UTF16 *dst, const UTF16 *fmt, const unsigned *b, const unsigned *c);
void FormatTwoNumbers(const unsigned *a, UTF16 *dst, const UTF16 *fmt, const unsigned *b);

// A table cell as the statistics build it (CFeStyledCell of sprites.cpp, 0x50 bytes).
struct SStatCell
{
    char                  m_pad[0x20];
    CVec4                 colour;
    CVec2                 pivot;
    CVec2                 scale;
    float                 height;
    CFont                *font;
    const unsigned short *text;
    unsigned int          style;
};
// The table's draw record of one cell, and one row's label / value pair (+0x16C, five rows).
struct SStatCellRec
{
    void *draw, *drawText, *data;
};
struct SStatCellPair
{
    SStatCellRec label, value;
};
struct CFeIconXform;
struct CFeStyledCell;
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);   // 0x001C3750
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);                                                              // 0x001C4750

struct SPlainVec2 { float x, y; };      // a CVec2 without the 8-byte alignment
struct SPlainVec4 { float x, y, z, w; };

// One column/row descriptor of the stat table (12 bytes: offset, extent, flag).
struct SStatLine
{
    float         offset;
    float         extent;
    unsigned char flag;
};

// The statistics table inside CB3ProfileMessageBoxComponent (+0xF8..+0x5E0), as ShowSaveSlot fills it.
struct SStatTable
{
    CVec2         maxSize;              // +0xF8 (-1 = unlimited)
    int           rows, cols;           // +0x100
    SStatLine    *rowLine;              // +0x108
    SStatLine    *colLine;              // +0x10C
    SStatCellRec *cells;                // +0x110
    int           arg;                  // +0x114
};
struct SStatView
{
    char          m_00[0xF8];
    SStatTable    table;                // +0xF8
    SStatLine     rowLine[5];           // +0x118
    SStatLine     colLine[2];           // +0x154
    SStatCellRec  cells[5][2];          // +0x16C [row][label / value]
    char          m_1e4[0x1F0 - 0x1E4];
    SStatCell     text[2][5];           // +0x1F0 [label / value][row]
    char          m_510[0x5DC - 0x510];
    int           textBuffer;                // +0x5DC
};
typedef char CheckLayout_SStatView[(int)&((SStatView *)0)->cells == 0x16C && (int)&((SStatView *)0)->text == 0x1F0 && (int)&((SStatView *)0)->textBuffer == 0x5DC ? 1 : -1];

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

// Inline copies of CFeTexDict::Alloc (0x1C6850), CFeSpriteSetup::SetupPanelEx (0xFAD30) and CB3TableComponent::Prepare
// (0xED090) for ShowSaveSlot. The layer must be passed as a pointer.
static __forceinline CFeSpriteDef *AllocInline(int parent, CFeHeapLayer *layer)
{
    CFeBlock *block = MsgBoxMoveBlock(&layer->blocks);
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)spr->m_38 = parent;
    return spr;
}

static __forceinline void SetupPanelExInline(CFeSpriteSetup *p, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                                             int a, int b)
{
    CVec2 *inv = &p->invSize;           // +0x20..+0x2C must go through one pointer
    *inv = CVec2(1.0f / size->x, 1.0f / size->y);
    ((int *)inv)[2] = a;                // m_28
    ((int *)inv)[3] = b;                // m_2C
    p->pos = *anchor - *pivot * *size;
    p->size = *size;
    p->colour = g_feFade.m_white;
    p->draw = DrawFePanelEx;
}

static __forceinline void PanelBehindTable(CB3TableComponent &t, bool panel, const CVec2 *anchor, const CVec2 *pivot,
                                           const CVec2 *size, const void *data, bool panelBox)
{
    t.m_active = true;
    t.m_0B = false;
    t.m_flags = panel ? 1 : 0;
    if (panelBox)
        t.m_flags |= 2;
    t.Raw<int>(0x1C) = 0;
    int root = g_feFade.m_texDict.m_textureId;
    CFeSpriteDef *text = AllocInline(root, g_feFade.m_texDict.m_layers + t.m_layer + 1);
    t.m_text = text;
    text->SetupAnchoredRect(data, anchor, &g_feFade.m_black, pivot, size);
    if (t.m_flags & 1) {
        CFeSpriteSetup *back = (CFeSpriteSetup *)AllocInline(root, g_feFade.m_texDict.m_layers + t.m_layer);
        t.m_panel = (int)back;
        if (t.m_flags & 2)
            SetupPanelExInline(back, anchor, pivot, &((CFeSpriteDef *)t.m_text)->size, 0x1F, 0);
        else
            SetupPanelExInline(back, anchor, pivot, size, 0x1F, 0);
    }
}

// FUNCTION: 0x000d2020
// Shows save slot `pos` below the list: for an empty or damaged slot, or one there is no room for, just a line that says so
// (texts "Empty", "Unusable Burnout 3 Profile", "Not enough free blocks to save new profile"); otherwise the profile's
// name, date of save, playing time, events unlocked and gold medals, in a table with a panel behind it.
void CB3ProfileMessageBoxComponent::ShowSaveSlot(int pos)
{
    SPlainVec4 hidden = { 0.0f, 0.0f, 0.0f, 0.0f };
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    // `rec` must be set after the call above (0xD206A)
    CVec4 selected;
    selected.v = g_feFade.m_selected.v;
    SProfileRecord *rec = &g_saveGame.m_slots[pos].profile;
#define D2020_CENTRE_Y (Raw<float>(0xF4) * 0.5f + Raw<CFeSpriteDef *>(0x88)->pos.y)

    // The line of text in the box. Must stay a macro, and the pairs must not be CVec2.
#define D2020_MESSAGE(fade, id)                                                                                    \
    do {                                                                                                           \
        SPlainVec2 pivot = { 0.5f, 0.5f };                                                                         \
        SPlainVec2 at = { 320.0f, D2020_CENTRE_Y };                                                                \
        Raw<CFeSpriteDef *>(0x8C)->SetupTextBox(krMessageTotalWidth, (const CVec2 *)&at, (const CVec2 *)&pivot, (fade),   \
                                                g_textBank->strings[(id) / 4], &Raw<char>(0x70), 3, 0);          \
    } while (0)
    if (g_feFade.m_screen == &g_screenMgr.m_myBurnoutProfileLoad) {
        if (rec->empty) {
            D2020_MESSAGE(&g_feFade, 0x22C4);
            return;
        }
        if (g_saveGame.Validate(pos) == 2) {
            D2020_MESSAGE(&g_feFade, 0x220);
            return;
        }
    } else if (g_feFade.m_screen == &g_screenMgr.m_myBurnoutProfileSave || g_feFade.m_screen == &g_screenMgr.m_myBurnoutProfileCreateNew) {
        if (rec->empty) {
            if (g_saveDevice.m_freeClusters < g_saveJob.m_clustersNeeded)
                D2020_MESSAGE(&g_feFade, 0x22C8);
            else
                D2020_MESSAGE(&g_feFade, 0x22C4);
            return;
        }
        if (g_saveGame.Validate(pos) == 2) {
            D2020_MESSAGE(&g_feFade, 0x220);
            return;
        }
    }

    // Statistics: the (invisible) title line first, then the table.
    D2020_MESSAGE((const CFeFade *)&hidden, 0x22C4);
    SStatView *v = (SStatView *)this;
    v->table.rowLine = v->rowLine;
    v->table.colLine = v->colLine;
    v->table.cells = v->cells[0];
    v->table.arg = v->textBuffer;
    v->table.maxSize = CVec2(-1.0f, -1.0f);
    v->table.rows = 5;
    v->table.cols = 2;

    CDateTime date;
    unsigned stamp = rec->timestamp;
    // ONLY-MATCHING: two equal choices
    date.FromSeconds(stamp ? stamp : stamp);
    date.ToLocalTime();

    float rowHeight = (float)kStatSize;
    // The {offset, extent, flag} of each row and column. The loops must walk a pointer to `extent`.
    float *line = &Raw<SStatLine>(0x118).extent;
    for (int n = 5; n > 0; n--) {
        line[-1] = 0.0f;
        line[0] = rowHeight;
        *(char *)&line[1] = 0;
        line += 3;
    }
    float *column = &Raw<SStatLine>(0x154).extent;
    for (int m = 0; m < 2; m++) {
        column[-1] = 0.0f;
        column[0] = 200.0f;
        *(char *)&column[1] = 0;
        column += 3;
    }

    Raw<const unsigned short *>(0x514) = g_textBank->strings[0x2830 / 4];
    Raw<const unsigned short *>(0x518) = g_textBank->strings[0x2834 / 4];
    Raw<const unsigned short *>(0x51C) = g_textBank->strings[0x2838 / 4];
    Raw<const unsigned short *>(0x520) = g_textBank->strings[0x12F4 / 4];
    Raw<const unsigned short *>(0x524) = g_textBank->strings[0x2840 / 4];

    // Name; date of save as month/day/year.
    Raw<const unsigned short *>(0x528) = rec->name;
    unsigned month = date.m_month;
    unsigned day = date.m_day;
    unsigned year = date.m_year;
    UTF16 *dateText = &Raw<UTF16>(0x53C);
    FormatThreeNumbersW(&month, dateText, g_textBank->strings[0x2844 / 4], &day, &year);
    Raw<const unsigned short *>(0x52C) = dateText;

    // Playing time as hours and minutes, singular or plural. Must stay one call per form.
    unsigned seconds = (unsigned)rec->playTime;
    unsigned hours = seconds / 3600;
    unsigned minutes = (seconds % 3600) / 60;
    UTF16 *timeText = &Raw<UTF16>(0x564);
    if (hours == 1) {
        if (minutes == 1)
            FormatTwoNumbersW(&hours, timeText, g_textBank->strings[0x2848 / 4], &minutes);
        else
            FormatTwoNumbersW(&hours, timeText, g_textBank->strings[0x284C / 4], &minutes);
    } else {
        if (minutes == 1)
            FormatTwoNumbersW(&hours, timeText, g_textBank->strings[0x2850 / 4], &minutes);
        else
            FormatTwoNumbersW(&hours, timeText, g_textBank->strings[0x2854 / 4], &minutes);
    }
    Raw<const unsigned short *>(0x530) = timeText;

    // Events unlocked and gold medals come from the live tables of the applied profile.
    ApplyProfile(rec);
    int events = g_calculatedData.NumAllEventsUnlocked();
    UTF16 *out = &Raw<UTF16>(0x58C);
    if (events < 0) {
        events = -events;
        *out++ = g_minusSign;
    }
    MsgBoxDigits(out, events, g_thousandSep);
    Raw<const unsigned short *>(0x534) = &Raw<UTF16>(0x58C);
    int medals = g_calculatedData.m_numGold;
    out = &Raw<UTF16>(0x5B4);
    if (medals < 0) {
        medals = -medals;
        *out++ = g_minusSign;
    }
    MsgBoxDigits(out, medals, 0);          // the game passes 0 here (no thousands separator for the medal count)
    Raw<const unsigned short *>(0x538) = &Raw<UTF16>(0x5B4);

    // Five label/value cell pairs and their draw records (label at +0x1F0, value at +0x380).
    for (int i = 0; i < 5; i++) {
        v->text[0][i].pivot = kStatLabelPivot;
        v->text[0][i].colour.v = selected.v;
        v->text[0][i].text = Raw<const unsigned short *>(0x514 + i * 4);
        v->text[0][i].height = 24.0f;
        v->text[0][i].font = g_graphicsManager.m_font;
        v->text[0][i].style = 0;
        v->text[1][i].pivot = kStatValuePivot;
        v->text[1][i].colour.v = selected.v;
        v->text[1][i].text = Raw<const unsigned short *>(0x528 + i * 4);
        v->text[1][i].height = 24.0f;
        v->text[1][i].font = g_graphicsManager.m_font;
        v->text[1][i].style = 0;
        v->cells[i][0].draw = (void *)DrawFeCellFitB;
        v->cells[i][0].drawText = (void *)FeDrawCellText;
        v->cells[i][0].data = &v->text[0][i];
        v->cells[i][1].draw = (void *)DrawFeCellFitB;
        v->cells[i][1].drawText = (void *)FeDrawCellText;
        v->cells[i][1].data = &v->text[1][i];
    }

    // The panel behind the table: 400 x (5 rows), centred on the box.
    SPlainVec2 size = { 400.0f, (float)(kStatSize * 5) };
    SPlainVec2 pivot = { 0.5f, 0.5f };
    SPlainVec2 anchor = { 320.0f, D2020_CENTRE_Y };
    PanelBehindTable(g_widgetMgr.m_table, false, (const CVec2 *)&anchor, (const CVec2 *)&pivot, (const CVec2 *)&size,
                     &Raw<char>(0xF8), true);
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
