// Harness driver for src/net/netmsgblocks.cpp. Shaped like the receive handler 0xFE2C0: find the
// sender's player object, then tail-call with this=EAX, outA=EDX (player+0x580), outB=ECX
// (player+0x5A0).
#include "net/netmsg.h"

struct CNetMsgNATData : CNetMsgHeader
{
    int ids[8];
    int states[8];
    bool Receive(int *outA, int *outB);
};

struct CPlayerStandIn
{
    char pad[8];
    int  id;                    // +0x08
    char pad2[0x580 - 0xc];
    int  a[8];                  // +0x580
    int  b[8];                  // +0x5A0
};

struct CSessionStandIn
{
    char            pad[8];
    CPlayerStandIn *players[8]; // +0x08
    int             numPlayers; // +0x28
    char            pad2[0x78 - 0x2c];
    int             localId;    // +0x78
};

struct CMsgEnvelope
{
    int pad;
    int sender;                 // +0x04
};

extern "C" __declspec(dllexport) bool HarnessEntry(CMsgEnvelope *env, CNetMsgNATData *msg, CSessionStandIn *s)
{
    if (env->sender != s->localId) {
        for (int i = 0; i < s->numPlayers; i++) {
            CPlayerStandIn *p = s->players[i];
            if (p && p->id == env->sender) {
                if (!s->players[i])
                    return false;
                return msg->Receive(s->players[i]->a, s->players[i]->b);
            }
        }
    }
    return false;
}
