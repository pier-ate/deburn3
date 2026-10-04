// Harness driver for src/cg1/online/online_005.cpp.
#include <string.h>
#include "cg1/online/lobbystubs.h"

char        *g_lobbyRecord;
// g_rankWhen: defined in src/cg1/online/online_005.cpp (tools/datadefs.py)
char         g_rankAuth[0x20];
// g_rankNumPlayers: defined in src/cg1/online/online_005.cpp (tools/datadefs.py)
SRankPlayer  g_rankPlayers[8];
int g_sink;
// The lobby state block (0x49F548-0x49FA00) is passed around by address in the lobby client's file.
void *volatile g_lobbyStateAddr[] = { &g_rankWhen, g_rankAuth, &g_rankNumPlayers, g_rankPlayers, &g_lobbyRecord };
static int (*volatile g_pick)();

// 0xB1A70: the results screen: find our entry, then read fields (entry in ESI from EBP).
extern "C" __declspec(dllexport) int HarnessResults(char mode)
{
    char buf[0x20];
    int own = g_lobbyClient.FindOwnRankEntry();
    if (own == -1)
        return 0;
    int other = g_lobbyClient.FindOwnRankEntry();
    g_sink += other;
    int r;
    if (mode == 8)
        r = g_lobbyClient.GetRankField(6, own, buf, sizeof(buf));
    else
        r = g_lobbyClient.GetRankField(4, own, buf, sizeof(buf));
    return r + buf[0] + own;
}

// 0xB4B10: `push 0x47E; push esi; mov edi, ebp; mov ebx, 0x57BCFC; call`.
extern "C" __declspec(dllexport) int HarnessSubmit(char *record, const char *results)
{
    g_pick();
    int r = g_lobbyClient.SubmitRanking(record, results, 0x47e);
    g_sink += *record;
    return r;
}

// 0xA4900 / 0xA71E0: `mov esi, 0x57BCFC; call`.
extern "C" __declspec(dllexport) int HarnessLeave()
{
    if (g_pick())
        return g_lobbyClient.LeaveGame();
    return g_lobbyClient.MoveToLobby() + 1;
}
