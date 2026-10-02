// Online lobby screen C_vt_003ABF34 (config/tu_split.csv tu 258, 0x9EA20-0xA4900, .CRT$XCU
// segment 245: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include <string.h>
#include "frontend/online/screens_C_vt_003ABF34.h"

// FUNCTION: 0x000a1ab0 ?Slot1@COnlineScreen3ABF34@@
// Slot 1: forgets the lobby client's buddy callback.
void COnlineScreen3ABF34::Slot1()
{
    g_netSession.m_lobby.m_buddyCb[0] = 0;
    g_netSession.m_lobby.m_buddyCb[1] = 0;
}

// FUNCTION: 0x000a48d0 ?FindEntry@COnlineScreen3ABF34@@
// The index of the pop-up entry with `id`, or -1.
int COnlineScreen3ABF34::FindEntry(int id)
{
    for (int i = 0; i < m_count; i++) {
        if (m_ids[i] == id)
            return i;
    }
    return -1;
}

// FUNCTION: 0x000a4880 ?AddEntry@COnlineScreen3ABF34@@
// Appends a pop-up entry labelled with text `text`.
void COnlineScreen3ABF34::AddEntry(int text, int id, bool enabled)
{
    CMenuItem *item = &m_items[m_count];
    item->text = g_textBank->strings[text];
    item->enabled = enabled;
    item->highlight = false;
    m_ids[m_count] = id;
    m_count++;
}

// FUNCTION: 0x000a3420 ?ScrollBack@COnlineScreen3ABF34@@ (NONMATCHING: register allocation only (game: this=ECX, difference in EAX, total in EDX; ours: this=EDX, difference in ECX); tried: top/shown locals, operand order, m_top-- forms, --m_top)
// Scrolls the list back up while fewer than a full page of rows would be shown.
void COnlineScreen3ABF34::ScrollBack()
{
    int total = g_netSession.m_numPlayers + g_fe_4A1D4C;
    int top = m_top;
    int shown = total - top;
    while (top != 0 && shown < ONLINE_VISIBLE_ROWS) {
        top = m_top - 1;
        m_top = top;
        shown = total - top;
    }
}

// FUNCTION: 0x000a29c0 ?SetRowCallbacks@COnlineScreen3ABF34@@
// Blanks the title and gives the visible row `row` its draw callbacks.
void COnlineScreen3ABF34::SetRowCallbacks(int row)
{
    char blank[4];
    blank[0] = 0;
    if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
        Utf8ToUnicode(m_title, blank, 3);
        m_rows[row].m_draw = FeDrawRowCell;
        m_rows[row].m_drawText = FeDrawRowText;
        m_rows[row].m_ctx = (char *)this + 0xEE0;
    }
}

// FUNCTION: 0x000a41b0 ?OnlineConfirmPressed@@
// Confirm button for the lobby: the "select" input when the pad may act on the session (connected
// or in a game, and the host or the owner), else the plain accept input.
bool OnlineConfirmPressed()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if (lobby->IsConnected() || g_fe_5A3759) {
        if (g_fe_5A375A) {
            if (lobby->IsGameOwner())
                return g_race.input.MenuSelect(0);
        } else if (g_netSession.m_hostPlayerId == g_netSession.m_localPlayerId) {
            return g_race.input.MenuSelect(0);
        }
    }
    return g_race.input.MenuAccept(0);
}

// FUNCTION: 0x0009fa30 ?OnPlayerListEvent@@
// Lobby callback (the library calls it cdecl): a player's row changes.
bool OnPlayerListEvent(int id, char valid, COnlineScreen3ABF34 *screen)
{
    if (valid)
        screen->SetRowCallbacks(g_netSession.FindPlayerSlot(id));
    return true;
}

// FUNCTION: 0x0009f790 ?OnPlayerName@@
// Lobby callback: shows a player's name in the detail box.
bool OnPlayerName(const char *volatile tag, const char *name)
{
    UTF16 text[0x80];
    Utf8ToUnicode(text, name, 0x80);
    g_widgetMgr.m_w4160.Func_C1ED0(text, tag);
    return true;
}

// FUNCTION: 0x000a2fc0 ?ClosePopup@COnlineScreen3ABF34@@
// Closes the pop-up: from the list state back to the rows, from the answered state to state 3.
void COnlineScreen3ABF34::ClosePopup()
{
    if (m_state == 2) {
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 1);
        ShowRows();
    } else if (m_state == 5) {
        m_state = 3;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 1);
    }
}

// FUNCTION: 0x000a1220 ?ConfirmPrompt@COnlineScreen3ABF34@@ (NONMATCHING: the game has a `push ecx`/`pop ecx` stack slot and calls CSfxPlayer::Func_141440 instead of tail-jumping to it; tried: bool locals, explicit return)
// Confirm on a waiting prompt: dismisses it, rebuilds the rows and plays the confirm sound.
void COnlineScreen3ABF34::ConfirmPrompt()
{
    if (FePromptState() == 2 && OnlineConfirmPressed()) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        ShowRows();
        g_sfx.Func_141440();
    }
}

// FUNCTION: 0x0009f9c0 ?PollPrompt@COnlineScreen3ABF34@@ (NONMATCHING: the game has a `push ecx` slot and keeps the prompt widget in EDI across the calls; ours re-materialises 0x550DA0; tried: local widget pointer, answer local)
// Polls the prompt: once it is answered "yes" (0) runs the chosen pop-up entry.
void COnlineScreen3ABF34::PollPrompt()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        Func_A01F0();
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000a4800 ?OnlineAveragePing@@
// The mean ping over the session's players (an empty slot is the local player).
unsigned OnlineAveragePing()
{
    unsigned total = 0;
    int ping;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        if (g_netSession.m_players[i] == 0) {
            ping = LobbyApiGetInfo(g_netSession.m_lobby.m_lobby, 'self')->m_ping;
        } else if (!g_netSession.m_lobby.GetPlayerPing(g_netSession.m_players[i]->Name4B8(), &ping)) {
            ping = 0;
        }
        total += ping;
    }
    return total / g_netSession.m_numPlayers;
}

// FUNCTION: 0x000a28f0 ?SetRowStyle@COnlineScreen3ABF34@@
// Gives the visible row `row` its draw callbacks and the colour block for `flags` (4, 2 or 1; none
// clears the callbacks).
void COnlineScreen3ABF34::SetRowStyle(int row, unsigned char flags)
{
    if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
        if (flags & 4) {
            m_rows[row].m_draw = FeDrawRowCell;
            m_rows[row].m_drawText = FeDrawRowText;
            m_rows[row].m_ctx = (char *)this + row * 0xC0 + 0xA10;
            return;
        }
        if (flags & 2) {
            m_rows[row].m_draw = FeDrawRowCell;
            m_rows[row].m_drawText = FeDrawRowText;
            m_rows[row].m_ctx = (char *)this + row * 0xC0 + 0xA50;
            return;
        }
        if (flags & 1) {
            m_rows[row].m_draw = FeDrawRowCell;
            m_rows[row].m_drawText = FeDrawRowText;
            m_rows[row].m_ctx = (char *)this + row * 0xC0 + 0xA90;
            return;
        }
        m_rows[row].m_draw = 0;
        m_rows[row].m_drawText = 0;
        m_rows[row].m_ctx = (char *)this + row * 0xC0 + 0xA10;
    }
}

// FUNCTION: 0x000a3aa0 ?OnlineLoadGameInfo@@
// Copies the joined game's event and track into the tour settings.
void OnlineLoadGameInfo()
{
    SLobbyGameInfo info;
    g_netSession.m_lobby.GetGameInfo(&info);
    union { CgsID id; unsigned part[2]; } event, track;
    track.part[0] = info.m_trackLo;
    track.part[1] = info.m_trackHi;
    event.part[0] = info.m_eventLo;
    event.part[1] = info.m_eventHi;
    g_tourEvent = event.id;
    g_fe_463B00 = info.m_mode;
    g_tourTrack = track.id;
    g_fe_463C65 = info.m_ranked == 1;
    if (g_trackList.IsEnabled(track.id) && (info.m_mode == 0 || info.m_mode == 1)) {
        g_fe_4D4B34 = 1;
        return;
    }
    g_fe_4D4B34 = info.m_1f;
}

// FUNCTION: 0x000a2a20 ?SetRowIcon@COnlineScreen3ABF34@@ (NONMATCHING: only the icon-slot block differs (7 lines): the game computes the row record (this+row*0x48) before the slot (this+row*0x20) and stores the parameter through the slot base, we fuse the offsets; tried: m_icons[], raw pointers, split id stores)
// Gives the visible row `row` the icon `id` (0: the blank icon, -1: none).
void COnlineScreen3ABF34::SetRowIcon(int row, CgsID id, int param)
{
    if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
        if (id == 0) {
            m_rows[row].m_iconDraw = FeDrawBlank;
            m_rows[row].m_iconText = FeDrawBlankText;
            m_rows[row].m_iconCtx = (char *)this + 0x320;
            return;
        }
        if (id == (CgsID)-1) {
            m_rows[row].m_iconDraw = 0;
            m_rows[row].m_iconText = 0;
            return;
        }
        SOnlineRow *r = (SOnlineRow *)((char *)this + row * 0x48);
        char *slot = (char *)this + row * 0x20;
        *(CgsID *)(slot + 0x7D0) = id;
        *(void **)((char *)r + 0x19C) = slot + 0x7D0;
        *(void **)((char *)r + 0x194) = (void *)FeDrawIcon;
        *(void **)((char *)r + 0x198) = (void *)FeDrawIconText;
        *(int *)(slot + 0x7D8) = param;
    }
}

// FUNCTION: 0x000a3000 ?ShowDetail@COnlineScreen3ABF34@@ (NONMATCHING: the game has the `push ecx` slot and calls the last widget Release instead of tail-jumping; its bool arguments load as `xor eax,eax; mov al,[x]` and before the Func_CDDD0 result; tried: bool/uchar Raw members)
// State 1 to 2: opens the detail panel and closes the list widgets.
void COnlineScreen3ABF34::ShowDetail()
{
    if (m_state == 1) {
        C_vt_003AB5A8 &panel = g_widgetMgr.m_w0F40;
        m_state = 2;
        panel.Func_CDDD0(true, 1);
        panel.Raw<int>(0x3208) = 0x27E;
        panel.Func_CED80(panel.Raw<bool>(0x18) ^ panel.Raw<bool>(0x19), panel.Raw<bool>(0x1A),
                         panel.Raw<bool>(0x1B));
        panel.Raw<int>(0x320C) = 0x40;
        g_widgetMgr.m_w49D0.Func_ED140();
        FeReleaseBlockWidget(g_widgetMgr.m_w4A10);
        if (g_widgetMgr.m_w0AC4.m_active)
            g_widgetMgr.m_w0AC4.Func_F1DB0();
        if (g_widgetMgr.m_w6078.m_active)
            g_widgetMgr.m_w6078.Release();
    }
}

// FUNCTION: 0x000a3b30 ?VehicleClass@COnlineScreen3ABF34@@ (NONMATCHING: the game keeps the id low word in its stack slot and reloads it for the fallback return (no ESI use); we cache it in ESI; every strncmp/return block otherwise matches; tried: *(int*)&id, volatile id, id copy, masked return)
// The class of a vehicle id is the first four characters of its name (see GetVehicleClass,
// 0x157300); an id of another class gives its own low word.
int COnlineScreen3ABF34::VehicleClass(CgsID id)
{
    char name[16];
    CgsIDToString(id, name);
    if (strncmp(name, "COMP", 4) == 0)
        return 0;
    if (strncmp(name, "MSCL", 4) == 0)
        return 1;
    if (strncmp(name, "CUPE", 4) == 0)
        return 2;
    if (strncmp(name, "SPRT", 4) == 0)
        return 3;
    if (strncmp(name, "SUPR", 4) == 0)
        return 4;
    if (strncmp(name, "HSPC", 4) == 0)
        return 5;
    if (strncmp(name, "HEVY", 4) == 0)
        return 6;
    return (int)id;
}

// FUNCTION: 0x000a19b0 ?OnlineCheckLobbyReady@@
// Polls the prompt and, once it is answered and the lobby request is done (2), leaves the screen
// with result 0x1E.
void OnlineCheckLobbyReady()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    bool controller = OnlineIsController();
    if (g_widgetMgr.m_w0E70.Poll(0, !controller) == 0 && lobby->GetRequestStatus() == 2) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        g_fe_557A68 = 0x1E;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
        g_sfx.Func_141440();
    }
}
