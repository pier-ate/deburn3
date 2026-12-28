// Harness driver for src/net/snapshothandlers.cpp (with the real src/net/netmsgblocks.cpp as Receive).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "net/netsession_min.h"
#include "common/pin.h"                // ASM_OPAQUE (esc41, R6d)
#include "lobby_vstubs.h"
#include "frontend/fefade.h"
CFeFade g_feFade;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_feFade };
int CLobbyClient::GetHostPlayerId() { ASM_OPAQUE(); return 3; }

struct CNetMsgNATData : CNetMsgHeader
{
    int ids[8];
    int states[8];
    bool Receive(int *outA, int *outB);
};

struct CNetMsgPeers : CNetMsgHeader { SPeerList list; };
void HandleStartCountdown(CNetMsgPeers *msg, int unused, CNetSession *session);
void (*volatile g_peerHandler)(CNetMsgPeers *, int, CNetSession *) = HandleStartCountdown;
void HandleHello(CNetMsgHeader *msg, int unused, CNetSession *session);
void NATDataMessageArrivedCallback(CNetMsgNATData *msg, int unused, CNetSession *session);
void HandleStamp(int unused, CNetMsgHeader *msg, CNetSession *session);

struct CNetMsgData : CNetMsgHeader { int size; int offset; char data[1]; bool Receive(void *out); };
void HandleSnapBlock(CNetMsgData *msg, int unused, CNetSession *session);
void HandleMark(int unused, CNetMsgHeader *msg, CNetSession *session);

CNetSession g_netSession;
int g_netClock;

// Handlers are registered as callbacks (address taken: cdecl, stack arguments).
void (*volatile g_handlers[])(CNetMsgHeader *, int, CNetSession *) = {
    HandleHello, (void (*)(CNetMsgHeader *, int, CNetSession *))NATDataMessageArrivedCallback,
};

void (*volatile g_stampHandler)(int, CNetMsgHeader *, CNetSession *) = HandleStamp;
void (*volatile g_markHandler)(int, CNetMsgHeader *, CNetSession *) = HandleMark;
struct CNetMsgJoin;
void HandlePlayerResult(CNetMsgJoin *msg, int unused, CNetSession *session);
void (*volatile g_joinHandler)(CNetMsgJoin *, int, CNetSession *) = HandlePlayerResult;
void (*volatile g_snapHandler)(CNetMsgData *, int, CNetSession *) = HandleSnapBlock;

extern "C" __declspec(dllexport) void HarnessEntry(CNetMsgNATData *m, CNetSession *s)
{
    g_handlers[0](m, 0, s);
    g_peerHandler((CNetMsgPeers *)m, 0, s);
}
