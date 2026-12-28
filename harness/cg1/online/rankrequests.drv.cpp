// Harness driver for src/cg1/online/rankrequests.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include <string.h>
#include "cg1/online/lobbystubs.h"

#define g_lobby g_lobbyClient
int g_sink;
const int g_boards[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };   // 0x3EB0A8

// 0x6FB45 (`mov esi, 0x57BCFC; call`) and the lobby's own shutdown slot 0x1B9740 (this from ECX).
extern "C" __declspec(dllexport) void HarnessClose()
{
    g_lobby.CloseRankQuery();
}
class CLobbyShutdown : public CLobbyClient { public: void Shutdown(); };
static int *volatile g_handle;
void CLobbyShutdown::Shutdown()
{
    CloseRankQuery();
    if (*g_handle) { g_lib(*g_handle); *g_handle = 0; }
}
typedef void (CLobbyShutdown::*ShutdownFn)();
PIN_METHOD(CLobbyShutdown, Shutdown, ShutdownFn);

// 0xB0AC0: the leaderboard screen's requests; board index in BL.
extern "C" __declspec(dllexport) int HarnessRequests(char board, int a, int around)
{
    int r = g_lobby.RequestRankAroundSelf(0, g_boards[board], a, -1);
    if (r == 1) return 1;
    r = g_lobby.RequestRankUsers(2, g_boards[board], a, 0, &r, board);
    if (r == 1) return 2;
    r = g_lobby.RequestRankRange(1, g_boards[board], a, 0, -1);
    if (r == 1) return 3;
    g_sink += a;
    return g_lobby.RequestRankSelf(0, g_boards[board], around);
}
