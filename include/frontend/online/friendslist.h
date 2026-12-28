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
    void EnterBrowse();                 // 0x95430 (this EAX): state 2, re-opens the list widgets
    void CloseBusyDialog();             // 0x92E70 (this ESI): states 7 and 9
    void PollJoinMessage();                 // 0x93890 (this on the stack, ret 4): state 4
    void PollFriendRequestMessage();                // also 0x93890: state 0x13, does the same
    void PollMessageKeyboard();               // 0x938C0 (this on the stack, ret 4): page list navigation
    void PollMailSent();                 // 0x93AF0 (this on the stack, ret 4): state 8
    void PollFriendSearch();                // 0x93B60 (this on the stack, ret 4): state 0xA, the typed-name check and the page keys
    void PollInsertDisc();                // 0x95EE0 (this on the stack, ret 4): state 0x14
    void PollBrowseInput();             // 0x931B0 (this EDI): the browse list's accept / back / up / down keys
    void PollRevokePrompt();             // 0x94690 (this EBX): state 14: about a player we asked to be a friend; yes sends answer 2
    void PollAcceptPrompt();           // 0x94860 (this EBX): state 15: answers 0 to a player who asked us to be a friend
    void PollRejectPrompt();           // 0x94A30 (this EBX): state 16: answers 1
    void PollUnmutePrompt();          // 0x944B0 (this on the stack, ret 4): state 13: "unmute this player?"
    void PollMutePrompt();              // 0x942B0 (this on the stack, ret 4): state 12: "mute this player?"
    void PollBlockPrompt();           // 0x94C00 (this EBX): state 17: answers 3
    void RunMenuEntry();                  // 0x932B0 (this EAX): the accept action
    void PollNameEntry();               // 0x92B30 (this EAX): states 6, 7 and 9: the typed name is confirmed / sent
    void PollRosterList();              // 0x92EA0 (this EBX): the roster list's accept / back / pad keys
    void PollRemovePrompt();             // 0x93F40 (this on the stack, ret 4): the buddy action prompts (m_pad0f0 = sub state)
    void BuildFriendMenu(bool arg);          // 0x95510 (this EAX, arg on the stack, ret 4): rebuilds the roster action list for m_name
    int  &SubState() { return m_pad0f0; }

    // An entry of the menu of what can be done with a friend; the layout of a CMenuItem.
    struct SEntry
    {
        const unsigned short *text;     // +0x00
        bool                  disabled;  // +0x04 the entry cannot be chosen
        char                  pad[3];
    };

    char   m_friendName[0x10];          // +0x04 the friend another screen is told about, or the name typed
    char   m_hostName[0x20];            // +0x014 (0x95190: strncpy target)
    char   m_joinPassword[0x20];        // +0x034 the typed password of the friend's game (CB3OnlineJoinGamePage::Prepare)
    int    m_gameId;                    // +0x054
    int    m_sessionId;                 // +0x058
    CFeListPos m_view;                  // +0x5C first visible entry, entries (the scroll bar's list)
    unsigned short m_pos;               // +0x060 the selected entry (0x931B0)
    unsigned short m_count;             // +0x062 entries in the list
    SEntry m_entries[17];               // +0x064 (8 bytes each)
    // +0x0EC what the screen is doing:
    //   0 signing in to the friends server    1 that failed          2 the list            3 the menu of one friend
    //   4 a message, back to the list on OK   5 ready to go to the friend's game           6 keyboard: password of that game
    //   7 keyboard: a message                 8 the message is sent  9 keyboard: a name to add
    //   10 looking that name up               11 remove the friend?  12 block mail?        13 unblock it?
    //   14 take our request back?             15 accept a request?   16 reject it?         17 block it?
    //   18 a game invitation is sent          19 as 4                20 the friend plays another game: insert its disc
    int    m_state;
    int    m_pad0f0;                    // SubState(): the step within state 11
    int    m_values[17];                // +0x0F4 what each entry of the menu does (the cases of RunMenuEntry)
    unsigned short *m_messageBuffer;    // +0x138 0x180 characters: the text about where the friend is
    char   m_name[0x14];                // +0x13C the buddy's name (0x94690)
    bool   m_nameFound;                       // +0x150
    bool   m_answer;                    // +0x151 the last prompt answer
    bool   m_nameAnswered;                       // +0x152
    bool   m_answered;                  // +0x153

    int    m_numEntries;                // +0x154
    void  *m_buf158;                    // +0x158 (0x8A8 bytes from the screens' text memory, g_feFade.m_strings)
    int    m_textBase;                  // +0x15C
};

typedef char CheckSize_COnlineScreen3ABF94[sizeof(CB3OnlineBuddiesMenuPage) == 0x160 ? 1 : -1];


// 0x555994 (parent id), 0x55599C (the sprite allocated while browsing) and 0x5559A4 are fields of
// g_widgetMgr.m_buddyDisplay (+0xE74/+0xE7C/+0xE84), read through Raw<>.


void FriendRevokedCallback(char flag, void *user);        // 0xAC920 (src/frontend/online/playerlist.cpp)

// Prompt answer callbacks: the buddy client calls them as cb(ok, user) (BuddyMuteCallback 0x1BDFD0, two cdecl
// stack arguments). The unused `user` must stay.
void LobbyMuteDone(bool ok, void *user);         // 0x94E90
void LobbyUnmuteDone(bool ok, void *user);         // 0x94F10
void LobbyAcceptDone(bool ok, void *user);         // 0x95010
void LobbyRejectDone(bool ok, void *user);         // 0x95090
void LobbyBlockDone(bool ok, void *user);         // 0x95110
void LobbyInviteDone(bool ok, void *user);         // 0x95E60
// 0x95190: a callback of the lobby library.
bool LobbyGameInfoCb(bool ok, const char *name, int unused, int sessionId, int userId, bool flagB,
                     unsigned flags, CB3OnlineBuddiesMenuPage *screen);
void LobbyRemoveDone(bool ok, CB3OnlineBuddiesMenuPage *screen);   // 0x94DF0 (state 10: the confirm prompt)
void LobbyAskDone(bool ok, CB3OnlineBuddiesMenuPage *screen);   // 0x94F90
void LobbyAddDone(bool ok, CB3OnlineBuddiesMenuPage *screen);     // 0x94DD0 (FindUser's done callback)

#endif
