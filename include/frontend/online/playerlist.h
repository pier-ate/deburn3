// CB3OnlinePlayersMenuPage (g_screenMgr+0x5000; 0xAB850-0xADFE0): PLAYERS, the list of the last ten players met online, and a menu of
// what can be done with the chosen one. BuildMenu (0xABE10) puts the entries together from what the friends' client says.
#ifndef FRONTEND_ONLINE_PLAYERLIST_H
#define FRONTEND_ONLINE_PLAYERLIST_H

#include "frontend/online/onlinescreens.h"
#include "frontend/online/onlinetable.h"

class CB3OnlinePlayersMenuPage : public CScreen
{
public:
    enum EState
    {
        STATE_PLAYERS         = 0,      // the list of names is up
        STATE_MENU            = 1,
        STATE_ADDING_FRIEND   = 2,
        STATE_TYPING_MAIL     = 3,
        STATE_MAIL_SENT       = 4,      // waits for the result
        STATE_BLOCK_QUESTION  = 5,
        STATE_LEAVE           = 6,      // OK of a message leaves the screen; nothing sets it
        STATE_REVOKE_QUESTION = 7
    };
    enum EAction                        // what an entry of the menu does (m_values)
    {
        ACTION_ADD_FRIEND,              // 0
        ACTION_REVOKE_REQUEST,          // 1 takes our friend request back
        ACTION_WRITE_MAIL,              // 2
        ACTION_STATS,                   // 3
        ACTION_BLOCK_MESSAGES,          // 4
        ACTION_FEEDBACK                 // 5
    };
    // The columns of the table, and its first row.
    enum { COL_REQUEST, COL_HEADSET, COL_NAME, COL_EXTRA, COLS };
    enum { ROW_CAPTIONS, ROWS = 11 };

    void Update();                       // 0xAB9C0 (this ECX): state dispatcher
    void Release();                       // 0x20CD0 (the shared empty function)
    void AddItem(int value, bool disabled, int textId);  // 0xADF90 (this EAX, textId ESI, ret 8)
    void CloseWidgets();                // 0xABD70 (this EAX)
    void PollMailSent();                 // 0xABB20 (this on the stack, ret 4)
    void PollFriendPrompt();                    // 0xAC720 (this on the stack, ret 4)
    void OnKeyboardCancel();            // 0xADEE0 (this EAX)
    void OnKeyboardDone();                  // 0xADD60 (this EAX): sends the message typed in state 3
    void BuildMenu();                   // 0xABE10 (this EAX)
    // State handlers reached from Update.
    void UpdatePlayerList();                  // 0xAC170 (this EAX), state 0
    void UpdatePlayerMenu();                  // 0xAC440 (this EAX), state 1
    void UpdateKeyboard();                  // 0xABB90 (this ESI), state 3
    void PollMutePrompt();                  // 0xAC9A0 (this EAX), state 5
    void PollFriendRequestPrompt();                  // 0xAC760 (this on the stack, ret 4), state 7
    void LayoutTable();                  // 0xACB90 (this ESI)

    char       m_name[0x14];            // +0x04 the chosen player (at most 0x10 characters)
    // The table of the names, built by LayoutTable: a row of captions, then one row per player. The columns: a friend request
    // has been sent, the player has a headset, the name, a second text (his rank; its cells are set up, but not drawn).
    STable        m_table;              // +0x018
    STableTrack   m_tableRows[11];      // +0x038
    STableTrack   m_tableCols[4];       // +0x0BC
    STableCell    m_cells[11][4];       // +0x0EC
    CFeStyledCell m_nameTexts[10];      // +0x300
    CFeStyledCell m_nameCaption;        // +0x620
    CFeStyledCell m_extraTexts[10];     // +0x670
    CFeStyledCell m_extraCaption;       // +0x990
    SOnlineIconCtx m_requestIcons[10];  // +0x9E0
    SOnlineIconCtx m_headsetIcon;       // +0xC60 the headset

    CFeListPos m_menuList;              // +0xCA0 (pos, count) of the menu below
    CFeListPos m_nameList;              // +0xCA4 the same of the list of players shown first
    CMenuItem  m_items[6];              // +0xCA8
    int        m_values[6];             // +0xCD8 what each entry does (EAction)
    unsigned char m_numItems;           // +0xCF0
    char       m_padcf1[3];
    UTF16     *m_names[10];             // +0xCF4 the players' names, 0x10 characters each
    UTF16     *m_extra[10];             // +0xD1C the texts of the last column; nothing fills them
    UTF16     *m_workText;              // +0xD44 0x10 characters, for the table
    UTF16     *m_unusedText;            // +0xD48 0x20 characters
    char       m_padd4c;
    char       m_state;                 // +0xD4D
};
typedef char CheckLayout_CB3OnlinePlayersMenuPage[sizeof(CB3OnlinePlayersMenuPage) == 0xD50 &&
                                                  offsetof(CB3OnlinePlayersMenuPage, m_nameTexts) == 0x300 &&
                                                  offsetof(CB3OnlinePlayersMenuPage, m_menuList) == 0xCA0 &&
                                                  offsetof(CB3OnlinePlayersMenuPage, m_state) == 0xD4D ? 1 : -1];

// Lobby completion callbacks (cdecl): 0xADF10 and 0xAC920.
void FriendAddedCallback(char ok, void *user);
void FriendRevokedCallback(char ok, void *user);

// 0x550E34: the kind of message box shown (g_widgetMgr+0xE70 +0x94), MSGBOX_...
inline int PromptState() { return g_widgetMgr.m_messageBox.m_mode; }

// The table's pivot, passed to g_widgetMgr.m_table.PrepareSplitBackground between its anchor and size (0x405AA0, 0x405AA8).
extern CVec2 g_playerTablePivot;           // 0x004A3080

#endif
