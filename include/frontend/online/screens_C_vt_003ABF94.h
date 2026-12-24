// The online lobby / race-room screen C_vt_003ABF94 (src/frontend/online/C_vt_003ABF94.cpp,
// 0x92160-0x95F10). Layout from the member offsets in 0x921A0 / 0x923F0 / 0x95510.
#ifndef FRONTEND_ONLINE_SCREENS_C_VT_003ABF94_H
#define FRONTEND_ONLINE_SCREENS_C_VT_003ABF94_H

#include "frontend/online/onlinescreens.h"
#include "frontend/feicons.h"

class COnlineScreen3ABF94 : public CScreen
{
public:
    void Slot0();                       // 0x923F0
    void Slot1();                       // 0x20CD0 (the shared empty function)
    bool Activate();                    // 0x921A0 (this EAX): makes this the current screen (called by the flow, not virtual)
    // 0x92160 (this EAX, textId ESI, value and enabled on the stack, ret 8): appends a menu entry.
    void AddEntry(int textId, int value, bool enabled);
    void EnterBrowse();                 // 0x95430 (this EAX): state 2, re-opens the list widgets
    void CloseBusyDialog();             // 0x92E70 (this ESI): states 7 and 9
    void PollDialog4();                 // 0x93890 (this on the stack, ret 4): state 4
    void PollDialog19();                // state 0x13: the same body, folded onto 0x93890 by the linker (/OPT:ICF)
    void PollPageInput();               // 0x938C0 (this on the stack, ret 4): page list navigation
    void PollDialog8();                 // 0x93AF0 (this on the stack, ret 4): state 8
    void PollDialog10();                // 0x93B60 (this on the stack, ret 4): state 0xA, the typed-name check and the page keys (p410_fron)
    void PollDialog14();                // 0x95EE0 (this on the stack, ret 4): state 0x14
    void PollBrowseInput();             // 0x931B0 (this EDI): the browse list's accept / back / up / down keys
    void PollBlockPrompt();             // 0x94690 (this EBX): state with a block-confirm prompt (BlockEx mode 2)
    void PollInvitePrompt0();           // 0x94860 (this EBX): BlockEx mode 0
    void PollInvitePrompt1();           // 0x94A30 (this EBX): BlockEx mode 1
    void PollUninvitePrompt();          // 0x944B0 (this on the stack, ret 4): Uninvite confirm prompt
    void PollMarkPrompt();              // 0x942B0 (this on the stack, ret 4): named-request confirm prompt
    void PollInvitePrompt2();           // 0x94C00 (this EBX): BlockEx mode 3
    void Func_932B0();                  // 0x932B0 (this EAX): not decompiled yet (the accept action)
    void PollNameEntry();               // 0x92B30 (this EAX): states 6, 7 and 9: the typed name is confirmed / sent
    void PollRosterList();              // 0x92EA0 (this EBX): the roster list's accept / back / pad keys
    void PollBuddyPrompt();             // 0x93F40 (this on the stack, ret 4): the buddy action prompts (m_pad0f0 = sub state)
    void Func_95510(bool arg);          // 0x95510 (this EAX, arg on the stack, ret 4): rebuilds the roster action list for m_name
    int  &SubState() { return m_pad0f0; }

    struct SEntry
    {
        const unsigned short *text;     // +0x00
        bool                  enabled;  // +0x04
        char                  pad[3];
    };

    char   m_pad04[0x14 - 0x04];
    char   m_hostName[0x20];            // +0x014 (0x95190: strncpy target)
    bool   m_34;                        // +0x034
    char   m_pad35[0x54 - 0x35];
    int    m_userId;                    // +0x054
    int    m_sessionId;                 // +0x058
    CFeListPos m_view;                  // +0x5C first visible entry, entries (the scroll bar's list)
    unsigned short m_pos;               // +0x060 the selected entry (0x931B0)
    unsigned short m_count;             // +0x062 entries in the list
    SEntry m_entries[17];               // +0x064 (8 bytes each)
    int    m_state;                     // +0x0EC
    int    m_pad0f0;
    int    m_values[17];                // +0x0F4
    char   m_pad138[0x13c - 0x138];
    char   m_name[0x14];                // +0x13C the buddy's name (0x94690)
    bool   m_150;                       // +0x150
    bool   m_answer;                    // +0x151 the last prompt answer
    bool   m_152;                       // +0x152
    bool   m_answered;                  // +0x153

    int    m_numEntries;                // +0x154
    void  *m_buf158;                    // +0x158 (0x8A8 bytes from the screen heap, g_fe_559278)
    int    m_textBase;                  // +0x15C
};

typedef char CheckSize_COnlineScreen3ABF94[sizeof(COnlineScreen3ABF94) == 0x160 ? 1 : -1];


// esc71: 0x555994 (parent id), 0x55599C (the sprite allocated while browsing) and 0x5559A4 are fields of
// g_widgetMgr.m_w4BF0 (+0xE74/+0xE7C/+0xE84), read through Raw<>.
extern const CVec2 g_feListPivot;       // 0x00404DF8 {0.5, 0}
extern const CVec2 g_feListAnchor;      // 0x00404DF0 {600, 112}


void PromptCallbackB(char flag, void *user);        // 0xAC920 (src/frontend/online/C_vt_003AC0F0.cpp)

// Prompt answer callbacks: the buddy client calls them as cb(ok, user) (BuddyF0Callback 0x1BDFD0, two cdecl
// stack arguments). The unused `user` matters: an address-taken function taken in aligned-mode code has an
// aligned entry for its own argument size, so the 8 argument bytes decide the `push ecx` pad (R7c).
void LobbyPromptCb0(bool ok, void *user);         // 0x94E90
void LobbyPromptCb1(bool ok, void *user);         // 0x94F10
void LobbyPromptCb3(bool ok, void *user);         // 0x95010
void LobbyPromptCb4(bool ok, void *user);         // 0x95090
void LobbyPromptCb5(bool ok, void *user);         // 0x95110
void LobbyPromptCb6(bool ok, void *user);         // 0x95E60
// 0x95190 (cdecl, no direct callers: a lobby callback; the unused third argument is a placeholder)
bool LobbyGameInfoCb(bool ok, const char *name, int unused, int sessionId, int userId, bool flagB,
                     unsigned flags, COnlineScreen3ABF94 *screen);
void LobbyPromptCb2(bool ok, COnlineScreen3ABF94 *screen);   // 0x94DF0 (state 10: the confirm prompt)
void LobbyPromptCb7(bool ok, COnlineScreen3ABF94 *screen);   // 0x94F90
void LobbyAddDone(bool ok, COnlineScreen3ABF94 *screen);     // 0x94DD0 (AddBuddy's done callback)

#endif
