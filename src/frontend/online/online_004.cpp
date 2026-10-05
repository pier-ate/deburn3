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

// FUNCTION: 0x000a7130 ?Slot0@COnlineScreen3ABDF4@@ (NONMATCHING the push ecx pad now matches; left: the game copies this to EAX at entry (its callees take this in EAX) and switches on ECX with movzx (m_state is probably unsigned char), ours keeps this in ECX and copies per arm; tried (esc21): (unsigned char) switch (fixes movzx only))
// The per-frame update: dispatches on the menu state once the screen is fully faded in.
void COnlineScreen3ABDF4::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    switch (m_state) {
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

// FUNCTION: 0x000a7ff0 ?ResetMenu@COnlineScreen3ABDF4@@ (NONMATCHING items[2]/[3] stores go through ESI+0x10 instead of EDI+0x40 (6 lines); tried: local items pointer placement, list/items declaration order, m_items vs items for [2]/[3])
// Back to the four-entry main menu (this EDI); leaves any lobby game still open.
void COnlineScreen3ABDF4::ResetMenu()
{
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
    g_widgetMgr.m_w0D80.Func_D4700(0x145, 0, 3);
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

// FUNCTION: 0x000a8330 ?Func_A8330@COnlineScreen3ABDF4@@QAEXXZ (NONMATCHING frame, conventions of all six callees and the 9-row copy loop match; only schedule differs: game hoists the g_feScrollHeight float load and the Init anchor push above the w4A10 byte stores, loads m_0c once into EDX before the list stores, and pushes g_feTextureId after `inc eax` for the first Alloc; tried: do-while loop (fixed the unroll), real Alloc body in the stand-in, Init stand-in with height before the clobber)
// Opens the game list (state 2): a framed text box with a background panel, the scroll bar and
// the page hint, and clears the nine row styles to the fade colour (this EDI).
void COnlineScreen3ABDF4::Func_A8330()
{
    CVec2 zero(0.0f, 0.0f);
    m_state = STATE_GAMELIST;
    m_scroll = 0;
    C_vt_003AB4A8 &box = g_widgetMgr.m_w49D0;
    int root = g_feTextureId;
    box.m_active = true;
    box.m_0B = false;
    box.m_flags = 1;
    box.Raw<int>(0x1C) = 0;
    CFeSpriteDef *text = g_feTexDict.Alloc(box.m_layer + 1, root);
    box.m_0c = text;
    text->SetupAnchoredRect(&s_listSize, &zero, m_pad50 + 8, &s_listAnchor, &g_feListColour);
    if (box.m_flags & 1) {
        CFeSpriteSetup *back = (CFeSpriteSetup *)g_feTexDict.Alloc(box.m_layer, root);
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
    g_widgetMgr.m_w6078.Init(scrollList, &s_listPivot, &g_feScrollAnchor, g_feScrollHeight);
    g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x145, 0, 3);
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

// FUNCTION: 0x000a71e0 ?UpdateMenu@COnlineScreen3ABDF4@@ (NONMATCHING the game keeps three constant/callee-saved registers (ebx=0, esi, edi) and merges the phase=3 stores differently; ours uses immediates and pushes only edi; tried: case merging)
// States 0 and 9: the main menu (this EAX). Accept runs the selected entry, back asks to leave.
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
            break;
        case 1:
            g_feScreenPhase = 3;
            g_fe_557A6C = g_race.input.m_b38;
            break;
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
        default:
            return;
        }
        g_fe_557A68 = 1;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        PlayFeStartSound();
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

// FUNCTION: 0x000a8d70 ?CloseEntryWidgets@@YAXXZ
void CloseEntryWidgets()
{
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Release();
    if (g_widgetMgr.m_w4A10.m_active) {
        g_widgetMgr.m_w4A10.m_active = false;
        if (g_fe_554954) {
            g_feTexDict.Free(g_fe_554954, g_widgetMgr.m_w4A10.m_layer);
            g_fe_554954 = 0;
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
    g_widgetMgr.m_w0D80.Func_D4700(4, 0, 3);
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
    g_widgetMgr.m_w0D80.Func_D4700(4, 0, 3);
}
