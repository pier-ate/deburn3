// Harness driver for src/net/net_016.cpp.
#include "common/pin.h"
#include "net/netsession_min.h"

CNetSession g_netSession;               // 0x00572980
void *volatile harness_escape = &g_netSession;

bool FewerThanHalfFlagged(void *ctx, int id);

// 0x1BB6B0: standard thiscall (ret 0x18); pinned, clobbers through a call.
static void (*volatile g_fp)();
volatile int g_lobbySink;
void CLobbyClient::QueryPlayers(int a, int id, int b, int max, PlayerCallback cb, void *ctx)
{
    g_fp();
    g_lobbySink = cb(ctx, a, id, b, max, 0);
}
typedef void (CLobbyClient::*PFN_Query)(int, int, int, int, CLobbyClient::PlayerCallback, void *);
PIN_METHOD(CLobbyClient, QueryPlayers, PFN_Query);

void CLobbyClient::Vfn00() {} void CLobbyClient::Vfn01() {} void CLobbyClient::Vfn02() {}
void CLobbyClient::Vfn03() {} void CLobbyClient::Vfn04() {} void CLobbyClient::Vfn05() {}
void CLobbyClient::Vfn06() {} void CLobbyClient::Vfn07() {} void CLobbyClient::Vfn08() {}
void CLobbyClient::Vfn09() {} void CLobbyClient::Vfn10() {} void CLobbyClient::Vfn11() {}
void CLobbyClient::Vfn12() {} void CLobbyClient::Vfn13() {} void CLobbyClient::Vfn14() {}
void CLobbyClient::Vfn15() {} void CLobbyClient::Vfn16() {} void CLobbyClient::Vfn17() {}
void CLobbyClient::Vfn18() {} void CLobbyClient::Vfn19() {} void CLobbyClient::Vfn20() {}
void CLobbyClient::Vfn21() {} void CLobbyClient::Vfn22() {} void CLobbyClient::Vfn23() {}
void CLobbyClient::Vfn24() {} void CLobbyClient::Vfn25() {} void CLobbyClient::Vfn26() {}
void CLobbyClient::Vfn27() {} void CLobbyClient::Vfn28() {} void CLobbyClient::Vfn29() {}
int  CLobbyClient::GetHostPlayerId() { return 0; }

int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    // 0x9F29B: or edx,-1; mov ecx,0x572980; call; test al,al
    if (FewerThanHalfFlagged(&g_netSession, -1))
        g_sink++;
}
