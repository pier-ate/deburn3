// Online game browser C_vt_003ABE74 (config/tu_split.csv tu 265, 0xA9560-0xAB320, .CRT$XCU
// segment 251: headers H1 H2 H3 H5 H4 H6 H7).
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/screens_C_vt_003ABE74.h"
#include "cg1/wstring.h"

extern const int g_onlineRowTexts[];            // 0x00394158 text ids of the table's captions

// FUNCTION: 0x000a9560 ?IsBelowLimit@COnlineScreen3ABE74@@
bool COnlineScreen3ABE74::IsBelowLimit(int row)
{
    return m_entries[row].players < m_entries[row].maxPlayers;
}

// FUNCTION: 0x000a98e0 ?ShowLobbyError@COnlineScreen3ABE74@@ (NONMATCHING: everything matches except the game's push ecx / pop ecx 4-byte frame reservation, as at 0x92140; tried: plain)
// Closes the table's widgets and shows the lobby error `code` as a prompt (this EAX, code on the stack).
void COnlineScreen3ABE74::ShowLobbyError(int code)
{
    m_state = 3;
    if (g_fe_55490A)
        g_widgetMgr.m_w49D0.Func_ED140();
    if (g_fe_55494A) {
        g_fe_55494A = false;
        if (g_fe_554954) {
            g_feTexDict.Free(g_fe_554954, g_fe_554948);
            g_fe_554954 = 0;
        }
    }
    if (g_fe_55496A) {
        g_fe_55496A = false;
        g_feTexDict.Free(g_fe_554990, g_fe_554968 + 1);
        if (g_fe_554994) {
            g_feTexDict.Free(g_fe_554994, g_fe_554968);
            g_fe_554994 = 0;
        }
        g_fe_554990 = 0;
    }
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    FeSetPrompt(2, g_textBank->strings[g_netSession.ErrorTextId(code)], 0, false);
}

// FUNCTION: 0x000a99f0 ?OnlineListGames@@YA_NHPAVCOnlineScreen3ABE74@@@Z
// Completion callback of the game-list query: collects the sessions, sorts the new ones.
bool OnlineListGames(int count, COnlineScreen3ABE74 *screen)
{
    if (count > 0) {
        int before = screen->m_count;
        g_netSession.m_lobby.ListGames((void *)OnlineListGames, screen);
        if (before < screen->m_count)
            qsort(screen->m_entries, screen->m_count, sizeof(SOnlineGameEntry), CompareGameEntries);
    }
    screen->m_done = true;
    return true;
}

// FUNCTION: 0x000a9a50 ?OnlineListAddId@@YA_NHHHHDPAVCOnlineScreen3ABE74@@@Z
// Callback of the second query: remembers up to 20 ids (false once the list is full).
bool OnlineListAddId(int id, int b, int c, int d, char flag, COnlineScreen3ABE74 *screen)
{
    screen->m_flag1941 = flag;
    if (screen->m_idCount == 20) {
        screen->m_flag1941 = 1;
        return false;
    }
    screen->m_ids[screen->m_idCount] = id;
    screen->m_idCount++;
    return true;
}

// FUNCTION: 0x000aa1f0 ?CompareGameEntries@@YAHPBX0@Z
// qsort order: ascending distance, then descending players and capacity, then by name.
int __cdecl CompareGameEntries(const void *pa, const void *pb)
{
    const SOnlineGameEntry *a = (const SOnlineGameEntry *)pa;
    const SOnlineGameEntry *b = (const SOnlineGameEntry *)pb;
    if ((int)a->distance < (int)b->distance)
        return -1;
    if ((int)a->distance > (int)b->distance)
        return 1;
    if (a->players > b->players)
        return -1;
    if (a->players < b->players)
        return 1;
    if (a->maxPlayers > b->maxPlayers)
        return -1;
    if (a->maxPlayers < b->maxPlayers)
        return 1;
    return _stricmp(a->name, b->name);
}

// FUNCTION: 0x000ab240 ?SetRowLabel@COnlineScreen3ABE74@@
void COnlineScreen3ABE74::SetRowLabel(int row, int textIndex)
{
    if (textIndex == -1) {
        Cell(row * 5 + 8).drawText = 0;
        Cell(row * 5 + 8).draw = 0;
        return;
    }
    Label(row * 5 + 8).text = g_textBank->strings[g_onlineRowTexts[textIndex]];
    Cell(row * 5 + 8).drawText = FeDrawCellText;
    Cell(row * 5 + 8).draw = FeDrawCell;
}

// FUNCTION: 0x000ab2a0 ?SetRowCount@COnlineScreen3ABE74@@
// Writes "cur/max" into the row's text buffer, or clears the cell for cur = -1.
void COnlineScreen3ABE74::SetRowCount(int cur, int max, int row)
{
    if (cur == -1) {
        Cell(row * 5 + 9).draw = 0;
        Cell(row * 5 + 9).drawText = 0;
        return;
    }
    char text[8];
    _snprintf(text, 6, "%d/%d", cur, max);
    Utf8ToUnicode(m_rowText[row], text, 6);
    Cell(row * 5 + 9).draw = FeDrawCell;
    Cell(row * 5 + 9).drawText = FeDrawCellText;
}

// FUNCTION: 0x000aa240 ?SelectRow@COnlineScreen3ABE74@@
// Copies row `row`'s session into the join request block (m_08..m_5c) and points the request at
// the net session. False if the row is past the sessions found.
bool COnlineScreen3ABE74::SelectRow(int row)
{
    if (row >= m_count)
        return false;
    m_18c4 = m_entries[row].m_44;
    m_08 = m_entries[row].m_20;
    m_0c = m_entries[row].m_24;
    m_10 = m_entries[row].m_30;
    m_14 = m_entries[row].m_38;
    strncpy(m_name, m_entries[row].name, 0x20);
    m_38 = m_entries[row].m_30;
    g_netSession.Func_1B7AB0(m_10);
    m_serviceId = g_lobbyServiceId;
    m_3c = m_entries[row].name;
    m_54 = &g_netSession;
    m_5c = &g_netSession;
    m_4c = 0;
    m_40 = g_lobbyRequestData;
    m_50 = NetSessionCallback1;
    m_58 = NetSessionCallback2;
    return true;
}

// FUNCTION: 0x000ab130 ?SetRowHeader@COnlineScreen3ABE74@@
// Sets the caption of column 3 of a table row (this EDX, row EAX, kind ECX): one of five texts, or
// nothing.
void COnlineScreen3ABE74::SetRowHeader(int row, int kind)
{
    Cell(row * 5 + 7).drawText = FeDrawCellText;
    Cell(row * 5 + 7).draw = FeDrawCell;
    switch (kind) {
    case 0:
        Label(row * 5 + 7).text = g_textBank->strings[0x2c5];
        break;
    case 1:
        Label(row * 5 + 7).text = g_textBank->strings[0x2c8];
        break;
    case 4:
        Label(row * 5 + 7).text = g_textBank->strings[0x2c9];
        break;
    case 3:
        Label(row * 5 + 7).text = g_textBank->strings[0x2c6];
        break;
    case 2:
        Label(row * 5 + 7).text = g_textBank->strings[0x2ca];
        break;
    case 5:
        Label(row * 5 + 7).text = 0;
        Cell(row * 5 + 7).draw = 0;
        Cell(row * 5 + 7).drawText = 0;
        break;
    default:
        Cell(row * 5 + 7).draw = 0;
        Cell(row * 5 + 7).drawText = 0;
        break;
    }
}
