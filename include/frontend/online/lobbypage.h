// The lobby of an online game, CB3OnlineLobbyPage (src/frontend/online/lobbypage.cpp, 0x9EA20-0xA4900): the table of the players who
// have joined, where they chat, choose cars and wait until the game's owner starts the race.
#ifndef FRONTEND_ONLINE_LOBBYPAGE_H
#define FRONTEND_ONLINE_LOBBYPAGE_H

#include "core/inobject.h"
#include "core/vec4init.h"
#include "frontend/online/onlinescreens.h"
#include "frontend/online/onlinetable.h"
#include "cg1/unicode.h"
#include "cg1/fenode.h"                 // FeDrawIconTextAt (0x1C4A00)
#include "assets/idlist.h"
#include "cg1/cgsid.h"
#include "net/netvoice.h"               // g_netComms (the voice chat state)
#include "net/netmsg.h"
#include "cg1/wstring.h"                 // IntToWStr, g_minusSign
#include "frontend/fedraw.h"            // DrawFeIconRow, SizeFeIconRow (the bar callbacks)

// Column draw callbacks of the list rows (2D library): DrawFeIcon 0x1C4320 (frontend/fedraw.h)
// and FeDrawIconTextAt 0x1C4A00 (cg1/fenode.h); the icon pair 0xED280/0xED6A0 is DrawFeIconBox /
// SizeFeIconBox (fedraw.h).

struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);         // 0x1C3750
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);     // 0x1C4750

enum
{
    ONLINE_VISIBLE_ROWS = 6,
    ONLINE_MAX_ENTRIES  = 7,
};

// The columns of the player table (row 0 of the table is the heading).
enum EPlayerColumn
{
    PLAYER_COL_FRIEND = 0,              // friend request sent to this player
    PLAYER_COL_NAME   = 1,
    PLAYER_COL_RANK   = 2,              // the number that CLobbyClient::GetPlayerRank gives; its heading is "RANK"
    PLAYER_COL_VOICE  = 3,
    PLAYER_COL_CAR    = 4,
    PLAYER_COL_SIGNAL = 5,
    PLAYER_COLS       = 6,
};

class CB3OnlineLobbyPage;
// An online game's name, password and settings: what CLobbyClient::GetGameInfo (0x1BC710) reports about the joined game, and what
// the screens that make a game hand to CreateGame, which reads it as SLobbyCreateParams (cg1/lobbyclient.h). The eight words from
// +0x0C on are the game's "PARAMS" in the lobby.
struct SLobbyGameInfo
{
    const char *m_name;                 // +0x00
    const char *m_password;             // +0x04
    int         m_maxPlayers;           // +0x08
    unsigned    m_trackLo;              // +0x0C
    int         m_rank;
    int         m_mode;                 // +0x14 CB3OnlineGameOptionsPage::EMode
    union
    {
        unsigned m_word18;              // +0x18 the next four as the setters below write them
        struct
        {
            char m_videoFormat;
            char m_redTeamSeriesLock;   // +0x19 as m_seriesLock, for the red team of a road rage
            char m_redTeamInfiniteBoost;    // +0x1A
            char m_language;            // +0x1B g_language of the console that made the game
        };
    };
    union
    {
        int m_word1c;                   // +0x1C
        struct
        {
            char m_invite;              // +0x1C who may join (CB3OnlineGameCreateOptionsPage::m_invite)
            char m_seriesLock;          // +0x1D the cars allowed: 0 any, 1 the class of the owner's car, n class n - 2
            char m_pad1E;
            unsigned char m_numLaps;    // +0x1F laps or rounds
        };
    };
    unsigned    m_trackHi;              // +0x20
    unsigned    m_eventLo;              // +0x24
    unsigned    m_eventHi;              // +0x28
    char        m_pad2C[0x3c - 0x2c];

    // The setters of the game options screen. The bytes are cleared alone and then or-ed in as part of their word, which must stay.
    void SetTrack(CgsID id) { m_trackHi = (unsigned)(id >> 32); m_trackLo = (unsigned)id; }
    void SetCrashEvent(CgsID id) { m_eventLo = (unsigned)id; m_eventHi = (unsigned)(id >> 32); }
    void SetNumLaps(int laps) { m_numLaps = 0; m_word1c |= laps << 24; }
    void SetSeriesLock(int lock) { m_seriesLock = 0; m_word1c |= lock << 8; }
    void SetRedTeamSeriesLock(int lock) { m_redTeamSeriesLock = 0; m_word18 |= lock << 8; }
    void SetLanguage(unsigned char language) { m_language = 0; m_word18 |= language << 24; }
};

// Tour/lobby settings the lobby screen fills in.
#define g_tourEvent IN_OBJECT(g_eventRequest, 0x140, CgsID *)  // 0x00463C30
#define g_tourTrack IN_OBJECT(g_eventRequest, 0xe8, CgsID *)  // 0x00463BD8
#define g_onlineRaceType IN_OBJECT(g_eventRequest, 0x10, int *)  // 0x00463B00 the game's mode
#define g_redTeamInfiniteBoost IN_OBJECT(g_eventRequest, 0x175, bool *)  // 0x00463C65 ranked
#define g_onlineNumLaps IN_OBJECT(g_game, 0x2d994, int *)  // 0x004D4B34 set when the chosen track is available

void OnlineLoadGameInfo();              // 0xA3AA0

// EA's lobby library: the info record for a four-character tag ('self').
struct LobbyInfoT { char m_pad00[0x24]; int m_rank; };
extern "C" LobbyInfoT *LobbyApiGetInfo(LobbyApiRefT *lobby, int tag);   // 0x216460
unsigned OnlineAverageRank();           // 0xA4800
bool OnlineConfirmPressed();
void OnlineCheckLobbyReady();           // 0xA19B0            // 0xA41B0
bool OnPlayerListEvent(int id, char valid, CB3OnlineLobbyPage *screen);   // 0x9FA30 (callback, cdecl)
bool OnPlayerName(const char *tag, const char *name);                           // 0x9F790 (callback, cdecl)
#ifndef OWN_g_fe_5A3759
#define g_onlineStage IN_OBJECT(g_netSession, 0x30dd9, bool *)  // 0x005A3759
#else
extern bool g_onlineStage;  // 0x005A3759
#endif
// CB3TableSelectComponent's Release as the game inlines it: frees the widget's block on its layer.
inline void FeReleaseBlockWidget(CB3TableSelectComponent &w)
{
    if (w.m_active) {
        struct CFeSpriteDef *&block = w.m_bar;
        w.m_active = false;
        if (block) {
            g_feFade.m_texDict.Free(w.m_layer, block);
            block = 0;
        }
    }
}

// The button prompt's state byte (g_widgetMgr+0xF04, 0x550E34; 2 = a prompt waits for its answer).
inline unsigned char FePromptState() { return *(unsigned char *)&g_widgetMgr.m_messageBox.m_mode; }

// Whether this console controls the session (inlined in 0xA19B0, 0xA1450, 0xA41B0): in a game its
// owner, else the host.
__forceinline bool OnlineIsController()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if (lobby->AmIInGame() || g_onlineStage) {
        if (g_onlineMenus)
            return lobby->IsGameOwner();
        return g_netSession.m_hostPlayerId == g_netSession.m_localPlayerId;
    }
    return false;
}

inline bool FePromptWaiting()
{
    if (FePromptState() == 2)
        return true;
    return false;
}

extern int g_extraLobbyPlayers;                 // 0x004A1D4C (added to the session's player count when scrolling)

class CB3OnlineLobbyPage : public CScreen
{
public:
    enum EState
    {
        STATE_MENU            = 0,      // the lobby menu is open
        STATE_PLAYERS         = 1,      // the player table
        STATE_CHAT            = 2,      // typing a chat line
        STATE_PLAYER_MENU     = 3,      // the menu of the chosen player
        STATE_ADDING_FRIEND   = 4,
        STATE_TYPING_MAIL     = 5,
        STATE_MAIL_SENT       = 6,
        STATE_BLOCK_QUESTION  = 7,      // "block messages from this person?"
        STATE_KICK_QUESTION   = 8,
        STATE_LEAVE_QUESTION  = 9,
        STATE_LEAVING         = 0xA,
        STATE_LAUNCHING       = 0xB,    // the race is about to start
        STATE_UPDATING_GAME   = 0xC,    // the lobby changes or unlocks the game; this player's parameters follow
        STATE_UPDATING_PLAYER = 0xD,    // the lobby changes this player's parameters; then to m_nextScreen
        STATE_UPDATING_MEAN   = 0xE,    // the lobby takes the new mean of the players' ranks (OnlineAverageRank)
        STATE_CAR_NOT_ALLOWED = 0xF,    // the series lock changed: choose another car
        STATE_ERROR           = 0x10,
        STATE_LOCKING         = 0x11,   // the owner has started: the game is locked first
    };
    // m_nextScreen: the result the screen ends with, or none.
    enum { NEXT_NONE = 0x4E };
    // The entries of the two menus (m_ids).
    enum EMenuEntry
    {
        ENTRY_START_GAME     = 0,
        ENTRY_CHANGE_VEHICLE = 1,
        ENTRY_GAME_OPTIONS   = 2,
        ENTRY_SWITCH_TEAMS   = 3,
        ENTRY_VOICE_OUTPUT   = 4,
        ENTRY_FRIENDS        = 5,
        ENTRY_LEAVE_GAME     = 6,
        ENTRY_ADD_FRIEND     = 7,
        ENTRY_SEND_MAIL      = 8,
        ENTRY_VIEW_PROFILE   = 9,
        ENTRY_BLOCK_MAIL     = 10,
        ENTRY_FEEDBACK       = 11,
        ENTRY_KICK           = 12,
    };

    void Update();                      // 0x9EE60
    void Release();                       // 0xA1AB0 (clears the lobby's buddy callback)
    bool Open(int arg);                 // 0x9EA20 (this=EAX, arg (a UTF-8 title) on the stack, ret 4; returns true)
    void LayoutScreen();                  // 0xA1AC0 (this=ESI)
    void UpdateHints();                 // 0xA30D0 (this on the stack, ret 4)

    // Entries of the pop-up list.
    int  FindEntry(int id);             // 0xA48D0 (this EDX, id ESI)
    void AddEntry(int text, int id, bool disabled);  // 0xA4880 (this EAX, text ESI, id/disabled on the stack, ret 8)

    void SetRowStyle(int row, unsigned char flags);   // 0xA28F0 (row EAX, this ECX, flags EBX)
    void SetRowIcon(int row, CgsID id, int param);  // 0xA2A20 (row EAX, this EDX, id and param on the stack, ret 0xC)
    void ShowDetail();                  // 0xA3000 (this EAX)
    void BuildGameOptionsText();        // 0xA3D80 (this on the stack, ret 4): the joined game's one-line options text at +0x1384
    int  GetCarClass(CgsID id);        // 0xA3B30 (ret 8; this is unused): the class index of a vehicle id, else the id's low word
    void ScrollBack();                  // 0xA3420 (this ECX)
    void ShowRows();                    // 0x9FC20 (this ESI): resets the widgets and the row layout, state 1
    void ClosePopup();                  // 0xA2FC0 (this EAX)
    void ConfirmPrompt();               // 0xA1220 (this ESI)
    void PollPrompt();                  // 0x9F9C0 (this on the stack, ret 4)
    void UpdateSelectPlayerPageMode();  // 0xA0BF0 (this=EDI): list navigation with the pad's up/down/accept of the active player
    void UpdateBuddyDetailsPageMode();  // 0xA0EA0 (this=EAX): the buddy details page's input
    void RebuildList();                 // 0xA3460 (this=EAX)
    void ShowLobbyMenu();                  // 0x9FE30 (this=EAX)
    void UpdateNormalPageMode();        // 0xA07F0 (this=EAX): the pop-up list's input
    void ShowPlayerMenu();                  // 0xA01F0 (this EAX): runs the chosen pop-up entry
    void SetRowCallbacks(int row);      // 0xA29C0 (row EAX, this ECX)
    void PollKickPrompt();                  // 0xA1450 (this=EAX)
    void UpdateConfirmLeave();                  // 0xA1870 (this=EAX)
    void UpdateLaunchGame();                  // 0xA1560 (this=EAX)
    void UpdateKeyboard();                  // 0x9F7D0 (this=EAX): menu buttons of the lobby
    void UpdateNATData();               // 0xA05B0 (this on the stack, ret 4): lobby readiness and NAT link checks between the peers
    void UpdateVoIP();                  // 0x9FA60 (this on the stack, ret 4): per-frame voice chat upkeep
    void HandleError(int code);          // 0x9ED10 (this=ECX, code=EAX): closes the open widgets and shows lobby error `code` (state 0x10)
    bool CheckCarClassLimit(CgsID id, bool flag);   // 0xA3C40 (this=EAX, id and flag on the stack, ret 0xC): whether the vehicle `id` fits the game's class limits
    void UpdateBuddyBanningMode();                  // 0xA1250 (this=EAX): state 5 prompt poll (ban/block the buddy at +0x50)
    void OnKeyboardDone();                  // 0xA2DC0 (this=EAX): the text entry was confirmed (state 2: chat line, state 5: message)
    void UpdateLatency();                  // 0xA16E0 (this on the stack, ret 4): refreshes every row's signal bars
    // Per-row helpers: `row` is a list row; rows outside the visible window are ignored.
    void SetRowName(int row, const char *name, bool flagA, bool flagB);   // 0xA2640 (row EAX, name EDX, this EDI, flagB BL, flagA on the stack, ret 4)
    void SetRowRank(int row, int value, bool flagA, bool flagB);          // 0xA2760 (row EAX, value ECX, this EDI, flagB BL, flagA on the stack, ret 4)
    void SetRowBars(int row, int level);                                   // 0xA2AE0 (row EAX, this ECX, level ESI)
    void ClearRow(int row);                                                // 0xA2C20 (row EAX, this ESI)

    CFeListPos m_cursor;                        // +0x04 the chosen one of the visible rows
    bool       m_gameInfoChanged;               // +0x08 m_gameInfo was changed (new track or event): send it to the lobby
    bool       m_chooseTeam;                    // +0x09 just joined: go to the red team if it has fewer players
    char       m_pad0a[2];
    float      m_time;                          // +0x0C since the screen was opened
    char       m_pad10[0x50 - 0x10];
    char       m_playerName[0x10];              // +0x50 the player whose menu is open
    STable     m_table;                         // +0x60 the player table and its parts
    STableTrack m_rowTracks[ONLINE_VISIBLE_ROWS + 1];           // +0x80
    STableTrack m_colTracks[PLAYER_COLS];                       // +0xD4
    STableCell m_cells[ONLINE_VISIBLE_ROWS + 1][PLAYER_COLS];   // +0x11C [0] = the heading
    char       m_pad314[0x320 - 0x314];
    CFeStyledCell  m_noCarText;                 // +0x320 "?" in place of the car's picture
    CFeStyledCell  m_nameTexts[ONLINE_VISIBLE_ROWS];            // +0x370
    CFeStyledCell  m_rankTexts[ONLINE_VISIBLE_ROWS];            // +0x550
    CFeStyledCell  m_nameHeading;               // +0x730
    CFeStyledCell  m_rankHeading;               // +0x780
    SOnlineCarIcon m_carIcons[ONLINE_VISIBLE_ROWS];             // +0x7D0
    SOnlineIconCtx m_headingIcons[PLAYER_COLS]; // +0x890 by column (1 and 2 are texts and not used)
    SOnlineIconCtx m_voiceIcons[ONLINE_VISIBLE_ROWS][3];        // +0xA10 VOICE_ICON_..
    CFeStyledCell  m_talkText;                  // +0xE90 (m_talkBuffer, blank)
    SOnlineIconCtx m_talkIcon;                  // +0xEE0 in place of the voice icon of a player who talks
    SOnlineIconRow m_signalBars[ONLINE_VISIBLE_ROWS];           // +0xF20
    SOnlineIconCtx m_friendIcons[ONLINE_VISIBLE_ROWS];          // +0x1100
    CFeListPos m_scroll;                        // +0x1280 the chosen player in the whole table (the scroll bar's)
    CFeListPos m_menuPos;                       // +0x1284 the open menu's
    CMenuItem  m_items[ONLINE_MAX_ENTRIES];     // +0x1288
    int        m_ids[ONLINE_MAX_ENTRIES];       // +0x12C0 what each does (EMenuEntry)
    unsigned char m_count;                      // +0x12DC entries in use
    char       m_pad12dd[3];
    SLobbyGameInfo   m_gameInfo;                // +0x12E0 the game, when it is to be changed (the lobby reads it as SLobbyCreateParams)
    SLobbyGameParams m_params;                  // +0x131C this player's parameters; m_params[2]: PARAM_ flags
    UTF16     *m_nameBuffers[ONLINE_VISIBLE_ROWS];              // +0x1344 0x10 characters each
    UTF16     *m_rankBuffers[ONLINE_VISIBLE_ROWS];              // +0x135C 0x10 characters each
    UTF16     *m_workBuffer;                    // +0x1374 m_table's
    UTF16     *m_talkBuffer;                    // +0x1378 3 characters
    UTF16     *m_gameName;                      // +0x137C the screen's heading
    // The game mixes up the sizes of the next two: Open gives the first 0x100 characters and the second 2, although
    // the options line is up to 0x100 long and "?" needs 2.
    UTF16     *m_noCarBuffer;                   // +0x1380
    UTF16     *m_optionsText;                   // +0x1384 the line about the game's options
    int        m_numRows;                       // +0x1388 players in the table
    int        m_ownRow;                        // +0x138C this console's player
    int        m_top;                           // +0x1390 first visible row
    int        m_seriesLock;                    // +0x1394 the game's series locks when they were last looked at
    int        m_redTeamSeriesLock;             // +0x1398
    float      m_voiceSentTime;                 // +0x139C when the voice state was last sent to the others
    int        m_nextScreen;                    // +0x13A0 the screen's result after STATE_UPDATING_PLAYER (NEXT_NONE = stay)
    bool       m_allLinked;                     // +0x13A4 every console is connected to every other one
    bool       m_allCarsAllowed;                // +0x13A5 everybody has a car that the game allows (and no team is empty)
    bool       m_listBuilt;                     // +0x13A6
    bool       m_wasOwner;                      // +0x13A7 this player owned the game at the last look
    bool       m_paramsChanged;                 // +0x13A8 m_params is to be sent to the lobby
    bool       m_returnToChat;                  // +0x13A9 the chat keyboard was open when STATE_UPDATING_MEAN began
    bool       m_redTeamHasPlayer;              // +0x13AA
    bool       m_blueTeamHasPlayer;             // +0x13AB
    char       m_state;                         // +0x13AC EState
    char       m_pad13ad[3];

    // The icons of m_voiceIcons.
    enum { VOICE_ICON_OFF = 0, VOICE_ICON_SPEAKERS = 1, VOICE_ICON_HEADSET = 2, VOICE_ICONS = 3 };
    // The flags in m_params.m_params[2].
    enum { PARAM_IN_LOBBY = 1, PARAM_RED_TEAM = 2 };
};

typedef char CheckSize_COnlineScreen3ABF34[sizeof(CB3OnlineLobbyPage) == 0x13B0 ? 1 : -1];
typedef char CheckSize_SLobbyGameInfo[sizeof(SLobbyGameInfo) == 0x3C ? 1 : -1];

// A network player's connection quality (probably seconds of lag, +0x5D8).
inline float &OnlinePlayerLag(CNetPlayer *p) { return p->m_ping; }

// A player's voice-state message (+0xC58 in the player object; src/net/netmsgvoicestate.cpp).
struct CNetMsgVoiceState : CNetMsgHeader
{
    unsigned char state;        // +0x10
    void Post(unsigned char st);    // 0xFBD90 (this=EAX, st=DL)
};

// The vehicle a network player chose (+0x4D8).
inline CgsID OnlinePlayerVehicle(CNetPlayer *p) { return *(CgsID *)&p->m_lobbyInfo.vehicleIdLow; }
// 0x0057C3CA is g_localPlayerKey.m_32 (gamemodes/modec.h).

// The online players' input records (0x4AE724, stride 0x188; the active one is selected by the
// signed byte at 0x4AED45). Only the fields the lobby screen reads. These are the pads g_game.input.pads (CPad, game/input.h):
// every pair of shorts is one of the menu inputs CPad::menu.rep[], from +0x10 on, 12 bytes each.
struct COnlinePlayerInput
{
    char  m_pad00[0x10];
    short m_left;                       // +0x10 left
    char  m_pad12[0x1c - 0x12];
    short m_right;                      // +0x1C right
    char  m_pad1e[0x28 - 0x1e];
    short m_up;                         // +0x28 up (0xA0BF0)
    char  m_pad2a[0x34 - 0x2a];
    short m_down;                         // +0x34 down
    char  m_pad36[0x40 - 0x36];
    short m_accept;                         // +0x40 accept (0xAE320)
    short m_acceptHeld;                     // +0x42 the same input is down
    char  m_pad44[0x58 - 0x44];
    short m_back;                         // +0x58 (0xA0BF0: the kick prompt request)
    char  m_pad5a[0x72 - 0x5a];
    short m_cycleVoice;                         // +0x72 (cleared when the screen reads it, 0x9FA60)
    char  m_pad74[0x7c - 0x74];
    short m_start;                         // +0x7C nonzero while the player may start the game
    char  m_pad7e[0x88 - 0x7e];
    short m_openMenu;                         // +0x88 (0xA0BF0)
    char  m_pad8a[0x188 - 0x8a];
};
#define g_onlinePlayers IN_OBJECT(g_game, 0x7584, COnlinePlayerInput (*)[])  // 0x004AE724
#define g_onlineActivePlayer IN_OBJECT(g_game, 0x7ba5, signed char *)  // 0x004AED45
#define g_numEventPlayers IN_OBJECT(g_eventRequest, 0x1c, int *)  // 0x00463B0C
#define g_hostPlayerId IN_OBJECT(g_netSession, 0x30dc0, int *)  // 0x005A3740 (the lobby's host id)

// Colours of the list rows (0x4054B0: normal, highlighted, own). The front end's item
// colours are g_feFade.colour (0x557880), g_feFade.m_selected (+0x10) and g_feFade.m_highlight (+0x20).
extern CVec4F g_feRowColours[3];                // 0x004054B0

// Text-size callback of an icon (stored at +0x15C of the screen's rows by Update): the icon's
// size in pixels, doubled in x plus two (0xA4790).
void OnlineIconSize(CVec2 *out, int unused, SOnlineIconCtx *ctx);

// The placement a row's icons are drawn into (position, scale and a colour multiplied in).
struct SOnlineTint
{
    char  pad[0x20];
    CVec2 pos;                          // +0x20
    CVec2 size;                         // +0x28
    CVec4 colour;                       // +0x30
};
// Draw callback of a row's arrow pair (cdecl, 0xA4220): a left and a right icon around the cell centre.
void OnlineArrowsDraw(const CVec2 *origin, const CVec2 *extent, int unused, const SOnlineTint *tint);

#endif
