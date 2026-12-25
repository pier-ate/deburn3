// C_vt_003AC0F0 (g_screenMgr+0x5000; 0xAB850-0xADFE0): the online "friends / players" screen: a
// six-entry menu built by BuildMenu (0xABE10) from what the buddy list reports, and a state
// machine in m_state. Layout and names are provisional.
#ifndef FRONTEND_ONLINE_SCREENS_C_VT_003AC0F0_H
#define FRONTEND_ONLINE_SCREENS_C_VT_003AC0F0_H

#include "frontend/online/onlinescreens.h"

class COnlineScreen3AC0F0 : public CScreen
{
public:
    enum EState { STATE_0 = 0, STATE_MENU = 1, STATE_2 = 2, STATE_3 = 3, STATE_4 = 4, STATE_5 = 5,
                  STATE_LEAVE = 6, STATE_7 = 7 };

    void Slot0();                       // 0xAB9C0 (this ECX): state dispatcher
    void Slot1();                       // 0x20CD0 (the shared empty function)
    void AddItem(int value, bool enabled, int textId);  // 0xADF90 (this EAX, textId ESI, ret 8)
    void CloseWidgets();                // 0xABD70 (this EAX)
    void PollPrompt4();                 // 0xABB20 (this on the stack, ret 4)
    void PollTab2();                    // 0xAC720 (this on the stack, ret 4)
    void ResumeFromState3();            // 0xADEE0 (this EAX)
    void Func_ADD60();                  // 0xADD60 (this EAX) not decompiled yet (state 3 resume with a prompt)
    void BuildMenu();                   // 0xABE10 (this EAX) not decompiled yet
    // State handlers reached from Slot0 (not decompiled yet; placeholder names).
    void Func_AC170();                  // 0xAC170 (this EAX), state 0
    void Func_AC440();                  // 0xAC440 (this EAX), state 1
    void Func_ABB90();                  // 0xABB90 (this ESI), state 3
    void Func_AC9A0();                  // 0xAC9A0 (this EAX), state 5
    void Func_AC760();                  // 0xAC760 (this on the stack, ret 4), state 7
    void Func_ACB90();                  // 0xACB90 (this ESI; realigns the stack to 16)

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
void PromptCallbackA(char flag, void *user);     // cb(ok, user) of the buddy client (R7c)
void PromptCallbackB(char flag, void *user);

// 0x550E34: the prompt bar's state (g_widgetMgr+0xE70 +0x94); 2 = a prompt is showing.
// MERGE ITEM (widgetmgr.h owner): name the C_vt_003AB5A0 field.
inline int PromptState() { return *((const char *)&g_widgetMgr.m_w0E70 + 0x94); }

// The text box layout constants passed to g_widgetMgr.m_w49D0.Func_ECA20 (0x405AA0, 0x4A3080,
// 0x405AA8): placeholders.
extern float g_feTextBoxPos[2];         // 0x00405AA0 (b7x: float pairs, not const char [])
extern float g_feTextBoxSize[2];        // 0x004A3080
extern float g_feTextBoxAlign[2];       // 0x00405AA8

#endif
