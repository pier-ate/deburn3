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
    void ShowLobbyCar();                // 0x6DE50 (this on the stack, ret 4): shows the lobby car pick for the game's class
    void ApplyHostResult(int result);   // 0x6D9C0 (this ESI, result EAX; p174_fe: added, placeholder name)
};

void LobbyFlowStartGame(int result);                             // 0x6DE20 (result EAX)

#endif
