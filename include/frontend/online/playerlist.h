// CB3OnlinePlayersMenuPageStorage (g_screenMgr+0x5000; 0xAB850-0xADFE0): the online "friends / players" screen: a
// six-entry menu built by BuildMenu (0xABE10) from what the buddy list reports, and a state
// machine in m_state.
#ifndef FRONTEND_ONLINE_PLAYERLIST_H
#define FRONTEND_ONLINE_PLAYERLIST_H

#include "frontend/online/onlinescreens.h"

class CB3OnlinePlayersMenuPage : public CScreen
{
public:
    enum EState { STATE_0 = 0, STATE_MENU = 1, STATE_2 = 2, STATE_3 = 3, STATE_4 = 4, STATE_5 = 5,
                  STATE_LEAVE = 6, STATE_7 = 7 };

    void Update();                       // 0xAB9C0 (this ECX): state dispatcher
    void Release();                       // 0x20CD0 (the shared empty function)
    void AddItem(int value, bool enabled, int textId);  // 0xADF90 (this EAX, textId ESI, ret 8)
    void CloseWidgets();                // 0xABD70 (this EAX)
    void PollPrompt4();                 // 0xABB20 (this on the stack, ret 4)
    void PollTab2();                    // 0xAC720 (this on the stack, ret 4)
    void ResumeFromState3();            // 0xADEE0 (this EAX)
    void OnKeyboardDone();                  // 0xADD60 (this EAX): state 3 resume with a prompt
    void BuildMenu();                   // 0xABE10 (this EAX)
    // State handlers reached from Update.
    void UpdatePlayerList();                  // 0xAC170 (this EAX), state 0
    void UpdatePlayerMenu();                  // 0xAC440 (this EAX), state 1
    void UpdateKeyboard();                  // 0xABB90 (this ESI), state 3
    void PollMutePrompt();                  // 0xAC9A0 (this EAX), state 5
    void PollFriendRequestPrompt();                  // 0xAC760 (this on the stack, ret 4), state 7
    void LayoutTable();                  // 0xACB90 (this ESI)

    char       m_name[0x14];            // +0x04 the persona being looked at (strncpy'd, 0x10 bytes)
    char       m_18[0xca0 - 0x18];      // +0x18
    CFeListPos m_menuList;              // +0xCA0 (pos, count) of the menu below
    CFeListPos m_nameList;              // +0xCA4 the persona list shown first
    CMenuItem  m_items[6];              // +0xCA8
    int        m_values[6];             // +0xCD8 what each entry does
    unsigned char m_numItems;           // +0xCF0 (0xCF1 on)
    char       m_padcf1[0xd4d - 0xcf1];
    char       m_state;                 // +0xD4D
};

// Lobby completion callbacks (cdecl): 0xADF10 and 0xAC920.
void PromptCallbackA(char flag, void *user);     // cb(ok, user) of the buddy client
void PromptCallbackB(char flag, void *user);

// 0x550E34: the prompt bar's state (g_widgetMgr+0xE70 +0x94); 2 = a prompt is showing.
inline int PromptState() { return *((const char *)&g_widgetMgr.m_messageBox + 0x94); }

// The text box layout constants passed to g_widgetMgr.m_w49D0.PrepareSplitBackground (0x405AA0, 0x4A3080,
// 0x405AA8).
extern CVec2 g_feTextBoxSize;           // 0x004A3080

#endif
