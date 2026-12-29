// The online list of games to join (CB3OnlineJoinGamePage): asks the lobby for the games, shows them nine at a time, and
// joins the chosen one, with a password if it needs one.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"

// The size of the lock, the icon of a game with a password; no arrow is drawn here.
const float krLockIconWidth  = 11.0f;
const float krLockIconHeight = 14.0f;

#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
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
#include "core/inobject.h"
#include "core/conv.h"
#include <stdio.h>
#include "frontend/online/joingame.h"
#include "cg1/wstring.h"
#include "frontend/online/onlinefe.h"
#include "cg1/xnetlink.h"
#include "frontend/raceresults.h"         // FormatWithText (0x62B00)
#include "core/textbank.h"
#include "cg1/lobbyclient.h"
#include "camera/tracktables.h"
#include "frontend/online/boardinput.h"                 // g_frontEndShared.m_strings.m_next, RawAt
#include "frontend/online/gameoptions.h"                // CB3OnlineGameOptionsPage::EMode
#include "frontend/online/terms.h"                      // g_feTextBoxParams
#include "frontend/helpbar.h"
#include "frontend/feicons.h"
#include "frontend/fecommon.h"
#include "frontend/felist.h"
#include "frontend/barsprites.h"
#include "frontend/menuflow.h"
#include "game/b3game.h"                                // g_game.input (CInput menu queries)
#include "frontend/screenmgr.h"                         // g_frontEndShared.m_phase, g_frontEndShared
#include "frontend/widgetmgr.h"
#include "frontend/textpanel.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const float krFirstRowGap       = 0.0f;                                 // between the headings and the first game
const float krHeadingIndent     = 0.0f;
const float krRowGap            = 1.0f;                                 // between two games
const float krTableTextHeight   = 24.0f;
const float krMessageTextHeight = 32.0f;

const float krListX = krTilePixels * 3.0f;                              // 0x0056EAB4 48
const float krGameListAnchorYInPixels = krTilePixels * 7.0f;            // 0x0056EB0C 112
const float krTablePixelWidth = krTilePixels * 34.0f;                   // 0x0056EA80 544
const float krTableFullHeight = krTilePixels * 16.0f;                   // 0x0056EA4C 256
const CVec2 kMessagePosition(krMenuTotalWidth * 0.5f, 168.0f);          // 0x004053B0 320
const float krTextSpan = 512.0f - krTilePixels;                         // 0x0056EA84 496
const CVec2 kScrollBarOriginPixels(krListX + krTablePixelWidth + 8.0f, krGameListAnchorYInPixels); // 0x0056EA90 600 112
const float krSessionScrollTrackFullHeight = krTableFullHeight;         // 0x0056EACC 256
const CVec2 kMessagePivot(0.5f, 0.5f);                                  // 0x004053B8
extern const CVec2 kPanelAnchor(64.0f, 112.0f);                         // 0x004053C0
const CVec2 kPanelSize(513.0f, 113.0f);                                 // 0x004053C8
const CVec2 kScrollBarPivot(0.5f, 0.0f);                                // 0x004053D0

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants257(float r) { return r * krHeadingIndent + r * krPopupHeight + r * krPopupWidth; }
#include "frontend/fesprite.h"                          // g_frontEndShared.m_text

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C the single help entry
#include "core/vec2init.h"
extern CVec2 g_feJoinPivot;                     // 0x004A2FB0

// Asks the lobby for nine games from number `first`. Must be called through this helper: called directly it changes how
// LobbyParseInts 0x1B8EF0 takes its parameters.
static __forceinline void BrowseListGames(int first, void *screen)
{
    g_netSession.m_lobby.ForAllGames(first, 9, 0x3C, (LobbyGameListCb)OnlineListGameCb, screen);
}
#include "frontend/fetextures.h"        // g_lobbyIconsTexture

// FUNCTION: 0x0009c360 ?Prepare@CB3OnlineJoinGamePage@@
// Opens the screen: allocates its text blocks, shows the title, the help bar and the text box with its panel. With a
// game's name (one already chosen, a friend's) it remembers the name and the password and asks the lobby to move to its room;
// else it clears both tables and asks the lobby for the list of games.
bool CB3OnlineJoinGamePage::Prepare(const char *gameName, int roomId, const char *password, int gameId)
{
    CONV_STACK_THIS();
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    unsigned short *text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x20;
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    m_workText = text;
    unsigned short **slots = m_rowText;         // slots[10] = m_nameTexts[1], the first game's name
    int left = ROWS;
    do {
        text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x20;
        slots[10] = text;
        text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 6;
        slots[0] = text;
        slots++;
    } while (--left);
    const unsigned short *title = g_textBank->strings[TEXT_JOINING_GAME];
    int len = 0;
    while (title[len] != 0)
        len++;
    text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += len + 0x20;
    m_joiningText = text;
    // The heading and the text "retrieving games".
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_ACTIVE_RACES]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_FRIENDS, 0);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_onScreenKeyboard.Prepare();
    LayoutTable();

    const unsigned short *help = g_textBank->strings[TEXT_RETRIEVING_GAMES];
    g_singleHelp.list.pos = 0;
    g_singleHelp.text = help;
    g_singleHelp.list.count = 1;
    g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 1);

    g_widgetMgr.m_text.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_feJoinPivot,
                                      &kPanelSize, (int)g_textBank->strings[TEXT_RETRIEVING_GAMES], krMessageTextHeight, true,
                                      krTextSpan, 0x67, 0);

    g_netSession.m_becameOwner = false;
    // The game was chosen elsewhere (a friend's): go to its room at once, under the message "joining friend".
    if (gameName) {
        m_wantedGameId = gameId;
        m_state = STATE_MOVING_TO_ROOM;
#if defined(_M_IX86) && _MSC_VER < 1400
        // ONLY-MATCHING: the two strcpy of the #else written out; the ternaries have equal arms and do nothing.
        {
            const char *s = gameName;
            int diff = (char *)this - s;
            const int kNameOffset = offsetof(CB3OnlineJoinGamePage, m_wantedGameName);
            int off = diff ? diff + kNameOffset : diff + kNameOffset;
            char c;
            do {
                const char *at = s ? s : s;
                c = *s;
                ((char *)at)[off] = c;
                s++;
            } while (c);
        }
        {
            const char *s = password;
            int off = m_password - s;
            char c;
            do {
                const char *at = s ? s : s;
                c = *s;
                ((char *)at)[off] = c;
                s++;
            } while (c);
        }
#else
        strcpy(m_wantedGameName, gameName);
        strcpy(m_password, password);
#endif
        const unsigned short *const *strings = g_textBank->strings;
        const unsigned short *prompt = strings[TEXT_JOINING_FRIEND];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[MSGBOX_TEXT].first <= 9)
            button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_TEXT].first]];
        if (g_promptButtons[MSGBOX_TEXT].second <= 9)
            button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_TEXT].second]];
        g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_TEXT, prompt, button1, button2, ANSWER_NONE, false);
        g_netSession.m_lobby.SelectRoom(roomId);
        g_menuFlow.m_onlineLoginToLobby.m_lobbyId = roomId;
        return true;
    }
    // Empty lists, and the request for the games.
    m_ticks = 0;
    m_first = 0;
    m_listChanged = false;
    m_cursor.pos = 0;
    m_cursor.count = 1;
    m_wantedGameName[0] = 0;
    m_password[0] = 0;
    m_wantedGameId = -1;
    m_count = 0;
    m_numShown = 0;
    // The two tables are contiguous: nine entries of the game list (m_received), then nine of the second (m_shown).
    SListedGame *list = m_received;
    for (int n = 0; n < ROWS; n++) {
        SListedGame &shown = list[n + ROWS];
        shown.m_gameId = 0;
        sprintf(shown.name, "");
        shown.id = 0;
        shown.m_crashEventLo = 0;
        shown.m_crashEventHi = 0;
        shown.m_numPlayers = 0;
        shown.m_maxPlayers = 0;
        shown.m_flags = 0;
        shown.m_carClass = -1;
        SListedGame &found = list[n];
        (&shown - 9)->m_gameId = 0;     // found.m_gameId; must be reached from shown
        sprintf(found.name, "");
        found.m_numPlayers = -1;
        found.m_maxPlayers = -1;
        found.m_carClass = -1;
        found.id = 0;
        found.m_crashEventLo = 0;
        found.m_crashEventHi = 0;
        found.m_flags = 0;
        found.m_gameMode = CB3OnlineGameOptionsPage::MODE_NONE;
    }
    int first = m_first;
    m_password[0] = 0;
    BrowseListGames(first, this);
    m_state = STATE_BROWSING;
    return true;
}

// FUNCTION: 0x0009c790 ?ShowLobbyError@CB3OnlineJoinGamePage@@
// Closes the list's widgets and shows the lobby error `code` as a prompt (-0x26: "This game is locked").
void CB3OnlineJoinGamePage::ShowLobbyError(int code)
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
    if (g_widgetMgr.m_scrollBar.m_active)
        g_widgetMgr.m_scrollBar.Release();
    if (code == -0x26)
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_GAME_IS_LOCKED], ANSWER_OK, false);
    else
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[g_netSession.ErrorTextId(code)], ANSWER_OK, false);
}

// FUNCTION: 0x0009c910
// Lobby game-list callback (cdecl; `screen` = the user pointer): appends a game on a known track to the screen's first
// table. `videoFormat` is SLobbyGameInfo::m_videoFormat: its low three bits must be 4, 0x10 = the host runs at 50 Hz. The entry
// can be joined (valid) unless `rank` (the mean of its players' ranks; here also the distance) is too far from the player's own
// (the lobby's "self" record) for the game's limit (the low byte of `limits`, an ERankLimit). A player
// without a rank cannot join a game with a limit.
bool OnlineListGameCb(const char *name, int id, int trackLo, int rank, int gameMode, int players, int maxPlayers, int roomId,
                      unsigned char videoFormat, unsigned int limits, int trackHi, int crashEventLo, int crashEventHi, int flags,
                      CB3OnlineJoinGamePage *screen)
{
    if ((videoFormat & 7) != 4)
        return true;
    if (videoFormat & 0x10)
        flags |= GAMEFLAG_50HZ;
    else
        flags |= GAMEFLAG_60HZ;
    union { CgsID q; struct { int lo, hi; } d; } track;
    track.d.lo = trackLo;
    track.d.hi = trackHi;
    if (FindTrackIndex(track.q) == -1)
        return true;
    // Whether the player's rank is within the game's limit.
    unsigned int rankLimit = limits & 0xFF;
    int *info = (int *)LobbyApiGetInfo(g_netSession.m_lobby.m_lobby, 'self');
    int ownRank = info[9];
    if (ownRank > rank)
        rank = ownRank - rank;
    else
        rank = rank - ownRank;
    SListedGame *list = screen->m_received;
    list[screen->m_count].valid = 1;
    switch (rankLimit) {
    case RANKLIMIT_1000:
        if (rank > 1000 || ownRank == 0)
            list[screen->m_count].valid = 0;
        break;
    case RANKLIMIT_2000:
        if (rank > 2000 || ownRank == 0)
            list[screen->m_count].valid = 0;
        break;
    case RANKLIMIT_5000:
        if (rank > 5000 || ownRank == 0)
            list[screen->m_count].valid = 0;
        break;
    default:
        list[screen->m_count].valid = 1;
        break;
    }
    // The next entry of the list.
    list[screen->m_count].m_gameId = id;
    strncpy(list[screen->m_count].name, name, 0x20);
    list[screen->m_count].id = track.q;
#if defined(_M_IX86) && defined(_MSC_VER) && _MSC_VER < 1400
    // ONLY-MATCHING; the #else says what it does. The two halves of the crash event are neighbouring stack parameters here.
    struct SPair { int a, b; };
    // A game of the list, seen only through the two numbers stored here.
    struct SRow { SPair pair; char pad[0x40]; };
    int pl = *(MATCH_VOLATILE int *)&players;
    ((SRow *)screen)[screen->m_count + 0x4E].pair = *(SPair *)&crashEventLo;
    int k = screen->m_count * 9;
    int old = (&screen->m_received[0].m_numPlayers)[k * 2];         // k * 8 bytes are m_count rows
    int *mx = &(&screen->m_received[0].m_numPlayers)[k * 2];
    BLOCK_BORDER(listMax)
    if ((int)mx > pl) {                                             // equal arms: decides nothing
        if (pl >= old)
            *mx = pl;
    } else {
        if (pl >= old)
            *mx = pl;
    }
#else
    list[screen->m_count].m_crashEventLo = crashEventLo;
    list[screen->m_count].m_crashEventHi = crashEventHi;
    if (players >= list[screen->m_count].m_numPlayers)
        list[screen->m_count].m_numPlayers = players;
#endif
    list[screen->m_count].m_flags = (unsigned char)flags;
    list[screen->m_count].m_maxPlayers = maxPlayers;
    list[screen->m_count].m_gameMode = gameMode;
    list[screen->m_count].m_carClass = (limits >> 8) & 0xFF;
    screen->m_count++;
    screen->m_listChanged = true;
    return true;
}

// FUNCTION: 0x0009cb10 ?IsEntryJoinable@CB3OnlineJoinGamePage@@
// An entry can be joined if it has room, has neither flag 1 nor 4, is valid, and its console runs at the same rate as
// this one.
int CB3OnlineJoinGamePage::IsEntryJoinable(int index)
{
    if (m_shown[index].m_numPlayers < m_shown[index].m_maxPlayers && (m_shown[index].m_flags & 5) == 0 && m_shown[index].valid) {
        if ((m_shown[index].m_flags & GAMEFLAG_50HZ) && g_graphicsManager.m_pal50)
            return 1;
        if ((m_shown[index].m_flags & GAMEFLAG_60HZ) && !g_graphicsManager.m_pal50)
            return 1;
    }
    return 0;
}

// Sets the scroll bar's position and length.
static __forceinline void SetScroll(CFeListPos *scroll, short pos, short count)
{
    scroll->pos = pos;
    scroll->count = count;
}

// IsEntryJoinable's test (0x9CB10) expanded in UpdateList. Every field must go through the full table path, not through
// a reference to the entry.
static __forceinline int EntryJoinable(const CB3OnlineJoinGamePage *s, int index)
{
    if (s->m_shown[index].m_numPlayers < s->m_shown[index].m_maxPlayers && (s->m_shown[index].m_flags & 5) == 0 && s->m_shown[index].valid) {
        if (((s->m_shown[index].m_flags & GAMEFLAG_50HZ) && g_graphicsManager.m_pal50) || ((s->m_shown[index].m_flags & GAMEFLAG_60HZ) && !g_graphicsManager.m_pal50))
            return 1;
    }
    return 0;
}

// The number of games the lobby request found.
static __forceinline int LobbyTotalGames()
{
    if (!g_netSession.m_lobby.m_roomGames)
        return 0;
    return LobbyRequestGetId(g_netSession.m_lobby.m_roomGames);
}

// UpdateList must call SetRowCarClass (0x9E740) through this: called directly it takes `this` on the stack.
static __forceinline void UpdateListSetRowCarClass(CB3OnlineJoinGamePage *s, int row, int textIndex)
{
    s->SetRowCarClass(row, textIndex);
}

// The button hints at the bottom of the screen. UpdateList and Update must call through these helpers: called directly
// they change how 0xD3F30 and 0xD45E0 take `this` in the whole program.
static __forceinline void ListPrompt(unsigned __int64 hints, int arrows)
{
    g_widgetMgr.m_prompts.Prepare(hints, arrows);
}
static __forceinline void ListPromptRe(unsigned __int64 hints, int arrows)
{
    g_widgetMgr.m_prompts.SetPrompts(hints, arrows);
}

// The caption arm of ShowTextPanel (frontend/textpanel.h: BuildText with SetupStyledTextB 0x1C4EE0 inside) as UpdateList
// expands it; the copy is only here for the equal arms below.
static __forceinline void ListCaptionText(CFeSpriteDef *sprite, float height, int style, const unsigned short *text,
                                          const CVec2 &scale, const CVec2 *anchor, const CVec2 *pivot,
                                          const CVec4 *colour, CFont *font)
{
    // ONLY-MATCHING: `sprite ? font : font` leaves no instruction; as one more use of `sprite` it gives it a register.
    sprite->SetupFontText(height, sprite ? font : font, anchor, pivot, colour, text, g_2dTextDrawB[style]);
    CVec2 ts(scale.x / sprite->size.x, scale.y / sprite->size.y);
    sprite->textScale = *(CFeTextScale *)&ts;
}
// The widget's sprites are at +0x30 / +0x34.
static __forceinline void ListCaption(CB3TextComponent *w, const CVec2 *textPos, const CVec2 *textPivot,
                                      const unsigned short *text, float height)
{
    w->m_active = true;
    w->m_0B = false;
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    w->m_text = g_frontEndShared.m_spritePool.Alloc(root, w->m_layer + 1);
    ListCaptionText(w->m_text, height, 1, text, CVec2(2.0f, 2.0f), textPos, textPivot,
                    &g_frontEndShared.colour, g_graphicsManager.m_font);
    w->m_panel = 0;
}
static __forceinline void ListCaptionPanel(CB3TextComponent *w, int flags, const CVec2 *textPos, const CVec2 *textPivot,
                                           const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                                           const unsigned short *text, float height)
{
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    ListCaption(w, textPos, textPivot, text, height);
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_frontEndShared.m_spritePool.Alloc(root, w->m_layer);
    w->m_panel = panel;
    panel->SetupPanelEx(anchor, pivot, size, flags | 0x18, 0);
}

// FUNCTION: 0x0009cb60 ?UpdateList@CB3OnlineJoinGamePage@@QAE_NXZ
// Per-frame refresh of the game list: once the lobby request has delivered its entries (the
// callback 0x9C910 filled the first table), copies them to the second table, rebuilds the rows,
// colours them by whether they can be joined, moves the selection highlight and the scroll
// bar and shows the help text. About every 60 frames it asks the lobby again.
bool CB3OnlineJoinGamePage::UpdateList()
{
    // Once a second (Update sets m_ticks to 0x3D to have it now): empty the first table and ask the lobby again.
    if (++m_ticks > 0x3C) {
        // Nothing came since the last request: "no games", in place of the table.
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
            ListCaptionPanel(&g_widgetMgr.m_text, 3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_feJoinPivot,
                             &kPanelSize, g_textBank->strings[TEXT_NO_GAMES_FOUND], krMessageTextHeight);
            if (g_widgetMgr.m_prompts.m_active) {
                CFeWidget *w = &g_widgetMgr.m_prompts;
                w->Release();
            }
            ListPrompt(HINT_BACK | HINT_FRIENDS, 0);
        }
        for (int n = 0; n < ROWS; n++) {
            SListedGame &found = m_received[n];
            found.m_gameId = 0;
            sprintf(found.name, "0");
            found.id = 0;
            found.m_crashEventLo = 0;
            found.m_crashEventHi = 0;
            found.m_numPlayers = 0;
            found.m_maxPlayers = 0;
            found.m_flags = 0;
            found.m_gameMode = CB3OnlineGameOptionsPage::MODE_NONE;
            found.m_carClass = -1;
        }
        m_ticks = 0;
        m_count = 0;
        m_listChanged = true;
        BrowseListGames(m_first, this);
        return false;
    }
    if (m_count == 0)
        return false;
    if (!m_listChanged)
        return false;
    m_state = STATE_BROWSING;
    m_listChanged = false;
    // The first games are here: the table with its cursor bar and scroll bar replaces the text box.
    if (g_widgetMgr.m_text.m_active) {
        g_widgetMgr.m_text.Release();
        CVec2 size(krTablePixelWidth, krTableFullHeight);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(krListX, krGameListAnchorYInPixels);
        g_widgetMgr.m_table.Prepare(true, &anchor, &pivot, &size, &m_table, false);
        g_widgetMgr.m_tableSelect.m_active = true;
        g_widgetMgr.m_tableSelect.m_0B = false;
        g_widgetMgr.m_tableSelect.m_list = &m_cursor;
        g_widgetMgr.m_tableSelect.m_shown = -1;
        g_widgetMgr.m_tableSelect.m_firstLine = 1;
        g_widgetMgr.m_tableSelect.m_table = g_widgetMgr.m_table.m_text;
        g_widgetMgr.m_table.FitToText();
        g_widgetMgr.m_scrollBar.Init(&kScrollBarOriginPixels, &kScrollBarPivot, &m_scroll, krSessionScrollTrackFullHeight);
    }
    // The rows with a game, then the empty ones.
    m_numShown = m_count;
    int i = 0;
    for (; i < m_count; i++) {
        m_shown[i] = m_received[i];
        SetRowIcon((m_shown[i].m_flags & GAMEFLAG_PASSWORD) == GAMEFLAG_PASSWORD, i);
        Utf8ToUnicode(m_shown[i].name, m_nameTexts[i + 1], 0x20);
        if ((char)IsEntryJoinable(i))
            m_labels[i + 1][COL_NAME].colour = g_frontEndShared.colour;
        else
            m_labels[i + 1][COL_NAME].colour = g_frontEndShared.m_dimmed;
        SetRowMode(i, m_shown[i].m_gameMode);
        UpdateListSetRowCarClass(this, i, m_shown[i].m_carClass);
        SetRowCount(m_shown[i].m_numPlayers, i, m_shown[i].m_maxPlayers);
    }
    for (; i < ROWS; i++) {
        m_cells[i + 1][COL_LOCK].draw = 0;
        m_cells[i + 1][COL_LOCK].measure = 0;
        if (EntryJoinable(this, i))
            m_lockIcons[i].colour = g_frontEndShared.colour;
        else
            m_lockIcons[i].colour = g_frontEndShared.m_dimmed;
        Utf8ToUnicode("", m_nameTexts[i + 1], 0x20);
        if (EntryJoinable(this, i))
            m_labels[i + 1][COL_NAME].colour = g_frontEndShared.colour;
        else
            m_labels[i + 1][COL_NAME].colour = g_frontEndShared.m_dimmed;
        m_labels[i + 1][COL_MODE].text = 0;
        m_cells[i + 1][COL_MODE].draw = 0;
        m_cells[i + 1][COL_MODE].measure = 0;
        if (EntryJoinable(this, i))
            m_labels[i + 1][COL_MODE].colour = g_frontEndShared.colour;
        else
            m_labels[i + 1][COL_MODE].colour = g_frontEndShared.m_dimmed;
        m_cells[i + 1][COL_CAR_CLASS].measure = 0;
        m_cells[i + 1][COL_CAR_CLASS].draw = 0;
        m_cells[i + 1][COL_PLAYERS].measure = 0;
        m_cells[i + 1][COL_PLAYERS].draw = 0;
    }
    g_widgetMgr.m_table.FitToText();
    // The cursor stays inside the list; the scroll bar shows its place among all games found.
    int count = m_count;
    unsigned short pos = m_cursor.pos;
    int oldPos = pos;
    m_cursor.count = (short)count;
    if (oldPos >= count)
        pos = count - 1;
    m_cursor.pos = pos;
    if (m_cursor.pos + m_first >= LobbyTotalGames())
        SetScroll(&m_scroll, LobbyTotalGames() - 1, LobbyTotalGames());
    else
        SetScroll(&m_scroll, m_cursor.pos + m_first, LobbyTotalGames());
    // Colours of the row the cursor left and of the one it is on, the button prompts, and the help text, which says so when a
    // game runs at the other frame rate (50 or 60 Hz).
    if (oldPos != -1) {
        int k = 0;
        do {                            // must be a do-while: a `for` is unrolled
            if (EntryJoinable(this, oldPos))
                m_labels[oldPos + 1][k].colour = g_frontEndShared.colour;
            else
                m_labels[oldPos + 1][k].colour = g_frontEndShared.m_dimmed;
        } while (++k < COLS);
        if (EntryJoinable(this, oldPos))
            m_lockIcons[oldPos].colour = g_frontEndShared.colour;
        else
            m_lockIcons[oldPos].colour = g_frontEndShared.m_dimmed;
    }
    if (EntryJoinable(this, m_cursor.pos)) {
        int k = 0;
        do {
            m_labels[m_cursor.pos + 1][k].colour = g_frontEndShared.m_selected;
        } while (++k < COLS);
        m_lockIcons[m_cursor.pos].colour = g_frontEndShared.m_selected;
    }
    if (EntryJoinable(this, m_cursor.pos)) {
        if (g_widgetMgr.m_prompts.m_active) {
            CFeWidget *w = &g_widgetMgr.m_prompts;
            w->Release();
        }
        ListPrompt(HINT_BACK | HINT_SELECT | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
    } else {
        if (g_widgetMgr.m_prompts.m_active) {
            CFeWidget *w = &g_widgetMgr.m_prompts;
            w->Release();
        }
        ListPrompt(HINT_BACK | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
    }
    unsigned char flags = m_shown[m_cursor.pos].m_flags;
    if (((flags & GAMEFLAG_50HZ) && g_graphicsManager.m_pal50) || ((flags & GAMEFLAG_60HZ) && !g_graphicsManager.m_pal50))
        g_widgetMgr.m_helpBar.SetText(g_textBank->strings[TEXT_RETRIEVING_GAMES], false, true, 80.0f);
    else
        g_widgetMgr.m_helpBar.SetText(g_textBank->strings[TEXT_HOST_OTHER_TV_STANDARD], false, true, 80.0f);
    return true;
}

// FUNCTION: 0x0009d490
// Joins the lobby game shown in list entry `index`: copies the entry's ids and name into the screen, resets the session
// and sends the lobby the request to join it (its number, name and password).
bool CB3OnlineJoinGamePage::JoinEntry(int index)
{
    if (index >= m_count)
        return false;
    m_trackId = m_shown[index].id;
    m_joinGameId = m_shown[index].m_gameId;
    m_joinMode = m_shown[index].m_gameMode;
    const char *src = m_shown[index].name;
    char *dst = m_joinName;
    char c;
    do {
        c = *src;
        *dst++ = c;
        src++;
    } while (c);
    g_netSession.ClearAllPlayers();
    SLobbyRequest request;
    request.gameId = m_shown[index].m_gameId;
    g_netSession.SetGameID(m_joinGameId);
    request.carIdLow = g_onlineCarId;
    request.carIdHigh = g_onlineCarIdHi;
    request.flagsAndColour = 0;
    request.name = m_shown[index].name;
    request.password = m_password;
    request.playersCallback = NetSessionLobbyCallbackA;
    request.userA = &g_netSession;
    request.eventCallback = NetSessionLobbyCallbackB;
    request.userB = &g_netSession;
    g_netSession.ClearBufferedMessages();
    g_titleKeySet = false;
    g_netSession.ResetNATStatusData();
    g_netSession.m_lobby.Join(&request);
    return true;
}

// Expands the "joining" text (TEXT_JOINING_GAME) with the game's name.
static __forceinline void JoinFormat(UTF16 *dst, const UTF16 *fmt, const UTF16 *text)
{
    FormatWithText(dst, fmt, text);
}

// Update must make its sound calls (and the text formatting above) through helpers: called directly they change how
// FindSound 0x1C9E50 and WStrFormat 0x1B2FF0 take their parameters in the whole program.
static __forceinline void BrowseSfxPlay(void *bank, CgsID id, float vol, float pitch, bool loop, float fade)
{
    g_sfx.Play(bank, id, vol, pitch, loop, fade);
}
static __forceinline void BrowseSfxKbMove() { g_sfx.PlayKbMove(); }
static __forceinline void BrowseSfxKbSelect() { g_sfx.PlayKbSelect(); }
static __forceinline void BrowseSfxVertical() { g_sfx.PlayVertical(); }
static __forceinline void PlayBrowseSelect() { g_sfx.PlaySelect(); }
static __forceinline void BrowseSfxBack() { g_sfx.PlayBack(); }
static __forceinline void BrowseSfxJoined() { g_sfx.PlayJoinedGame(); }

// The text box parameters of Update's written-out ShowTextPanel. Must stay a helper.
static __forceinline void BrowseTextBoxParams()
{
    g_feTextBoxParams.offset = CVec2(0.0f, 0.0f);
    g_feTextBoxParams.lineGap = 1.0f;
    g_feTextBoxParams.font = g_graphicsManager.m_font;
    g_feTextBoxParams.size = krMessageTextHeight;
    g_feTextBoxParams.firstLine = -1;
    g_feTextBoxParams.lastLine = -1;
}

// FUNCTION: 0x0009d580 ?Update@CB3OnlineJoinGamePage@@
// Per-frame update of the online game list, once the screen is up and no
// fade is running. By m_state: the list with its cursor; waiting to be let into the chosen game; moving to a room of
// the lobby first, then joining; no games found; an error message; the keyboard for a game's password.
// The locals `request` and `name` must be declared at the top.
void CB3OnlineJoinGamePage::Update()
{
    SLobbyRequest request;
    UTF16 name[0x20];
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    switch (m_state) {
    case STATE_BROWSING: {
        UpdateList();
        CLobbyClient *lobby = &g_netSession.m_lobby;
        switch (lobby->GetLobbyStatus()) {
        case LOBBYREQ_PENDING:
            return;
        case LOBBYREQ_DONE:
            if (m_numShown > 0 && g_game.input.MenuAccept(0)) {
                unsigned short idx = m_cursor.pos;
                if ((char)IsEntryJoinable(idx)) {
                    m_password[0] = 0;
                    if (m_shown[idx].m_flags & GAMEFLAG_PASSWORD) {
                        m_state = STATE_PASSWORD;
                        g_widgetMgr.m_onScreenKeyboard.Show(true, 0);
                        g_widgetMgr.m_onScreenKeyboard.SetAllowableCharacters(TEXT_LETTERS_PASSWORD);
                        g_widgetMgr.m_onScreenKeyboard.m_maxLength = 0x11;
                        g_widgetMgr.m_onScreenKeyboard.SetText(g_textBank->strings[TEXT_ENTER_GAME_PASSWORD], true);
                    } else if (JoinEntry(idx)) {
                        m_state = STATE_JOINING;
                        PlayBrowseSelect();
                        if (g_widgetMgr.m_table.m_active)
                            g_widgetMgr.m_table.DoRelease();
                        if (g_widgetMgr.m_tableSelect.m_active)
                            g_widgetMgr.m_tableSelect.Release();
                        if (g_widgetMgr.m_text.m_active)
                            g_widgetMgr.m_text.Release();
                        if (g_widgetMgr.m_scrollBar.m_active)
                            g_widgetMgr.m_scrollBar.Release();
                        Utf8ToUnicode(m_joinName, name, 0x20);
                        JoinFormat(m_joiningText, g_textBank->strings[TEXT_JOINING_GAME], name);
                        g_widgetMgr.m_helpBar.SetText(m_joiningText, false, false, 80.0f);
                        g_widgetMgr.m_text.ShowPanelText(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor,
                                                       &g_feJoinPivot, &kPanelSize,
                                                       (int)m_joiningText, krMessageTextHeight, true,
                                                       krTextSpan, 0x67, 0);
                    }
                }
            }
            break;
        case LOBBYREQ_FAILED: {
            int code = g_netSession.m_lobby.m_lastError;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_requestDone = true;
            ShowLobbyError(code);
            break;
        }
        }
        // The cursor, leaving the screen and the highlight of the selected game.
        unsigned oldPos = m_cursor.pos;
        CFeListPos *cursor = &m_cursor;
        if (g_game.input.MenuBack(0)) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            goto leaveBack;
        }
        if (g_game.input.MenuPressedY(0)) {     // Y = the friends list
            g_frontEndShared.m_result = CFrontEndShared::RESULT_FRIENDS_LIST;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            if (!g_sfx.m_backStarted) {
                g_sfx.m_backStarted = true;
                if (g_sfx.m_inGame)
                    BrowseSfxPlay(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
                else
                    BrowseSfxPlay(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
            }
            return;
        }
        if (g_game.input.MenuUp(0)) {
            if (!cursor->Prev()) {
                int first = m_first;
                if (first <= 0)
                    return;
                first--;
                m_first = first;
                m_ticks = 0x3D;
                UpdateList();
                return;
            }
        } else {
            if (!g_game.input.MenuDown(0))
                return;
            if (!cursor->Next()) {
                int first = m_first;
                if ((int)m_cursor.pos >= g_netSession.m_lobby.GetNumRoomGames() - first - 1)
                    return;
                first++;
                m_first = first;
                m_ticks = 0x3D;
                UpdateList();
                return;
            }
        }
        BrowseSfxVertical();
        {
            // Read from the list that is just being received; UpdateList, which writes this text again in the next frame, reads
            // m_shown, the list on the screen.
            unsigned char flags = m_received[cursor->pos].m_flags;
            if (((flags & GAMEFLAG_50HZ) && g_graphicsManager.m_pal50) || ((flags & GAMEFLAG_60HZ) && !g_graphicsManager.m_pal50))
                g_widgetMgr.m_helpBar.SetText(g_textBank->strings[TEXT_RETRIEVING_GAMES], false, true, 80.0f);
            else if (g_graphicsManager.m_pal50)
                g_widgetMgr.m_helpBar.SetText(g_textBank->strings[TEXT_HOST_RUNS_60HZ], false, true, 80.0f);
            else
                g_widgetMgr.m_helpBar.SetText(g_textBank->strings[TEXT_HOST_RUNS_50HZ], false, true, 80.0f);
        }
        {
            int pos = m_cursor.pos;
            if (m_first + pos >= g_netSession.m_lobby.GetNumRoomGames()) {
                int total = g_netSession.m_lobby.GetNumRoomGames();
                m_scroll.pos = (short)(g_netSession.m_lobby.GetNumRoomGames() - 1);
                m_scroll.count = (short)total;
            } else {
                short total = (short)g_netSession.m_lobby.GetNumRoomGames();
                m_scroll.pos = (short)(m_first + pos);
                m_scroll.count = total;
            }
        }
        if ((char)IsEntryJoinable(m_cursor.pos))
            ListPromptRe(HINT_BACK | HINT_SELECT | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
        else
            ListPromptRe(HINT_BACK | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
        {
            int k = 0;
            CVec4 *lab = &m_labels[oldPos + 1][0].colour;
            do {
                if ((char)IsEntryJoinable(oldPos))
                    *lab = g_frontEndShared.colour;
                else
                    *lab = g_frontEndShared.m_dimmed;
                unsigned cur = m_cursor.pos;
                if ((char)IsEntryJoinable(cur))
                    m_labels[1][k + cur * 5].colour = g_frontEndShared.m_selected;
                k++;
                lab += sizeof(CFeStyledCell) / sizeof(CVec4);
            } while (k < COLS);
        }
        {
            if ((char)IsEntryJoinable(oldPos))
                m_lockIcons[oldPos].colour = g_frontEndShared.colour;
            else
                m_lockIcons[oldPos].colour = g_frontEndShared.m_dimmed;
            unsigned cur = m_cursor.pos;
            if ((char)IsEntryJoinable(cur))
                m_lockIcons[cur].colour = g_frontEndShared.m_selected;
        }
        return;
    }
    // Done = the player is in the game, once the list of its players is complete and has him in it (FindFreeSlot: the entry
    // without a CNetPlayer is this console's).
    case STATE_JOINING: {
        CLobbyClient *lobby = &g_netSession.m_lobby;
        switch (lobby->GetLobbyStatus()) {
        case LOBBYREQ_PENDING:
            return;
        case LOBBYREQ_FAILED:
            goto lobbyError;
        case LOBBYREQ_DONE:
            if (g_netSession.m_playersFinal && g_netSession.FindFreeSlot() > -1) {
                g_frontEndShared.m_pad = g_game.input.acceptPad;
                g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
                g_frontEndShared.m_startFlag = false;
                g_frontEndShared.m_timer = g_feFadeDuration;
                g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
                if (!g_sfx.m_selectStarted) {
                    g_sfx.m_selectStarted = true;
                    if (g_sfx.m_inGame)
                        BrowseSfxPlay(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
                    else
                        BrowseSfxPlay(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
                }
                BrowseSfxJoined();
            }
            return;
        }
        return;
    }
    case STATE_MOVING_TO_ROOM: {
        CLobbyClient *lobby = &g_netSession.m_lobby;
        switch (lobby->GetLobbyStatus()) {
        case LOBBYREQ_FAILED:
            goto lobbyError;
        case LOBBYREQ_DONE: {
            int id = m_wantedGameId;
            request.gameId = id;
            g_netSession.SetGameID(id);
            request.carIdLow = g_onlineCarId;
            request.carIdHigh = g_onlineCarIdHi;
            request.flagsAndColour = 0;
            request.name = m_wantedGameName;
            request.password = m_password;
            request.playersCallback = NetSessionLobbyCallbackA;
            request.userA = &g_netSession;
            request.eventCallback = NetSessionLobbyCallbackB;
            request.userB = &g_netSession;
            g_netSession.ClearBufferedMessages();
            g_titleKeySet = false;
            g_netSession.ResetNATStatusData();
            g_netSession.m_lobby.Join(&request);
            m_state = STATE_JOINING;
            return;
        }
        }
        return;
    }
    lobbyError: {
        int code = g_netSession.m_lobby.m_lastError;
        g_netSession.m_lobby.m_failed = false;
        g_netSession.m_lobby.m_busy = false;
        g_netSession.m_lobby.m_requestDone = true;
        ShowLobbyError(code);
        return;
    }
    case STATE_NO_GAMES:
        UpdateList();
        if (g_game.input.MenuBack(0))
            goto closing;
        if (!g_game.input.MenuPressedY(0))
            return;
        g_frontEndShared.m_result = CFrontEndShared::RESULT_FRIENDS_LIST;
    leaveBack:
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_inGame)
                BrowseSfxPlay(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
            else
                BrowseSfxPlay(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    case STATE_ERROR:
        if (g_widgetMgr.m_messageBox.Poll(0, true))
            return;
        if (g_widgetMgr.m_messageBox.m_active) {
            g_widgetMgr.m_messageBox.DoRelease();
            PlayBrowseSelect();
        }
        if (m_wantedGameName[0]) {
        closing:
            g_frontEndShared.m_result = CFrontEndShared::RESULT_LEAVE_LIST;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            if (!g_sfx.m_selectStarted) {
                g_sfx.m_selectStarted = true;
                if (g_sfx.m_inGame)
                    BrowseSfxPlay(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
                else
                    BrowseSfxPlay(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
            }
            return;
        }
        m_state = STATE_BROWSING;
        if (g_widgetMgr.m_text.m_active)
            g_widgetMgr.m_text.Release();
        {
            g_widgetMgr.m_helpBar.SetText(g_textBank->strings[TEXT_RETRIEVING_GAMES], false, false, 80.0f);
            // ShowTextPanel (frontend/textpanel.h) written out: in this large function the inline would stay a call.
            const UTF16 *boxText = g_textBank->strings[TEXT_RETRIEVING_GAMES];
            int texture = g_frontEndShared.m_spritePool.m_rootNode;
            g_widgetMgr.m_text.m_active = true;
            g_widgetMgr.m_text.m_0B = false;
            int root = g_frontEndShared.m_spritePool.m_rootNode;
            BrowseTextBoxParams();
            // Must be stored and used through the member.
            g_widgetMgr.m_text.m_text = g_frontEndShared.m_spritePool.Alloc(root, g_widgetMgr.m_text.m_layer + 1);
            g_widgetMgr.m_text.m_text->SetupTextBox(krTextSpan, &kMessagePosition,
                                                                         &kMessagePivot, &g_frontEndShared, boxText,
                                                                         &g_feTextBoxParams, 0x67, 0);
            g_widgetMgr.m_text.m_panel = 0;
            CFeSpriteSetup *panel = (CFeSpriteSetup *)g_frontEndShared.m_spritePool.Alloc(texture, g_widgetMgr.m_text.m_layer);
            g_widgetMgr.m_text.m_panel = panel;
            panel->SetupPanelEx(&kPanelAnchor, &g_feJoinPivot, &kPanelSize, 0x1B, 0);
            PlayBrowseSelect();
        }
        return;
    case STATE_PASSWORD: {
        if (g_game.input.MenuBack(0)) {
            BrowseSfxBack();
            HideDialog();
            m_state = STATE_BROWSING;
            return;
        }
        CB3OnScreenKeyboardComponent &dlg = g_widgetMgr.m_onScreenKeyboard;
        if (g_game.input.MenuLeft(0)) {
            dlg.SelectNextLeft();
            BrowseSfxKbMove();
            return;
        }
        if (g_game.input.MenuRight(0)) {
            dlg.SelectNextRight();
            BrowseSfxKbMove();
            return;
        }
        if (g_game.input.MenuUp(0)) {
            dlg.SelectNextUp();
            BrowseSfxKbMove();
            return;
        }
        if (g_game.input.MenuDown(0)) {
            dlg.SelectNextDown();
            BrowseSfxKbMove();
            return;
        }
        if (g_game.input.MenuPressedLeftTrigger(0)) {
            dlg.PressShift();
            BrowseSfxKbSelect();
            return;
        }
        if (g_game.input.MenuPressedRightTrigger(0)) {
            dlg.PressCapsLock();
            BrowseSfxKbSelect();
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
                dlg.PressSymbols();
                BrowseSfxKbSelect();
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
                BrowseSfxKbSelect();
                dlg.PressAccents();
                return;
            }
        }
        if (g_game.input.MenuAccept(0)) {
            dlg.PressKey(dlg.m_selectedKey);
            BrowseSfxKbSelect();
        }
        return;
    }
    }
}

#include "frontend/feiconuvs.h"         // g_iconRects: [9] (0x00557740) is copied into every lock icon
struct SBarWords2 { int w[2]; };        // a CVec2 copied as two ints

// FUNCTION: 0x0009e160
// Lays the five-column table out: the row and column tables, then for each of the ten rows the
// cells, texts and icons (row 0 is the caption row; column 0 holds the row's icon, shown for a game with a password).
// Cell(i * 5 + j), Label(..) and m_lockIcons[i - 1] must be written out at every use, not kept in a local.
void CB3OnlineJoinGamePage::LayoutTable()
{
    m_table.numRows = 1 + ROWS;
    m_table.numCols = COLS;
    m_table.rows = m_rowTracks;
    m_table.cols = m_colTracks;
    m_table.cells = m_cells[0];
    m_table.workText = m_workText;
    m_table.maxSize = CVec2(-1.0f, -1.0f);
    m_colTracks[COL_LOCK].gap = 7.0f;
    m_colTracks[COL_LOCK].size = krLockIconWidth;
    m_colTracks[COL_LOCK].flexible = false;
    m_colTracks[COL_NAME].gap = 5.0f;
    m_colTracks[COL_NAME].size = 238.0f;
    m_colTracks[COL_NAME].flexible = false;
    m_colTracks[COL_MODE].gap = 10.0f;
    m_colTracks[COL_MODE].size = 105.0f;
    m_colTracks[COL_MODE].flexible = false;
    m_colTracks[COL_CAR_CLASS].gap = 5.0f;
    m_colTracks[COL_CAR_CLASS].size = 78.0f;
    m_colTracks[COL_CAR_CLASS].flexible = false;
    m_colTracks[COL_PLAYERS].gap = 5.0f;
    m_colTracks[COL_PLAYERS].size = 70.0f;
    m_colTracks[COL_PLAYERS].flexible = false;
    m_rowTracks[0].gap = 5.0f;
    m_rowTracks[0].size = krTableTextHeight;
    m_rowTracks[0].flexible = false;
    m_rowTracks[1].gap = krFirstRowGap;
    m_rowTracks[1].size = krTableTextHeight;
    m_rowTracks[1].flexible = false;
    for (int k = 2; k < 1 + ROWS; k++) {
        m_rowTracks[k].gap = krRowGap;
        m_rowTracks[k].size = krTableTextHeight;
        m_rowTracks[k].flexible = false;
    }
    for (int i = 0; i < 1 + ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            if (j == COL_LOCK) {
                if (i > 0) {
                    m_lockIcons[i - 1].size = CVec2(krLockIconWidth, krLockIconHeight);
                    m_lockIcons[i - 1].colour = g_frontEndShared.colour;
                    m_lockIcons[i - 1].texture = (CTexture *)g_lobbyIconsTexture;
                    *(SBarWords2 *)&m_lockIcons[i - 1].uv0 = *(const SBarWords2 *)&g_iconRects[9].uv0;
                    *(SBarWords2 *)&m_lockIcons[i - 1].uv1 = *(const SBarWords2 *)&g_iconRects[9].uv1;
                    m_lockIcons[i - 1].pivot = CVec2(0.5f, 0.5f);
                    Cell(i * 5 + j).record = &m_lockIcons[i - 1];
                }
                Cell(i * 5 + j).draw = 0;
                Cell(i * 5 + j).measure = 0;
                continue;
            }
            if (i == 0) {
                Label(i * 5 + j).colour = g_frontEndShared.m_text;
                Label(i * 5 + j).text = g_textBank->strings[g_onlineColCaptions[j]];
                Cell(i * 5 + j).draw = (PTableCellCb)DrawFeCellFitB;
                Cell(i * 5 + j).measure = (PTableCellCb)FeGetCellTextSize;
            } else {
                Label(i * 5 + j).colour = g_frontEndShared.colour;
                if (j == COL_NAME) {
                    Label(i * 5 + j).text = m_nameTexts[i];
                    Cell(i * 5 + j).draw = (PTableCellCb)DrawFeCellFitB;
                    Cell(i * 5 + j).measure = (PTableCellCb)FeGetCellTextSize;
                } else if (j == COL_PLAYERS) {
                    Label(i * 5 + j).text = m_rowText[i - 1];
                    Cell(i * 5 + j).draw = (PTableCellCb)DrawFeCellFitB;
                    Cell(i * 5 + j).measure = (PTableCellCb)FeGetCellTextSize;
                } else {
                    Label(i * 5 + j).text = 0;      // must come first
                    Cell(i * 5 + j).draw = 0;
                    Cell(i * 5 + j).measure = 0;
                }
            }
            if (j == COL_PLAYERS)
                Label(i * 5 + j).pivot = CVec2(0.5f, 0.0f);
            else
                Label(i * 5 + j).pivot = CVec2(0.0f, 0.0f);
            Label(i * 5 + j).height = krTableTextHeight;
            Label(i * 5 + j).font = g_graphicsManager.m_fontSmall;
            Label(i * 5 + j).style = 0;
            Cell(i * 5 + j).record = &Label(i * 5 + j);
        }
    }
}

// FUNCTION: 0x0009e590 ?SetRowIcon@CB3OnlineJoinGamePage@@
// Shows or hides the icon of column 0 of a table row and tints it by whether the entry can be joined.
void CB3OnlineJoinGamePage::SetRowIcon(bool on, int row)
{
    if (on) {
        m_cells[row + 1][COL_LOCK].measure = (PTableCellCb)FeGetIconSize;
        m_cells[row + 1][COL_LOCK].draw = (PTableCellCb)DrawFeIcon;
    } else {
        m_cells[row + 1][COL_LOCK].draw = 0;
        m_cells[row + 1][COL_LOCK].measure = 0;
    }
    char ok = IsEntryJoinable(row);     // the callee returns a full int, the callers test AL
    if (ok)
        m_lockIcons[row].colour = g_frontEndShared.colour;
    else
        m_lockIcons[row].colour = g_frontEndShared.m_dimmed;
}

// FUNCTION: 0x0009e600 ?SetRowMode@CB3OnlineJoinGamePage@@
// Sets the caption of column 2 of a table row (one of five texts, or nothing) and tints it by
// whether the entry can be joined.
void CB3OnlineJoinGamePage::SetRowMode(int row, int gameMode)
{
    Cell(row * 5 + 5 + COL_MODE).measure = (PTableCellCb)FeGetCellTextSize;
    Cell(row * 5 + 5 + COL_MODE).draw = (PTableCellCb)DrawFeCellFitB;
    switch (gameMode) {
    case CB3OnlineGameOptionsPage::MODE_RACE:
        Label(row * 5 + 5 + COL_MODE).text = g_textBank->strings[TEXT_MODE_SINGLE_RACE];
        break;
    case CB3OnlineGameOptionsPage::MODE_ROAD_RAGE:
        Label(row * 5 + 5 + COL_MODE).text = g_textBank->strings[TEXT_MODE_ROAD_RAGE];
        break;
    case CB3OnlineGameOptionsPage::MODE_PARTY_CRASH:
        Label(row * 5 + 5 + COL_MODE).text = g_textBank->strings[TEXT_MODE_PARTY_CRASH];
        break;
    case CB3OnlineGameOptionsPage::MODE_DOUBLE_IMPACT:
        Label(row * 5 + 5 + COL_MODE).text = g_textBank->strings[TEXT_MODE_DOUBLE_IMPACT];
        break;
    case CB3OnlineGameOptionsPage::MODE_TEAM_CRUSH:
        Label(row * 5 + 5 + COL_MODE).text = g_textBank->strings[TEXT_MODE_TEAM_CRUSH];
        break;
    case CB3OnlineGameOptionsPage::MODE_NONE:
        Label(row * 5 + 5 + COL_MODE).text = 0;
        Cell(row * 5 + 5 + COL_MODE).draw = 0;
        Cell(row * 5 + 5 + COL_MODE).measure = 0;
        break;
    default:
        Cell(row * 5 + 5 + COL_MODE).draw = 0;
        Cell(row * 5 + 5 + COL_MODE).measure = 0;
        break;
    }
    char ok = IsEntryJoinable(row);
    if (ok)
        Label(row * 5 + 5 + COL_MODE).colour = g_frontEndShared.colour;
    else
        Label(row * 5 + 5 + COL_MODE).colour = g_frontEndShared.m_dimmed;
}

// FUNCTION: 0x0009e740 ?SetRowCarClass@CB3OnlineJoinGamePage@@
// Sets the caption of column 3, the cars the game allows (an index of g_joinGameCarClassTexts); -1 empties the cell.
void CB3OnlineJoinGamePage::SetRowCarClass(int row, int textIndex)
{
    if (textIndex == -1) {
        Cell(row * 5 + 5 + COL_CAR_CLASS).measure = 0;
        Cell(row * 5 + 5 + COL_CAR_CLASS).draw = 0;
        return;
    }
    Label(row * 5 + 5 + COL_CAR_CLASS).text = g_textBank->strings[g_joinGameCarClassTexts[textIndex]];
    Cell(row * 5 + 5 + COL_CAR_CLASS).measure = (PTableCellCb)FeGetCellTextSize;
    Cell(row * 5 + 5 + COL_CAR_CLASS).draw = (PTableCellCb)DrawFeCellFitB;
    char ok = IsEntryJoinable(row);
    if (ok)
        Label(row * 5 + 5 + COL_CAR_CLASS).colour = g_frontEndShared.colour;
    else
        Label(row * 5 + 5 + COL_CAR_CLASS).colour = g_frontEndShared.m_dimmed;
}

// FUNCTION: 0x0009e7d0 ?SetRowCount@CB3OnlineJoinGamePage@@
// Writes "cur/max" into the row's text buffer (or clears the cell for cur = -1) and tints it.
void CB3OnlineJoinGamePage::SetRowCount(int cur, int row, int max)
{
    if (cur == -1) {
        Cell(row * 5 + 5 + COL_PLAYERS).measure = 0;
        Cell(row * 5 + 5 + COL_PLAYERS).draw = 0;
        return;
    }
    char text[8];
    _snprintf(text, 6, "%d/%d", cur, max);
    Utf8ToUnicode(text, m_rowText[row], 6);
    Cell(row * 5 + 5 + COL_PLAYERS).measure = (PTableCellCb)FeGetCellTextSize;
    Cell(row * 5 + 5 + COL_PLAYERS).draw = (PTableCellCb)DrawFeCellFitB;
    char ok = IsEntryJoinable(row);
    if (ok)
        Label(row * 5 + 5 + COL_PLAYERS).colour = g_frontEndShared.colour;
    else
        Label(row * 5 + 5 + COL_PLAYERS).colour = g_frontEndShared.m_dimmed;
}


// FUNCTION: 0x0009e880 ?JoinWithPassword@CB3OnlineJoinGamePage@@
// Confirms the typed password (STATE_PASSWORD; an empty one does nothing): joins the selected game, then swaps the keyboard for
// "JOINING GAME ..", a text with a panel behind it.
void CB3OnlineJoinGamePage::JoinWithPassword()
{
    if (m_state == STATE_PASSWORD) {
        int length = 0;
        while (g_widgetMgr.m_onScreenKeyboard.m_text[length] != 0)
            length++;
        if (length > 0) {
            UnicodeToUtf8(g_widgetMgr.m_onScreenKeyboard.m_text, m_password, 0x20);
            if (JoinEntry(m_cursor.pos)) {
                g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
                m_state = STATE_JOINING;
                if (g_widgetMgr.m_table.m_active)
                    g_widgetMgr.m_table.DoRelease();
                if (g_widgetMgr.m_tableSelect.m_active)
                    g_widgetMgr.m_tableSelect.Release();
                if (g_widgetMgr.m_text.m_active)
                    g_widgetMgr.m_text.Release();
                if (g_widgetMgr.m_scrollBar.m_active)
                    g_widgetMgr.m_scrollBar.Release();
                UTF16 name[0x20];
                Utf8ToUnicode(m_joinName, name, 0x20);
                JoinFormat(m_joiningText, g_textBank->strings[TEXT_JOINING_GAME], name);
                g_widgetMgr.m_helpBar.SetText(m_joiningText, false, false, 80.0f);
                g_widgetMgr.m_text.ShowPanelText(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor,
                                               &g_feJoinPivot, &kPanelSize,
                                               (int)m_joiningText, krMessageTextHeight, true,
                                               krTextSpan, 0x67, 0);
                return;
            }
            if (m_state == STATE_PASSWORD)
                g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        }
    }
}

// FUNCTION: 0x0009ea00 ?HideDialog@CB3OnlineJoinGamePage@@
// Closes the keyboard, if the player was typing the password.
void CB3OnlineJoinGamePage::HideDialog()
{
    if (m_state == STATE_PASSWORD)
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
extern const int g_joinGameCarClassTexts[11] = { TEXT_CLASS_NONE, TEXT_CLASS_OF_HOST, TEXT_COMPACT, TEXT_MUSCLE, TEXT_COUPE, TEXT_SPORT, TEXT_SUPER, TEXT_RACE_SPECIAL, TEXT_HEAVYWEIGHT, TEXT_SUPER_HEAVYWEIGHT, TEXT_HEAVYWEIGHT_SPECIAL }; // 0x003938C4
extern const int g_onlineColCaptions[5] = { TEXT_NONE, TEXT_GAME_LIST_NAME, TEXT_GAME_LIST_MODE, TEXT_GAME_LIST_SERIES, TEXT_GAME_LIST_PLAYERS }; // 0x003938F0
CVec2 g_feJoinPivot(0.0f, 0.0f);                         // 0x004A2FB0
// ==== end of data ====
