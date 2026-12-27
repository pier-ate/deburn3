// Harness driver for src/net/recentplayers.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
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

#include "lobby_vstubs.h"
int CLobbyClient::GetHostPlayerId() { ASM_OPAQUE(); return 3; }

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
