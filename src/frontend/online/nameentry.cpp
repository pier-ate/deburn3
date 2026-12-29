// The online screen that asks for a player name (CB3OnlineDupNameMenuPage): five names from the lobby server and an entry that opens
// the on-screen keyboard. The name typed there registers the account.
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
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "frontend/online/nameentry.h"
#include <stdio.h>
#include <string.h>
#include "cg1/unicode.h"
#include "cg1/lobbyclient.h"          // SLobbyAccount
#include "frontend/menuflow.h"          // g_menuFlow (the account form is its state at +0x830)
#include "core/conv.h"
#include "frontend/fescreen.h"
#include "frontend/felist.h"
#include "net/netsession.h"
#include "game/b3game.h"
#include "audio/sfxplayer.h"
#include "frontend/screenmgr.h"
#include "frontend/textpanel.h"
#include "frontend/scrollbar.h"
#include "frontend/fesprite.h"          // Draw2DImage
#include "frontend/online/boardinput.h"                 // brings frontend/online/onlinefe.h: FeSetPrompt
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order.
const float krMessageTextHeight = 26.0f;

const CVec2 kCaptionPosition(krMenuTotalWidth * 0.5f, 120.0f);          // 0x00404D30 320
const CVec2 kCaptionPivot(0.5f, 0.0f);                                  // 0x00404D38
const CVec2 kPanelAnchor(64.0f, 112.0f);                                // 0x00404D40
const CVec2 kPanelSize(512.0f, 64.0f);                                  // 0x00404D48

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants248(float r) { return r * krPopupWidth; }

extern const float krOnlineDownArrowAnchorX;  // 0x00571968
extern const float krLobbyLabelPivotX;  // 0x00571920
extern const float krScrollLobbyAnchorY;  // 0x005718A4
extern const float krRowPitch;  // 0x005718AC the row pitch
extern const float krVSelectScrollArrowOffset;  // 0x0057190C
extern const float krScrollBarClearance;  // 0x00571950
extern const float krScrollListMenuExtentX;     // 0x005718C8 (scrollvselect.cpp's copy of the screen width)
extern CVec2 g_nameEntryPanelPivot;               // 0x004A2ED0 (0, 0)

// CFeSpritePool::Alloc (0x1C6850) written out. Both forms must stay: the block taken through the layer (for the rows), or
// through the layer's block list.
static __forceinline CFeBlock *TakeLayerBlock(CFeHeapLayer *l)
{
    CFeBlock *block = l->blocks.heap->freeList;
    if (!block)
        return 0;
    l->blocks.heap->freeList = block->next;
    if (block->next)
        block->next->prev = 0;
    CFeBlockList *list = &l->blocks;
    CFeBlock *used = list->used;
    if (!used)
        block->next = 0;
    else {
        block->next = used;
        used->prev = block;
    }
    list->used = block;
    return block;
}

static __forceinline CFeBlock *TakeListBlock(CFeBlockList *list)
{
    CFeBlock *block = list->heap->freeList;
    if (!block)
        return 0;
    list->heap->freeList = block->next;
    if (block->next)
        block->next->prev = 0;
    CFeBlock *used = list->used;
    if (!used)
        block->next = 0;
    else {
        block->next = used;
        used->prev = block;
    }
    list->used = block;
    return block;
}

static __forceinline CFeSpriteDef *NewRowSprite(int parent, int layer)
{
    CFeSpritePool &dict = g_frontEndShared.m_spritePool;  // must be a reference, here and in NewSprite
    CFeSpriteDef *spr = (CFeSpriteDef *)(TakeLayerBlock(&dict.m_layers[layer]) + 1);
    *(int *)spr->nodeBytes = parent;
    return spr;
}

static __forceinline CFeSpriteDef *NewSprite(int parent, int layer)
{
    CFeSpritePool &dict = g_frontEndShared.m_spritePool;
    CFeSpriteDef *spr = (CFeSpriteDef *)(TakeListBlock(&dict.m_layers[layer].blocks) + 1);
    *(int *)spr->nodeBytes = parent;
    return spr;
}

static __forceinline void SetListPos(CFeListPos *list, int pos, int count)
{
    list->pos = pos;
    list->count = count;
}

static __forceinline void SetItem(CB3OnlineDupNameMenuPage::SItem *item, const unsigned short *text, bool disabled)
{
    item->text = text;
    item->disabled = disabled;
}

// CFeSprite::SetImage with the Draw2DImage callback, expanded in place (as in src/frontend/screens/crashselect.cpp).
static __forceinline void SetImageHere(CFeSprite *spr, const CVec2 &pos, const CVec2 &pivot, const CVec2 &size,
                                       const CVec4 *colour, CTexture *texture, const CVec2 *uv0, const CVec2 *uv1, int flags)
{
    CFeImageCtx *ctx = (CFeImageCtx *)spr->context;
    ctx->texture = texture;
    ctx->palette = flags;
    ctx->uv0 = *uv0;
    ctx->uv1 = *uv1;
    CVec2 off = size * pivot;
    spr->pos = pos - off;
    spr->size = size;
    spr->colour = *colour;
    spr->draw = (PFN_FeSpriteFn)Draw2DImage;
}

// CFeSpriteSetup::SetupBar (0xFB810) written out. ONLY-MATCHING: the order of the statements, the pointers `lo` and `to`,
// and the reciprocals of the parameters rather than of `size` must stay.
static __forceinline void SetupBarHere(CFeSpriteSetup *bar, const CVec2 *anchor, const CVec2 *pivot,
                                       float width, float a, float b, const CVec4 *colour)
{
    CVec2 size(width, g_barHeight);
    bar->invSize = CVec2(1.0f / width, 1.0f / g_barHeight);
    float *lo = (float *)&bar->drawData;
    bar->drawParam = b;
    *lo = a;
    bar->pos = *anchor - size * *pivot;
    bar->size = size;
    CVec4 *to = &bar->colour;
    to->v = colour->v;
    bar->draw = DrawFeBar;
}

// CB3ScrollVSelectComponent::MoveBar expanded in place (the same body as src/frontend/widgets/scrollvselect.cpp).
static __forceinline void SlideBarHere(CB3ScrollVSelectComponent *w, float t)
{
    int idx = w->m_centreRow;
    CFeSpriteDef *row = w->m_labels[idx];
    float rowTop = row->size.x;
    float top = krScrollBarClearance + rowTop;
    float base = krScrollListMenuExtentX;
    float slid = (top - base) * t + base;
    float diff = slid - top;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(diff * -0.5f, (float)idx * krRowPitch + w->m_top);
    float a = w->m_x;
    a -= w->m_pivotX * rowTop;
    SetupBarHere((CFeSpriteSetup *)w->m_bar, &anchor, &pivot, diff + 640.0f, a, slid,
                 &g_frontEndShared.m_white);       // 0x557990
}

// CFeSpriteSetup::SetupPanelEx (0xFAD30) expanded in place (the same body as src/frontend/widgets/profilemessagebox.cpp).
static __forceinline void SetupPanelExInline(CFeSpriteSetup *p, const CVec2 *anchor, const CVec2 *pivot,
                                             const CVec2 *size, int a, int b)
{
    p->invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    p->drawData = a;
    *(int *)&p->drawParam = b;
    p->pos = *anchor - *size * *pivot;
    p->size = *size;
    p->colour = g_frontEndShared.m_white;
    p->draw = DrawFePanelEx;
}

// frontend/textpanel.h's BuildText and ShowTextPanel (mode true) with SetupPanelEx written out too:
// the text box on the text-panel widget and the panel sprite behind it. `width` must be passed by value.
static __forceinline bool BuildPromptText(CB3TextComponent *w, const CVec2 *textPos, const CVec2 *textPivot,
                                          const unsigned short *text, float height, float width, int a, int b)
{
    w->m_active = true;
    w->m_0B = false;
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    g_feTextBoxParams.offset = CVec2(0.0f, 0.0f);
    g_feTextBoxParams.font = g_graphicsManager.m_font;
    g_feTextBoxParams.lineGap = 1.0f;
    g_feTextBoxParams.size = height;
    g_feTextBoxParams.firstLine = -1;
    g_feTextBoxParams.lastLine = -1;
    w->m_text = NewSprite(root, w->m_layer + 1);
    w->m_text->SetupTextBox(width, textPos, textPivot, &g_frontEndShared, text, &g_feTextBoxParams, a, b);
    w->m_panel = 0;
    return true;
}

static __forceinline bool ShowPromptBox(CB3TextComponent *w, int flags, const CVec2 *textPos, const CVec2 *textPivot,
                                        const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                                        const unsigned short *text, float height)
{
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    bool ok = BuildPromptText(w, textPos, textPivot, text, height, size->x, 3, 0);
    CFeSpriteSetup *panel = (CFeSpriteSetup *)NewSprite(root, w->m_layer);
    w->m_panel = panel;
    SetupPanelExInline(panel, anchor, pivot, size, flags | 0x18, 0);
    return ok;
}

// FUNCTION: 0x00090fc0 ?Activate@CB3OnlineDupNameMenuPage@@
// Makes this the current screen: the five names from the lobby, the list widget over them and the text box on its panel.
// `newAccount`: an account is being made, the name starts as the account form's; `personaExists` picks the text of the box.
// The do loop and `rowSprites` must stay as they are.
bool CB3OnlineDupNameMenuPage::Activate(bool newAccount, bool personaExists)
{
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    int n = 0;
    do {
        unsigned short *p = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x20;
        m_text[n++] = p;
    } while (n < NAMES);
    unsigned short *p = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x20;
    m_name = p;
    if (newAccount) {
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_NEW_ACCOUNT_STEP_2]);
        Utf8ToUnicode(g_menuFlow.m_onlineCreateAccount.m_name, m_name, 0x20);
    } else {
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_SELECT_EA_PERSONA]);
    }
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    for (int i = 0; i < NAMES; i++)
        Utf8ToUnicode(g_netSession.m_lobby.m_alternateNames[i], m_text[i], 0x20);

    // The list: the names that the server offers, then "choose a new name".
    SetListPos((CFeListPos *)&m_pos, 0, ROWS);
    SetItem(&m_items[0], m_text[0], false);
    SetItem(&m_items[1], m_text[1], false);
    SetItem(&m_items[2], m_text[2], false);
    SetItem(&m_items[3], m_text[3], false);
    SetItem(&m_items[4], m_text[4], false);
    SetItem(&m_items[ROW_NEW_NAME], g_textBank->strings[TEXT_CHOOSE_NEW_NAME], false);

    // CB3ScrollVSelectComponent::Setup (0xE2D80, frontend/widgets/scrollvselect.cpp) written out: five rows, the third
    // selected, centred labels.
    CB3ScrollVSelectComponent *w = &g_widgetMgr.m_scrollVSelect;
    CFeListPos *list = (CFeListPos *)&m_pos;
    int tex = g_frontEndShared.m_spritePool.m_rootNode;
    w->m_active = true;
    float width = krMenuPageRightEdge - 30.0f - 64.0f;
    w->m_0B = false;
    int layer = w->m_layer;
    int rowLayer = layer + 1;
    w->m_maxTextWidth = width;
    w->m_arrowX = krOnlineDownArrowAnchorX;
    w->m_x = krLobbyLabelPivotX;
    w->m_pivotX = 0.5f;
    w->m_rows = 5;
    w->m_list = list;
    w->m_items = (CMenuItem *)m_items;
    w->m_showGreyed = false;
    w->m_centreRow = 2;
    w->m_shown = -1;
    w->m_top = krScrollLobbyAnchorY - krRowPitch * 2.0f;
    w->m_pulseTime = -1.0f;
    CFeSpriteDef **rowSprites = w->m_labels;
    for (int i = 0; i < w->m_rows; i++) {
        rowSprites[i] = NewRowSprite(tex, rowLayer);
        w->LayoutLabel(i);
    }
    // The arrows above and below the list, dimmed at its ends, and the bar behind the selected row.
    w->m_upArrow = NewSprite(tex, layer);
    w->m_downArrow = NewSprite(tex, layer);
    CVec4 colour;
    colour = g_frontEndShared.colour;
    float y = (float)(w->m_rows - 1) * krRowPitch * 0.0f + w->m_top - krVSelectScrollArrowOffset;
    if (w->m_list->pos == 0)
        colour = g_frontEndShared.m_dimmed;
    SetImageHere((CFeSprite *)w->m_upArrow, CVec2(w->m_arrowX, y), CVec2(0.5f, 0.5f),
                 CVec2(17.0f, 9.0f), &colour, g_feSharedIconTextures[0], &g_iconRects[13].uv0, &g_iconRects[13].uv1, 0);
    CVec4 colour2;
    colour2 = g_frontEndShared.colour;
    // The down arrow sits below the last row: no `* 0.0f` as for the up arrow.
    float y2 = (float)(w->m_rows - 1) * krRowPitch + w->m_top;
    y2 += krVSelectScrollArrowOffset;
    if (w->m_list->pos == w->m_list->count - 1)
        colour2 = g_frontEndShared.m_dimmed;
    SetImageHere((CFeSprite *)w->m_downArrow, CVec2(w->m_arrowX, y2), CVec2(0.5f, 0.5f),
                 CVec2(17.0f, 9.0f), &colour2, g_feSharedIconTextures[0], &g_iconRects[14].uv0, &g_iconRects[14].uv1, 0);
    w->m_bar = NewSprite(tex, layer);
    SlideBarHere(w, 0.0f);

    // The box that says why another name is needed.
    if (personaExists)
        ShowPromptBox(&g_widgetMgr.m_text, 3, &kCaptionPosition, &kCaptionPivot, &kPanelAnchor, &g_nameEntryPanelPivot, &kPanelSize,
                      g_textBank->strings[TEXT_PERSONA_EXISTS], krMessageTextHeight);
    else
        ShowPromptBox(&g_widgetMgr.m_text, 3, &kCaptionPosition, &kCaptionPivot, &kPanelAnchor, &g_nameEntryPanelPivot, &kPanelSize,
                      g_textBank->strings[TEXT_ACCOUNT_NAME_EXISTS], krMessageTextHeight);
    m_state = STATE_LIST;
    m_newAccount = newAccount;
    g_widgetMgr.m_onScreenKeyboard.Prepare();
    return true;
}

// FUNCTION: 0x000919f0 ?Update@CB3OnlineDupNameMenuPage@@UAEXXZ
// Per-frame update while the screen is shown. The list: up/down move, accept on the last entry opens the keyboard but does
// nothing on the five names, back leaves. The keyboard: d-pad moves, accept presses the key, the triggers are shift and
// caps lock, Black and White change page, back closes it. Then it waits for the lobby request: success leaves, and so does
// error -7 with RESULT_NAME_TAKEN; any other failure shows its message.
void CB3OnlineDupNameMenuPage::Update()
{
    CONV_ALIGN_NEED();                  // ONLY-MATCHING
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_onScreenKeyboard;
    switch ((unsigned char)m_state) {
    case STATE_FAILED:
        if (g_widgetMgr.m_messageBox.Poll(0, true) != ANSWER_OK)
            return;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        m_state = STATE_LIST;
        return;
    case STATE_LIST:
        if (g_game.input.MenuUp(0) && ((CFeListPos *)&m_pos)->Prev())
            return;
        if (g_game.input.MenuDown(0) && ((CFeListPos *)&m_pos)->Next())
            return;
        if (g_game.input.MenuAccept(0)) {
            if (m_pos != ROW_NEW_NAME)
                return;
            m_state = STATE_KEYBOARD;
            w.Show(true, 0);
            w.SetAllowableCharacters(TEXT_LETTERS_NAME);
            w.SetText(m_name, false);
            w.m_maxLength = 0x11;
            return;
        }
        if (g_game.input.MenuBack(0))
            OnlineScreenBack(CFrontEndShared::RESULT_BACK);
        return;
    case STATE_KEYBOARD: {
        if (g_game.input.MenuLeft(0)) {
            w.SelectNextLeft();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuRight(0)) {
            w.SelectNextRight();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuUp(0)) {
            w.SelectNextUp();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuDown(0)) {
            w.SelectNextDown();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            w.PressKey(w.m_selectedKey);
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressedLeftTrigger(0)) {
            w.PressShift();
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressedRightTrigger(0)) {
            g_sfx.PlayKbSelect();
            w.PressCapsLock();
            return;
        }
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[kMenuBlack].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                w.PressSymbols();
                return;
            }
        }
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[kMenuWhite].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                w.PressAccents();
                return;
            }
        }
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayKbDelete();
            CloseKeyboard();
        }
        return;
    }
    case STATE_WAITING:
        CLobbyClient *lobby = &g_netSession.m_lobby;    // must be called through a pointer (a virtual call)
        switch (lobby->GetLobbyStatus()) {
        case LOBBYREQ_PENDING:
            return;
        case LOBBYREQ_DONE:
            OnlineScreenAccept();
            return;
        case LOBBYREQ_FAILED: {
            int code = g_netSession.m_lobby.m_lastError;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_requestDone = true;
            if (code != -7) {
                m_state = STATE_FAILED;
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                const unsigned short **strings = g_textBank->strings;
                const unsigned short *text = strings[g_netSession.ErrorTextId(code)];
                const unsigned short *button1 = 0;
                const unsigned short *button2 = 0;
                if (g_promptButtons[MSGBOX_OK].first <= 9)
                    button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].first]];
                if (g_promptButtons[MSGBOX_OK].second <= 9)
                    button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].second]];
                g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_OK, text, button1, button2, ANSWER_OK, false);
                return;
            }
            g_frontEndShared.m_result = CFrontEndShared::RESULT_NAME_TAKEN;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
            return;
        }
        }
        return;
    }
}

// FUNCTION: 0x00091f10 ?ConfirmName@CB3OnlineDupNameMenuPage@@
// The name was typed: converts it, checks its length (4..16; `name` holds only 15) and that it does not start with
// a digit, then registers the account and waits, or shows what is wrong. Without a new account it sends nothing but waits too.
void CB3OnlineDupNameMenuPage::ConfirmName()
{
    if (m_state != STATE_KEYBOARD)
        return;
    g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
    char gender[2];
    char born[9];
    char name[0x10];
    UnicodeToUtf8(g_widgetMgr.m_onScreenKeyboard.m_text, name, 0x10);
    Utf8ToUnicode(name, m_name, 0x20);
    if (strlen(name) > 0x10 || strlen(name) < 4) {
        m_state = STATE_FAILED;
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_ACCOUNT_NAME_LENGTH], ANSWER_OK, false);
        return;
    }
    if (name[0] >= '0' && name[0] <= '9') {
        m_state = STATE_FAILED;
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_ACCOUNT_NAME_INVALID], ANSWER_OK, false);
        return;
    }
    if (m_newAccount) {
        CB3OnlineCreateAccountState *form = &g_menuFlow.m_onlineCreateAccount;
        _snprintf(born, 9, "%4d%02d%02d", form->m_year, form->m_month, form->m_day);
        *(short *)gender = form->m_male ? 0x4D : 0x46;       // 'M' or 'F'; must be ints
        strncpy(form->m_name, name, 0x20);
        SLobbyAccount account;
        account.m_name = form->m_name;
        account.m_password = form->m_password;
        account.m_mail = form->m_email;
        account.m_parentMail = form->m_parentEmail;
        account.m_born = born;
        account.m_gender = gender;
        account.m_contactMe = *(bool *)&form->m_contactMe;
        account.m_shareInfo = *(bool *)&form->m_shareInfo;
        account.m_from = form->m_country;
        account.m_lang = form->m_language;
        g_netSession.m_lobby.RegisterAccount(&account);
    }
    m_state = STATE_WAITING;
    FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_SIGNING_IN_TO_EA_DOTS], ANSWER_NONE, false);
}

// FUNCTION: 0x00092140 ?CloseKeyboard@CB3OnlineDupNameMenuPage@@
// Closes the keyboard. Called by Update and the flow state (0x6CC60).
void CB3OnlineDupNameMenuPage::CloseKeyboard()
{
    if (m_state == STATE_KEYBOARD) {
        m_state = STATE_LIST;
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
CVec2 g_nameEntryPanelPivot(0.0f, 0.0f);                           // 0x004A2ED0
// ==== end of data ====
