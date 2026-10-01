// Harness driver for src/net/net_017.cpp.
// - NetAllPlayersFinished: `call; test al,al` (0x6A921 and nine more).
// - CRecentPlayers::Add: this=ESI (session+0x9970), name=EDI (0xFD5F4), no result.
#include <string.h>
#include "common/pin.h"
#include "net/netsession_min.h"

struct CRecentPlayers
{
    char          names[10][16];
    unsigned char count;
    void Add(const char *name);
};
bool NetAllPlayersFinished();

static int  CrtSink(const char *p) { return *p; }
static int (*volatile g_crt)(const char *) = CrtSink;
extern "C" int __cdecl _stricmp(const char *a, const char *b) { return g_crt(a) - g_crt(b); }
extern "C" char *__cdecl strncpy(char *d, const char *s, size_t n) { g_crt(s); return d + n; }
PIN_FUNC(_stricmp);
PIN_FUNC(strncpy);

#define V(n) void CLobbyClient::Vfn##n() {}
V(00) V(01) V(02) V(03) V(04) V(05) V(06) V(07) V(08) V(09) V(10) V(11) V(12) V(13) V(14)
V(15) V(16) V(17) V(18) V(19) V(20) V(21) V(22) V(23) V(24) V(25) V(26) V(27) V(28) V(29)
int CLobbyClient::GetHostPlayerId() { return 3; }

CNetSession    g_netSession;
CRecentPlayers g_recent[2];
int            g_state;

struct CMsg { char pad[0x14]; char name[16]; };

extern "C" __declspec(dllexport) void HarnessEntry(CMsg *m, int i)
{
    if (NetAllPlayersFinished())
        g_state = 3;
    g_recent[i].Add(m->name);
    if (!NetAllPlayersFinished())
        g_state = 4;
}
