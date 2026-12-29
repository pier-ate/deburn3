// Free functions around the lobby's menu-flow state (CB3OnlineLobbyState, frontend/menuflow.h; src/frontend/flow/gamelobby.cpp).
#ifndef FRONTEND_ONLINE_LOBBYFLOW_H
#define FRONTEND_ONLINE_LOBBYFLOW_H

#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "frontend/online/lobbypage.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/joingame.h"
#include "net/netsession.h"

// 0x98E80 / 0x995F0: open the online screen `screen` with the
// request block `request` (= g_screenMgr.m_onlineGameCreateOptions + 4, 0x55DF90). 0x98E80 takes both on the stack
// (ret 8); 0x995F0 takes the request in EAX and (screen, flag) on the stack (ret 8).
bool __stdcall PrepareGameCreatePage(void *screen, void *request);   // returns true
bool __stdcall OpenOnlineGameOptions(void *request, void *screen, bool newGame);   // returns true

void LobbyFlowBackToLobby(int result);                             // 0x6DE20 (result EAX)

#endif
