// The online game browser: asks the lobby server for games, shows up to nine that fit as a table and joins the chosen
// one. Also used to join the first game that fits without asking (MODE_QUICK_MATCH).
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

// The size of the lock, the icon of a game with a password.
const float krLockIconWidth  = 11.0f;
const float krLockIconHeight = 14.0f;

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
#include "frontend/online/lobbypage.h"      // LobbyInfoT
#include "frontend/online/terms.h"
#include "frontend/barsprites.h"
#include "frontend/fesprite.h"
#include "assets/idlist.h"
#include "render/graphicsmgr.h"
#include "cg1/lobbyclient.h"
#include "net/netsession.h"
#include "frontend/helpbar.h"
#include "frontend/fescreen.h"
#include "frontend/menuflow.h"
#include "frontend/felist.h"
#include "frontend/textpanel.h"
#include "frontend/screenviews.h"               // SLobbyFilter

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const float krPivotTop          = 0.0f;                                 // a text's pivot on its upper edge
const float krHeadingIndent     = 0.0f;
const float krRowGap            = 1.0f;                                 // between two games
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

extern const int g_onlineRowTexts[];            // 0x00394158 text ids: the kinds of cars a game allows, then the table's captions
#include "frontend/fetextures.h"                // g_lobbyIconsTexture
#include "frontend/online/gameoptions.h"        // CB3OnlineGameOptionsPage::EMode

// FUNCTION: 0x000a9560 ?HasRoom@CB3OnlineOptimatchMenuPage@@
// Whether the game in a row still has room. Must be `extern inline`: it decides Update's code around the call.
extern inline __declspec(noinline) bool CB3OnlineOptimatchMenuPage::HasRoom(int row)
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
    g_netSession.m_becameOwner = false;
    for (int row = 0; row < 9; row++) {
        unsigned short *nameText = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x20;
        m_nameTexts[1 + row] = nameText;
        unsigned short *cellText = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 6;
        m_rowText[row] = cellText;
    }
    unsigned short *workText = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x20;
    m_workText = workText;
    const unsigned short *joinCaption = g_textBank->strings[TEXT_JOINING_GAME];
    int captionLen = 0;
    while (joinCaption[captionLen] != 0)
        captionLen++;
    unsigned short *statusText = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += captionLen + 0x20;
    m_statusText = statusText;
    m_mode = mode;
    m_filter = filter;
    // The heading and the text "retrieving games".
    if (mode == MODE_QUICK_MATCH)
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_QUICK_MATCH]);
    else
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_OPTIMATCH]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_FRIENDS, 0);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_onScreenKeyboard.Prepare();
    OnlineInitTable(this);
    const unsigned short *helpText = g_textBank->strings[TEXT_RETRIEVING_GAMES];
    g_singleHelp.list.pos = 0;
    g_singleHelp.text = helpText;
    g_singleHelp.list.count = 1;
    g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 1);
    g_widgetMgr.m_text.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_gameBrowserPanelPivot,
                                      &kPanelSize, (int)g_textBank->strings[TEXT_RETRIEVING_GAMES], krMessageTextHeight, true,
                                      krTextExtentX, 0x67, 0);
    // An empty list, and the request for the games.
    m_state = STATE_SEARCHING;
    m_cursor.pos = 0;
    m_cursor.count = 1;
    m_count = 0;
    SOnlineGameEntry *entry = m_entries;
    for (int i = 0; i < ROWS; i++, entry++) {
        entry->m_gameId = -1;
        sprintf(entry->name, "");
        entry->m_trackLo = 0;
        entry->m_trackHi = 0;
        entry->m_crashEventLo = 0;
        entry->m_crashEventHi = 0;
        entry->players = 0;
        entry->maxPlayers = 0;
        entry->rankDifference = 0x7FFFFFFF;
        entry->m_roomId = 0;
        entry->m_carClass = -1;
    }
    g_netSession.m_lobby.StartListGames(500, -1, false, (void *)OnlineListGames, (int)this);
    m_ownRank = LobbyApiGetInfo(g_netSession.m_lobby.m_lobby, 'self')->m_rank;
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
    m_state = STATE_ERROR;
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    if (g_widgetMgr.m_tableSelect.m_active) {
        g_widgetMgr.m_tableSelect.m_active = false;
        if (g_widgetMgr.m_tableSelect.m_bar) {
            g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_tableSelect.m_layer, g_widgetMgr.m_tableSelect.m_bar);
            g_widgetMgr.m_tableSelect.m_bar = 0;
        }
    }
    if (g_widgetMgr.m_text.m_active) {
        g_widgetMgr.m_text.m_active = false;
        g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_text.m_layer + 1, g_widgetMgr.m_text.m_text);
        if (g_widgetMgr.m_text.m_panel) {
            g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_text.m_layer, g_widgetMgr.m_text.m_panel);
            g_widgetMgr.m_text.m_panel = 0;
        }
        g_widgetMgr.m_text.m_text = 0;
    }
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    FE_SET_PROMPT_DIRECT(MSGBOX_OK, g_textBank->strings[g_netSession.ErrorTextId(errorCode)], ANSWER_OK, false);
}

// FUNCTION: 0x000a99f0 ?OnlineListGames@@YA_NHPAVCB3OnlineOptimatchMenuPage@@@Z
// Completion callback of the game-list query: collects the games and, when that brought new ones, sorts them all.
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
// Callback for each room of the lobby (ForAllLobbys): remembers the ids of up to 20 (false once the list is full).
bool OnlineListAddId(int id, int name, int numPlayers, int limit, char last, CB3OnlineOptimatchMenuPage *screen)
{
    screen->m_roomListDone = last;
    if (screen->m_idCount == 20) {
        screen->m_roomListDone = 1;
        return false;
    }
    screen->m_ids[screen->m_idCount] = id;
    screen->m_idCount++;
    return true;
}

// Three words of an entry that are copied as one record (entry +0x20): the track's id and `crashEventLo`, the low half of the crash
// event's id.
struct SOnlineTrackWords
{
    int lo, hi, crashEventLo;
};
union SOnlineTrackRef
{
    CgsID             id;
    SOnlineTrackWords w;
};

// FUNCTION: 0x000a9a90 ?OnlineAddGame@@YA_NPBDHHIHHHHHHHHHEPAVCB3OnlineOptimatchMenuPage@@@Z
// Callback of the game-list query: filters one found session (video format, whom its owner lets in, full, flags,
// the player's own wishes) and adds it to the entries. After nine it compares with a tenth that does not exist: it lies in
// m_cursor and the first labels, which a further game can overwrite. QUICK MATCH joins the first game that gets this far.
// `diff` is how far the game's rank is from the player's own.
// Returns false once the join progress is shown (stop listing), true to continue.
// `format` must be signed for the shift, the entry written as full member paths.
bool OnlineAddGame(const char *name, int id, int trackLo, unsigned rank, int gameMode, int players,
                   int maxPlayers, int roomId, int format, int limits, int trackHi, int crashEventLo, int crashEventHi,
                   unsigned char flags, CB3OnlineOptimatchMenuPage *screen)
{
    // The same video format, not started (flag 1), not locked (flag 4), not full, no password.
    // The rank test in between lets every game through while the next entry is a fresh one (its difference is 0x7FFFFFFF);
    // it takes that difference for a rank.
    if ((signed char)format != (g_graphicsManager.m_pal50 ? 0x14 : 0x24))
        return true;
    unsigned language = (format >> 24) & 0xFF;
    unsigned rankLimit = limits & 0xFF;
    unsigned ownRank = screen->m_ownRank;
    unsigned diff = ownRank > rank ? ownRank - rank : rank - ownRank;
    int entryDiff = (int)screen->m_entries[screen->m_cur].rankDifference;
    unsigned other = (int)ownRank > entryDiff ? ownRank - entryDiff : entryDiff - ownRank;
    if (diff > other)
        return true;
    if (flags & 1)
        return true;
    if (flags & 4)
        return true;
    if (players == maxPlayers)
        return true;
    if (flags & GAMEFLAG_PASSWORD)
        return true;
    // Whom the game's owner lets in. A player without a rank cannot join a game with a limit.
    switch (rankLimit) {
    case RANKLIMIT_1000:
        if (diff > 1000 || ownRank == 0)
            return true;
        break;
    case RANKLIMIT_2000:
        if (diff > 2000 || ownRank == 0)
            return true;
        break;
    case RANKLIMIT_5000:
        if (diff > 5000 || ownRank == 0)
            return true;
        break;
    }
    // The player's own wishes: rank, mode, language.
    if (screen->m_mode == CB3OnlineOptimatchMenuPage::MODE_OPTIMATCH) {
        const SLobbyFilter *filter = (const SLobbyFilter *)screen->m_filter;
        switch (filter->rankLimit) {
        case RANKLIMIT_1000:
            if (diff > 1000)
                return true;
            break;
        case RANKLIMIT_2000:
            if (diff > 2000)
                return true;
            break;
        case RANKLIMIT_5000:
            if (diff > 5000)
                return true;
            break;
        }
        int wantedMode = filter->gameMode;
        if (wantedMode != CB3OnlineGameOptionsPage::MODE_ANY && wantedMode != gameMode)
            return true;
        if (filter->language != 0 && (unsigned)filter->language != language && (filter->language != 1 || language != 0))
            return true;
    }
    SOnlineTrackRef track;
    track.w.lo = trackLo;
    track.w.hi = trackHi;
    track.w.crashEventLo = crashEventLo;
    if (g_game.trackList.Find(track.id) < 0)
        return true;
    // The game fits: into the next entry.
    SOnlineGameEntry entry;
    entry.m_gameId = id;
    strncpy(entry.name, name, 0x20);
    entry.m_crashEventHi = crashEventHi;
    entry.maxPlayers = maxPlayers;
    entry.m_gameMode = gameMode;
    entry.players = players;
    *(SOnlineTrackWords *)&entry.m_trackLo = track.w;
    entry.rankDifference = diff;
    entry.m_roomId = roomId;
    entry.m_carClass = (limits >> 8) & 0xFF;
    // ONLY-MATCHING: the ternary decides nothing, both arms are the same.
    if (screen->m_cur == 9 &&
        CompareGameEntries(&entry, screen ? &screen->m_entries[9] : &screen->m_entries[9]) >= 0)
        return true;
    bool free = screen->m_entries[screen->m_cur].m_gameId == -1;
    screen->m_entries[screen->m_cur] = entry;
    int row = screen->m_cur;
    if (free) {
        screen->m_count++;
        screen->m_cur = row + 1;
    }
    if (screen->m_mode == CB3OnlineOptimatchMenuPage::MODE_QUICK_MATCH && screen->ShowJoinProgress(row))
        return false;
    return true;
}


// ShowResults must make these calls through helpers of their own: called directly, the called functions take their
// parameters in other registers.
static __forceinline void ResultsRowMode(CB3OnlineOptimatchMenuPage *s, int row, int gameMode) { s->SetRowMode(row, gameMode); }
static __forceinline void ResultsRowCarClass(CB3OnlineOptimatchMenuPage *s, int row, int textIndex) { s->SetRowCarClass(row, textIndex); }
static __forceinline void ResultsRowCount(CB3OnlineOptimatchMenuPage *s, int cur, int max, int row)
{
    s->SetRowCount(cur, max, row);
}
static __forceinline void ResultsPrompt(unsigned __int64 hints, int arrows)
{
    g_widgetMgr.m_prompts.Prepare(hints, arrows);
}

#pragma inline_depth(1)     // must stay: the helpers above are inlined, SetRowMode, SetRowCarClass and SetRowCount are not
// FUNCTION: 0x000a9d10 ?ShowResults@CB3OnlineOptimatchMenuPage@@
// Called when the game-list query has finished. Without games it shows the "no games" text box
// (STATE_NO_GAMES); otherwise, unless this is a QUICK MATCH, it sorts the entries, fills the nine rows,
// opens the list and scroll bar and highlights the selected row. The "Select" prompt is only there when that game has room.
bool CB3OnlineOptimatchMenuPage::ShowResults()
{
    CONV_STACK_THIS();
    if (m_count == 0) {
        m_state = STATE_NO_GAMES;
        if (g_widgetMgr.m_text.m_active)
            g_widgetMgr.m_text.Release();
        if (g_widgetMgr.m_table.m_active)
            g_widgetMgr.m_table.DoRelease();
        if (g_widgetMgr.m_tableSelect.m_active) {
            g_widgetMgr.m_tableSelect.m_active = false;
            if (g_widgetMgr.m_tableSelect.m_bar) {
                g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_tableSelect.m_layer, g_widgetMgr.m_tableSelect.m_bar);
                g_widgetMgr.m_tableSelect.m_bar = 0;
            }
        }
        if (g_widgetMgr.m_scrollBar.m_active)
            g_widgetMgr.m_scrollBar.Release();
        g_widgetMgr.m_text.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_gameBrowserPanelPivot,
                                          &kPanelSize, (int)g_textBank->strings[TEXT_NO_GAMES_FOUND], krMessageTextHeight, false, 0.0f, 0, 0);
        CFeWidget *prompt = &g_widgetMgr.m_prompts;
        if (prompt->m_active)
            prompt->Release();
        ResultsPrompt(HINT_BACK | HINT_FRIENDS | HINT_CREATE_GAME, 0);
        return true;
    }
    if (m_mode == MODE_QUICK_MATCH)
        return true;
    // The table with its cursor bar and scroll bar, in place of the text box.
    m_state = STATE_BROWSING;
    if (g_widgetMgr.m_text.m_active) {
        g_widgetMgr.m_text.Release();
        CVec2 size(krGameListExtentX, krResultGamesExtentY);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(krListPosX, krGamesY);
        g_widgetMgr.m_table.Prepare(true, &anchor, &pivot, &size, &m_table, false);
        g_widgetMgr.m_tableSelect.m_active = true;
        g_widgetMgr.m_tableSelect.m_0B = false;
        g_widgetMgr.m_tableSelect.m_list = &m_cursor;
        g_widgetMgr.m_tableSelect.m_shown = -1;
        g_widgetMgr.m_tableSelect.m_firstLine = 1;
        g_widgetMgr.m_tableSelect.m_table = g_widgetMgr.m_table.m_text;
        g_widgetMgr.m_table.FitToText();
        g_widgetMgr.m_scrollBar.Init(&kScrollPosition, &kScrollBarPivot, &m_cursor, krSessionScrollHeight);
    }
    // The rows with a game, then the empty ones.
    qsort(m_entries, m_count, sizeof(SOnlineGameEntry), CompareGameEntries);
    int i;
    for (i = 0; i < m_count; i++) {
        Utf8ToUnicode(m_entries[i].name, m_nameTexts[1 + i], 0x20);
        ResultsRowMode(this, i, m_entries[i].m_gameMode);
        ResultsRowCarClass(this, i, m_entries[i].m_carClass);
        ResultsRowCount(this, m_entries[i].players, m_entries[i].maxPlayers, i);
    }
    for (; i < ROWS; i++) {
        m_cells[i + 1][COL_LOCK].draw = 0;
        m_cells[i + 1][COL_LOCK].measure = 0;
        Utf8ToUnicode("", m_nameTexts[1 + i], 0x20);
        Label((i + 1) * COLS + COL_MODE).text = 0;
        m_cells[i + 1][COL_MODE].draw = 0;
        m_cells[i + 1][COL_MODE].measure = 0;
        m_cells[i + 1][COL_CAR_CLASS].measure = 0;
        m_cells[i + 1][COL_CAR_CLASS].draw = 0;
        m_cells[i + 1][COL_PLAYERS].draw = 0;
        m_cells[i + 1][COL_PLAYERS].measure = 0;
    }
    g_widgetMgr.m_table.FitToText();
    // The cursor stays inside the list; its row gets the colour of a selected one.
    unsigned short pos = m_cursor.pos;
    int old = pos;
    int count = m_count;
    m_cursor.count = count;
    if (old >= count)
        pos = count - 1;
    m_cursor.pos = pos;
    if (old != -1) {
        int k = 0;
        // ONLY-MATCHING: `labels` is set twice to the same address, the second time by a ternary with equal arms.
        char *labels = (char *)&m_labels[1][0].colour;
        int row = old * sizeof(m_labels[0]);
        labels = count ? (char *)&m_labels[1][0].colour : (char *)&m_labels[1][0].colour;
        do {
            *(CVec4 *)(labels + row + k * sizeof(CFeStyledCell)) = g_frontEndShared.colour;     // Label((old + 1) * COLS + k).colour
            Label((m_cursor.pos + 1) * COLS + k).colour = g_frontEndShared.m_selected;
            k++;
        } while (k < COLS);
        m_lockIcons[old].colour = g_frontEndShared.colour;
        m_lockIcons[m_cursor.pos].colour = g_frontEndShared.m_selected;
    }
    CFeWidget *prompt = &g_widgetMgr.m_prompts;
    if (m_entries[m_cursor.pos].players < m_entries[m_cursor.pos].maxPlayers) {
        if (prompt->m_active)
            prompt->Release();
        ResultsPrompt(HINT_BACK | HINT_SELECT | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
    } else {
        if (prompt->m_active)
            prompt->Release();
        ResultsPrompt(HINT_BACK | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
    }
    return true;
}
#pragma inline_depth()

// FUNCTION: 0x000aa1f0 ?CompareGameEntries@@YAHPBX0@Z
// qsort order: the nearest rank first, then the most players, then the most places, then by name.
int __cdecl CompareGameEntries(const void *pa, const void *pb)
{
    const SOnlineGameEntry *a = (const SOnlineGameEntry *)pa;
    const SOnlineGameEntry *b = (const SOnlineGameEntry *)pb;
    if ((int)a->rankDifference < (int)b->rankDifference)
        return -1;
    if ((int)a->rankDifference > (int)b->rankDifference)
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
// Takes row `row`'s session as the chosen game and fills m_request, the request to join it. False if the row is past
// the sessions found.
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
    m_request.gameId = m_entries[row].m_gameId;
    g_netSession.SetGameID(m_gameId);
    *(SOnlineCarId *)&m_request.carIdLow = g_onlineCarIdWords;
    m_request.name = m_entries[row].name;
    m_request.userA = &g_netSession;
    m_request.userB = &g_netSession;
    m_request.flagsAndColour = 0;
    m_request.password = "";
    m_request.playersCallback = (void (*)(void *))PlayerListChangedCallback;
    m_request.eventCallback = (void (*)(void *))LeftGameCallback;
    return true;
}

// FUNCTION: 0x000aa2f0 ?ShowJoinProgress@CB3OnlineOptimatchMenuPage@@
// Selects the row's session, closes the front end's text widgets and shows the "joining <name>"
// text box with its panel.
bool CB3OnlineOptimatchMenuPage::ShowJoinProgress(int row)
{
    if (!SelectRow(row))
        return false;
    m_state = STATE_JOIN_CHOSEN;
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    if (g_widgetMgr.m_tableSelect.m_active) {
        g_widgetMgr.m_tableSelect.m_active = false;
        if (g_widgetMgr.m_tableSelect.m_bar) {
            g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_tableSelect.m_layer, g_widgetMgr.m_tableSelect.m_bar);
            g_widgetMgr.m_tableSelect.m_bar = 0;
        }
    }
    if (g_widgetMgr.m_text.m_active)
        g_widgetMgr.m_text.Release();
    if (g_widgetMgr.m_scrollBar.m_active)
        g_widgetMgr.m_scrollBar.Release();
    // Must be one struct.
    struct { UTF16 empty[0x1E]; UTF16 *name; UTF16 buf[0x20]; } nameStr;
    Utf8ToUnicode(m_name, nameStr.buf, 0x20);
    const UTF16 *format = g_textBank->strings[TEXT_JOINING_GAME];
    UTF16 *text = m_statusText;
    nameStr.empty[0] = 0;
    nameStr.name = nameStr.buf;
    WStrFormat1(text, format, nameStr.name ? nameStr.name : nameStr.empty);
    g_widgetMgr.m_helpBar.SetText(m_statusText,false, false, 80.0f);
    g_widgetMgr.m_text.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_gameBrowserPanelPivot,
                                      &kPanelSize, (int)m_statusText,krMessageTextHeight, true, krTextExtentX, 0x67, 0);
    return true;
}

// The room id the lobby flow shows (g_menuFlow+0x6AC = 0x56781C).
static __forceinline unsigned &MenuFlowRoom() { return *(unsigned *)&g_menuFlow.m_onlineLoginToLobby.m_lobbyId; }

// Update, too, must make some of its calls through helpers (here and below): called directly, functions further down
// take their parameters in other registers.
static __forceinline bool JoinProgress(CB3OnlineOptimatchMenuPage *s, int row) { return s->ShowJoinProgress(row); }
static __forceinline bool RowBelowLimit(CB3OnlineOptimatchMenuPage *s, int row) { return s->HasRoom(row); }

// The text box and panel after an error message (Update's STATE_ERROR): ShowTextPanel written out.
static __forceinline void JoinShowTextPanel(const unsigned short *text)
{
    int texture = g_frontEndShared.m_spritePool.m_rootNode;
    g_widgetMgr.m_text.m_active = true;
    g_widgetMgr.m_text.m_0B = false;
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    g_feTextBoxParams.offset = CVec2(0.0f, 0.0f);
    g_feTextBoxParams.lineGap = 1.0f;
    g_feTextBoxParams.font = g_graphicsManager.m_font;
    g_feTextBoxParams.size = krMessageTextHeight;
    g_feTextBoxParams.firstLine = -1;
    g_feTextBoxParams.lastLine = -1;
    g_widgetMgr.m_text.m_text = g_frontEndShared.m_spritePool.Alloc(root, g_widgetMgr.m_text.m_layer + 1);
    g_widgetMgr.m_text.m_text->SetupTextBox(krTextExtentX, &kMessagePosition, &kMessagePivot,
                                                                 &g_frontEndShared, text, &g_feTextBoxParams, 0x67, 0);
    g_widgetMgr.m_text.m_panel = 0;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_frontEndShared.m_spritePool.Alloc(texture, g_widgetMgr.m_text.m_layer);
    g_widgetMgr.m_text.m_panel = panel;
    panel->SetupPanelEx(&kPanelAnchor, &g_gameBrowserPanelPivot, &kPanelSize, 0x1b, 0);
}

// Update's sound calls.
static __forceinline void JoinSfxPlay(void *bank, CgsID id, float volume, float pitch, bool loop, float fade)
{
    g_sfx.Play(bank, id, volume, pitch, loop, fade);
}
// PlayFeBackSound (frontend/fescreen.h) through that helper.
static __forceinline void JoinPlayBack()
{
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_inGame)
            JoinSfxPlay(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
        else
            JoinSfxPlay(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
    }
}
static __forceinline void JoinSfxMove() { g_sfx.PlayVertical(); }
static __forceinline void JoinSfxJoined() { g_sfx.PlayJoinedGame(); }

// FUNCTION: 0x000aa4d0 ?Update@CB3OnlineOptimatchMenuPage@@
// Per-frame update, by state. To join a game: SEARCHING, BROWSING, JOIN_CHOSEN, ENTERING_ROOM, JOINING, done. When no
// game was found: NO_GAMES, LISTING_ROOMS, TRYING_ROOMS, and RESULT_CREATE_GAME opens the screen that makes a game.
void CB3OnlineOptimatchMenuPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    CLobbyClient *lobby = &g_netSession.m_lobby;       // the status query is a virtual call
    switch (m_state) {
    case STATE_SEARCHING:
        switch (lobby->GetLobbyStatus()) {
        case LOBBYREQ_FAILED: {
            int code = g_netSession.m_lobby.m_lastError;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_requestDone = true;
            ShowLobbyError(code);
        }
        }
        if (m_done) {
            ShowResults();
            return;
        }
        return;
    case STATE_BROWSING: {
        int prev = m_cursor.pos;
        CFeListPos *list = &m_cursor;
        if (m_count > 0 && g_game.input.MenuAccept(0)) {
            int row = m_cursor.pos;
            if (!HasRoom(row))
                return;
            JoinProgress(this, row);
            return;
        }
        if (g_game.input.MenuBack(0)) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            JoinPlayBack();
            return;
        }
        if (g_game.input.MenuPressedY(0)) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_FRIENDS_LIST;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            if (!g_sfx.m_backStarted) {
                g_sfx.m_backStarted = true;
                if (g_sfx.m_inGame) {
                    JoinSfxPlay(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
                    return;             // must stay, though there is nothing left to skip
                }
                JoinSfxPlay(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
            }
            return;
        }
        if (!((g_game.input.MenuUp(0) && list->Prev()) || (g_game.input.MenuDown(0) && list->Next())))
            return;
        if (HasRoom(m_cursor.pos))
            g_widgetMgr.m_prompts.SetPrompts(HINT_BACK | HINT_SELECT | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
        else
            g_widgetMgr.m_prompts.SetPrompts(HINT_BACK | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
        for (int k = 0; k < COLS; k++) {
            Label((prev + 1) * COLS + k).colour = g_frontEndShared.colour;
            Label((m_cursor.pos + 1) * COLS + k).colour = g_frontEndShared.m_selected;
        }
        m_lockIcons[prev].colour = g_frontEndShared.colour;
        m_lockIcons[m_cursor.pos].colour = g_frontEndShared.m_selected;
        JoinSfxMove();
        return;
    }
    case STATE_NO_GAMES:
        switch (lobby->GetLobbyStatus()) {
        case LOBBYREQ_FAILED: {
            int code = g_netSession.m_lobby.m_lastError;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_requestDone = true;
            ShowLobbyError(code);
        }
        }
        if (g_game.input.MenuBack(0)) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_LEAVE_LIST;
            goto startTail;
        }
        if (g_game.input.MenuPressedY(0)) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_FRIENDS_LIST;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            if (!g_sfx.m_backStarted) {
                g_sfx.m_backStarted = true;
                // ONLY-MATCHING: the volatile reads stop the compiler from merging these calls with those of STATE_BROWSING.
                if (g_sfx.m_inGame)
                    JoinSfxPlay(*(void *MATCH_VOLATILE *)&g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
                else
                    JoinSfxPlay(*(void *MATCH_VOLATILE *)&g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
            }
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            m_roomListDone = 0;
            m_idCount = 0;
            g_netSession.m_lobby.ForAllLobbys((CLobbyClient::BuddyListCb)OnlineListAddId, this);
            m_state = STATE_LISTING_ROOMS;
            return;
        }
        return;
    case STATE_LISTING_ROOMS:
        if (!m_roomListDone)
            return;
        m_roomIndex = 0;
        m_roomId = m_ids[m_roomIndex];
        g_netSession.m_lobby.SelectRoom(m_roomId);
        MenuFlowRoom() = m_roomId;
        m_state = STATE_TRYING_ROOMS;
        return;
    case STATE_ERROR: {                 // after OK the text says "retrieving games", but nothing asks for them again: it stays
        if (g_widgetMgr.m_messageBox.Poll(0, true))
            return;
        m_state = STATE_BROWSING;
        g_widgetMgr.m_messageBox.DoRelease();
        g_widgetMgr.m_helpBar.SetText(g_textBank->strings[TEXT_RETRIEVING_GAMES], false, false, 80.0f);
        JoinShowTextPanel(g_textBank->strings[TEXT_RETRIEVING_GAMES]);
        return;
    }
    case STATE_JOIN_CHOSEN:
        if (lobby->GetLobbyStatus() != LOBBYREQ_DONE)
            return;
        g_netSession.m_lobby.SelectRoom(m_roomId);
        MenuFlowRoom() = m_roomId;
        m_state = STATE_ENTERING_ROOM;
        return;
    case STATE_JOINING:
        switch (lobby->GetLobbyStatus()) {
        case LOBBYREQ_PENDING:
            return;
        case LOBBYREQ_DONE:
            if (!g_netSession.ArePlayersFinal())
                return;
            if (!(g_netSession.FindFreeSlot() > -1))
                return;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            PlayFeStartSound();
            JoinSfxJoined();
            return;
        case LOBBYREQ_FAILED: {
            int code = g_netSession.m_lobby.m_lastError;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_requestDone = true;
            ShowLobbyError(code);
            return;
        }
        }
        return;
    case STATE_ENTERING_ROOM:
    case STATE_TRYING_ROOMS:
        switch (lobby->GetLobbyStatus()) {
        case LOBBYREQ_PENDING:
            return;
        case LOBBYREQ_DONE:
            if (m_state == STATE_TRYING_ROOMS) {
                g_frontEndShared.m_result = CFrontEndShared::RESULT_CREATE_GAME;
            startTail:
                g_frontEndShared.m_startFlag = false;
                g_frontEndShared.m_timer = g_feFadeDuration;
                g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
                PlayFeStartSound();
                return;
            }
            g_netSession.ClearAllPlayers();
            g_netSession.ClearBufferedMessages();
            g_titleKeySet = false;
            g_netSession.ResetNATStatusData();
            g_netSession.m_lobby.Join(&m_request);
            m_state = STATE_JOINING;
            return;
        case LOBBYREQ_FAILED: {
            m_roomIndex++;
            if (m_state == STATE_TRYING_ROOMS && m_idCount > m_roomIndex) {
                m_roomId = m_ids[m_roomIndex];
                g_netSession.m_lobby.SelectRoom(m_roomId);
                MenuFlowRoom() = m_roomId;
                return;
            }
            int code = g_netSession.m_lobby.m_lastError;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_requestDone = true;
            ShowLobbyError(code);
            return;
        }
        }
        return;
    }
}

#include "frontend/feiconuvs.h"                 // g_iconRects: [9] (0x00557740) is the lock
struct SOnlineWords2 { int w[2]; };     // 8-byte halves of g_iconRects[9] (the game copies them as two integer struct copies)

// FUNCTION: 0x000aad00 ?OnlineInitTable@@YAXPAVCB3OnlineOptimatchMenuPage@@@Z
// Sets up the table's column geometry and its 10 x 5 grid of labels and cells: row 0 is the
// caption row (text ids from g_onlineRowTexts), the other rows get the item colour, a pointer into the
// row's text slots and the draw callbacks.
void OnlineInitTable(CB3OnlineOptimatchMenuPage *screen)
{
    typedef CB3OnlineOptimatchMenuPage P;
    screen->m_table.numRows = 1 + P::ROWS;
    screen->m_table.numCols = P::COLS;
    screen->m_table.rows = screen->m_rowTracks;
    screen->m_table.cols = screen->m_colTracks;
    screen->m_table.cells = screen->m_cells[0];
    screen->m_table.workText = screen->m_workText;
    screen->m_table.maxSize = CVec2(-1.0f, -1.0f);
    screen->m_colTracks[P::COL_LOCK].gap = 7.0f;
    screen->m_colTracks[P::COL_LOCK].size = krLockIconWidth;
    screen->m_colTracks[P::COL_LOCK].flexible = false;
    screen->m_colTracks[P::COL_NAME].gap = 5.0f;
    screen->m_colTracks[P::COL_NAME].size = 238.0f;
    screen->m_colTracks[P::COL_NAME].flexible = false;
    screen->m_colTracks[P::COL_MODE].gap = 10.0f;
    screen->m_colTracks[P::COL_MODE].size = 105.0f;
    screen->m_colTracks[P::COL_MODE].flexible = false;
    screen->m_colTracks[P::COL_CAR_CLASS].gap = 5.0f;
    screen->m_colTracks[P::COL_CAR_CLASS].size = 78.0f;
    screen->m_colTracks[P::COL_CAR_CLASS].flexible = false;
    screen->m_colTracks[P::COL_PLAYERS].gap = 5.0f;
    screen->m_colTracks[P::COL_PLAYERS].size = 70.0f;
    screen->m_colTracks[P::COL_PLAYERS].flexible = false;
    screen->m_rowTracks[0].gap = 5.0f;
    screen->m_rowTracks[0].size = krTableTextHeight;
    screen->m_rowTracks[0].flexible = false;
    screen->m_rowTracks[1].gap = 0.0f;
    screen->m_rowTracks[1].size = krTableTextHeight;
    screen->m_rowTracks[1].flexible = false;
    for (int k = 2; k < 1 + P::ROWS; k++) {
        screen->m_rowTracks[k].gap = krRowGap;
        screen->m_rowTracks[k].size = krTableTextHeight;
        screen->m_rowTracks[k].flexible = false;
    }
    for (int row = 0; row < 1 + P::ROWS; row++) {
        for (int col = 0; col < P::COLS; col++) {
            if (col == P::COL_LOCK) {
                if (row > 0) {
                    screen->m_lockIcons[row - 1].size = CVec2(krLockIconWidth, krLockIconHeight);
                    screen->m_lockIcons[row - 1].colour = g_frontEndShared.colour;
                    screen->m_lockIcons[row - 1].texture = (CTexture *)g_lobbyIconsTexture;
                    *(SOnlineWords2 *)&screen->m_lockIcons[row - 1].uv0 = *(const SOnlineWords2 *)&g_iconRects[9].uv0;
                    *(SOnlineWords2 *)&screen->m_lockIcons[row - 1].uv1 = *(const SOnlineWords2 *)&g_iconRects[9].uv1;
                    screen->m_lockIcons[row - 1].pivot = CVec2(0.5f, 0.5f);
                    screen->Cell(row * P::COLS + col).record = &screen->m_lockIcons[row - 1];
                }
                screen->Cell(row * P::COLS + col).draw = 0;
                screen->Cell(row * P::COLS + col).measure = 0;
                continue;
            }
            if (row == 0) {
                screen->Label(row * P::COLS + col).colour = g_frontEndShared.m_text;
                screen->Label(row * P::COLS + col).text = g_textBank->strings[g_onlineRowTexts[11 + col]];
                screen->Cell(row * P::COLS + col).draw = (PTableCellCb)DrawFeCellFitB;
                screen->Cell(row * P::COLS + col).measure = (PTableCellCb)FeGetCellTextSize;
            } else {
                screen->Label(row * P::COLS + col).colour = g_frontEndShared.colour;
                if (col == P::COL_NAME) {
                    screen->Label(row * P::COLS + col).text = screen->m_nameTexts[row];
                    screen->Cell(row * P::COLS + col).draw = (PTableCellCb)DrawFeCellFitB;
                    screen->Cell(row * P::COLS + col).measure = (PTableCellCb)FeGetCellTextSize;
                } else if (col == P::COL_PLAYERS) {
                    screen->Label(row * P::COLS + col).text = screen->m_rowText[row - 1];
                    screen->Cell(row * P::COLS + col).draw = (PTableCellCb)DrawFeCellFitB;
                    screen->Cell(row * P::COLS + col).measure = (PTableCellCb)FeGetCellTextSize;
                } else {
                    screen->Label(row * P::COLS + col).text = 0;
                    screen->Cell(row * P::COLS + col).draw = 0;
                    screen->Cell(row * P::COLS + col).measure = 0;
                }
            }
            if (col == P::COL_PLAYERS)
                screen->Label(row * P::COLS + col).pivot = CVec2(0.5f, krPivotTop);
            else
                screen->Label(row * P::COLS + col).pivot = CVec2(0.0f, 0.0f);
            screen->Label(row * P::COLS + col).height = krTableTextHeight;
            screen->Label(row * P::COLS + col).font = g_graphicsManager.m_fontSmall;
            screen->Label(row * P::COLS + col).style = 0;
            screen->Cell(row * P::COLS + col).record = &screen->Label(row * P::COLS + col);
        }
    }
}

// FUNCTION: 0x000ab130 ?SetRowMode@CB3OnlineOptimatchMenuPage@@
// Sets the third cell of a table row, the name of the game's mode; any other number (MODE_NONE) empties the cell.
void CB3OnlineOptimatchMenuPage::SetRowMode(int row, int gameMode)
{
    Cell(row * COLS + COLS + COL_MODE).measure = (PTableCellCb)FeGetCellTextSize;
    Cell(row * COLS + COLS + COL_MODE).draw = (PTableCellCb)DrawFeCellFitB;
    switch (gameMode) {
    case CB3OnlineGameOptionsPage::MODE_RACE:
        Label(row * COLS + COLS + COL_MODE).text = g_textBank->strings[TEXT_MODE_SINGLE_RACE];
        break;
    case CB3OnlineGameOptionsPage::MODE_ROAD_RAGE:
        Label(row * COLS + COLS + COL_MODE).text = g_textBank->strings[TEXT_MODE_ROAD_RAGE];
        break;
    case CB3OnlineGameOptionsPage::MODE_PARTY_CRASH:
        Label(row * COLS + COLS + COL_MODE).text = g_textBank->strings[TEXT_MODE_PARTY_CRASH];
        break;
    case CB3OnlineGameOptionsPage::MODE_DOUBLE_IMPACT:
        Label(row * COLS + COLS + COL_MODE).text = g_textBank->strings[TEXT_MODE_DOUBLE_IMPACT];
        break;
    case CB3OnlineGameOptionsPage::MODE_TEAM_CRUSH:
        Label(row * COLS + COLS + COL_MODE).text = g_textBank->strings[TEXT_MODE_TEAM_CRUSH];
        break;
    case CB3OnlineGameOptionsPage::MODE_NONE:
        Label(row * COLS + COLS + COL_MODE).text = 0;
        Cell(row * COLS + COLS + COL_MODE).draw = 0;
        Cell(row * COLS + COLS + COL_MODE).measure = 0;
        break;
    default:
        Cell(row * COLS + COLS + COL_MODE).draw = 0;
        Cell(row * COLS + COLS + COL_MODE).measure = 0;
        break;
    }
}

// FUNCTION: 0x000ab240 ?SetRowCarClass@CB3OnlineOptimatchMenuPage@@
// Sets the fourth cell of a table row, the game's car category; -1 clears it.
void CB3OnlineOptimatchMenuPage::SetRowCarClass(int row, int textIndex)
{
    if (textIndex == -1) {
        Cell(row * COLS + COLS + COL_CAR_CLASS).measure = 0;
        Cell(row * COLS + COLS + COL_CAR_CLASS).draw = 0;
        return;
    }
    Label(row * COLS + COLS + COL_CAR_CLASS).text = g_textBank->strings[g_onlineRowTexts[textIndex]];
    Cell(row * COLS + COLS + COL_CAR_CLASS).measure = (PTableCellCb)FeGetCellTextSize;
    Cell(row * COLS + COLS + COL_CAR_CLASS).draw = (PTableCellCb)DrawFeCellFitB;
}

// FUNCTION: 0x000ab2a0 ?SetRowCount@CB3OnlineOptimatchMenuPage@@
// Writes "cur/max" into the row's text buffer, or clears the cell for cur = -1.
void CB3OnlineOptimatchMenuPage::SetRowCount(int cur, int max, int row)
{
    if (cur == -1) {
        Cell(row * COLS + COLS + COL_PLAYERS).draw = 0;
        Cell(row * COLS + COLS + COL_PLAYERS).measure = 0;
        return;
    }
    char text[8];
    _snprintf(text, 6, "%d/%d", cur, max);
    Utf8ToUnicode(text, m_rowText[row], 6);
    Cell(row * COLS + COLS + COL_PLAYERS).draw = (PTableCellCb)DrawFeCellFitB;
    Cell(row * COLS + COLS + COL_PLAYERS).measure = (PTableCellCb)FeGetCellTextSize;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
extern const int g_onlineRowTexts[16] = {                // 0x00394158 11 car categories, then ([11 + col]) the table's captions
    TEXT_CLASS_NONE, TEXT_CLASS_OF_HOST, TEXT_COMPACT, TEXT_MUSCLE, TEXT_COUPE, TEXT_SPORT, TEXT_SUPER, TEXT_RACE_SPECIAL, TEXT_HEAVYWEIGHT, TEXT_SUPER_HEAVYWEIGHT, TEXT_HEAVYWEIGHT_SPECIAL, TEXT_NONE, TEXT_GAME_LIST_NAME, TEXT_GAME_LIST_MODE, TEXT_GAME_LIST_SERIES, TEXT_GAME_LIST_PLAYERS,
};
CVec2 g_gameBrowserPanelPivot(0.0f, 0.0f);                           // 0x004A3050
// ==== end of data ====
