// deburn3 web build: what port/online/nat.cpp provides natively (NAT traversal through libjuice), as "no peer
// connection". Browsers have no UDP, so online play is out of the web build's scope (docs/research/pc-port-web.md);
// the game's sockets fail (port/web/platform/winsock.cpp) and XBOX LIVE finds no network.
#include <port/online.h>

extern "C" {
void PortNatSignedIn(const char *) {}
void PortNatPeer(uint32_t, const char *) {}
void PortNatForget(uint32_t) {}
int PortNatSend(uint32_t, const char *, int) { return 0; }
int PortNatPending(void) { return 0; }
int PortNatRecv(char *, int, uint32_t *) { return -1; }
}
