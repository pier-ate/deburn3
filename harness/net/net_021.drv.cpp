// Harness driver for src/net/net_021.cpp. Call sites:
// - HasHeadset: `mov eax,0x57392c; call; test al,al` (0x866B0, 0x866C5);
// - GetVoiceIcon: `mov esi,0x57392c; call; cmp eax,5; ja; jmp [table]` (0x9FBA5);
// - RemoveVoicePeer: `mov ecx,[edi+8]; push 0x57392c; call` (0x10247B), result ignored;
// - ConnectVoicePeer: edx=[esi+8], edi=esi+0x14, ebx=session+0xFAC (0xFD993), result ignored.
#include "net/netvoice.h"
#include "net/voip_standins.h"

CNetComms g_netComms;

struct CNetPlayerStandIn
{
    int  pad[2];
    int  id;                    // +0x08
    int  pad2[2];
    char addr[16];              // +0x14
};

struct CSessionStandIn
{
    char      pad[0xfac];
    CNetComms comms;            // +0xFAC
};

unsigned char g_state;
bool          g_flag;
int           g_res;

void Leave(CNetPlayerStandIn *p)
{
    g_netComms.RemoveVoicePeer(p->id);
    g_res = 0x10;
}

void Join(CSessionStandIn *s, CNetPlayerStandIn *p)
{
    s->comms.ConnectVoicePeer(p->id, p->addr);
    g_res = 4;
}

#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry(CSessionStandIn *s, CNetPlayerStandIn *p, bool a)
{
    if (a) {
        if (!g_netComms.HasHeadset())
            g_res = 1;
    } else if (g_netComms.HasHeadset())
        g_res = 2;

    switch (g_netComms.GetVoiceIcon()) {
    case 0: g_state = 0; break;
    case 1: g_state = 4; break;
    case 2: g_state = 1; break;
    case 3: g_state = 2; break;
    case 4: g_state = 3; break;
    case 5: g_state = 5; break;
    }
    Leave(p);
    Join(s, p);
}
#pragma inline_depth()
