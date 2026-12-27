// Stand-ins for the CLobbyClient virtual slots named in wave 4 (lobbyclient.cpp) and the
// placeholder slots 42-52, for harnesses that need the lobby client's vtable but don't link
// src/cg1/online/lobbyclient.cpp. Included by lobbystubs.h and net/lobby_vstubs.h.
#ifndef HARNESS_LOBBY_SLOTSTUBS_H
#define HARNESS_LOBBY_SLOTSTUBS_H

#include "cg1/lobbyclient.h"
#include "common/pin.h"

static volatile int g_lobbySlotSink;
void  CLobbyClient::Construct(int a) { g_lobbySlotSink = a; }
int   CLobbyClient::GetMemoryRequirements(int a) { return a + 1; }
int   CLobbyClient::DisconnectFromServer() { return 2; }
int   CLobbyClient::AbortRequest() { return 3; }
int   CLobbyClient::GetErrorText(char *out) { *out = 0; return 4; }
int   CLobbyClient::GetRequestStatus2(int a, int b) { return a + b; }
bool  CLobbyClient::IsLoggedIn() { return m_loggedIn; }
int   CLobbyClient::GetUserId() { return m_userId; }
void  CLobbyClient::StartGame() { g_lobbySlotSink = 5; }
bool  CLobbyClient::HasLaunched() { return m_busy; }
void  CLobbyClient::LaunchComplete() { g_lobbySlotSink = 6; }
bool  CLobbyClient::PopMessage(char **t, int *s, int u) { *t = 0; *s = u; return false; }
int   CLobbyClient::GetOwnPlayerId() { ASM_OPAQUE(); return 7; }   // m30: original (0x1BBBE0) contains asm
void  CLobbyClient::FindUserByMail(const char *m) { g_lobbySlotSink = *m; }
void  CLobbyClient::FindUserByName(const char *n) { g_lobbySlotSink = *n + 1; }
bool  CLobbyClient::RegisterServerDisconnectCallback(int a, int b) { g_lobbySlotSink = a + b; return true; }
void *CLobbyClient::GetSessionKey() { return m_sessionKey; }
void  CLobbyClient::GetRoomUserIn(const char *p, int a, int b) { g_lobbySlotSink = *p + a + b; }
void *CLobbyClient::GetAlternateAccountName(int i) { return m_alternateNames[i]; }
bool  CLobbyClient::RegisterChatMessageCallback(int a, int b) { g_lobbySlotSink = a - b; return true; }
void *CLobbyClient::GetCurrentLobbyName() { return m_room; }
bool  CLobbyClient::AmIInGame() { return m_inGame; }
void  CLobbyClient::Vfn42() { g_lobbySlotSink = 42; }
int   CLobbyClient::CreateIdentGame(const SLobbyCreateParams *p) { g_lobbySlotSink = p->m_maxSize + 11; return 11; }
int   CLobbyClient::CreateGame(const SLobbyCreateParams *p) { g_lobbySlotSink = p->m_maxSize; return 43; }
void  CLobbyClient::Vfn44() { g_lobbySlotSink = 44; }
void  CLobbyClient::Vfn45() { g_lobbySlotSink = 45; }
void  CLobbyClient::Vfn46() { g_lobbySlotSink = 46; }
void  CLobbyClient::Vfn47() { g_lobbySlotSink = 47; }
void  CLobbyClient::Vfn48() { g_lobbySlotSink = 48; }
void  CLobbyClient::Vfn50() { g_lobbySlotSink = 50; }

#endif
