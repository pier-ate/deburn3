// The online lobby menu object at 0x564490 (config/tu_split.csv tu 264, 0xA6EE0-0xA9560,
// .CRT$XCU segment 250: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/screens_online_004.h"
#include <string.h>
#include "audio/sfxplayer.h"
#include "cg1/unicode.h"
#include "frontend/screenmgr.h"          // g_feFade
#include "frontend/feicons.h"            // CFeSpriteDef::SetupAnchoredRect
#include "net/fesprites.h"               // CFeSpriteSetup::SetupPanelEx
#include "frontend/C_vt_003AB5D8.h"
#include "frontend/online/screens_C_vt_003ABE14.h"   // OnlineShowPrompt
#include "frontend/online/screens_C_vt_003ABF04.h"   // g_feTextHeap
#include "frontend/online/screens_C_vt_003ABF34.h"   // OnPlayerName
#include "frontend/online/onlinefe.h"                // g_buddyClient, g_onlineLocales
#include "frontend/C_vt_003AB540.h"
#include "cg1/wstring.h"
#include "cg1/buddyclient.h"
#include "net/netsession_min.h"
#include "core/textbank.h"
#include "game/raceobj.h"
#include "core/conv.h"

// FUNCTION: 0x000a6ee0 ?Open@COnlineScreen3ABDF4@@QAE_NXZ
// (esc126: HarnessOpen calls Open after ALIGN_PROVIDER(), the game's caller 0x6EEE0 being realign8; `wide` is [100];
// esc128: the last register, Func_A86D0's this in EAX, came from addressing A86D0's tables from `this`.)
// Becomes the current screen: reserves the row texts, shows the lobby's name and the page widgets,
// resets the menu and (unless the buddy client is in state 6) logs the player in to the buddy service
// under the lobby name.
bool COnlineScreen3ABDF4::Open()
{
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = this;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    unsigned short **row = m_rows;
    int n = 9;
    do {
        unsigned short *text = g_feTextHeap;
        g_feTextHeap += 0x20;
        *row = text;
        row++;
        n--;
    } while (n != 0);
    unsigned short *text = g_feTextHeap;
    g_feTextHeap += 0x20;
    m_454 = text;
    text = g_feTextHeap;
    g_feTextHeap += 0x20;
    m_458 = text;
    Utf8ToUnicode(g_netSession.m_lobby.m_room + 0x1C, m_458, 0x20);
    g_widgetMgr.m_w0A98.SetText(14, m_458);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x145, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w4160.Func_C1970(1);
    g_netSession.m_lobby.m_buddyCb[0] = (int)OnPlayerName;
    g_netSession.m_lobby.m_buddyCb[1] = (int)this;
    g_widgetMgr.m_w0F40.Func_CD7F0();
    ResetMenu();
    Func_A86D0();

    const unsigned short *format = g_textBank->strings[0xBF1];
    struct { unsigned short text[30]; const unsigned short *override; } lobbyName;
    lobbyName.override = 0;
    Utf8ToUnicode(g_netSession.m_lobby.m_room + 0x1C, lobbyName.text, 30);
    const unsigned short *name = lobbyName.override;
    if (name == 0)
        name = lobbyName.text;
    unsigned short wide[100];
    WStrFormat(wide, format, name, 0, 0, 0);
    char user[104];
    char password[104];
    UnicodeToUtf8(wide, user, 100);
    UnicodeToUtf8(g_textBank->strings[0xBF3], password, 100);
    const char *locale = g_onlineLocales[g_language];
    strncpy(g_buddyClient.m_user, user, 100);
    strncpy(g_buddyClient.m_password, password, 100);
    strncpy(g_buddyClient.m_locale, locale, 3);
    if (g_buddyClient.m_state != BUDDYSTATE_6) {
        g_buddyClient.m_state = BUDDYSTATE_ONLINE;
        BuddyApiLogin(g_buddyClient.m_ref, g_buddyClient.m_password, g_buddyClient.m_locale);
        BuddyApiPresence(g_buddyClient.m_ref, 1, g_buddyClient.m_presence, &g_buddyClient, 0);
    }
    return true;
}

// FUNCTION: 0x000a7130 ?Slot0@COnlineScreen3ABDF4@@
// The per-frame update: dispatches on the menu state once the screen is fully faded in.
void COnlineScreen3ABDF4::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    switch ((unsigned char)m_state) {
    case STATE_MENU:
    case STATE_WAITING:
        UpdateMenu();
        return;
    case STATE_1:
        Func_A7410();
        return;
    case STATE_GAMELIST:
        Func_A76D0();
        return;
    case STATE_3:
        Func_A7A00();
        return;
    case STATE_4:
        PollLeavePrompt();
        return;
    case STATE_5:
        Func_A9120();
        return;
    case STATE_6:
        PollPrompt6();
        return;
    case STATE_7:
        Func_A8F80();
        return;
    case STATE_LEAVEPROMPT:
        PollLobbyRequest();
        break;
    }
}

// FUNCTION: 0x000a8b80 ?CloseMenuWidget@@YAXXZ
// Closes the menu widget (g_widgetMgr+0xAC4) if it is open. Inlined in most callers; this is the
// out-of-line copy (a tail jump to the widget's Release).
inline void CloseMenuWidget()
{
    if (g_widgetMgr.m_w0AC4.m_active)
        g_widgetMgr.m_w0AC4.Release();
}

// FUNCTION: 0x000a7ff0 ?ResetMenu@COnlineScreen3ABDF4@@ (NONMATCHING items[2]/[3] stores go through ESI+0x10 instead of EDI+0x40 (6 lines); tried: local items pointer placement (before [2], before [3], at top), m_items everywhere with list local or &m_list (lea esi then hoists one item earlier, 33), items only for [3] (11); suspect: game's lea esi sits before [2] without feeding the stores: maybe an inlined helper taking items/list params; best score 6)
// Back to the four-entry main menu (this EDI); leaves any lobby game still open.
void COnlineScreen3ABDF4::ResetMenu()
{
    CONV_ALIGN_NEED();      // W in the game: PollLeavePrompt 0xA8E60 pads for it (esc97)
    m_state = STATE_MENU;
    m_items[0].text = g_textBank->strings[0x417];
    m_items[0].enabled = false;
    m_items[0].highlight = false;
    m_items[1].text = g_textBank->strings[0x416];
    m_items[1].enabled = false;
    m_items[1].highlight = false;
    CMenuItem *items = m_items;
    items[2].text = g_textBank->strings[0x399];
    items[2].enabled = false;
    items[2].highlight = false;
    items[3].text = g_textBank->strings[0x418];
    items[3].enabled = false;
    items[3].highlight = false;
    CFeListPos *list = &m_list;
    list->pos = 0;
    list->count = 4;
    CloseMenuWidget();
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, items, false, kScreenWidth, false);
    g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x145, 3);
    if (g_fe_57BD1C) {
        m_state = STATE_WAITING;
        g_netSession.Func_1B7CC0();
        g_netSession.m_lobby.LeaveGame();
    }
}

// Layout data of the game list (pairs of floats in .data 0x405870..0x405880).
static CVec2 s_listAnchor(32.0f, 128.0f);       // 0x405870
static CVec2 s_listSize(241.0f, 240.0f);        // 0x405878
static CVec2 s_listPivot(0.5f, 0.0f);           // 0x405880
extern CVec4 g_feListColour;            // 0x00557980 (placeholder name)
extern CVec2 g_feScrollAnchor;          // 0x0056EEF0 (placeholder name)
extern float g_feScrollHeight;          // 0x0056EF10 (placeholder name)

// FUNCTION: 0x000a8330 ?Func_A8330@COnlineScreen3ABDF4@@QAEXXZ (NONMATCHING only the EAX/ECX arg set-up order of SetupAnchoredRect: game mov eax,size before lea ecx,pivot; tried: do-while loop, real Alloc body, dropping g_feScrollHeight from the stand-in escape array fixed the schedule 30->6; sv68_02 also tried: text kept only in box.m_0c, size via a local pointer, &m_pad58[0], zero built by two stores (all score 6); suspect: the box block is an inline expansion of C_vt_003AB4A8::Func_ED090 0xED090 (same Alloc/SetupAnchoredRect/SetupPanelEx shape, MATCHing), so try box.Func_ED090(true, &s_listAnchor, &zero, &s_listSize, m_pad58, false) through an inline copy, else the esc45 (pivot, size) declaration swap; best score 6)
// Opens the game list (state 2): a framed text box with a background panel, the scroll bar and
// the page hint, and clears the nine row styles to the fade colour (this EDI).
void COnlineScreen3ABDF4::Func_A8330()
{
    CVec2 zero(0.0f, 0.0f);
    m_state = STATE_GAMELIST;
    m_scroll = 0;
    C_vt_003AB4A8 &box = g_widgetMgr.m_w49D0;
    int root = g_feTexDict.m_textureId;
    box.m_active = true;
    box.m_0B = false;
    box.m_flags = 1;
    box.Raw<int>(0x1C) = 0;
    CFeSpriteDef *text = g_feTexDict.Alloc(root, box.m_layer + 1);
    box.m_0c = text;
    text->SetupAnchoredRect(&s_listSize, &zero, m_pad58, &s_listAnchor, &g_feListColour);
    if (box.m_flags & 1) {
        CFeSpriteSetup *back = (CFeSpriteSetup *)g_feTexDict.Alloc(root, box.m_layer);
        box.m_10 = (int)back;
        if (box.m_flags & 2)
            back->SetupPanelEx(&s_listAnchor, &zero, &((CFeSpriteDef *)box.m_0c)->size, 0x1F, 0);
        else
            back->SetupPanelEx(&s_listAnchor, &zero, &s_listSize, 0x1F, 0);
    }
    m_gameList.pos = 0;
    CFeListPos *gameList = &m_gameList;
    gameList->count = 9;
    C_vt_003AB590 &bar = g_widgetMgr.m_w4A10;
    bar.Raw<CFeListPos *>(0x0C) = gameList;
    bar.m_active = true;
    bar.m_0B = false;
    bar.Raw<int>(0x18) = -1;
    bar.Raw<int>(0x1C) = 0;
    bar.Raw<void *>(0x10) = box.m_0c;
    CFeListPos *scrollList = (CFeListPos *)&m_24;
    scrollList->pos = 0;
    scrollList->count = 9;
    g_widgetMgr.m_w6078.Init(&s_listPivot, scrollList, &g_feScrollAnchor, g_feScrollHeight);
    g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x145, 3);
    CVec4 *style = &Style(0);
    int n = 9;
    do {
        *style = *(CVec4 *)&g_feFade;
        style = (CVec4 *)((char *)style + 0x50);
    } while (--n);
}

// FUNCTION: 0x000a8e40
// Enumeration callback (0x1BB4B0, user = the menu): keeps the name of the entry.
bool OnlineMenuNameCallback(const char *name, int a1, int a2, int a3, int a4, int a5, int a6,
                            int a7, COnlineScreen3ABDF4 *menu)
{
    strncpy(menu->m_name, name, sizeof(menu->m_name));
    return true;
}

// FUNCTION: 0x000a71e0 ?UpdateMenu@COnlineScreen3ABDF4@@
// States 0 and 9: the main menu (this EAX). Accept runs the selected entry, back asks to leave.
// Cases 0 and 1 each carry the whole accept tail: the duplicated zero stores (counted before the
// identical tails are merged) are what give the game its constant zero in EBX (esc50).
void COnlineScreen3ABDF4::UpdateMenu()
{
    if (m_state == STATE_WAITING) {
        // Called through a pointer: the game's call is virtual.
        CLobbyClient *lobby = &g_netSession.m_lobby;
        if (lobby->GetRequestStatus() == LOBBYREQ_PENDING)
            return;
        m_state = STATE_MENU;
    }
    if (g_race.input.MenuAccept(0)) {
        switch (m_list.pos) {
        case 0:
            g_feScreenPhase = 3;
            g_fe_557A6C = g_race.input.m_b38;
            g_fe_557A68 = 1;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            PlayFeStartSound();
            return;
        case 1:
            g_feScreenPhase = 3;
            g_fe_557A6C = g_race.input.m_b38;
            g_fe_557A68 = 1;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            PlayFeStartSound();
            return;
        case 2:
            CloseMenuWidget();
            Func_A80F0();
            g_sfx.Func_141440();
            return;
        case 3:
            CloseMenuWidget();
            Func_A8330();
            g_sfx.Func_141440();
            return;
        }
    } else if (g_race.input.MenuBack(0)) {
        m_state = STATE_LEAVEPROMPT;
        FeSetPrompt(0, g_textBank->strings[0xC3E], 0xf, false);
        g_netSession.m_lobby.MoveToLobby();
    } else if (g_race.input.MenuUp(0) && m_list.pos != 0) {
        m_list.pos--;
    } else if (g_race.input.MenuDown(0) && m_list.Next()) {
    } else if (g_race.input.MenuPressed10(0)) {
        g_fe_557A68 = 0x24;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000a7410 ?Func_A7410@COnlineScreen3ABDF4@@QAEXXZ
// State 1 (the page list is shown, first view): navigation of the 0xF40 widget by the pads and the menu
// buttons; back (any pad's sixth repeat) restores the saved state; the sixteenth button leaves the screen.
void COnlineScreen3ABDF4::Func_A7410()
{
    CONV_STACK_THIS();
    C_vt_003AB5A8 &w = g_widgetMgr.m_w0F40;
    CPad *pads[kNumPads];
    g_race.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[6].pressed) {
            RestoreState();
            return;
        }
    }
    if (g_race.input.MenuLeft(0)) {
        w.Func_CE080();
    playBack:
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
        return;
    }
    if (g_race.input.MenuRight(0)) {
        w.Func_CE140();
        goto playBack;
    }
    if (g_race.input.MenuUp(0)) {
        w.Func_CE200();
        g_sfx.PlayKbMove();
        return;
    }
    if (g_race.input.MenuDown(0)) {
        w.Func_CE250();
        g_sfx.PlayKbMove();
        return;
    }
    if (g_race.input.MenuAccept(0)) {
        w.Func_CF2E0(w.m_page.type, w.m_page.index);
        g_sfx.PlayKbSelect();
        return;
    }
    if (g_race.input.MenuPressed12(0)) {
        w.Func_CDF80();
        g_sfx.PlayKbSelect();
        return;
    }
    if (g_race.input.MenuPressed13(0)) {
        w.SelectPage2();
        g_sfx.PlayKbSelect();
        return;
    }
    g_race.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        bool pressed = false;
        if (p)
            pressed = p->menu.rep[14].pressed != 0;
        if (pressed) {
            w.SelectPage3();
            g_sfx.PlayKbSelect();
            return;
        }
    }
    g_race.input.GetPads(pads, 0);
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
    if (g_race.input.MenuPressed10(0)) {
        bool started = g_sfx.m_started;
        float timer = g_fe_557838;
        g_fe_557A68 = 0x24;
        g_feFlag_55927F = false;
        g_feScreenTimer = timer;
        g_feScreenPhase = 3;
        if (!started) {                     // PlayFeStartSound
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
    }
}

// CFeListPos::Next 0xCBDC0 as LTCG expanded it here.
static inline bool ListNextInline(CFeListPos *l)
{
    if (l->pos + 1 >= l->count)
        return false;
    l->pos++;
    return true;
}

// CFeListPos::SetCount as LTCG expanded it here; returns the clamped position, which the caller adds to the
// scroll (the game adds the register: mov dx,cx; add dx,[m_scroll]).
static inline unsigned short ListSetCountInline(CFeListPos *l, int n)
{
    unsigned short p = l->pos;
    l->count = (unsigned short)n;
    if (p >= n)
        p = (unsigned short)(n - 1);
    l->pos = p;
    return p;
}

// FUNCTION: 0x000a76d0 ?Func_A76D0@COnlineScreen3ABDF4@@QAEXXZ (NONMATCHING esc128: the SetCount helper returns the clamped p and m_24 = p + m_scroll (29 -> 16, the Release vcall regalloc went with it); left: game `mov dx,cx; add dx,[m_scroll]` and stores m_26 before m_24, ours `mov ax,[m_scroll]; add ax,cx`, m_24 first; tried (all 16): q = p; q += scroll, short add, m_scroll + p, m_24 = p; m_24 += .., int p, the call inside the sum, a sum local, a short total local; m_26 before the call 19; best score 16)
// State 2 (the game list): refreshes the nine rows from the lobby list, then handles the pads: up/down
// move the cursor (scrolling at the ends), accept asks for the picked name, back returns to the menu.
void COnlineScreen3ABDF4::Func_A76D0()
{
    CPad *pads[kNumPads];
    LobbyListUpdate(g_netSession.m_lobby.m_3f0);
    int total = LobbyListCount(g_netSession.m_lobby.m_3f0);
    if (m_scroll >= total)
        m_scroll = total - 1;
    m_468 = 0;
    m_464 = -1;
    g_netSession.m_lobby.ListPlayers(m_scroll, m_scroll + 8, (LobbyPlayerListCb)OnlineMenuRowCallback, this);
    for (int i = m_468; i < 9; i++)
        *m_rows[i] = 0;
    int shown = total - m_scroll;
    if (shown >= 9)
        shown = 9;
    unsigned short p = ListSetCountInline(&m_gameList, shown);
    m_26 = (short)total;
    m_24 = (unsigned short)(p + m_scroll);
    unsigned __int64 flags = g_widgetMgr.m_w0D80.Raw<unsigned __int64>(0x10) | 4;
    Style(m_gameList.pos) = g_feFade.colour;
    if (g_widgetMgr.m_w0D80.m_active) {
        CFeWidget *w = &g_widgetMgr.m_w0D80;
        w->Release();
    }
    g_widgetMgr.m_w0D80.Func_D4700(flags, 3);
    g_race.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[kMenuUp].pressed) {
            if (m_gameList.pos) {
                m_gameList.pos--;
                return;
            }
            if (m_scroll > 0) {
                m_scroll--;
                return;
            }
            goto done;
        }
    }
    g_race.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[kMenuDown].pressed) {
            if (ListNextInline(&m_gameList))
                return;
            if (m_gameList.pos < total - m_scroll - 1) {
                m_scroll++;
                return;
            }
            goto done;
        }
    }
    if (g_race.input.MenuAccept(0)) {
        m_name[0] = 0;
        g_netSession.m_lobby.Vfn17(m_gameList.pos + m_scroll, (PlayerListCb)OnlineMenuNameCallback, this);
        if (m_name[0]) {
            CloseEntryWidgets();
            Func_A84A0();
        }
    } else if (g_race.input.MenuBack(0)) {
        CloseEntryWidgets();
        ResetMenu();
    } else if (g_race.input.MenuPressed10(0)) {
        bool started = g_sfx.m_started;
        float timer = g_fe_557838;
        g_fe_557A68 = 0x24;
        g_feFlag_55927F = false;
        g_feScreenTimer = timer;
        g_feScreenPhase = 3;
        if (!started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        return;
    }
done:
    Style(m_gameList.pos) = g_feColourSelected;
}

// FUNCTION: 0x000a7a00 ?Func_A7A00@COnlineScreen3ABDF4@@QAEXXZ (NONMATCHING the game pushes ebx/ebp/esi/edi at entry and keeps zero in EBX and the constant 3 in EBP (flagsB loaded into EBP first, then mov ebp,3 reused for the three D4700 style args and the phase store); ours uses immediates, flagsB in EBX and no constant registers; switch table/case structure, callee conventions and the sound block follow the disassembly; tried: Release stand-in clobbering EAX/EDX (made it keep flags in callee-saved regs), named kPromptStyle constant)
// State 0 (the main menu): shows the hints of the picked item, and on accept runs it (join a game,
// the chat page, the add-buddy page, ...); back leaves, up/down move the cursor.
void COnlineScreen3ABDF4::Func_A7A00()
{
    const int kPromptStyle = 3;
    unsigned __int64 flags = g_widgetMgr.m_w0D80.Raw<unsigned __int64>(0x10);
    if (m_items[m_list.pos].enabled)
        flags &= ~4ULL;
    else
        flags |= 4;
    g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(flags, kPromptStyle);
    if (g_race.input.MenuAccept(0) && !m_items[m_list.pos].enabled) {
        switch (m_list.pos) {
        case 0:
            if (m_464 == m_gameList.pos) {
                g_fe_557A68 = 0x2C;
                goto sound;
            } else {
                m_state = STATE_4;
                int busy = g_buddyClient.Block(m_name, (BuddyDoneT)OnlinePromptCallbackA, this);
                const unsigned short *const *strings = g_textBank->strings;
                const unsigned short *button1 = 0;
                const unsigned short *button2 = 0;
                if (!busy) {
                    const unsigned short *text = strings[0x51];
                    if (g_promptButtons[0].first <= 9)
                        button1 = strings[g_buttonTextIds[g_promptButtons[0].first]];
                    if (g_promptButtons[0].second <= 9)
                        button2 = strings[g_buttonTextIds[g_promptButtons[0].second]];
                    g_widgetMgr.m_w0E70.SetPromptTexts(0, text, button1, button2, 0xF, false);
                    g_widgetMgr.m_w0D80.Release();
                } else {
                    const unsigned short *text = strings[0x53];
                    if (g_promptButtons[4].first <= 9)
                        button1 = strings[g_buttonTextIds[g_promptButtons[4].first]];
                    if (g_promptButtons[4].second <= 9)
                        button2 = strings[g_buttonTextIds[g_promptButtons[4].second]];
                    g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
                    g_widgetMgr.m_w0D80.Release();
                    g_widgetMgr.m_w0D80.Func_D4700(4, kPromptStyle);
                }
                return;
            }
        case 1:
            m_state = STATE_5;
            g_widgetMgr.m_w0F40.Func_CDDD0(true, 0);
            g_widgetMgr.m_w0F40.Func_D0120(0x27E);
            g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x105, 0xF);
            return;
        case 2:
            g_fe_557A68 = 0x2C;
            goto sound;
        case 3: {
            m_state = STATE_7;
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[0x47];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[14].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[14].first]];
            if (g_promptButtons[14].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[14].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(7, text, button1, button2, 5, false);
            g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x104, 0xC);
            return;
        }
        case 4:
            g_fe_557A68 = 0x2A;
            goto sound;
        }
        return;
    } else if (g_race.input.MenuBack(0)) {
        if (g_widgetMgr.m_w0AC4.m_active)
            g_widgetMgr.m_w0AC4.Release();
        Func_A8330();
        return;
    } else if (g_race.input.MenuUp(0) && m_list.pos) {
        m_list.pos--;
        return;
    } else if (g_race.input.MenuDown(0) && m_list.pos + 1 < m_list.count) {
        m_list.pos++;
        return;
    } else if (g_race.input.MenuPressed10(0)) {
        g_fe_557A68 = 0x24;
        goto sound;
    }
    return;
sound:
    {
        float timer = g_fe_557838;
        bool started = g_sfx.m_started;
        g_feFlag_55927F = false;
        g_feScreenTimer = timer;
        g_feScreenPhase = 3;
        if (!started) {
            g_sfx.m_started = true;
            g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, g_sfx.m_enabled, 0.0f);
        }
    }
}

// FUNCTION: 0x000a7d50 ?Func_A7D50@COnlineScreen3ABDF4@@
// The text entry was confirmed. State 1: the typed line goes out as a lobby chat message (an empty
// line restores the previous state). State 5: it is sent as a buddy message to the picked name and
// the result prompt is shown; an empty line returns to the menu.
void COnlineScreen3ABDF4::Func_A7D50()
{
    char chat[0x80];
    char text[200];
    if (m_state == STATE_1) {
        const UTF16 *name = g_widgetMgr.m_w0F40.Raw<const UTF16 *>(0x30D4);
        if (WStrLen(name) > 0) {
            UnicodeToUtf8(name, chat, 0x80);
            g_netSession.m_lobby.SendChat(chat);
        } else {
            RestoreState();
        }
    } else if (m_state == STATE_5) {
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        const UTF16 *name = g_widgetMgr.m_w0F40.Raw<const UTF16 *>(0x30D4);
        if (WStrLen(name) > 0) {
            UnicodeToUtf8(name, text, 200);
            m_state = STATE_6;
            g_buddyClient.m_110Done = OnlineShowPrompt;
            g_buddyClient.m_110User = this;
            int error = BuddyTranslateError(BuddyApiSendText(g_buddyClient.m_ref, m_name, text,
                                                             BuddyErrorCallback, &g_buddyClient));
            if (error == 0) {
                g_widgetMgr.m_w4BF0.Func_BC490(text);
                if (g_widgetMgr.m_w0E70.m_active)
                    g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(0, g_textBank->strings[0x2C], 0xF, false);
            } else {
                if (g_widgetMgr.m_w0E70.m_active)
                    g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(2, g_textBank->strings[0xBA], 0, false);
            }
        } else {
            ResetMenu();
        }
    }
}

// FUNCTION: 0x000a7f50 ?RestoreState@COnlineScreen3ABDF4@@
// Leaves a pop-up state (1 or 5) for the state saved in m_45c and sets that state up again.
void COnlineScreen3ABDF4::RestoreState()
{
    if (m_state == STATE_1 || m_state == STATE_5) {
        m_state = m_45c;
        ::Func_A8BA0();
        if (m_state == STATE_MENU)
            ResetMenu();
        else if (m_state == STATE_GAMELIST)
            Func_A8330();
        else if (m_state == STATE_3)
            Func_A84A0();
    }
}

// FUNCTION: 0x000a7fa0 ?LeaveState@COnlineScreen3ABDF4@@
void COnlineScreen3ABDF4::LeaveState()
{
    char s = m_state;
    if (s == STATE_1)
        return;
    if (s != STATE_MENU) {
        if (s == STATE_GAMELIST) {
            CloseEntryWidgets();
            Func_A80F0();
            return;
        }
        if (s != STATE_3)
            goto done;
    }
    CloseMenuWidget();
done:
    Func_A80F0();
}

// Layout of the prompt help box (placeholder names; .data 0x406C80, 0x406C88, 0x4A3270).
extern CVec2 g_fe_406C80;
extern CVec2 g_fe_406C88;
extern CVec2 g_fe_4A3270;

// FUNCTION: 0x000a8ba0 (NONMATCHING frame 0x18, the global copies, SetupAnchoredRect, the operator* / operator- chain and the C21F0/SetupPanelEx calls match; left: root->pos store schedule (game loads m_root early, stores x as an integer from the temp, then y+2 through a stack copy; ours stores x through xmm0 and loads m_root late) so the register choice differs from there to the end; tried: named prod local, operator+ with CVec2(0,2), pos=off then pos.y fix, x/y separate stores, scoped anchor (fixed frame size))
// Sets up the help text box after a pop-up state (called from RestoreState): hides the prompt
// widget, copies the layout into the text widget g_widgetMgr+0x4160 and builds its frame sprites.
void Func_A8BA0()
{
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    C_vt_003AB540 &w = g_widgetMgr.m_w4160;
    w.Raw<CVec2>(0x848) = g_fe_4A3270;
    w.Raw<CVec2>(0x850) = g_fe_406C88;
    w.Raw<CVec2>(0x858) = g_fe_406C88;
    w.Raw<CVec2>(0x10) = g_fe_406C88;
    w.Raw<CVec2>(0x840) = g_fe_406C80;
    w.Raw<float>(0xA8) = 9.0f;
    {
        CVec2 anchor(w.Raw<float>(0x840), w.Raw<float>(0x844) - 1.0f);
        w.m_860->SetupAnchoredRect(&w.Raw<CVec2>(0x858), &w.Raw<CVec2>(0x848), &w.Raw<CVec2>(0x10), &anchor,
                                   &g_feListColour);
    }
    CVec2 off = w.Raw<CVec2>(0x840) - w.Raw<CVec2>(0x848) * w.Raw<CVec2>(0x850);
    w.m_root->pos = CVec2(off.x, off.y + 2.0f);
    w.m_root->size = CVec2(w.Raw<float>(0x850), w.Raw<float>(0x854));
    ((CFeSpriteSetup *)w.m_864)->SetupPanelEx(&w.Raw<CVec2>(0x840), &w.Raw<CVec2>(0x848),
                                              &w.Raw<CVec2>(0x850), 0x1E, 0);
    w.Func_C21F0(9);
}

// FUNCTION: 0x000a8d70 ?CloseEntryWidgets@@YAXXZ
void CloseEntryWidgets()
{
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Release();
    if (g_widgetMgr.m_w4A10.m_active) {
        g_widgetMgr.m_w4A10.m_active = false;
        if (g_widgetMgr.m_w4A10.Raw<void *>(0x14)) {
            g_feTexDict.Free(g_widgetMgr.m_w4A10.m_layer, g_widgetMgr.m_w4A10.Raw<void *>(0x14));
            g_widgetMgr.m_w4A10.Raw<void *>(0x14) = 0;
        }
    }
    if (g_widgetMgr.m_w6078.m_active)
        g_widgetMgr.m_w6078.Release();
}

// FUNCTION: 0x000a8dd0 ?OnlineMenuRowCallback@@
bool OnlineMenuRowCallback(const char *name, int a1, bool first, int a3, int a4, int a5, int a6,
                           int a7, COnlineScreen3ABDF4 *menu)
{
    Utf8ToUnicode(name, menu->m_rows[menu->m_468], 0x20);
    if (first)
        menu->m_464 = menu->m_468;
    menu->Style(menu->m_468) = g_feFade.colour;
    menu->m_468++;
    return true;
}

// FUNCTION: 0x000a8ea0 ?PollLobbyRequest@COnlineScreen3ABDF4@@ (NONMATCHING block order: the game tests status 1, then 2, with the case-2 transition inline and the case-1 block after it; ours hoists the 0/1 constants and puts the flag block first; tried: switch/fallthrough, if-else chain, duplicate OnlineScreenBack per case)
// State 8 (waiting for the lobby while leaving): any answer backs out of the screen.
void COnlineScreen3ABDF4::PollLobbyRequest()
{
    // Called through a pointer: the game's call is virtual.
    CLobbyClient *lobby = &g_netSession.m_lobby;
    switch (lobby->GetRequestStatus()) {
    case LOBBYREQ_FAILED:
        lobby->m_failed = false;
        lobby->m_busy = false;
        lobby->m_aborted = true;
        // fall through
    case LOBBYREQ_DONE:
        OnlineScreenBack(3);
        break;
    }
}

// FUNCTION: 0x000a8e60 ?PollLeavePrompt@COnlineScreen3ABDF4@@
void COnlineScreen3ABDF4::PollLeavePrompt()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        CloseMenuWidget();
        ResetMenu();
    }
}

// FUNCTION: 0x000a9120 ?Func_A9120@COnlineScreen3ABDF4@@QAEXXZ (NONMATCHING block layout: the game lays out the Left arm (CE080 + shared Play tail) right after the pad loop, then the back arm (Play, CDDD0, Release, A84A0), then Right/Up/...; we put the back arm first, inside the loop; same family as State1 0xAFF30; tried: back arm inside loop, goto back label placed after the Left arm)
// State 5 (the page list is shown): navigation of the 0xF40 widget by the pads and the menu buttons;
// back (any pad's sixth repeat) returns to the main menu.
void COnlineScreen3ABDF4::Func_A9120()
{
    CONV_STACK_THIS();
    C_vt_003AB5A8 &w = g_widgetMgr.m_w0F40;
    CPad *pads[kNumPads];
    g_race.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[6].pressed) {
            g_sfx.Play(g_sfx.m_channelB, 0x87F985B778000000ui64, 0.3f, 1.0f, false, 0.0f);
            w.Func_CDDD0(false, 0);
            CloseMenuWidget();
            Func_A84A0();
            return;
        }
    }
    if (g_race.input.MenuLeft(0)) {
        w.Func_CE080();
    playBack:
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
        return;
    }
    if (g_race.input.MenuRight(0)) {
        w.Func_CE140();
        goto playBack;
    }
    if (g_race.input.MenuUp(0)) {
        w.Func_CE200();
        g_sfx.PlayKbMove();
        return;
    }
    if (g_race.input.MenuDown(0)) {
        w.Func_CE250();
        g_sfx.PlayKbMove();
        return;
    }
    if (g_race.input.MenuAccept(0)) {
        w.Func_CF2E0(w.m_page.type, w.m_page.index);
        g_sfx.PlayKbSelect();
        return;
    }
    if (g_race.input.MenuPressed12(0)) {
        w.Func_CDF80();
        g_sfx.PlayKbSelect();
        return;
    }
    if (g_race.input.MenuPressed13(0)) {
        w.SelectPage2();
        g_sfx.PlayKbSelect();
        return;
    }
    g_race.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        bool pressed = false;
        if (p)
            pressed = p->menu.rep[14].pressed != 0;
        if (pressed) {
            w.SelectPage3();
            g_sfx.PlayKbSelect();
            return;
        }
    }
    g_race.input.GetPads(pads, 0);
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
}

// FUNCTION: 0x000a93b0 ?PollPrompt6@COnlineScreen3ABDF4@@
void COnlineScreen3ABDF4::PollPrompt6()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        Func_A84A0();
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000a9420 ?OnlinePromptCallbackA@@YAXDPAX@Z
void OnlinePromptCallbackA(char flag, void *user)
{
    if (flag) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x52], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x53], 0, false);
    }
    g_widgetMgr.m_w0D80.Func_D4700(4, 3);
}

// FUNCTION: 0x000a94c0 ?OnlinePromptCallbackB@@YAXDPAX@Z
void OnlinePromptCallbackB(char flag, void *user)
{
    if (flag) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x49], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x4a], 0, false);
    }
    g_widgetMgr.m_w0D80.Func_D4700(4, 3);
}

// FUNCTION: 0x000a8f80 ?Func_A8F80@COnlineScreen3ABDF4@@QAEXXZ
// State 7: the "add buddy" prompt was answered. Accept (4) sends the request for the picked name
// and shows the matching result prompt; 5 goes back to state 3; 0 (cancel) leaves for the main menu.
void COnlineScreen3ABDF4::Func_A8F80()
{
    int answer = g_widgetMgr.m_w0E70.Poll(0, true);
    if (answer == 4) {
        g_buddyClient.m_F0Done = (BuddyDoneT)OnlinePromptCallbackB;
        g_buddyClient.m_F0User = this;
        int error = BuddyTranslateError(
            BuddyApiNamedRequest(g_buddyClient.m_ref, m_name, BuddyF0Callback, &g_buddyClient));
        if (error == 0) {
            BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
            if (entry)
                BuddyRosterSetMark(entry, error);
            g_widgetMgr.m_w0E70.Func_CCC90();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[0x48];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[0].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[0].first]];
            if (g_promptButtons[0].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[0].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(0, text, button1, button2, 0xF, false);
            g_widgetMgr.m_w0D80.Release();
        } else {
            g_widgetMgr.m_w0E70.Func_CCC90();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[0x4A];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[2].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
            if (g_promptButtons[2].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
            g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(4, 3);
        }
    } else if (answer == 5) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        m_state = STATE_3;
    } else if (answer == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        CloseMenuWidget();
        ResetMenu();
    }
}

// FUNCTION: 0x000a84a0 ?Func_A84A0@COnlineScreen3ABDF4@@QAEXXZ (NONMATCHING this=EDI and the flag logic match; the game computes &m_items (ESI) and &m_list (EBP) inside each arm of the m_464 test and keeps ESI/EBX/EBP saved (sub esp,8 + 3 pushes), ours hoists the leas before the compare (EBX) and saves fewer registers; tried: top locals, per-arm locals, phi locals, direct m_items/m_list)
// State 3: rebuilds the buddy-name menu for the picked name. The roster entry's pending / online /
// invited / blocked flags choose which of the five rows are greyed out (this EDI).
void COnlineScreen3ABDF4::Func_A84A0()
{
    CONV_ALIGN_NEED();      // W in the game: PollPrompt6 0xA93B0 pads for it (esc97)
    BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    bool pending = entry ? BuddyRosterIsPending(entry) == 1 : false;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    bool online = entry ? BuddyRosterFlag(entry) == 1 : false;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    bool invited = entry ? BuddyRosterIsInvited(entry) == 1 : false;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    bool blocked = entry ? BuddyRosterIsBlocked(entry) == 1 : false;
    bool plain = !pending && !invited && !blocked;
    if (m_464 == m_gameList.pos) {
        m_items[0].text = g_textBank->strings[0x4f];
        m_items[0].enabled = false;
        m_items[0].highlight = false;
        m_list.count = 1;
    } else {
        m_items[0].text = g_textBank->strings[0x4e];
        m_items[0].enabled = !(plain && g_buddyClient.m_connected);
        m_items[0].highlight = false;
        m_items[1].text = g_textBank->strings[0x1c];
        m_items[1].enabled = !(pending && g_buddyClient.m_connected);
        m_items[1].highlight = false;
        m_items[2].text = g_textBank->strings[0x4f];
        m_items[2].enabled = false;
        m_items[2].highlight = false;
        m_items[3].text = g_textBank->strings[0x1f];
        m_items[3].enabled = online || !g_buddyClient.m_connected;
        m_items[3].highlight = false;
        m_items[4].text = g_textBank->strings[0x42b];
        m_items[4].enabled = false;
        m_items[4].highlight = false;
        m_list.count = 5;
    }
    m_list.pos = 0;
    CloseMenuWidget();
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &m_list, m_items, false, kScreenWidth, false);
    m_state = STATE_3;
    g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x145, 3);
}

extern CVec2 g_fe_406C60;               // 0x00406C60 (placeholder names: the help box layout, 0xA80F0)
extern CVec2 g_fe_406C68;               // 0x00406C68
extern CVec2 g_fe_406C70;               // 0x00406C70
extern CVec2 g_fe_406C78;               // 0x00406C78

// The menu's row table: 9 cell styles of 0x50 bytes from +0x160 (colour at +0x20), a table of 9
// {fit, text, style} callbacks at +0xF0 and two column tables ({a, b, flag}) at +0x78 and +0xE4.
struct CFeStyledCell;
extern CFont *g_fontSmall;              // 0x004D6188
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const struct CFeIconXform *xf, CFeStyledCell *cell);  // 0x001C3750 (render2d_005.cpp)
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);                                                                      // 0x001C4750
struct SMenuCol { float a, b; bool flag; };                 // 0xC
struct SMenuCellFns { void *fit; void *text; void *style; };   // 0xC
struct SMenuStyle                                           // 0x50
{
    char            m_00[0x20];
    CVec4           colour;                                 // +0x20
    CVec2           pos;                                    // +0x30
    char            m_38[8];
    float           size;                                   // +0x40
    CFont          *font;                                   // +0x44
    unsigned short *text;                                   // +0x48
    int             m_4c;
};

// FUNCTION: 0x000a86d0 ?Func_A86D0@COnlineScreen3ABDF4@@QAEXXZ (NONMATCHING frame 0x14 vs 8, the 9 unrolled style/callback records are interleaved differently (game: colour copy, floats via [esp+8]/[esp+0xc] temps, table words in between) and the column tables are written in another order; behaviour is the same; esc128: every table addressed from `this` (no cols/extra/fns/styles pointer locals) gives this=EAX as in the game (was EDX, which cost the caller 0xA6EE0 its MATCH) and 483 -> 407; pointer locals for cols/extra/fns only: 480)
// Fills the menu's row styles: every row gets the normal colour, the small font and its text slot; the
// column tables start at 8 / 26 (and 216 for the extra column).
void COnlineScreen3ABDF4::Func_A86D0()
{
    RawAt<unsigned short *>(this, 0x74) = m_454;
    RawAt<CVec2>(this, 0x58) = CVec2(-1.0f, -1.0f);
    RawAt<SMenuCol *>(this, 0x68) = &RawAt<SMenuCol>(this, 0x78);
    RawAt<SMenuCol *>(this, 0x6C) = &RawAt<SMenuCol>(this, 0xE4);
    RawAt<SMenuCellFns *>(this, 0x70) = &RawAt<SMenuCellFns>(this, 0xF0);
    RawAt<int>(this, 0x60) = 9;
    RawAt<int>(this, 0x64) = 1;
    RawAt<SMenuCol>(this, 0xE4).a = 8.0f;
    RawAt<SMenuCol>(this, 0xE4).b = 216.0f;
    RawAt<SMenuCol>(this, 0xE4).flag = false;
    RawAt<SMenuCol>(this, 0x78).a = 8.0f;
    RawAt<SMenuCol>(this, 0x78).b = 26.0f;
    RawAt<SMenuCol>(this, 0x78).flag = false;
    for (int i = 1; i < 9; i++) {
        (&RawAt<SMenuCol>(this, 0x78))[i].a = 0.0f;
        (&RawAt<SMenuCol>(this, 0x78))[i].b = 26.0f;
        (&RawAt<SMenuCol>(this, 0x78))[i].flag = false;
    }
    for (int i = 0; i < 9; i++) {
        SMenuStyle &s = (&RawAt<SMenuStyle>(this, 0x160))[i];
        s.colour = g_feFade.colour;
        s.size = 26.0f;
        s.font = g_fontSmall;
        s.text = m_rows[i];
        s.m_4c = 0;
        s.pos = CVec2(0.0f, 0.5f);
        SMenuCellFns &f = (&RawAt<SMenuCellFns>(this, 0xF0))[i];
        f.fit = (void *)DrawFeCellFitB;
        f.text = (void *)(void (*)(CVec2 *, int, CFeStyledCell *))FeDrawCellText;
        f.style = &s;
    }
}

// FUNCTION: 0x000a80f0 ?Func_A80F0@COnlineScreen3ABDF4@@QAEXXZ (NONMATCHING prelude, widget calls, global copies and frame match; same unsolved schedule as Func_A8BA0 after SetupAnchoredRect (game loads m_root early and stores pos.x as an integer from the temp; ours loads m_root late via xmm0), plus the EAX/ECX arg-load order of SetupAnchoredRect; tried: root local, named q copy, separate x/y stores)
// Enters state 1 (remembering the old state in m_45c): closes the arrows widget and builds the
// framed help text box with the prompt hint (this EAX). The box is laid out like Func_A8BA0's.
void COnlineScreen3ABDF4::Func_A80F0()
{
    m_45c = m_state;
    m_state = STATE_1;
    CloseMenuWidget();
    g_widgetMgr.m_w0F40.Func_CDDD0(true, 0);
    g_widgetMgr.m_w0F40.m_3208 = 0x27E;
    g_widgetMgr.m_w0F40.Func_CED80B(g_widgetMgr.m_w0F40.m_18 ^ g_widgetMgr.m_w0F40.m_19,
                                    g_widgetMgr.m_w0F40.m_1A, g_widgetMgr.m_w0F40.m_1B);
    g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x40000144, 0xF);
    C_vt_003AB540 &w = g_widgetMgr.m_w4160;
    w.Raw<CVec2>(0x840) = g_fe_406C60;
    w.Raw<CVec2>(0x848) = g_fe_406C68;
    w.Raw<CVec2>(0x850) = g_fe_406C70;
    w.Raw<CVec2>(0x858) = g_fe_406C78;
    w.Raw<CVec2>(0x10) = g_fe_406C78;
    w.Raw<float>(0xA8) = 16.0f;
    {
        CVec2 anchor(w.Raw<float>(0x840), w.Raw<float>(0x844) - 1.0f);
        w.m_860->SetupAnchoredRect(&w.Raw<CVec2>(0x858), &w.Raw<CVec2>(0x848), &w.Raw<CVec2>(0x10), &anchor,
                                   &g_feListColour);
    }
    CVec2 off = w.Raw<CVec2>(0x840) - w.Raw<CVec2>(0x848) * w.Raw<CVec2>(0x850);
    w.m_root->pos = CVec2(off.x, off.y + 2.0f);
    w.m_root->size = CVec2(w.Raw<float>(0x850), w.Raw<float>(0x854));
    ((CFeSpriteSetup *)w.m_864)->SetupPanelEx(&w.Raw<CVec2>(0x840), &w.Raw<CVec2>(0x848),
                                              &w.Raw<CVec2>(0x850), 0x1D, 0);
    w.Func_C21F0(9);
}
