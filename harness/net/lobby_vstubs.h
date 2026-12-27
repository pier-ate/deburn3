// Empty stand-ins for the CLobbyClient virtuals (cg1/lobbyclient.h), for net drivers that
// instantiate CNetSession (and so the lobby client's vtable). GetHostPlayerId is defined by
// each driver.
#ifndef HARNESS_NET_LOBBY_VSTUBS_H
#define HARNESS_NET_LOBBY_VSTUBS_H

#include "cg1/lobbyclient.h"
#include "cg1/online/lobby_slotstubs.h"   // wave 4: the named slots and slots 42-52

#define LOBBY_VSTUB(n) void CLobbyClient::Vfn##n() {}
LOBBY_VSTUB(00) LOBBY_VSTUB(01) LOBBY_VSTUB(02) LOBBY_VSTUB(04) void CLobbyClient::Release() {} LOBBY_VSTUB(06)
LOBBY_VSTUB(07) LOBBY_VSTUB(08) LOBBY_VSTUB(09) LOBBY_VSTUB(10) LOBBY_VSTUB(12)
LOBBY_VSTUB(13) LOBBY_VSTUB(14) void CLobbyClient::GetNumPlayersInLobby() {} LOBBY_VSTUB(18)
LOBBY_VSTUB(19) LOBBY_VSTUB(20) LOBBY_VSTUB(21) LOBBY_VSTUB(22) LOBBY_VSTUB(23) LOBBY_VSTUB(24)
LOBBY_VSTUB(25) LOBBY_VSTUB(26) LOBBY_VSTUB(27) LOBBY_VSTUB(28) LOBBY_VSTUB(29) LOBBY_VSTUB(31)
LOBBY_VSTUB(32) LOBBY_VSTUB(33) LOBBY_VSTUB(34) LOBBY_VSTUB(35) LOBBY_VSTUB(36) LOBBY_VSTUB(37)
LOBBY_VSTUB(38) LOBBY_VSTUB(39) LOBBY_VSTUB(40)
int  CLobbyClient::GetPlayerInLobby(int, PlayerListCb, void *) { ASM_OPAQUE(); return 0; }   // slot 17 has a real signature (0x1BB4B0)
int  CLobbyClient::ForAllGames(int, int, int, LobbyGameListCb, void *) { ASM_OPAQUE(); return 0; }   // slot 15 (0x1BB040)
int  CLobbyClient::GetLobbyStatus() { ASM_OPAQUE(); return 0; }
bool CLobbyClient::IsGameOwner() { ASM_OPAQUE(); return false; }

#endif
