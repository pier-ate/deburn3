// Harness driver for src/cg1/online/lobbyservices.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include <string.h>
#include "cg1/online/lobbystubs.h"

char  *g_lobbyRecord;
void *(*g_onlineAlloc)(int size, int flags);
void  (*g_onlineFree)(void *mem);
int g_sink;
struct CFeedbackScreen { char m_pad[0x44]; unsigned short m_reason; char m_pad2[6]; const char *m_persona; };

// 0x97EE0: `mov ecx, [esi + 0x4C]; movzx eax, word [esi + 0x44]; push ecx; push 0x57BCFC; call`.
extern "C" __declspec(dllexport) void HarnessReport(CFeedbackScreen *screen)
{
    g_lobbyClient.ReportPlayer(screen->m_persona, screen->m_reason);
    g_sink++;
}

// 0x8F580 / 0xA5890: `mov esi, 0x57BCFC; call`.
extern "C" __declspec(dllexport) int HarnessWeb(int *out)
{
    int n = g_lobbyClient.ReceiveWebText();
    if (n < 0) {
        g_lobbyClient.FreeWebText();
        return -1;
    }
    *out = n;
    g_lobbyClient.FreeWebText();
    return 0;
}

// 0x9EE60 / 0xA07F0.
extern "C" __declspec(dllexport) int HarnessLock(int lock)
{
    if (lock)
        return g_lobbyClient.LockGame();
    return g_lobbyClient.UnlockGame() + 1;
}

// 0xFD889: `mov ebx, eax; call` (edi = the client); the result goes to 0x2147A0.
extern "C" __declspec(dllexport) void *HarnessFind(int id)
{
    void *r = g_lobbyClient.GetMachineAddress(id);
    g_sink += id;
    return r;
}
