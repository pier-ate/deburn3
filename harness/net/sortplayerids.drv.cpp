// Harness driver for src/net/sortplayerids.cpp. SortPlayerIds: `mov esi,0x572980; call` (0x1AA38).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include <stdlib.h>
#include "common/pin.h"
#include "net/netsession_min.h"

#include "lobby_vstubs.h"
int CLobbyClient::GetHostPlayerId() { ASM_OPAQUE(); return 3; }

static int  CrtSink(const void *p) { return *(const int *)p; }
static int (*volatile g_crt)(const void *) = CrtSink;
extern "C" void __cdecl qsort(void *b, size_t n, size_t w, int (__cdecl *cmp)(const void *, const void *))
{
    if (n > 1)
        g_crt(b), cmp(b, (char *)b + w);
}
PIN_FUNC(qsort);

CNetSession g_netSession;
int         g_cars;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    for (int i = 0; i < g_cars; i++)
        g_netSession.m_players[i] = 0;
    g_netSession.SortPlayerIds();
}
