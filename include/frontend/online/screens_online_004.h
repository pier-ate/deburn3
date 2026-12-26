// C_vt_003ABDF4: the online lobby/game-list menu at 0x00564490 (src/frontend/online/online_004.cpp,
// 0xA6EE0-0xA9560). A screen (CScreen vtable at +0): a four-entry menu (list +0x2C, items +0x30), a
// scrolling game list (list +0x28, scroll offset +0x460) and a state machine in m_state. Field
// names are provisional.
#ifndef FRONTEND_ONLINE_SCREENS_ONLINE_004_H
#define FRONTEND_ONLINE_SCREENS_ONLINE_004_H

#include "core/inobject.h"
#include "frontend/online/onlinescreens.h"

class COnlineScreen3ABDF4 : public CScreen
{
public:
    void Slot0();                       // 0xA7130 (this ECX, a vtable slot): the state dispatcher
    void Slot1();                       // 0x20CD0 (the shared empty function)
    enum EState { STATE_MENU = 0, STATE_1 = 1, STATE_GAMELIST = 2, STATE_3 = 3, STATE_4 = 4,
                  STATE_5 = 5, STATE_6 = 6, STATE_7 = 7, STATE_LEAVEPROMPT = 8, STATE_WAITING = 9 };

    void ResetMenu();                   // 0xA7FF0 (this EDI)
    bool Open();                        // 0xA6EE0 (this EAX; returns true): entry point of the TU (p360_fron: was void)
    void Func_A86D0();                  // 0xA86D0 (this EAX; p360_fron: added, not decompiled)
    void PollLeavePrompt();             // 0xA8E60 (this on the stack, ret 4): state 4
    void PollPrompt6();                 // 0xA93B0 (this on the stack, ret 4): state 6
    void LeaveState();                  // 0xA7FA0 (this ESI)
    void RestoreState();                // 0xA7F50 (this EAX)
    void Func_A7D50();                  // 0xA7D50 (this EAX; not decompiled, p51_hot: called by C_vt_003AC130's result handler)
    // Not yet decompiled (stand-ins in the harness).
    void UpdateMenu();                  // 0xA71E0 (this EAX)
    void Func_A7410();                  // 0xA7410 (this on the stack, ret 4)
    void Func_A76D0();                  // 0xA76D0 (this EBX)
    void Func_A7A00();                  // 0xA7A00 (this EAX; 0xA7A00-0xA7D33 incl. the fragment at 0xA7A40)
    void Func_A9120();                  // 0xA9120 (this on the stack, ret 4)
    void Func_A8F80();                  // 0xA8F80 (this EAX)
    void PollLobbyRequest();                  // 0xA8EA0 (no register arguments)
    void Func_A80F0();                  // 0xA80F0 (this EAX)
    void Func_A8330();                  // 0xA8330 (this EDI)
    void Func_A84A0();                  // 0xA84A0 (this EDI)

    char       m_name[0x20];            // +0x04 name picked by NameCallback
    unsigned short m_24;                // +0x24
    short      m_26;                    // +0x26
    CFeListPos m_gameList;              // +0x28
    CFeListPos m_list;                  // +0x2C
    CMenuItem  m_items[5];              // +0x30 (the fifth is used by 0xA84A0 only)
    char       m_pad58[0x180 - 0x58];
    char       m_styles[0x430 - 0x180]; // +0x180 nine 0x50-byte row records, the first 16 bytes a colour
    unsigned short *m_rows[9];          // +0x430
    unsigned short *m_454;              // +0x454
    unsigned short *m_458;              // +0x458
    char       m_45c;                   // +0x45C
    char       m_state;                 // +0x45D
    char       m_pad45e[2];
    int        m_scroll;                // +0x460
    int        m_464;                   // +0x464
    int        m_468;                   // +0x468
    int        m_46c;                   // +0x46C (p5x: up to the next screen of g_screenMgr)
    CVec4 &Style(int row) { return *(CVec4 *)(m_styles + row * 0x50); }
};
typedef char CheckLayout_COnlineScreen3ABDF4[offsetof(COnlineScreen3ABDF4, m_scroll) == 0x460 ? 1 : -1];

// Closes the arrows widget (g_widgetMgr+0xAC4) if open; defined `inline` in online_004.cpp (0xA8B80 is its
// out-of-line copy).
inline void CloseMenuWidget();

void Func_A8BA0();                      // 0xA8BA0 (not yet decompiled)

// Closes the entry widgets (0xA8D70).
void CloseEntryWidgets();

#define g_screenBDF4 IN_OBJECT(g_screenMgr, 0xb100, COnlineScreen3ABDF4 *)  // 0x00564490 (g_screenMgr+0xB100)

// Callback of the lobby library's player/game enumeration (0x1BB4B0): remembers the first name.
bool OnlineMenuNameCallback(const char *name, int a1, int a2, int a3, int a4, int a5, int a6,
                            int a7, COnlineScreen3ABDF4 *menu);    // 0xA8E40


// Row callback (0x1BB5B0, user = the menu): converts the name into the next row.
bool OnlineMenuRowCallback(const char *name, int a1, bool first, int a3, int a4, int a5, int a6,
                           int a7, COnlineScreen3ABDF4 *menu);     // 0xA8DD0
// Prompt callbacks (cdecl, called through pointers): 0xA9420 and 0xA94C0.
void OnlinePromptCallbackA(char flag, void *user);   // cb(ok, user) of the buddy client (R7c)
void OnlinePromptCallbackB(char flag, void *user);

#endif
