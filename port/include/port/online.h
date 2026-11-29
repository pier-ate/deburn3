// PC port: online play's host side (docs/research/pc-port-online.md "Client side (on1)").
//
// The game's own netcode and the decompiled EA online SDK (src/eaonline/) run unchanged; port/online/ supplies the
// Xbox layers under them: the XNet / XOnline imports on host sockets (xonline.cpp), the EA SDK functions not
// decompiled yet (eagaps.cpp), and the lobby protocol's version tag (port/src/eaonline/lobbyapi.cpp).
#pragma once

#include <stdint.h>

// The online settings: deburn3.ini [online], each with an environment override.
//   server = host:port    $B3_LOBBY          the lobby server (no default: empty = no network, XBOX LIVE lists no
//                                            account, as the original with no cable)
//   name = gamertag       $B3_ONLINE_NAME    an override of the signed-in name (no accounts; 15 characters at most).
//                                            Empty (the default): the profile's name (on5, PortOnlineName)
//   port_offset = N       $B3_ONLINE_PORTOFS added to the game's UDP ports (1000; default 40000 -> 41000)
//   nat = auto|off|relay  $B3_ONLINE_NAT     NAT traversal of the race traffic with libjuice (on6; default auto)
struct PortOnlineConfig {
    bool enabled;            // a server is configured and its address resolved
    char host[128];          // as configured
    uint32_t serverIp;       // IPv4, host order
    int serverPort;          // TCP port of the server (its redirector; default 21810 = the game's own 0x5532)
    char name[16];           // the gamertag override ("" = the profile's name)
    int portOffset;          // added to every UDP port the game binds / sends to
    uint32_t localIp;        // IPv4 host order of the interface that reaches the server (127.0.0.1 for a local one)
    // on6: `nat = auto|off|relay` ($B3_ONLINE_NAT): NAT traversal of the race datagrams (port/online/nat.cpp).
    // 1 auto (default): ICE per peer, the plain socket until it connects; 0 off: on5's plain sockets only;
    // 2 relay: relay candidates only and no plain path (tests: the race must pass through the server's TURN relay)
    int nat;
};

const PortOnlineConfig &PortOnlineGet();

// on5 (pc-port-online.md "The online name (on5)"): the gamertag the XBOX LIVE flow lists and signs in with: the
// override above, else the name of the profile the player started with (g_playerNames[0] 0x4CFAD4, UTF-16, up to 8
// characters; default "BURNOUT") in the gamertag character set (letters, digits, spaces; accented Latin letters
// folded to their base letter), "BURNOUT" when nothing is left.
const char *PortOnlineName();
// The name the lobby server signed us in as (its 'auth' reply's NAME: the server appends a number to a name that is
// already signed in, "BURNOUT" -> "BURNOUT2"); "" before the sign-in. Set by port/src/eaonline/lobbyapi.cpp.
const char *PortOnlineLobbyName();
void PortOnlineSetLobbyName(const char *name);

// The lobby protocol's version tag (pc-port-online.md "Version tag"): `DEBURN=<id>` in the client's VERS record
// (the '@dir' and 'auth' records), and the server's '@dir' reply must carry the same field.
#define PORT_LOBBY_TAG "DEBURN"
#define PORT_LOBBY_PROTOCOL "1"

// The game's UDP socket calls (CXNetLink, port/src/cg1/online/C_vt_003AC7CC.cpp): the port offset applied to the
// ports. Same arguments and results as the host's bind / sendto / recvfrom.
//
// Peer ports (on3, pc-port-online.md "Peer UDP ports (on3)"): the game addresses every peer on its race port 1000.
// Each deburn3 sends its own wire port (1000 + its offset) to the lobby server as `DBUDP` in its VERS record; the
// server hands each player's port out next to its address (`DBUDPn` beside `ADDRn` in the game records). The lobby
// client (port/src/eaonline/lobbyapi.cpp) registers every other player's address and port here, and PortNetSendTo
// sends a datagram for <address>:1000 to that player's own port; PortNetRecvFrom reports a registered player's
// datagrams as coming from port 1000. Unregistered addresses keep the local offset (on1's behaviour).
#define PORT_LOBBY_UDPFIELD "DBUDP"
// on5: the player's real address beside the virtual one the server puts in ADDRn / A (DBADDRn / DBADDR)
#define PORT_LOBBY_ADDRFIELD "DBADDR"
#define PORT_GAME_UDP_PORT 1000
extern "C" {
int PortNetBind(uintptr_t s, const void *addr, int len);
int PortNetSendTo(uintptr_t s, const char *buf, int len, int flags, const void *to, int tolen);
int PortNetRecvFrom(uintptr_t s, char *buf, int len, int flags, void *from, int *fromlen);
// the local wire port of the game's race socket (1000 + the offset)
int PortNetLocalPort(void);
// a peer's IPv4 as the game knows it (host order; since on5 a virtual address from the server), its real address
// (0 = the same) and its wire UDP port, from the lobby's records (port 0 = forget the address)
void PortNetSetPeer(uint32_t ipHost, uint32_t realIpHost, int udpPort, const char *name);
// on6: CXNetLink::RecvFrom's select on the race socket (port/src/cg1/online/C_vt_003AC7CC.cpp): also readable when
// a datagram that came over ICE is queued
int PortNetSelect(int n, void *readfds, void *writefds, void *exceptfds, const void *timeout);

// on6: NAT traversal (port/online/nat.cpp; pc-port-online.md "NAT traversal (on6)"). The lobby server's 'auth'
// reply carries DBNAT, the token of our NAT signalling connection (port/src/eaonline/lobbyapi.cpp).
#define PORT_LOBBY_NATFIELD "DBNAT"
void PortNatSignedIn(const char *token);
void PortNatPeer(uint32_t vipHost, const char *name);     // a remote player (its virtual address)
void PortNatForget(uint32_t vipHost);
// 1 = sent over the peer's ICE connection; 0 = not connected: use the plain socket; -1 = drop (nat = relay)
int PortNatSend(uint32_t vipHost, const char *buf, int len);
int PortNatPending(void);
// a datagram that came over ICE: its size and sender (virtual address), -1 = none
int PortNatRecv(char *buf, int len, uint32_t *vipHost);
}
