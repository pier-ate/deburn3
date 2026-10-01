// Harness driver for src/net/net_022.cpp (link with src/net/net_021.cpp: CycleVoiceMode inlines
// HasHeadset). CycleVoiceMode: `mov eax,0x57392c; call` (0xA0A93) or `mov eax,edi; call`
// (0x9FB34). SetVoiceMode is only called from CycleVoiceMode (this=ESI, mode=EDI, DL=0).
#include "net/netvoice.h"
#include "net/voip_standins.h"

CNetComms g_netComms;
int       g_out;

extern "C" __declspec(dllexport) void HarnessEntry(CNetComms *c, int i)
{
    if (i)
        g_out = c->CycleVoiceMode();
    g_netComms.CycleVoiceMode();
    g_out++;
}
