// Harness driver for src/net/votecount.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
// (q28x: the lobby's other slots are never called here)
#include "common/pin.h"
#include "net/netsession_min.h"

CNetSession g_netSession;               // 0x00572980
void *volatile harness_escape = &g_netSession;

bool FewerThanHalfFlagged(void *ctx, int id);

// 0x1BB6B0: standard thiscall (ret 0x18); pinned, clobbers through a call.
static void (*volatile g_fp)();
volatile int g_lobbySink;
void CLobbyClient::ForAllPlayers(int a, int id, int b, int max, PlayerCallback cb, void *ctx)
{
    g_fp();
    g_lobbySink = cb(ctx, a, id, b, max, 0);
}
typedef void (CLobbyClient::*PFN_Query)(int, int, int, int, CLobbyClient::PlayerCallback, void *);
PIN_METHOD(CLobbyClient, ForAllPlayers, PFN_Query);

#include "lobby_vstubs.h"
int  CLobbyClient::GetHostPlayerId() { ASM_OPAQUE(); return 0; }

int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    // 0x9F29B: or edx,-1; mov ecx,0x572980; call; test al,al
    if (FewerThanHalfFlagged(&g_netSession, -1))
        g_sink++;
}
