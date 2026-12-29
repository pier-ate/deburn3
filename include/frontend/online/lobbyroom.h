// CB3OnlineOpenLobbyPage: the online lobby room at 0x00564490 (src/frontend/online/lobbyroom.cpp,
// 0xA6EE0-0xA9560): a menu of four entries, the chat, the scrolling list of players and the menu of one of them.
#ifndef FRONTEND_ONLINE_LOBBYROOM_H
#define FRONTEND_ONLINE_LOBBYROOM_H

#include "core/inobject.h"
#include "frontend/online/onlinescreens.h"
#include "frontend/online/onlinetable.h"
#include "frontend/felist.h"            // CFeListPos

class CB3OnlineOpenLobbyPage : public CScreen
{
public:
    void Update();                       // 0xA7130 (this ECX, a vtable slot): the state dispatcher
    void Release();                       // 0x20CD0 (the shared empty function)
    enum { ROWS = 9 };                  // the players shown at a time

    // The values of m_state.
    enum EState
    {
        STATE_MENU,                     // 0 the main menu
        STATE_CHAT,                     // 1 typing a chat line
        STATE_PLAYERLIST,               // 2 the list of players
        STATE_PLAYER_MENU,              // 3 the menu of the chosen player
        STATE_ADDING_FRIEND,            // 4 asks the player as a friend; then the result's prompt
        STATE_TYPING_MAIL,              // 5
        STATE_MAIL_SENT,                // 6 says what became of the message
        STATE_BLOCK_QUESTION,           // 7 "block messages from this person?"
        STATE_LEAVEPROMPT,              // 8 no question: waits until the lobby is left
        STATE_WAITING                   // 9 the main menu, while the lobby leaves a game that was open
    };

    // The entries of the main menu and of a player's menu (the own one has only a "view profile").
    enum EMenuEntry { ENTRY_CREATE_GAME, ENTRY_JOIN_GAME, ENTRY_CHAT, ENTRY_VIEW_PLAYERS, MENU_ENTRIES };
    enum EPlayerEntry { ENTRY_ADD_FRIEND, ENTRY_SEND_MAIL, ENTRY_VIEW_PROFILE, ENTRY_BLOCK_MAIL, ENTRY_FEEDBACK, PLAYER_ENTRIES };

    void ResetMenu();                   // 0xA7FF0 (this EDI)
    bool Open();                        // 0xA6EE0 (this EAX; returns true): opens the screen
    void LayoutPlayerTable();                  // 0xA86D0 (this EAX)
    void PollFriendPrompt();             // 0xA8E60 (this on the stack, ret 4): state 4
    void PollMailSentPrompt();                 // 0xA93B0 (this on the stack, ret 4): state 6
    void StartChat();                  // 0xA7FA0 (this ESI): opens the chat keyboard in place of what is shown
    void LeaveKeyboard();                // 0xA7F50 (this EAX): closes the keyboard, back to m_returnState
    void OnKeyboardDone();                  // 0xA7D50 (this EAX): called by CB3OnlineOpenLobbyState's result handler
    void UpdateMenu();                  // 0xA71E0 (this EAX)
    void UpdateChat();                  // 0xA7410 (this on the stack, ret 4)
    void UpdateViewPlayers();                  // 0xA76D0 (this EBX)
    void UpdatePlayerSelected();                  // 0xA7A00 (this EAX; 0xA7A00-0xA7D33)
    void UpdateSendingMail();                  // 0xA9120 (this on the stack, ret 4)
    void PollBlockQuestion();                  // 0xA8F80 (this EAX)
    void PollLobbyRequest();                  // 0xA8EA0 (no register arguments)
    void OpenChatKeyboard();                  // 0xA80F0 (this EAX)
    void ShowPlayerList();                  // 0xA8330 (this EDI)
    void ShowPlayerMenu();                  // 0xA84A0 (this EDI)

    char       m_name[0x20];            // +0x04 name picked by NameCallback
    CFeListPos m_scrollPos;             // +0x24 the cursor's place in the whole list of players, for the scroll bar
    CFeListPos m_playerPos;             // +0x28 the cursor in the rows shown
    CFeListPos m_list;                  // +0x2C the cursor of the menus
    CMenuItem  m_items[PLAYER_ENTRIES]; // +0x30 their entries (the main menu has only MENU_ENTRIES)
    STable     m_table;                 // +0x58 the list of players: one column
    STableTrack m_rowTracks[ROWS];      // +0x78
    STableTrack m_colTracks[1];         // +0xE4
    STableCell m_cells[ROWS];           // +0xF0
    char       m_pad15c[0x160 - 0x15c];
    CFeStyledCell m_labels[ROWS];       // +0x160 the texts of the cells
    UTF16     *m_rows[ROWS];            // +0x430 the names
    UTF16     *m_rowText;               // +0x454 m_table's work text
    UTF16     *m_titleText;             // +0x458 the lobby's name
    char       m_returnState;           // +0x45C EState to go back to from the keyboard
    char       m_state;                 // +0x45D EState
    char       m_pad45e[2];
    int        m_scroll;                // +0x460 number of the first player shown
    int        m_ownRow;                // +0x464 the row of this console's player (-1 = not shown)
    int        m_numListed;             // +0x468 rows filled by OnlineMenuRowCallback
    int        m_pad46C;                   // +0x46C (up to the next screen of g_screenMgr)
};
typedef char CheckLayout_COnlineScreen3ABDF4[sizeof(CB3OnlineOpenLobbyPage) == 0x470 &&
                                             offsetof(CB3OnlineOpenLobbyPage, m_table) == 0x58 &&
                                             offsetof(CB3OnlineOpenLobbyPage, m_labels) == 0x160 &&
                                             offsetof(CB3OnlineOpenLobbyPage, m_scroll) == 0x460 ? 1 : -1];

// Closes the menu widget (g_widgetMgr+0xAC4) if open (0xA8B80, lobbyroom.cpp). Must stay inline.
inline void CloseMenuWidget();

void CloseChatKeyboard();                      // 0xA8BA0

// Closes the list of players: the table, its cursor bar and the scroll bar (0xA8D70).
void ClosePlayerList();

#define g_lobbyRoomScreen IN_OBJECT(g_screenMgr, 0xb100, CB3OnlineOpenLobbyPage *)  // 0x00564490 (g_screenMgr+0xB100)

// Callback of CLobbyClient::GetPlayerInLobby (0x1BB4B0): remembers the name of the picked player.
bool OnlineMenuNameCallback(const char *name, int id, int self, int unused1, int unused2, int unused3, int noText,
                            int last, CB3OnlineOpenLobbyPage *menu);    // 0xA8E40


// Callback of ForAllPlayersInLobby (0x1BB5B0): writes the name into the next row; `self` = it is this console's player.
bool OnlineMenuRowCallback(const char *name, int id, bool self, int unused1, int unused2, int unused3, int noText,
                           int last, CB3OnlineOpenLobbyPage *menu);     // 0xA8DD0
// The server's answers to "add friend" (0xA9420) and "block messages" (0xA94C0): show the matching message box.
void LobbyAddUserCallback(char worked, void *user);
void LobbyBanBuddyCallback(char worked, void *user);

#endif
