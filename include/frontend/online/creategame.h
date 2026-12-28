// CB3OnlineGameCreateOptionsPage (in g_screenMgr, entry at 0x98050): the screen for making an online game. Four rows: the
// game's name and password (typed on the on-screen keyboard), the rank limit and the number of players.
// Source: src/frontend/online/creategame.cpp.
#ifndef FRONTEND_ONLINE_CREATEGAME_H
#define FRONTEND_ONLINE_CREATEGAME_H

#include "frontend/online/onlinescreens.h"
#include "frontend/online/lobbypage.h"  // SLobbyGameInfo
#include "frontend/menudesc.h"

class CB3OnlineGameCreateOptionsPage : public CScreen
{
public:
    enum ERow { ROW_NAME, ROW_PASSWORD, ROW_RANK_LIMIT, ROW_PLAYERS, ROWS };
    enum EState
    {
        STATE_MENU,                     // 0
        STATE_NAME_KEYBOARD,            // 1 the keyboard is up for the game's name
        STATE_PASSWORD_KEYBOARD,        // 2
        STATE_SCROLL_RANK,              // 3 nothing sets the scrolling states: the menu changes the rows itself
        STATE_SCROLL_PLAYERS,           // 4
        STATE_MESSAGE                   // 5 "the password must have .. characters"
    };

    void Update();                       // 0x98370
    void Release();                       // 0x20CD0 (the shared empty function)
    bool Activate();                    // 0x98050
    void CloseKeyboard();                 // 0x98B70 (this EAX): closes the keyboard, back to the menu
    void PollMessage();                 // 0x98B90 (this on the stack, ret 4): STATE_MESSAGE
    void UpdateMenu();                  // 0x983E0 (this EDI)
    void UpdateKeyboard();                  // 0x98680 (this on the stack, ret 4)
    void UpdateScroll();                  // 0x988D0 (this EBX)
    void OnKeyboardDone();                  // 0x989F0 (this EDI: takes the typed text of the keyboard widget)

    void RefreshHelpText();                  // 0x98BC0 (this EAX): rebuilds the help text and its box
    void BuildHelpText();               // 0x98D20 (this ESI): writes the modes the number of players allows into m_helpText

    // +0x04 the game being made. The screen starts from its name (UTF-8; 0 = the player's name), password (0 = none), number of
    // players and m_rankLimit, and writes them back when it is accepted.
    SLobbyGameInfo m_game;
    unsigned short m_row;                // +0x40 the selected ERow
    unsigned short m_numRows;                // +0x42 (m_row and this are the SMenuHeader)
    COption m_bodies[4];                 // +0x44 the menu's rows
    unsigned short m_minPlayers;                // +0x94 lowest value of the m_numPlayers list
    unsigned short m_maxPlayers;                // +0x96 highest value of the m_numPlayers list
    unsigned short *m_nameText;               // +0x98 destination of the typed name (UTF-16)
    unsigned short *m_passwordText;               // +0x9c destination of the typed password (UTF-16)
    unsigned short *m_nameItemText;               // +0xA0 room for the name cut to its row
    unsigned short *m_passwordItemText;               // +0xA4 the same for the password
    unsigned short *m_helpText;               // +0xA8 the help text buffer
    char m_nameUtf8[0x20];                    // +0xAC the name as UTF-8
    char m_passwordUtf8[0xe0 - 0xcc];             // +0xCC the password as UTF-8, 0x11 bytes used
    int  m_state;                          // +0xE0 EState
    int  m_rankLimit;                          // +0xE4 ERankLimit: how far the rank of a player who joins may differ
    int  m_numPlayers;                          // +0xE8 the player limit (m_minPlayers..m_maxPlayers)
    char m_padec[0xf0 - 0xec];
};
typedef char CheckSize_COnlineScreen3ABE54[sizeof(CB3OnlineGameCreateOptionsPage) == 0xf0 ? 1 : -1];

#endif
