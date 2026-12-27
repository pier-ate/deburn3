// Harness driver for src/net/netmsgvoicestate.cpp. this in EAX (obj + 0xC58), state in DL, chosen by a
// switch over the voice status (0x9FBAF).
#include "net/netmsg.h"

struct CNetMsgVoiceState : CNetMsgHeader
{
    unsigned char state;
    void Post(unsigned char st);
};

struct CPlayerStandIn
{
    char              pad[0xc58];
    CNetMsgVoiceState voice;    // +0xC58
};

int            g_netClock;
CPlayerStandIn g_players[4];
int            g_status[4];
bool           g_sent;

extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    for (int i = 0; i < n; i++) {
        unsigned char st;
        switch (g_status[i]) {
        case 0: st = 0; break;
        case 1: st = 4; break;
        case 2: st = 1; break;
        case 3: st = 2; break;
        default: continue;
        }
        g_players[i].voice.Post(st);
        g_sent = true;
    }
}
