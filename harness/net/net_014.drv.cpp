// Harness driver for src/net/net_014.cpp.
#include "common/pin.h"
#include "net/netsession_min.h"
#include "lobby_vstubs.h"
int CLobbyClient::GetHostPlayerId() { return 3; }

int LobbyEventTextId(int kind);
int LobbyErrorTextId(int code);
bool IsReliableMsgType(int type);

CNetSession g_netSession;
int g_netClock;
volatile int g_sink;
static void (*volatile g_fp)();
// 0xFD660 (this=ESI): clobbers like the real one.
bool CNetSession::IsGameOwner() { g_fp(); g_sink = (int)this; g_fp(); g_sink += (int)this; return g_sink != 0; }

bool (*volatile g_rel)(int) = IsReliableMsgType;

void CNetPlayer::Func_1002F0() { g_fp(); g_sink = id; g_fp(); g_sink += id; }   // this=ESI
void CNetSession::Func_1B8750() { g_sink = (int)this; g_fp(); }                 // this=EAX
 __declspec(dllexport) void HarnessEntry(int k)
{
    if (g_netSession.IsClockStable())
        g_sink++;
    g_netSession.ResetSlots();
    g_netSession.Func_FE5C0();
    g_netSession.Func_FE4D0(k != 0);
    g_sink += (int)g_netSession.FindSlot(k);
    g_sink += LobbyEventTextId(k);
    g_sink += LobbyErrorTextId(k);
}
