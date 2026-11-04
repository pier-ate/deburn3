// Helpers of a menu-flow state in src/frontend/flow/flow_019.cpp (0x6D100-0x6E0C0) that apply the
// result of an online lobby request to the lobby screen (g_screenMgr+0x3810, 0x55CBA0).
#ifndef FRONTEND_ONLINE_LOBBYFLOW_H
#define FRONTEND_ONLINE_LOBBYFLOW_H

#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/screens_C_vt_003ABE7C.h"
#include "net/netsession_min.h"

// The state whose OnMessage (0x6D4C0) switches on the byte at +0x18 (placeholder).
struct CLobbyFlowState
{
    char m_pad00[0x18];
    char m_done;                        // +0x18 set once the result was applied
    void ApplyResult(int result);       // 0x6DD70 (this EDX, result EAX)
    void JoinResult(int result);        // 0x6E060 (result EAX, this on the stack, ret 4)
    void RejoinResult(int result);      // folded into 0x6E060 by the linker (identical body; esc420: OnMessage 0x6D4C0 keeps separate case 4/5 blocks)
    void ShowLobbyCar();                // 0x6DE50 (this on the stack, ret 4): shows the lobby car pick for the game's class
    void ApplyHostResult(int result);   // 0x6D9C0 (this ESI, result EAX; p174_fe: added, placeholder name)
    void HandleResult(int result);      // 0x6DAC0 (this EAX, result ECX; p364_fron: added, placeholder name): acts on a lobby screen result code (0..0x2C)
};

// 0x98E80 / 0x995F0 (p364_fron, placeholder names): open the online screen `screen` with the
// request block `request` (= g_screenMgr.m_s4BFC + 4, 0x55DF90). 0x98E80 takes both on the stack
// (ret 8); 0x995F0 takes the request in EAX and (screen, flag) on the stack (ret 8).
bool __stdcall OpenOnlineScreen98E80(void *screen, void *request);   // returns true (mov al,1); p423_fe: was void
bool __stdcall OpenOnlineScreen995F0(void *request, void *screen, bool flag);   // returns true (mov al,1); p473_fe: was void

void LobbyFlowStartGame(int result);                             // 0x6DE20 (result EAX)

#endif
