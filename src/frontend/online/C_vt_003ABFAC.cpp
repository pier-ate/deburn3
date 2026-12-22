// Online screen C_vt_003ABFAC (config/tu_split.csv tu 246, 0x90FC0-0x92160, .CRT$XCU segment 235:
// headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/screens_C_vt_003ABFAC.h"
#include <stdio.h>
#include <string.h>
#include "cg1/unicode.h"
#include "cg1/lobbyclient.h"          // SLobbyAccount
#include "frontend/menuflow.h"          // g_menuFlow (the account form is its state at +0x830)
#include "core/conv.h"
#include "frontend/fescreen.h"
#include "frontend/felist.h"
#include "net/netsession_min.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "frontend/screenmgr.h"
#include "frontend/textpanel.h"
#include "frontend/C_vt_003AB5D8.h"
#include "frontend/fesprite.h"          // Draw2DImage
#include "frontend/online/screens_C_vt_003ABF04.h"      // g_feTextHeap

extern float g_fe_56E3E8;               // 0x0056E3E8
extern float g_fe_571968;               // 0x00571968
extern float g_fe_571920;               // 0x00571920
extern float g_fe_5718A4;               // 0x005718A4
extern float g_fe_5718AC;               // 0x005718AC the row pitch
extern float g_fe_57190C;               // 0x0057190C
extern float g_fe_571950;               // 0x00571950
extern float g_fe_5718C8;               // 0x005718C8
extern CVec2 g_fe_4A2ED0;               // 0x004A2ED0 (0, 0)

// The text box and the panel behind it (.data constants at 0x404D30..0x404D4C).
static CVec2 s_boxPos   = CVec2(0.0f, 120.0f);          // 0x404D30
static CVec2 s_boxPivot = CVec2(0.5f, 0.0f);            // 0x404D38
static CVec2 s_anchor   = CVec2(64.0f, 112.0f);         // 0x404D40
static CVec2 s_size     = CVec2(512.0f, 64.0f);         // 0x404D48

// CFeSprite::SetImage with the Draw2DImage callback, expanded in place (as in C_vt_003ABF94.cpp).
static __forceinline void SetImageHere(CFeSpriteDef *def, const CVec2 *pos, const CVec2 *pivot,
                                       const CVec2 *size, const CVec4 *colour, CTexture *texture,
                                       const CVec2 *uv0, const CVec2 *uv1)
{
    CFeSprite *spr = (CFeSprite *)def;
    int *raw = (int *)spr;
    raw[0xC] = (int)texture;
    raw[0xD] = 0;
    raw[8] = ((const int *)uv0)[0];
    raw[9] = ((const int *)uv0)[1];
    raw[0xA] = ((const int *)uv1)[0];
    raw[0xB] = ((const int *)uv1)[1];
    CVec2 off = *size * *pivot;
    spr->pos = *pos - off;
    spr->size = *size;
    spr->colour = *colour;
    spr->draw = (PFN_FeSpriteFn)Draw2DImage;
}

// CFeSpriteSetup::SetupBar (0xFB810) expanded in place (the same body as src/frontend/screens/C_vt_003ABEBC.cpp).
static __forceinline void SetupBarHere(CFeSpriteSetup *bar, const CVec2 *anchor, const CVec2 *pivot,
                                       float a, float b, const CVec4 *colour, float width)
{
    CVec2 size(width, g_barHeight);
    bar->invSize = CVec2(1.0f / size.x, 1.0f / size.y);
    *(float *)&bar->m_28 = a;
    bar->m_2C = b;
    bar->pos = *anchor - *pivot * size;
    bar->size = size;
    bar->colour = *colour;
    bar->draw = DrawFeBar;
}

// CB3ScrollVSelectComponent::MoveBar expanded in place (the same body as src/frontend/widgets/C_vt_003AB588.cpp).
static __forceinline void SlideBarHere(CB3ScrollVSelectComponent *w, float t)
{
    int idx = w->Raw<signed char>(0x59);
    CFeSpriteDef *row = w->Raw<CFeSpriteDef *>(0x14 + idx * 4);
    float rowTop = row->size.x;
    float top = g_fe_571950 + rowTop;
    CFeSpriteSetup *bar = (CFeSpriteSetup *)w->Raw<void *>(0x38);
    float base = g_fe_5718C8;
    t = (top - base) * t + base;
    float diff = t - top;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(diff * -0.5f, (float)idx * g_fe_5718AC + w->Raw<float>(0x40));
    float a = w->Raw<float>(0x44) - w->Raw<float>(0x4C) * rowTop;
    SetupBarHere(bar, &anchor, &pivot, a, t, (const CVec4 *)g_feCameraTarget, diff + 640.0f);
}

// CFeSpriteSetup::SetupPanelEx (0xFAD30) expanded in place (the same body as src/frontend/widgets/C_vt_003AB538.cpp).
static __forceinline void SetupPanelExInline(CFeSpriteSetup *p, const CVec2 *anchor, const CVec2 *pivot,
                                             const CVec2 *size, int a, int b)
{
    p->invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    p->m_28 = a;
    *(int *)&p->m_2C = b;
    p->pos = *anchor - *pivot * *size;
    p->size = *size;
    p->colour = g_feWhite;
    p->draw = DrawFePanelEx;
}

// frontend/textpanel.h's ShowTextPanel(3, box, .., text, 26.0f, true, s_size.x, 3, 0) with SetupPanelEx expanded
// too (0x916C2..0x91994): the text box on the text-panel widget and the panel sprite behind it.
static __forceinline void ShowPromptBox(const unsigned short *text)
{
    C_vt_003AB550 &w = g_widgetMgr.m_w4A30;
    w.m_active = true;
    w.m_0B = false;
    int root = g_feTexDict.m_textureId;
    g_feTextBoxParams.offset = CVec2(0.0f, 0.0f);
    g_feTextBoxParams.scale = 1.0f;
    g_feTextBoxParams.font = g_font;
    g_feTextBoxParams.size = 26.0f;
    g_feTextBoxParams.a = -1;
    g_feTextBoxParams.b = -1;
    w.Raw<CFeSpriteDef *>(0x30) = g_feTexDict.Alloc(root, w.m_layer + 1);
    w.Raw<CFeSpriteDef *>(0x30)->SetupTextBox(s_size.x, &s_boxPos, &s_boxPivot, &g_feFade, text,
                                              &g_feTextBoxParams, 3, 0);
    w.Raw<void *>(0x34) = 0;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feTexDict.Alloc(root, w.m_layer);
    w.Raw<CFeSpriteSetup *>(0x34) = panel;
    SetupPanelExInline(panel, &s_anchor, &g_fe_4A2ED0, &s_size, 3 | 0x18, 0);
}

// FUNCTION: 0x00090fc0 ?Activate@COnlineScreen3ABFAC@@ (NONMATCHING 942 (w34a, was 1133; skeleton 366 -> 314, insns 533 -> 579, game 613): SetupPanelEx (ShowPromptBox) and SetupBar (SetupBarHere) expanded in place as the game does (1133 -> 1042), the five-text heap loop as `int n = 0; do {..} while (n < 5)` (a for loop is fully unrolled, the game's stays rolled `mov esi,5 .. dec esi; jne`: 1042 -> 982), the six list items through their own `SItem *` locals (950), the row sprites through a `CFeSpriteDef **` base (the game indexes [edi*4+abs], not a walked pointer: 942); left: the heap-loop / list-pos stores order (game stores m_pos/m_count first), `lea eax,&m_pos` before `lea ecx,m_items`, the first arrow image's colour/y evaluation order, the shared panel tail of the two ShowPromptBox arms. Earlier: structure, callees, conventions, frame (and esp,-16, sub esp,0x28), the five inlined Allocs and both text-box arms follow the disassembly; ~590 diff lines are register homes/schedule (game: heap loop counter in ESI, widget constants hoisted into XMM5/XMM1 before the Alloc loop, `this` fields written in a different order); tried: heap pointer local vs += form, inline Alloc stand-in + -inlT90 harness link, two ShowTextPanel arms; esc625: `g_feTextHeap += 0x20` on the global (esc624) gives the game's copy-then-add in both heap blocks, 1188 -> 1133)
// Makes this the current screen: the five room names (from the lobby, or the account form's name when `a`),
// the list widget over them and the text box on its panel (`b` picks the prompt text). this = EBX.
bool COnlineScreen3ABFAC::Activate(bool a, bool b)
{
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = this;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    int n = 0;
    do {
        unsigned short *p = g_feTextHeap;
        g_feTextHeap += 0x20;
        m_text[n] = p;
        n++;
    } while (n < 5);
    unsigned short *p = g_feTextHeap;
    g_feTextHeap += 0x20;
    m_name = p;
    if (a) {
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x3DA]);
        Utf8ToUnicode((const char *)&g_menuFlow + 0x854, m_name, 0x20);
    } else {
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x40B]);
    }
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    for (int i = 0; i < 5; i++)
        Utf8ToUnicode(g_netSession.m_lobby.m_rooms[i], m_text[i], 0x20);

    m_pos = 0;
    m_count = 6;
    SItem *it0 = &m_items[0];
    it0->text = m_text[0];
    it0->enabled = false;
    SItem *it1 = &m_items[1];
    it1->text = m_text[1];
    it1->enabled = false;
    SItem *it2 = &m_items[2];
    it2->text = m_text[2];
    it2->enabled = false;
    SItem *it3 = &m_items[3];
    it3->text = m_text[3];
    it3->enabled = false;
    float width = g_fe_56E3E8 - 30.0f - 64.0f;
    SItem *it4 = &m_items[4];
    it4->text = m_text[4];
    it4->enabled = false;
    SItem *it5 = &m_items[5];
    it5->text = g_textBank->strings[0x3FC];
    it5->enabled = false;

    CFeListPos *list = (CFeListPos *)&m_pos;
    CB3ScrollVSelectComponent *w = &g_widgetMgr.m_w0C8C;
    int layer = w->m_layer;
    int tex = g_feTexDict.m_textureId;
    w->Raw<float>(0x50) = width;
    w->Raw<float>(0x48) = g_fe_571968;
    w->Raw<float>(0x44) = g_fe_571920;
    w->Raw<float>(0x4C) = 0.5f;
    w->m_active = true;
    w->m_0B = false;
    w->Raw<char>(0x58) = 5;
    w->Raw<CFeListPos *>(0xC) = list;
    w->Raw<void *>(0x10) = m_items;
    w->Raw<bool>(0x5A) = false;
    w->Raw<char>(0x59) = 2;
    w->Raw<int>(0x3C) = -1;
    w->Raw<float>(0x40) = g_fe_5718A4 - g_fe_5718AC * 2.0f;
    w->Raw<float>(0x54) = -1.0f;
    CFeSpriteDef **rowSprites = &w->Raw<CFeSpriteDef *>(0x14);
    for (int i = 0; i < w->Raw<char>(0x58); i++) {
        rowSprites[i] = g_feTexDict.Alloc(tex, layer + 1);
        w->Func_E3140(i);
    }
    w->Raw<CFeSpriteDef *>(0x30) = g_feTexDict.Alloc(tex, layer);
    w->Raw<CFeSpriteDef *>(0x34) = g_feTexDict.Alloc(tex, layer);
    float pitch = g_fe_5718AC;
    float zero = 0.0f;
    CVec4 colour;
    colour = g_feFade.colour;
    if (w->Raw<CFeListPos *>(0xC)->pos == 0)
        colour = g_feColourHighlight;
    CVec2 size(17.0f, 9.0f);
    CVec2 pivot(0.5f, 0.5f);
    CVec2 at(w->Raw<float>(0x48), (float)(w->Raw<char>(0x58) - 1) * pitch * zero + w->Raw<float>(0x40) - g_fe_57190C);
    SetImageHere(w->Raw<CFeSpriteDef *>(0x30), &at, &pivot, &size, &colour, g_feArrowTexture[0],
                 &g_feIconUVs[13].uv0, &g_feIconUVs[13].uv1);
    CVec4 colour2;
    colour2 = g_feFade.colour;
    if (w->Raw<CFeListPos *>(0xC)->pos == w->Raw<CFeListPos *>(0xC)->count - 1)
        colour2 = g_feColourHighlight;
    CVec2 at2(w->Raw<float>(0x48), (float)(w->Raw<char>(0x58) - 1) * pitch * zero + w->Raw<float>(0x40) + g_fe_57190C);
    SetImageHere(w->Raw<CFeSpriteDef *>(0x34), &at2, &pivot, &size, &colour2, g_feArrowTexture[0],
                 &g_feIconUVs[14].uv0, &g_feIconUVs[14].uv1);
    w->Raw<CFeSpriteDef *>(0x38) = g_feTexDict.Alloc(tex, layer);
    SlideBarHere(w, 0.0f);

    if (b)
        ShowPromptBox(g_textBank->strings[0x415]);
    else
        ShowPromptBox(g_textBank->strings[0x3FB]);
    m_state = 0;
    m_flag = a;
    g_widgetMgr.m_w0F40.Func_CD7F0();
    return true;
}

// FUNCTION: 0x00092140 ?CloseCursor@COnlineScreen3ABFAC@@
// Called by Slot0 (this in EBP) and the flow state 0x6CC60 (this = g_screenMgr+0x...).
void COnlineScreen3ABFAC::CloseCursor()
{
    if (m_state == 1) {
        m_state = 0;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    }
}

// FUNCTION: 0x000919f0 ?Slot0@COnlineScreen3ABFAC@@UAEXXZ
// Per-frame update in phase 5. State 0: the keyboard cursor (up/down move, accept on the last entry opens
// the keyboard, back leaves); 1: the keyboard (d-pad moves, accept selects, the shoulder buttons change
// page, back closes it); 2: waits for the lobby request (success leaves, failure shows the error prompt);
// 3: the error prompt. this = EBP.
void COnlineScreen3ABFAC::Slot0()
{
    CONV_ALIGN_NEED();                  // the original realigns (`and esp,-8`) with no local of its own
    if (g_feScreenPhase != 5)
        return;
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_w0F40;
    switch ((unsigned char)m_state) {
    case 3:
        if (g_widgetMgr.m_w0E70.Poll(0, true) != 0)
            return;
        if (g_widgetMgr.m_w0E70.m_active)
            g_widgetMgr.m_w0E70.Func_CCC90();
        m_state = 0;
        return;
    case 0:
        if (g_game.input.MenuUp(0) && ((CFeListPos *)&m_pos)->Prev())
            return;
        if (g_game.input.MenuDown(0) && ((CFeListPos *)&m_pos)->Next())
            return;
        if (g_game.input.MenuAccept(0)) {
            if (m_pos != 5)
                return;
            m_state = 1;
            w.Func_CDDD0(true, 0);
            w.Func_D0120(0x280);
            w.SetText(m_name, false);
            *(int *)&w.m_320C[0] = 0x11;
            return;
        }
        if (g_game.input.MenuBack(0))
            OnlineScreenBack(3);
        return;
    case 1: {
        if (g_game.input.MenuLeft(0)) {
            w.Func_CE080();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuRight(0)) {
            w.Func_CE140();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuUp(0)) {
            w.Func_CE200();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuDown(0)) {
            w.Func_CE250();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            w.Func_CF2E0(w.m_page.type, w.m_page.index);
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed12(0)) {
            w.Func_CDF80();
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed13(0)) {
            g_sfx.PlayKbSelect();
            w.SelectPage2();
            return;
        }
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[14].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                w.SelectPage3();
                return;
            }
        }
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[15].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                w.SelectPage4();
                return;
            }
        }
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayKbDelete();
            CloseCursor();
        }
        return;
    }
    case 2:
        CLobbyClient *lobby = &g_netSession.m_lobby;    // a virtual call (slot 3), not devirtualised
        switch (lobby->GetRequestStatus()) {
        case 0:
            return;
        case 2:
            OnlineScreenAccept();
            return;
        case 1: {
            int code = g_netSession.m_lobby.m_resultCount;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_aborted = true;
            if (code != -7) {
                m_state = 3;
                if (g_widgetMgr.m_w0E70.m_active)
                    g_widgetMgr.m_w0E70.Func_CCC90();
                const unsigned short **strings = g_textBank->strings;
                const unsigned short *text = strings[g_netSession.ErrorTextId(code)];
                const unsigned short *button1 = 0;
                const unsigned short *button2 = 0;
                if (g_promptButtons[2].first <= 9)
                    button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
                if (g_promptButtons[2].second <= 9)
                    button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
                g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
                return;
            }
            g_fe_557A68 = 0x22;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            PlayFeStartSound();
            return;
        }
        }
        return;
    }
}

// FUNCTION: 0x00091f10 ?ConfirmName@COnlineScreen3ABFAC@@
// The name was typed (state 1): converts it, checks its length (4..16) and that it does not start with
// a digit, then registers the account (when the form was filled in) and waits (state 2), or shows the
// error prompt (state 3). this = EBX.
void COnlineScreen3ABFAC::ConfirmName()
{
    if (m_state != 1)
        return;
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    char gender[2];
    char born[9];
    char name[0x10];
    UnicodeToUtf8(g_widgetMgr.m_w0F40.Raw<const UTF16 *>(0x30D4), name, 0x10);
    Utf8ToUnicode(name, m_name, 0x20);
    if (strlen(name) > 0x10 || strlen(name) < 4) {
        m_state = 3;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        FeSetPrompt(2, g_textBank->strings[0x3D4], 0, false);
        return;
    }
    if (name[0] >= '0' && name[0] <= '9') {
        m_state = 3;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        FeSetPrompt(2, g_textBank->strings[0x3D5], 0, false);
        return;
    }
    if (m_flag) {
        char *form = (char *)&g_menuFlow;
        _snprintf(born, 9, "%4d%02d%02d", *(int *)(form + 0x850), *(int *)(form + 0x848), *(int *)(form + 0x84C));
        *(short *)gender = *(unsigned char *)(form + 0x91C) ? 0x4D : 0x46;
        strncpy(form + 0x854, name, 0x20);
        SLobbyAccount account;
        account.m_name = form + 0x854;
        account.m_password = form + 0x874;
        account.m_mail = form + 0x894;
        account.m_parentMail = form + 0x8D4;
        account.m_born = born;
        account.m_gender = gender;
        account.m_spamA = *(bool *)(form + 0x91A);
        account.m_spamB = *(bool *)(form + 0x91B);
        account.m_from = form + 0x914;
        account.m_lang = form + 0x917;
        g_netSession.m_lobby.RegisterAccount(&account);
    }
    m_state = 2;
    FeSetPrompt(0, g_textBank->strings[0xA2], 0xF, false);
}
