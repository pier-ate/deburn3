// Harness driver for src/net/net_020.cpp.
// - CNetMsgData::Receive: this=EAX, out=EDX (0xFE1C3, `lea edx,[edi+ecx]`), bool result.
// - CNetComms::VoiceInit: this=ESI=0x57392C (0xA5553), result ignored.
#include "net/netmsg.h"
#include "net/netvoice.h"
#include "net/voip_standins.h"

struct CNetMsgData : CNetMsgHeader
{
    int  size;
    int  pad14;
    char data[1];
    bool Receive(void *out);
};

struct SActivePad { char pad; char unk; bool valid; };
SActivePad g_activePad;
CNetComms g_netComms;

struct CPlayerStandIn
{
    char pad[0x4fc];
    int  lastSeq;               // +0x4FC
};

char g_buf[0x400];
int  g_mode;

void Fe1e0(CNetMsgData *msg, CPlayerStandIn *p, int seq, int ofs)
{
    if (seq > p->lastSeq) {
        msg->Receive(g_buf + ofs + seq);
        p->lastSeq = seq;
    }
}

extern "C" __declspec(dllexport) void HarnessEntry(CNetMsgData *msg, CPlayerStandIn *p, int seq, int ofs)
{
    Fe1e0(msg, p, seq, ofs);
    if (g_mode == 1)
        g_netComms.VoiceInit();
    g_mode = 3;
}
