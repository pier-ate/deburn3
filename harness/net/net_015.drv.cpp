// Harness driver for src/net/net_015.cpp. SortPlayerIds: `mov esi,0x572980; call` (0x1AA38).
#include <stdlib.h>
#include "common/pin.h"
#include "net/netsession_min.h"

#define V(n) void CLobbyClient::Vfn##n() {}
V(00) V(01) V(02) V(03) V(04) V(05) V(06) V(07) V(08) V(09) V(10) V(11) V(12) V(13) V(14)
V(15) V(16) V(17) V(18) V(19) V(20) V(21) V(22) V(23) V(24) V(25) V(26) V(27) V(28) V(29)
int CLobbyClient::GetHostPlayerId() { return 3; }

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
