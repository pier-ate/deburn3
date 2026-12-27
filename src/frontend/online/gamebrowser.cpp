// The online game browser: asks the lobby server for games, shows the nine best ones as a table and joins the chosen
// one. Also used to join the best game found without asking (mode 1).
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

const float krArrowIconWidth  = 11.0f;
const float krArrowIconHeight = 14.0f;

#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "core/inobject.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "core/conv.h"
#include "frontend/online/gamebrowser.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"
#include "frontend/screenmgr.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/terms.h"
#include "net/fesprites.h"
#include "frontend/fesprite.h"
#include "assets/idlist.h"
#include "render/graphicsmgr.h"
#include "cg1/lobbyclient.h"
#include "net/netsession_min.h"
#include "frontend/helpbar.h"
#include "frontend/fescreen.h"
#include "frontend/menuflow.h"
#include "frontend/felist.h"
#include "frontend/textpanel.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const float krFirstColumnLeft   = 0.0f;
const float krHeadingIndent     = 0.0f;
const float krColumnGap         = 1.0f;
const float krTableTextHeight   = 24.0f;
const float krMessageTextHeight = 32.0f;

const float krListPosX = krTilePixels * 3.0f;                           // 0x0056EFF8 48
const float krGamesY = krTilePixels * 7.0f;                             // 0x0056EFBC 112
const float krGameListExtentX = krTilePixels * 34.0f;                   // 0x0056F050 544
const float krResultGamesExtentY = krTilePixels * 16.0f;                // 0x0056F018 256
const CVec2 kMessagePosition(krMenuTotalWidth * 0.5f, 168.0f);          // 0x00405930 320
extern const float krTextExtentX = 512.0f - krTilePixels;               // 0x0056F024 496
const CVec2 kScrollPosition(krListPosX + krGameListExtentX + 8.0f, krGamesY); // 0x0056EFD8 600 112
const float krSessionScrollHeight = krResultGamesExtentY;               // 0x0056EFF0 256
const CVec2 kMessagePivot(0.5f, 0.5f);                                  // 0x00405938
const CVec2 kPanelAnchor(64.0f, 112.0f);                                // 0x00405940
const CVec2 kPanelSize(513.0f, 113.0f);                                 // 0x00405948
const CVec2 kScrollBarPivot(0.5f, 0.0f);                                // 0x00405950

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants264(float r) { return r * krHeadingIndent + r * krPopupHeight + r * krPopupWidth; }

extern const int g_onlineRowTexts[];            // 0x00394158 text ids of the table's captions
#include "frontend/fetextures.h"                // g_lobbyIconsTexture

// FUNCTION: 0x000a9560 ?IsBelowLimit@CB3OnlineOptimatchMenuPage@@
// Whether the game in a row still has room. Must be `extern inline`: it decides Update's code around the call.
extern inline __declspec(noinline) bool CB3OnlineOptimatchMenuPage::IsBelowLimit(int row)
{
    return m_entries[row].players < m_entries[row].maxPlayers;
}

// FUNCTION: 0x000a9590 ?Activate@CB3OnlineOptimatchMenuPage@@
// (Body below, behind its declarations.)
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
void OnlineInitTable(CB3OnlineOptimatchMenuPage *screen);      // 0xAAD00 (defined below)
extern CVec2 g_gameBrowserPanelPivot;              // 0x004A3050 (0, 0)


// Opens the screen: allocates row text buffers from the front end's text heap, sets up the widgets and the
// "searching" text box, clears the nine entries and starts the game-list query.
__declspec(noinline) bool CB3OnlineOptimatchMenuPage::Activate(int mode, void *filter)
{
    CONV_STACK_THIS();
    SetCurrentScreen(this);
    *(bool *)((char *)&g_netSession + 0x9A56) = false;
    for (int row = 0; row < 9; row++) {
        unsigned short *nameText = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x20;
        m_rowTextB[row] = nameText;
        unsigned short *cellText = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 6;
        m_rowText[row] = cellText;
    }
    unsigned short *scratchText = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x20;
    m_scratchText = scratchText;
    const unsigned short *joinCaption = g_textBank->strings[0x72];
    int captionLen = 0;
    while (joinCaption[captionLen] != 0)
        captionLen++;
    unsigned short *statusText = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += captionLen + 0x20;
    m_statusText = statusText;
    m_mode = mode;
    m_filter = filter;
    if (mode == 1)
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0xC46]);
    else
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0xC45]);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x41, 0);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_onScreenKeyboard.Func_CD7F0();
    OnlineInitTable(this);
    const unsigned short *helpText = g_textBank->strings[0x6F];
    g_singleHelp.list.pos = 0;
    g_singleHelp.text = helpText;
    g_singleHelp.list.count = 1;
    g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 1);
    g_widgetMgr.m_text.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_gameBrowserPanelPivot,
                                      &kPanelSize, (int)g_textBank->strings[0x6F], krMessageTextHeight, true,
                                      krTextExtentX, 0x67, 0);
    m_state = 0;
    m_sel = 0;
    m_selCount = 1;
    m_count = 0;
    SOnlineGameEntry *entry = m_entries;
    for (int i = 0; i < 9; i++, entry++) {
        entry->m_gameId = -1;
        sprintf(entry->name, "");
        entry->m_trackLo = 0;
        entry->m_trackHi = 0;
        entry->m_crashEventLo = 0;
        entry->m_crashEventHi = 0;
        entry->players = 0;
        entry->maxPlayers = 0;
        entry->distance = 0x7FFFFFFF;
        entry->m_roomId = 0;
        entry->m_carClass = -1;
    }
    g_netSession.m_lobby.StartListGames(500, -1, false, (void *)OnlineListGames, (int)this);
    const char *selfInfo = (const char *)LobbyApiGetInfo(g_netSession.m_lobby.m_lobby, 'self');
    m_distance = *(const unsigned *)(selfInfo + 0x24);
    m_1938 = 0;
    m_done = false;
    m_cur = 0;
    m_1934 = -1;
    return true;
}

// FUNCTION: 0x000a98e0 ?ShowLobbyError@CB3OnlineOptimatchMenuPage@@
// Switches to the error state, closes the screen's open widgets (freeing their textures) and shows
// the lobby error for `errorCode` as a prompt.
void CB3OnlineOptimatchMenuPage::ShowLobbyError(int errorCode)
{
    m_state = 3;
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    if (g_widgetMgr.m_tableSelect.m_active) {
        g_widgetMgr.m_tableSelect.m_active = false;
        if (g_widgetMgr.m_tableSelect.Raw<void *>(0x14)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_tableSelect.m_layer, g_widgetMgr.m_tableSelect.Raw<void *>(0x14));
            g_widgetMgr.m_tableSelect.Raw<void *>(0x14) = 0;
        }
    }
    if (g_widgetMgr.m_text.m_active) {
        g_widgetMgr.m_text.m_active = false;
        g_feFade.m_texDict.Free(g_widgetMgr.m_text.m_layer + 1, g_widgetMgr.m_text.Raw<void *>(0x30));
        if (g_widgetMgr.m_text.Raw<void *>(0x34)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_text.m_layer, g_widgetMgr.m_text.Raw<void *>(0x34));
            g_widgetMgr.m_text.Raw<void *>(0x34) = 0;
        }
        g_widgetMgr.m_text.Raw<void *>(0x30) = 0;
    }
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    FE_SET_PROMPT_DIRECT(2, g_textBank->strings[g_netSession.ErrorTextId(errorCode)], 0, false);
}

// FUNCTION: 0x000a99f0 ?OnlineListGames@@YA_NHPAVCB3OnlineOptimatchMenuPage@@@Z
// Completion callback of the game-list query: collects the sessions, sorts the new ones.
bool OnlineListGames(int count, CB3OnlineOptimatchMenuPage *screen)
{
    if (count > 0) {
        int before = screen->m_count;
        g_netSession.m_lobby.ListGames((void *)(OnlineAddGameFn)OnlineAddGame, screen);
        if (before < screen->m_count)
            qsort(screen->m_entries, screen->m_count, sizeof(SOnlineGameEntry), CompareGameEntries);
    }
    screen->m_done = true;
    return true;
}

// FUNCTION: 0x000a9a50 ?OnlineListAddId@@YA_NHHHHDPAVCB3OnlineOptimatchMenuPage@@@Z
// Callback of the second query: remembers up to 20 ids (false once the list is full).
bool OnlineListAddId(int id, int b, int c, int d, char flag, CB3OnlineOptimatchMenuPage *screen)
{
    screen->m_roomListDone = flag;
    if (screen->m_idCount == 20) {
        screen->m_roomListDone = 1;
        return false;
    }
    screen->m_ids[screen->m_idCount] = id;
    screen->m_idCount++;
    return true;
}

// The three words of an entry's track reference (entry +0x20: track id low, high, m_28), copied as one record.
struct SOnlineTrackWords
{
    int lo, hi, extra;
};
union SOnlineTrackRef
{
    CgsID             id;
    SOnlineTrackWords w;
};

// FUNCTION: 0x000a9a90 ?OnlineAddGame@@YA_NPBDHHIHHHHHHHHHEPAVCB3OnlineOptimatchMenuPage@@@Z
// Callback of the game-list query: filters one found session (video format, distance class, full, flags,
// the filter) and inserts it into the table, keeping the tenth slot as the "worst" for the sort.
// Returns false once the join progress is shown (stop listing), true to continue.
// `kind` must be signed for the shift, the entry written as full member paths.
bool OnlineAddGame(const char *name, int id, int trackLo, unsigned value, int level, int players,
                   int maxPlayers, int m_44, int kind, int cls, int trackHi, int m_28, int m_2c,
                   unsigned char flags, CB3OnlineOptimatchMenuPage *screen)
{
    if ((signed char)kind != (g_graphicsManager.m_pal50 ? 0x14 : 0x24))
        return true;
    unsigned group = (kind >> 24) & 0xFF;
    unsigned type = cls & 0xFF;
    unsigned distance = screen->m_distance;
    unsigned diff = distance > value ? distance - value : value - distance;
    int ref = (int)screen->m_entries[screen->m_cur].distance;
    unsigned other = (int)distance > ref ? distance - ref : ref - distance;
    if (diff > other)
        return true;
    if (flags & 1)
        return true;
    if (flags & 4)
        return true;
    if (players == maxPlayers)
        return true;
    if (flags & 2)
        return true;
    switch (type) {
    case 1:
        if (diff > 1000 || distance == 0)
            return true;
        break;
    case 2:
        if (diff > 2000 || distance == 0)
            return true;
        break;
    case 3:
        if (diff > 5000 || distance == 0)
            return true;
        break;
    }
    if (screen->m_mode == 0) {
        const SOnlineFilter *f = (const SOnlineFilter *)screen->m_filter;
        switch (f->type) {
        case 1:
            if (diff > 1000)
                return true;
            break;
        case 2:
            if (diff > 2000)
                return true;
            break;
        case 3:
            if (diff > 5000)
                return true;
            break;
        }
        int want = f->level;
        if (want != 5 && want != level)
            return true;
        if (f->group != 0 && (unsigned)f->group != group && (f->group != 1 || group != 0))
            return true;
    }
    SOnlineTrackRef track;
    track.w.lo = trackLo;
    track.w.hi = trackHi;
    track.w.extra = m_28;
    if (g_game.trackList.Find(track.id) < 0)
        return true;
    SOnlineGameEntry e;
    e.m_gameId = id;
    strncpy(e.name, name, 0x20);
    e.m_crashEventHi = m_2c;
    e.maxPlayers = maxPlayers;
    e.m_gameMode = level;
    e.players = players;
    *(SOnlineTrackWords *)&e.m_trackLo = track.w;
    e.distance = diff;
    e.m_roomId = m_44;
    e.m_carClass = (cls >> 8) & 0xFF;
    // ONLY-MATCHING: the ternary decides nothing, both arms are the same.
    if (screen->m_cur == 9 &&
        CompareGameEntries(&e, screen ? &screen->m_entries[9] : &screen->m_entries[9]) >= 0)
        return true;
    bool free = screen->m_entries[screen->m_cur].m_gameId == -1;
    screen->m_entries[screen->m_cur] = e;
    int row = screen->m_cur;
    if (free) {
        screen->m_count++;
        screen->m_cur = row + 1;
    }
    if (screen->m_mode == 1 && screen->ShowJoinProgress(row))
        return false;
    return true;
}


// ShowResults must make these calls through helpers of their own: called directly, the called functions take their
// parameters in other registers.
static __forceinline void ResultsRowHeader(CB3OnlineOptimatchMenuPage *s, int row, int kind) { s->SetRowHeader(row, kind); }
static __forceinline void ResultsRowLabel(CB3OnlineOptimatchMenuPage *s, int row, int text) { s->SetRowLabel(row, text); }
static __forceinline void ResultsRowCount(CB3OnlineOptimatchMenuPage *s, int cur, int max, int row)
{
    s->SetRowCount(cur, max, row);
}
static __forceinline void ResultsPrompt(unsigned __int64 flags, int c)
{
    g_widgetMgr.m_prompts.Prepare(flags, c);
}

#pragma inline_depth(1)     // must stay: the helpers above are inlined, SetRowHeader/Label/Count are not
// FUNCTION: 0x000a9d10 ?ShowResults@CB3OnlineOptimatchMenuPage@@
// Called when the game-list query has results to show. With none it shows the "no games" text box and
// state 2; otherwise (unless the screen is in mode 1) it sorts the entries, fills the nine rows,
// opens the list and scroll bar, highlights the selected row and prompts "join" or "full".
bool CB3OnlineOptimatchMenuPage::ShowResults()
{
    CONV_STACK_THIS();
    if (m_count == 0) {
        m_state = 2;
        if (g_widgetMgr.m_text.m_active)
            g_widgetMgr.m_text.Release();
        if (g_widgetMgr.m_table.m_active)
            g_widgetMgr.m_table.DoRelease();
        if (g_widgetMgr.m_tableSelect.m_active) {
            g_widgetMgr.m_tableSelect.m_active = false;
            if (g_widgetMgr.m_tableSelect.Raw<void *>(0x14)) {
                g_feFade.m_texDict.Free(g_widgetMgr.m_tableSelect.m_layer, g_widgetMgr.m_tableSelect.Raw<void *>(0x14));
                g_widgetMgr.m_tableSelect.Raw<void *>(0x14) = 0;
            }
        }
        if (g_widgetMgr.m_scrollBar.m_active)
            g_widgetMgr.m_scrollBar.Release();
        g_widgetMgr.m_text.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_gameBrowserPanelPivot,
                                          &kPanelSize, (int)g_textBank->strings[0x74], krMessageTextHeight, false, 0.0f, 0, 0);
        CFeWidget *prompt = &g_widgetMgr.m_prompts;
        if (prompt->m_active)
            prompt->Release();
        ResultsPrompt(0x4000000041ULL, 0);
        return true;
    }
    if (m_mode == 1)
        return true;
    m_state = 1;
    if (g_widgetMgr.m_text.m_active) {
        g_widgetMgr.m_text.Release();
        CVec2 size(krGameListExtentX, krResultGamesExtentY);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(krListPosX, krGamesY);
        g_widgetMgr.m_table.Prepare(true, &anchor, &pivot, &size, (char *)this + 0x1578, false);
        g_widgetMgr.m_tableSelect.m_active = true;
        g_widgetMgr.m_tableSelect.m_0B = false;
        g_widgetMgr.m_tableSelect.Raw<CFeListPos *>(0x0C) = (CFeListPos *)&m_sel;
        g_widgetMgr.m_tableSelect.Raw<int>(0x18) = -1;
        g_widgetMgr.m_tableSelect.Raw<int>(0x1C) = 1;
        g_widgetMgr.m_tableSelect.Raw<void *>(0x10) = g_widgetMgr.m_table.m_text;
        g_widgetMgr.m_table.FitToText();
        g_widgetMgr.m_scrollBar.Init(&kScrollPosition, &kScrollBarPivot, (CFeListPos *)&m_sel, krSessionScrollHeight);
    }
    qsort(m_entries, m_count, sizeof(SOnlineGameEntry), CompareGameEntries);
    int i;
    for (i = 0; i < m_count; i++) {
        Utf8ToUnicode(m_entries[i].name, m_rowTextB[i], 0x20);
        ResultsRowHeader(this, i, m_entries[i].m_gameMode);
        ResultsRowLabel(this, i, m_entries[i].m_carClass);
        ResultsRowCount(this, m_entries[i].players, m_entries[i].maxPlayers, i);
    }
    for (; i < 9; i++) {
        Row(i + 1).cell[0].draw = 0;
        Row(i + 1).cell[0].drawText = 0;
        Utf8ToUnicode("", m_rowTextB[i], 0x20);
        Label((i + 1) * 5 + 2).text = 0;
        Row(i + 1).cell[2].draw = 0;
        Row(i + 1).cell[2].drawText = 0;
        Row(i + 1).cell[3].drawText = 0;
        Row(i + 1).cell[3].draw = 0;
        Row(i + 1).cell[4].draw = 0;
        Row(i + 1).cell[4].drawText = 0;
    }
    g_widgetMgr.m_table.FitToText();
    unsigned short s = m_sel;
    int old = s;
    int count = m_count;
    m_selCount = count;
    if (old >= count)
        s = count - 1;
    m_sel = s;
    if (old != -1) {
        int k = 0;
        // ONLY-MATCHING: `labels` is set twice to the same address, the second time by a ternary with equal arms.
        char *labels = (char *)this + 0x4F0;    // Label(5).colour, row 1
        int row = old * 0x190;                  // byte offset of the row's five labels
        labels = count ? (char *)this + 0x4F0 : (char *)this + 0x4F0;
        do {
            *(CVec4 *)(labels + row + k * 0x50) = g_feFade.colour;    // Label((old + 1) * 5 + k).colour
            *(CVec4 *)Label((m_sel + 1) * 5 + k).colour = g_feFade.m_selected;
            k++;
        } while (k < 5);
        *(CVec4 *)((char *)this + 0x12E0 + old * 0x40) = g_feFade.colour;
        *(CVec4 *)((char *)this + 0x12E0 + m_sel * 0x40) = g_feFade.m_selected;
    }
    CFeWidget *prompt = &g_widgetMgr.m_prompts;
    if (m_entries[m_sel].players < m_entries[m_sel].maxPlayers) {
        if (prompt->m_active)
            prompt->Release();
        ResultsPrompt(0x145, 3);
    } else {
        if (prompt->m_active)
            prompt->Release();
        ResultsPrompt(0x141, 3);
    }
    return true;
}
#pragma inline_depth()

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

// FUNCTION: 0x000aa240 ?SelectRow@CB3OnlineOptimatchMenuPage@@
// Copies row `row`'s session into the join request block (m_trackLo..m_joinUserB) and points the request at
// the net session. False if the row is past the sessions found.
bool CB3OnlineOptimatchMenuPage::SelectRow(int row)
{
    if (row >= m_count)
        return false;
    m_roomId = m_entries[row].m_roomId;
    m_trackLo = m_entries[row].m_trackLo;
    m_trackHi = m_entries[row].m_trackHi;
    m_gameId = m_entries[row].m_gameId;
    m_gameMode = m_entries[row].m_gameMode;
    strncpy(m_name, m_entries[row].name, 0x20);
    m_joinSlot = m_entries[row].m_gameId;
    g_netSession.SetGameID(m_gameId);
    m_serviceId = g_lobbyServiceId;
    m_joinName = m_entries[row].name;
    m_joinUserA = &g_netSession;
    m_joinUserB = &g_netSession;
    m_4c = 0;
    m_joinPassword = "";
    m_joinCallbackA = (void (*)())PlayerListChangedCallback;
    m_joinCallbackB = (void (*)())NotifyLobbyEvent;
    return true;
}

// FUNCTION: 0x000aa2f0 ?ShowJoinProgress@CB3OnlineOptimatchMenuPage@@
// Selects the row's session, closes the front end's text widgets and shows the "joining <name>"
// text box with its panel (state 7).
bool CB3OnlineOptimatchMenuPage::ShowJoinProgress(int row)
{
    if (!SelectRow(row))
        return false;
    m_state = 7;
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    if (g_widgetMgr.m_tableSelect.m_active) {
        g_widgetMgr.m_tableSelect.m_active = false;
        if (g_widgetMgr.m_tableSelect.Raw<void *>(0x14)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_tableSelect.m_layer, g_widgetMgr.m_tableSelect.Raw<void *>(0x14));
            g_widgetMgr.m_tableSelect.Raw<void *>(0x14) = 0;
        }
    }
    if (g_widgetMgr.m_text.m_active)
        g_widgetMgr.m_text.Release();
    if (g_widgetMgr.m_scrollBar.m_active)
        g_widgetMgr.m_scrollBar.Release();
    // Must be one struct.
    struct { UTF16 empty[0x1E]; UTF16 *name; UTF16 buf[0x20]; } nameStr;
    Utf8ToUnicode(m_name, nameStr.buf, 0x20);
    const UTF16 *format = g_textBank->strings[0x72];
    UTF16 *text = JoinText();
    nameStr.empty[0] = 0;
    nameStr.name = nameStr.buf;
    WStrFormat1(text, format, nameStr.name ? nameStr.name : nameStr.empty);
    g_widgetMgr.m_helpBar.SetText(JoinText(), false, false, 80.0f);
    g_widgetMgr.m_text.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_gameBrowserPanelPivot,
                                      &kPanelSize, (int)JoinText(), krMessageTextHeight, true, krTextExtentX, 0x67, 0);
    return true;
}

// The room id the lobby flow shows (g_menuFlow+0x6AC = 0x56781C).
static __forceinline unsigned &MenuFlowRoom() { return *(unsigned *)((char *)&g_menuFlow + 0x6AC); }

// Update, too, must make some of its calls through helpers (here and below): called directly, functions further down
// take their parameters in other registers.
static __forceinline bool JoinProgress(CB3OnlineOptimatchMenuPage *s, int row) { return s->ShowJoinProgress(row); }
static __forceinline bool RowBelowLimit(CB3OnlineOptimatchMenuPage *s, int row) { return s->IsBelowLimit(row); }

// The text box and panel of Update's state 3: ShowTextPanel written out.
static __forceinline void JoinShowTextPanel(const unsigned short *text)
{
    int texture = g_feFade.m_texDict.m_textureId;
    g_widgetMgr.m_text.m_active = true;
    g_widgetMgr.m_text.m_0B = false;
    int root = g_feFade.m_texDict.m_textureId;
    g_feTextBoxParams.offset = CVec2(0.0f, 0.0f);
    g_feTextBoxParams.scale = 1.0f;
    g_feTextBoxParams.font = g_graphicsManager.m_font;
    g_feTextBoxParams.size = krMessageTextHeight;
    g_feTextBoxParams.a = -1;
    g_feTextBoxParams.b = -1;
    g_widgetMgr.m_text.Raw<CFeSpriteDef *>(0x30) = g_feFade.m_texDict.Alloc(root, g_widgetMgr.m_text.m_layer + 1);
    g_widgetMgr.m_text.Raw<CFeSpriteDef *>(0x30)->SetupTextBox(krTextExtentX, &kMessagePosition, &kMessagePivot,
                                                                 &g_feFade, text, &g_feTextBoxParams, 0x67, 0);
    g_widgetMgr.m_text.Raw<void *>(0x34) = 0;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(texture, g_widgetMgr.m_text.m_layer);
    g_widgetMgr.m_text.Raw<CFeSpriteSetup *>(0x34) = panel;
    panel->SetupPanelEx(&kPanelAnchor, &g_gameBrowserPanelPivot, &kPanelSize, 0x1b, 0);
}

// Update's sound calls.
static __forceinline void JoinSfxPlay(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    g_sfx.Play(channel, id, volume, pitch, loop, fade);
}
// PlayFeBackSound (frontend/fescreen.h) through that helper.
static __forceinline void JoinPlayBack()
{
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_enabled)
            JoinSfxPlay(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
        else
            JoinSfxPlay(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
    }
}
static __forceinline void JoinSfxMove() { g_sfx.PlayVertical(); }
static __forceinline void JoinSfxJoined() { g_sfx.PlayJoinedGame(); }

// FUNCTION: 0x000aa4d0 ?Update@CB3OnlineOptimatchMenuPage@@
// Per-frame update of the game browser (virtual slot 0): runs only in screen phase 5 and dispatches on the
// state: 0 waits for the query, 1 is the table (select, join, back, move), 2 the buddy prompt, 3 the
// "searching" box, 4/6 the room selection replies, 5 the join reply, 7 and 8 the room lookups.
void CB3OnlineOptimatchMenuPage::Update()
{
    if (g_feFade.m_phase != 5)
        return;
    CLobbyClient *lobby = &g_netSession.m_lobby;       // the status query is a virtual call
    switch (m_state) {
    case 0:
        switch (lobby->GetLobbyStatus()) {
        case 1: {
            int code = g_netSession.m_lobby.m_resultCount;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_aborted = true;
            ShowLobbyError(code);
        }
        }
        if (m_done) {
            ShowResults();
            return;
        }
        return;
    case 1: {
        int prev = m_sel;
        CFeListPos *list = (CFeListPos *)&m_sel;
        if (m_count > 0 && g_game.input.MenuAccept(0)) {
            int row = m_sel;
            if (!IsBelowLimit(row))
                return;
            JoinProgress(this, row);
            return;
        }
        if (g_game.input.MenuBack(0)) {
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            JoinPlayBack();
            return;
        }
        if (g_game.input.MenuPressed10(0)) {
            g_feFade.m_result = 0x24;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            if (!g_sfx.m_backStarted) {
                g_sfx.m_backStarted = true;
                if (g_sfx.m_enabled) {
                    JoinSfxPlay(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
                    return;             // must stay, though there is nothing left to skip
                }
                JoinSfxPlay(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
            }
            return;
        }
        if (!((g_game.input.MenuUp(0) && list->Prev()) || (g_game.input.MenuDown(0) && list->Next())))
            return;
        if (IsBelowLimit(m_sel))
            g_widgetMgr.m_prompts.SetPrompts(0x145, 3);
        else
            g_widgetMgr.m_prompts.SetPrompts(0x141, 3);
        for (int k = 0; k < 5; k++) {
            *(CVec4 *)Label((prev + 1) * 5 + k).colour = g_feFade.colour;
            *(CVec4 *)Label((m_sel + 1) * 5 + k).colour = g_feFade.m_selected;
        }
        *(CVec4 *)((char *)this + 0x12E0 + prev * 0x40) = g_feFade.colour;
        *(CVec4 *)((char *)this + 0x12E0 + m_sel * 0x40) = g_feFade.m_selected;
        JoinSfxMove();
        return;
    }
    case 2:
        switch (lobby->GetLobbyStatus()) {
        case 1: {
            int code = g_netSession.m_lobby.m_resultCount;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_aborted = true;
            ShowLobbyError(code);
        }
        }
        if (g_game.input.MenuBack(0)) {
            g_feFade.m_result = 0x18;
            goto startTail;
        }
        if (g_game.input.MenuPressed10(0)) {
            g_feFade.m_result = 0x24;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            if (!g_sfx.m_backStarted) {
                g_sfx.m_backStarted = true;
                // ONLY-MATCHING: the volatile reads stop the compiler from merging these calls with case 1's.
                if (g_sfx.m_enabled)
                    JoinSfxPlay(*(MATCH_VOLATILE int *)&g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
                else
                    JoinSfxPlay(*(MATCH_VOLATILE int *)&g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
            }
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            m_roomListDone = 0;
            m_idCount = 0;
            g_netSession.m_lobby.ForAllLobbys((CLobbyClient::BuddyListCb)OnlineListAddId, this);
            m_state = 8;
            return;
        }
        return;
    case 8:
        if (!m_roomListDone)
            return;
        m_roomIndex = 0;
        m_roomId = m_ids[m_roomIndex];
        g_netSession.m_lobby.SelectRoom(m_roomId);
        MenuFlowRoom() = m_roomId;
        m_state = 6;
        return;
    case 3: {
        if (g_widgetMgr.m_messageBox.Poll(0, true))
            return;
        m_state = 1;
        g_widgetMgr.m_messageBox.DoRelease();
        g_widgetMgr.m_helpBar.SetText(g_textBank->strings[0x6F], false, false, 80.0f);
        JoinShowTextPanel(g_textBank->strings[0x6F]);
        return;
    }
    case 7:
        if (lobby->GetLobbyStatus() != 2)
            return;
        g_netSession.m_lobby.SelectRoom(m_roomId);
        MenuFlowRoom() = m_roomId;
        m_state = 4;
        return;
    case 5:
        switch (lobby->GetLobbyStatus()) {
        case 0:
            return;
        case 2:
            if (!g_netSession.IsOnlineFlag5())
                return;
            if (!(g_netSession.FindFreeSlot() > -1))
                return;
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            g_feFade.m_pad = g_game.input.m_b38;
            PlayFeStartSound();
            JoinSfxJoined();
            return;
        case 1: {
            int code = g_netSession.m_lobby.m_resultCount;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_aborted = true;
            ShowLobbyError(code);
            return;
        }
        }
        return;
    case 4:
    case 6:
        switch (lobby->GetLobbyStatus()) {
        case 0:
            return;
        case 2:
            if (m_state == 6) {
                g_feFade.m_result = 0x2D;
            startTail:
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 3;
                PlayFeStartSound();
                return;
            }
            g_netSession.ClearAllPlayers();
            g_netSession.ClearBufferedMessages();
            g_titleKeySet = false;
            g_netSession.ResetNATStatusData();
            g_netSession.m_lobby.Join((const SLobbyRequest *)&m_joinSlot);
            m_state = 5;
            return;
        case 1: {
            m_roomIndex++;
            if (m_state == 6 && m_idCount > m_roomIndex) {
                m_roomId = m_ids[m_roomIndex];
                g_netSession.m_lobby.SelectRoom(m_roomId);
                MenuFlowRoom() = m_roomId;
                return;
            }
            int code = g_netSession.m_lobby.m_resultCount;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_aborted = true;
            ShowLobbyError(code);
            return;
        }
        }
        return;
    }
}

#include "frontend/feiconuvs.h"                 // g_iconRects: [9] (0x00557740) is the picture of the rows' bars
struct SOnlineColumn { float a, b; bool flag; };   // 0xC bytes: the column geometry records at +0x1598 / +0x1610
struct SOnlineWords2 { int w[2]; };     // 8-byte halves of g_iconRects[9] (the game copies them as two integer struct copies)
// The highlight bar of table row i (0x40 bytes each from +0x12E0; the rows' cells point at them).
static inline char *TableBar(CB3OnlineOptimatchMenuPage *s, int i) { return (char *)s + 0x12E0 + i * 0x40; }

// FUNCTION: 0x000aad00 ?OnlineInitTable@@YAXPAVCB3OnlineOptimatchMenuPage@@@Z
// Sets up the table's column geometry and its 10 x 5 grid of labels and cells: row 0 is the
// caption row (text ids from g_onlineRowTexts), the other rows get the item colour, a pointer into the
// row's text slots and the draw callbacks.
void OnlineInitTable(CB3OnlineOptimatchMenuPage *screen)
{
    char *base = (char *)screen;
#define OF(off) (*(float *)(base + (off)))
#define OP(off) (*(void **)(base + (off)))
    *(int *)(base + 0x1580) = 10;
    *(int *)(base + 0x1584) = 5;
    OP(0x1588) = base + 0x1598;
    OP(0x158C) = base + 0x1610;
    OP(0x1590) = base + 0x164C;
    OP(0x1594) = OP(0x1570);
    *(CVec2 *)(base + 0x1578) = CVec2(-1.0f, -1.0f);
    OF(0x1610) = 7.0f;
    OF(0x1614) = krArrowIconWidth;
    base[0x1618] = 0;
    OF(0x161C) = 5.0f;
    OF(0x1620) = 238.0f;
    base[0x1624] = 0;
    OF(0x1628) = 10.0f;
    OF(0x162C) = 105.0f;
    base[0x1630] = 0;
    OF(0x1634) = 5.0f;
    OF(0x1638) = 78.0f;
    base[0x163C] = 0;
    OF(0x1640) = 5.0f;
    OF(0x1644) = 70.0f;
    base[0x1648] = 0;
    OF(0x1598) = 5.0f;
    OF(0x159C) = krTableTextHeight;
    base[0x15A0] = 0;
    OF(0x15A4) = 0.0f;
    OF(0x15A8) = krTableTextHeight;
    base[0x15AC] = 0;
    {
        char *column = base + 0x15B4;
        int remaining = 8;
        do {
            *(float *)(column - 4) = krColumnGap;
            *(float *)column = krTableTextHeight;
            *(unsigned char *)(column + 4) = 0;
            column += 12;
        } while (--remaining != 0);
    }
    for (int row = 0; row < 10; row++) {
        for (int col = 0; col < 5; col++) {
            if (col == 0) {
                if (row > 0) {
                    *(CVec2 *)(TableBar(screen, row - 1) + 0x10) = CVec2(krArrowIconWidth, krArrowIconHeight);
                    *(CVec4 *)TableBar(screen, row - 1) = *(CVec4 *)&g_feFade;
                    *(int *)(TableBar(screen, row - 1) + 0x30) = (int)g_lobbyIconsTexture;
                    *(SOnlineWords2 *)(TableBar(screen, row - 1) + 0x20) = *(const SOnlineWords2 *)&g_iconRects[9].uv0;
                    *(SOnlineWords2 *)(TableBar(screen, row - 1) + 0x28) = *(const SOnlineWords2 *)&g_iconRects[9].uv1;
                    *(CVec2 *)(TableBar(screen, row - 1) + 0x18) = CVec2(0.5f, 0.5f);
                    screen->Cell(row * 5 + col).data = TableBar(screen, row - 1);
                }
                screen->Cell(row * 5 + col).draw = 0;
                screen->Cell(row * 5 + col).drawText = 0;
                continue;
            }
            if (row == 0) {
                *(CVec4 *)screen->Label(row * 5 + col).colour = g_feFade.m_text;
                screen->Label(row * 5 + col).text = g_textBank->strings[g_onlineRowTexts[11 + col]];
                screen->Cell(row * 5 + col).draw = (void (*)())DrawFeCellFitB;
                screen->Cell(row * 5 + col).drawText = (void (*)())FeDrawCellText;
            } else {
                *(CVec4 *)screen->Label(row * 5 + col).colour = *(CVec4 *)&g_feFade;
                if (col == 1) {
                    screen->Label(row * 5 + col).text = *(const unsigned short **)(base + 0x1548 + row * 4);
                    screen->Cell(row * 5 + col).draw = (void (*)())DrawFeCellFitB;
                    screen->Cell(row * 5 + col).drawText = (void (*)())FeDrawCellText;
                } else if (col == 4) {
                    screen->Label(row * 5 + col).text = *(const unsigned short **)(base + 0x1520 + row * 4);
                    screen->Cell(row * 5 + col).draw = (void (*)())DrawFeCellFitB;
                    screen->Cell(row * 5 + col).drawText = (void (*)())FeDrawCellText;
                } else {
                    screen->Label(row * 5 + col).text = 0;
                    screen->Cell(row * 5 + col).draw = 0;
                    screen->Cell(row * 5 + col).drawText = 0;
                }
            }
            if (col == 4)
                *(CVec2 *)(screen->Label(row * 5 + col).m_10) = CVec2(0.5f, krFirstColumnLeft);
            else
                *(CVec2 *)(screen->Label(row * 5 + col).m_10) = CVec2(0.0f, 0.0f);
            *(float *)(&screen->Label(row * 5 + col).m_10[0x10]) = krTableTextHeight;
            *(CFont **)(&screen->Label(row * 5 + col).m_10[0x14]) = g_graphicsManager.m_fontSmall;
            *(int *)(&screen->Label(row * 5 + col).m_2c[0]) = 0;
            screen->Cell(row * 5 + col).data = (char *)&screen->Label(row * 5 + col) - 0x20;
        }
    }
#undef OF
#undef OP
}

// FUNCTION: 0x000ab130 ?SetRowHeader@CB3OnlineOptimatchMenuPage@@
// Sets the third cell of a table row, the game's race type: one of five texts from the text bank, or nothing
// (kind 5 clears the text and the draw callbacks too).
void CB3OnlineOptimatchMenuPage::SetRowHeader(int row, int headerKind)
{
    Cell(row * 5 + 7).drawText = (void (*)())FeDrawCellText;
    Cell(row * 5 + 7).draw = (void (*)())DrawFeCellFitB;
    switch (headerKind) {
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

// FUNCTION: 0x000ab240 ?SetRowLabel@CB3OnlineOptimatchMenuPage@@
// Sets the fourth cell of a table row, the game's car category; -1 clears it.
void CB3OnlineOptimatchMenuPage::SetRowLabel(int row, int textIndex)
{
    if (textIndex == -1) {
        Cell(row * 5 + 8).drawText = 0;
        Cell(row * 5 + 8).draw = 0;
        return;
    }
    Label(row * 5 + 8).text = g_textBank->strings[g_onlineRowTexts[textIndex]];
    Cell(row * 5 + 8).drawText = (void (*)())FeDrawCellText;
    Cell(row * 5 + 8).draw = (void (*)())DrawFeCellFitB;
}

// FUNCTION: 0x000ab2a0 ?SetRowCount@CB3OnlineOptimatchMenuPage@@
// Writes "cur/max" into the row's text buffer, or clears the cell for cur = -1.
void CB3OnlineOptimatchMenuPage::SetRowCount(int cur, int max, int row)
{
    if (cur == -1) {
        Cell(row * 5 + 9).draw = 0;
        Cell(row * 5 + 9).drawText = 0;
        return;
    }
    char text[8];
    _snprintf(text, 6, "%d/%d", cur, max);
    Utf8ToUnicode(text, m_rowText[row], 6);
    Cell(row * 5 + 9).draw = (void (*)())DrawFeCellFitB;
    Cell(row * 5 + 9).drawText = (void (*)())FeDrawCellText;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
extern const int g_onlineRowTexts[16] = {                // 0x00394158 11 car categories, then ([11 + col]) the table's captions
    914, 913, 350, 351, 352, 353, 354, 355, 356, 357, 358, 3984, 907, 908, 910, 911,
};
CVec2 g_gameBrowserPanelPivot(0.0f, 0.0f);                           // 0x004A3050
// ==== end of data ====
