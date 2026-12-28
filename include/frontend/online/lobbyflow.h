// Helpers of a menu-flow state in src/frontend/flow/gamelobby.cpp (0x6D100-0x6E0C0) that act on the
// results of the lobby screen (g_screenMgr+0x3810, 0x55CBA0) and of the screens opened from it.
#ifndef FRONTEND_ONLINE_LOBBYFLOW_H
#define FRONTEND_ONLINE_LOBBYFLOW_H

#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "frontend/online/lobbypage.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/joingame.h"
#include "net/netsession_min.h"

// The state whose OnMessage (0x6D4C0) switches on the byte at +0x18.
struct CLobbyFlowState
{
    char m_pad00[0x18];
    // m_openScreen.
    enum
    {
        SCREEN_CAR,                     // the car choice
        SCREEN_LOBBY,
        SCREEN_GAME_OPTIONS,
        SCREEN_MESSAGE,                 // why the game is gone
        SCREEN_PLAYER,                  // a report on a player, or a player's statistics
        SCREEN_PLAYER_5                 // the same; nobody sets it
    };

    char m_openScreen;                  // +0x18
    void ApplyResult(int result);       // 0x6DD70 (this EDX, result EAX)
    void PlayerCardResult(int result);        // 0x6E060 (result EAX, this on the stack, ret 4)
    void PlayerCardResult2(int result);      // also 0x6E060: does the same as PlayerCardResult, but must stay a function of its own (OnMessage 0x6D4C0)
    void ShowLobbyCar();                // 0x6DE50 (this on the stack, ret 4): shows the lobby car pick for the game's class
    void ApplyCarResult(int result);   // 0x6D9C0 (this ESI, result EAX)
    void HandleResult(int result);      // 0x6DAC0 (this EAX, result ECX): acts on a lobby screen result code (0..0x2C)
};

// 0x98E80 / 0x995F0: open the online screen `screen` with the
// request block `request` (= g_screenMgr.m_onlineGameCreateOptions + 4, 0x55DF90). 0x98E80 takes both on the stack
// (ret 8); 0x995F0 takes the request in EAX and (screen, flag) on the stack (ret 8).
bool __stdcall PrepareGameCreatePage(void *screen, void *request);   // returns true
bool __stdcall OpenOnlineGameOptions(void *request, void *screen, bool newGame);   // returns true

void LobbyFlowBackToLobby(int result);                             // 0x6DE20 (result EAX)

#endif
