// The online friends list, CB3OnlineBuddiesMenuPage (src/frontend/online/friendslist.cpp, 0x92160-0x95F10): the list, the menu
// of what can be done with one friend, and the questions and keyboards that belong to its entries.
#ifndef FRONTEND_ONLINE_FRIENDSLIST_H
#define FRONTEND_ONLINE_FRIENDSLIST_H

#include "frontend/online/onlinescreens.h"
#include "frontend/feicons.h"

class CB3OnlineBuddiesMenuPage : public CScreen
{
public:
    void Update();                       // 0x923F0
    void Release();                       // 0x20CD0 (the shared empty function)
    bool Activate();                    // 0x921A0 (this EAX): makes this the current screen (called by the flow, not virtual)
    // 0x92160 (this EAX, textId ESI, value and disabled on the stack, ret 8): appends a menu entry.
    void AddEntry(int textId, int value, bool disabled);
    void EnterBrowse();                 // 0x95430 (this EAX): back to STATE_LIST, re-opens the list widgets
    void OnKeyboardCancel();            // 0x92E70 (this ESI): closes the keyboard for a message or a name
    void PollJoinMessage();             // 0x93890 (this on the stack, ret 4): STATE_JOINING
    void PollFriendRequestMessage();    // also 0x93890: STATE_ADDING_FRIEND, does the same
    void PollMessageKeyboard();         // 0x938C0 (this on the stack, ret 4): STATE_TYPE_MAIL
    void PollMailSent();                // 0x93AF0 (this on the stack, ret 4): STATE_SENDING_MAIL
    void PollFriendSearch();            // 0x93B60 (this on the stack, ret 4): STATE_TYPE_NAME and STATE_SEARCHING
    void PollInsertDisc();              // 0x95EE0 (this on the stack, ret 4): STATE_INSERT_DISC
    void PollBrowseInput();             // 0x931B0 (this EDI): STATE_FRIEND_MENU (not the list): accept / back / up / down
    void PollRevokePrompt();            // 0x94690 (this EBX): STATE_ASK_REVOKE: about a player we asked to be a friend
    void PollAcceptPrompt();            // 0x94860 (this EBX): STATE_ASK_ACCEPT: about a player who asked us to be a friend
    void PollRejectPrompt();            // 0x94A30 (this EBX): STATE_ASK_REJECT
    void PollUnmutePrompt();            // 0x944B0 (this on the stack, ret 4): STATE_ASK_UNBLOCK_MAIL
    void PollMutePrompt();              // 0x942B0 (this on the stack, ret 4): STATE_ASK_BLOCK_MAIL
    void PollBlockPrompt();             // 0x94C00 (this EBX): STATE_ASK_BLOCK
    void RunMenuEntry();                // 0x932B0 (this EAX): runs the chosen entry of the friend's menu
    void OnKeyboardDone();              // 0x92B30 (this EAX): the typed password, message or name is used
    void PollRosterList();              // 0x92EA0 (this EBX): STATE_LIST
    void PollRemovePrompt();            // 0x93F40 (this on the stack, ret 4): STATE_ASK_REMOVE
    // 0x95510 (this EAX, justFound on the stack, ret 4): builds the menu for the friend m_name.
    void BuildFriendMenu(bool justFound);
    int  &SubState() { return m_removeStep; }

    // An entry of the menu of what can be done with a friend; the layout of a CMenuItem.
    struct SEntry
    {
        const unsigned short *text;     // +0x00
        bool                  disabled;  // +0x04 the entry cannot be chosen
        char                  pad[3];
    };

    char   m_friendName[0x10];          // +0x04 the friend another screen is told about, or the name typed
    char   m_hostName[0x20];            // +0x014 the name of the friend's game, not of its host (set at 0x95190)
    char   m_joinPassword[0x20];        // +0x034 the typed password of the friend's game (CB3OnlineJoinGamePage::Prepare)
    int    m_gameId;                    // +0x054
    int    m_sessionId;                 // +0x058 the lobby (room) the friend is in
    CFeListPos m_view;                  // +0x5C the selected friend in the whole list, number of friends (for the scroll bar)
    unsigned short m_pos;               // +0x060 the selected entry of the friend's menu (0x931B0)
    unsigned short m_count;             // +0x062 entries in that menu
    SEntry m_entries[17];               // +0x064 (8 bytes each)
    // What the screen is doing.
    enum EState
    {
        STATE_SIGNING_IN,               // 0 in to the friends server
        STATE_SIGN_IN_FAILED,           // 1 the error message
        STATE_LIST,                     // 2
        STATE_FRIEND_MENU,              // 3 what can be done with the selected friend
        STATE_JOINING,                  // 4 the lobby looks up where the friend is; OK on an error goes back to the list
        STATE_JOIN,                     // 5 ready to go to the friend's game
        STATE_TYPE_PASSWORD,            // 6 keyboard: the password of that game
        STATE_TYPE_MAIL,                // 7 keyboard: a message
        STATE_SENDING_MAIL,             // 8
        STATE_TYPE_NAME,                // 9 keyboard: the name of a player to add
        STATE_SEARCHING,                // 10 the server looks that name up
        STATE_ASK_REMOVE,               // 11 remove the friend? The steps are m_removeStep.
        STATE_ASK_BLOCK_MAIL,           // 12
        STATE_ASK_UNBLOCK_MAIL,         // 13
        STATE_ASK_REVOKE,               // 14 take our request back?
        STATE_ASK_ACCEPT,               // 15 accept a player's request to be a friend?
        STATE_ASK_REJECT,               // 16
        STATE_ASK_BLOCK,                // 17
        STATE_INVITING,                 // 18 a game invitation is sent
        STATE_ADDING_FRIEND,            // 19 a request to be a friend is sent
        STATE_INSERT_DISC               // 20 the friend plays another game: insert its disc
    };
    // The steps of STATE_ASK_REMOVE.
    enum ERemoveStep
    {
        REMOVE_ASK,                     // "Are you sure ...?"
        REMOVE_UNBLOCK,                 // waits for the server: the player's mail is no longer blocked
        REMOVE_TEMPORARY,               // ... : a player who is only in the list for now is out of it
        REMOVE_FRIEND,                  // ... : the friend is removed
        REMOVE_SHOWN                    // the message that it worked, or not
    };
    // What an entry of the friend's menu does.
    enum EAction
    {
        ACTION_JOIN, ACTION_SEND_MAIL, ACTION_READ_MAIL, ACTION_VIEW_PROFILE, ACTION_BLOCK_MAIL, ACTION_UNBLOCK_MAIL,
        ACTION_REMOVE, ACTION_INVITE, ACTION_ACCEPT_INVITE, ACTION_DECLINE_INVITE, ACTION_CANCEL_INVITE, ACTION_REVOKE_REQUEST,
        ACTION_ACCEPT_REQUEST, ACTION_REJECT_REQUEST, ACTION_BLOCK_REQUEST, ACTION_ADD_FRIEND,
        ACTION_REMOVE_OTHER             // any entry of the list that is not a friend
    };
    int    m_state;                     // +0x0EC an EState
    int    m_removeStep;                // SubState(): an ERemoveStep
    int    m_values[17];                // +0x0F4 the EAction of each entry of the menu
    unsigned short *m_messageBuffer;    // +0x138 0x180 characters: the text that asks for the disc of the friend's game
    char   m_name[0x14];                // +0x13C the buddy's name (0x94690)
    bool   m_nameFound;                 // +0x150 STATE_SEARCHING: the server knows the typed name
    bool   m_answer;                    // +0x151 STATE_ASK_REMOVE: the last request worked
    bool   m_nameAnswered;              // +0x152 STATE_SEARCHING: the server has answered
    bool   m_answered;                  // +0x153 STATE_ASK_REMOVE: the last request was answered

    int    m_numEntries;                // +0x154
    void  *m_buf158;                    // +0x158 text memory of the friends list's widget (g_widgetMgr.m_buddyDisplay)
    int    m_textBase;                  // +0x15C its size, 0x454 characters; no reader found
};

typedef char CheckSize_COnlineScreen3ABF94[sizeof(CB3OnlineBuddiesMenuPage) == 0x160 ? 1 : -1];


// 0x555994 (m_root), 0x55599C (m_cursorBar) and 0x5559A4 (m_inputEnabled) are fields of g_widgetMgr.m_buddyDisplay
// (+0xE74/+0xE7C/+0xE84).


void FriendRevokedCallback(char flag, void *user);        // 0xAC920 (src/frontend/online/playerlist.cpp)

// The callbacks of the requests: the buddy client calls them as cb(ok, user) with the server's answer (BuddyMuteCallback
// 0x1BDFD0, two cdecl stack arguments). The unused `user` must stay.
void LobbyMuteDone(bool ok, void *user);         // 0x94E90
void LobbyUnmuteDone(bool ok, void *user);         // 0x94F10
void LobbyAcceptDone(bool ok, void *user);         // 0x95010
void LobbyRejectDone(bool ok, void *user);         // 0x95090
void LobbyBlockDone(bool ok, void *user);         // 0x95110
void LobbyInviteDone(bool ok, void *user);         // 0x95E60
// 0x95190: a callback of the lobby library.
bool LobbyGameInfoCb(bool ok, const char *name, int roomName, int roomId, int gameId, bool hasPassword,
                     unsigned videoFormat, CB3OnlineBuddiesMenuPage *screen);
void LobbyRemoveDone(bool ok, CB3OnlineBuddiesMenuPage *screen);   // 0x94DF0 (the steps of STATE_ASK_REMOVE)
void LobbyAskDone(bool ok, CB3OnlineBuddiesMenuPage *screen);   // 0x94F90
void LobbyAddDone(bool ok, CB3OnlineBuddiesMenuPage *screen);     // 0x94DD0 (FindUser's done callback)

#endif
