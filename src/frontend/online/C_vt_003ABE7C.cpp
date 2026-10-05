// Online friends list C_vt_003ABE7C (config/tu_split.csv tu 257, 0x9C330-0x9EA20, .CRT$XCU segment
// 244: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include <stdio.h>
#include "frontend/online/screens_C_vt_003ABE7C.h"
#include "cg1/wstring.h"
#include "frontend/online/onlinefe.h"
#include "cg1/xnetlink.h"
#include "frontend/loadscreen.h"          // FormatWithText (0x62B00)
#include "core/textbank.h"
#include "cg1/lobbyclient.h"
#include "camera/tracktables.h"

// FUNCTION: 0x0009c790 ?ShowLobbyError@COnlineScreen3ABE7C@@
// Closes the list's widgets and shows the lobby error `code` as a prompt (-0x26: the "full" text).
void COnlineScreen3ABE7C::ShowLobbyError(int code)
{
    m_state = 4;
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
    if (g_widgetMgr.m_w6078.m_active)
        g_widgetMgr.m_w6078.Release();
    if (code == -0x26)
        FeSetPrompt(2, g_textBank->strings[0xC9D], 0, false);
    else
        FeSetPrompt(2, g_textBank->strings[g_netSession.ErrorTextId(code)], 0, false);
}

// FUNCTION: 0x0009c910 (NONMATCHING only scheduling of the (i, j) pair stores and the players load: the game stores i then j through EAX one after the other and loads `players` (+0x34) before the pair, ours loads both into ECX/EDX first and takes a lea; tried: CgsID member, int pair, pair pointer local, index local, diff local vs value reused, info pointer local)
// Lobby game-list callback (cdecl; `screen` = the user pointer): for a game of kind 4 (the low three
// bits of `kind`) on a known track, appends an entry to the screen's first table. The entry is usable
// (valid) unless its value is too far from the lobby's "fles" value for the difficulty class (g & 0xFF:
// 1, 2, 3 = 1000, 2000, 5000).
bool OnlineListGameCb(const char *name, int id, int idLo, int value, int c, int players, int d, int e,
                      unsigned char kind, unsigned int g, int idHi, int i, int j, int flags,
                      COnlineScreen3ABE7C *screen)
{
    if ((kind & 7) == 4) {
        if (kind & 0x10)
            flags |= 0x10;
        else
            flags |= 0x20;
        union { CgsID q; struct { int lo, hi; } d; } track;
        track.d.lo = idLo;
        track.d.hi = idHi;
        if (FindTrackIndex(track.q) != -1) {
            unsigned int cls = g & 0xFF;
            int *info = (int *)LobbyApiGetInfo(g_netSession.m_lobby.m_lobby, 0x73656C66);
            int fles = info[9];
            if (fles > value)
                value = fles - value;
            else
                value = value - fles;
            SOnlineListEntry1 *list = (SOnlineListEntry1 *)((char *)screen + 0x15E8);
            list[screen->m_count].valid = 1;
            switch (cls) {
            case 1:
                if (value > 1000 || fles == 0)
                    list[screen->m_count].valid = 0;
                break;
            case 2:
                if (value > 2000 || fles == 0)
                    list[screen->m_count].valid = 0;
                break;
            case 3:
                if (value > 5000 || fles == 0)
                    list[screen->m_count].valid = 0;
                break;
            default:
                list[screen->m_count].valid = 1;
                break;
            }
            list[screen->m_count].m_3C = id;
            strncpy(list[screen->m_count].name, name, 0x20);
            list[screen->m_count].id = track.q;
            int n = screen->m_count + 0x4E;
            *(int *)((char *)screen + n * 0x48) = i;
            *(int *)((char *)screen + n * 0x48 + 4) = j;
            if (players >= list[screen->m_count].m_34)
                list[screen->m_count].m_34 = players;
            list[screen->m_count].m_44 = (unsigned char)flags;
            list[screen->m_count].m_38 = d;
            list[screen->m_count].m_30 = c;
            list[screen->m_count].m_40 = (g >> 8) & 0xFF;
            screen->m_count++;
            *((char *)screen + 0x1B14) = 1;
        }
    }
    return true;
}

// FUNCTION: 0x0009cb10 ?IsEntryJoinable@COnlineScreen3ABE7C@@
// An entry can be joined if it has room, is not blocked or full-flagged, is valid, and matches the
// region flag the entry's 0x10 / 0x20 bits ask for.
int COnlineScreen3ABE7C::IsEntryJoinable(int index)
{
    if (m_listB[index].cur < m_listB[index].max && (m_listB[index].flags & 5) == 0 && m_listB[index].valid) {
        if ((m_listB[index].flags & 0x10) && g_fe_4D617E)
            return 1;
        if ((m_listB[index].flags & 0x20) && !g_fe_4D617E)
            return 1;
    }
    return 0;
}

// FUNCTION: 0x0009e590 ?SetRowIcon@COnlineScreen3ABE7C@@
// Shows or hides the icon of column 0 of a table row and tints the row's bar by whether the entry
// can be joined.
void COnlineScreen3ABE7C::SetRowIcon(bool on, int row)
{
    if (on) {
        Cell(row * 5 + 5).drawText = (void (*)())FeDrawIconTextAt;
        Cell(row * 5 + 5).draw = (void (*)())DrawFeIcon;
    } else {
        Cell(row * 5 + 5).draw = 0;
        Cell(row * 5 + 5).drawText = 0;
    }
    char ok = IsEntryJoinable(row);     // the callee returns a full int, the callers test AL
    if (ok)
        Bar(row).colour = g_feFade.colour;
    else
        Bar(row).colour = g_feColourHighlight;
}

// FUNCTION: 0x0009e600 ?SetRowHeader@COnlineScreen3ABE7C@@
// Sets the caption of column 2 of a table row (one of five texts, or nothing) and tints it by
// whether the entry can be joined.
void COnlineScreen3ABE7C::SetRowHeader(int row, int kind)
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
    char ok = IsEntryJoinable(row);
    if (ok)
        Label(row * 5 + 7).colour = g_feFade.colour;
    else
        Label(row * 5 + 7).colour = g_feColourHighlight;
}

// FUNCTION: 0x0009e740 ?SetRowLabel@COnlineScreen3ABE7C@@
void COnlineScreen3ABE7C::SetRowLabel(int row, int textIndex)
{
    if (textIndex == -1) {
        Cell(row * 5 + 8).drawText = 0;
        Cell(row * 5 + 8).draw = 0;
        return;
    }
    Label(row * 5 + 8).text = g_textBank->strings[g_onlineRowTexts2[textIndex]];
    Cell(row * 5 + 8).drawText = FeDrawCellText;
    Cell(row * 5 + 8).draw = FeDrawCell;
    char ok = IsEntryJoinable(row);
    if (ok)
        Label(row * 5 + 8).colour = g_feFade.colour;
    else
        Label(row * 5 + 8).colour = g_feColourHighlight;
}

// FUNCTION: 0x0009e7d0 ?SetRowCount@COnlineScreen3ABE7C@@
// Writes "cur/max" into the row's text buffer (or clears the cell for cur = -1) and tints it.
void COnlineScreen3ABE7C::SetRowCount(int cur, int row, int max)
{
    if (cur == -1) {
        Cell(row * 5 + 9).drawText = 0;
        Cell(row * 5 + 9).draw = 0;
        return;
    }
    char text[8];
    _snprintf(text, 6, "%d/%d", cur, max);
    Utf8ToUnicode(text, m_rowText[row], 6);
    Cell(row * 5 + 9).drawText = FeDrawCellText;
    Cell(row * 5 + 9).draw = FeDrawCell;
    char ok = IsEntryJoinable(row);
    if (ok)
        Label(row * 5 + 9).colour = g_feFade.colour;
    else
        Label(row * 5 + 9).colour = g_feColourHighlight;
}

extern const unsigned short *g_fe_553F44;       // 0x00553F44 the text being typed (UTF-16)
extern CVec2 g_feJoinTextPos;                   // 0x004053B0 {0, 168}
extern CVec2 g_feJoinTextPivot;                 // 0x004053B8 {0.5, 0.5}
extern CVec2 g_feJoinAnchor;                    // 0x004053C0 {64, 112}
extern CVec2 g_feJoinSize;                      // 0x004053C8
extern CVec2 g_feJoinPivot;                     // 0x004A2FB0
extern float g_feJoinUnused;                    // 0x0056EA84

// FUNCTION: 0x0009e880 ?Func_9E880@COnlineScreen3ABE7C@@ (NONMATCHING only the FormatWithText arg load order: the game loads the text bank/fmt chain, stores text[0], then loads this+0x1274 and pushes it after the add esp; ours loads this+0x1274 first; tried: fmt local, dst local, array assigned vs initialised, inline fmt)
// Confirms the typed password (state 5): joins the entry, then swaps the dialog for the "joining"
// message (the typed name formatted into the text, plus a panel behind it).
void COnlineScreen3ABE7C::Func_9E880()
{
    if (m_state == 5) {
        int length = 0;
        while (g_fe_553F44[length] != 0)
            length++;
        if (length > 0) {
            UnicodeToUtf8(g_fe_553F44, (char *)this + 0x15A4, 0x20);
            if (JoinEntry(*(unsigned short *)((char *)this + 0x1AF8))) {
                g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
                m_state = 1;
                if (g_fe_55490A)
                    g_widgetMgr.m_w49D0.Func_ED140();
                if (g_fe_55494A)
                    g_widgetMgr.m_w4A10.Release();
                if (g_fe_55496A)
                    g_widgetMgr.m_w4A30.Release();
                if (g_widgetMgr.m_w6078.m_active)
                    g_widgetMgr.m_w6078.Release();
                UTF16 name[0x20];
                Utf8ToUnicode((char *)this + 0x10, name, 0x20);
                const UTF16 *text[1] = { name };
                const UTF16 *fmt = g_textBank->strings[0x72];
                UTF16 *dst;
                dst = *(UTF16 **)((char *)this + 0x1274);
                FormatWithText(text, fmt, dst);
                g_widgetMgr.m_w0D08.SetText(*(UTF16 **)((char *)this + 0x1274), false, false, 80.0f);
                g_widgetMgr.m_w4A30.Func_EDA80(3, &g_feJoinTextPos, &g_feJoinTextPivot, &g_feJoinAnchor,
                                               &g_feJoinPivot, &g_feJoinSize,
                                               *(int *)((char *)this + 0x1274), 32.0f, true,
                                               g_feJoinUnused, 0x67, 0);
                return;
            }
            if (m_state == 5)
                g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        }
    }
}

// FUNCTION: 0x0009ea00 ?HideDialog@COnlineScreen3ABE7C@@
void COnlineScreen3ABE7C::HideDialog()
{
    if (m_state == 5)
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
}

// FUNCTION: 0x0009d490
// Joins the lobby game shown in list entry `index` (the table at +0x1870, 0x48-byte entries; m_listB is
// the same table from +0x1880): copies the entry's ids and name into the screen, resets the session
// and sends the lobby the request (new game slot, name, password).
// Entry fields: +0x1870 id, +0x1874, +0x1880 name, +0x18A0, +0x18AC the lobby slot.
bool COnlineScreen3ABE7C::JoinEntry(int index)
{
    if (index >= m_count)
        return false;
    char *e = (char *)this + index * 0x48;
    int *self = (int *)this;
    self[2] = *(int *)(e + 0x1870);
    self[3] = *(int *)(e + 0x1874);
    self[0x30 / 4] = *(int *)(e + 0x18AC);
    self[0x34 / 4] = *(int *)(e + 0x18A0);
    const char *src = e + 0x1880;
    char *dst = (char *)this + 0x10;
    char c;
    do {
        c = *src;
        *dst++ = c;
        src++;
    } while (c);
    g_netSession.Func_1B7CC0();
    SLobbyRequest request;
    request.slot = *(int *)(e + 0x18AC);
    g_netSession.Func_1B7AB0(self[0x30 / 4]);
    request.a = g_fe_463B70;
    request.b = g_fe_463B74;
    request.c = 0;
    request.name = e + 0x1880;
    request.password = (const char *)this + 0x15A4;
    request.callbackA = NetSessionLobbyCallbackA;
    request.userA = &g_netSession;
    request.callbackB = NetSessionLobbyCallbackB;
    request.userB = &g_netSession;
    g_netSession.Func_1B81B0();
    g_titleKeySet = false;
    g_netSession.Func_FDAC0();
    g_netSession.m_lobby.Join(&request);
    return true;
}
