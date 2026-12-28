// Harness driver for src/net/netmsggamemodestatus.cpp. this in EAX (car + 0x1640), event in DL.
#include "net/netmsg.h"

struct CNetMsgGameModeStatus : CNetMsgHeader
{
    unsigned char status;
    void Post(unsigned char ev);
};

struct CCarStandIn
{
    char            pad[0x1640];
    CNetMsgGameModeStatus msg;        // +0x1640
};

int          g_netClock;
CCarStandIn *g_cars[8];         // 0x00572988
int          g_numCars;         // 0x005729A8

extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    // mov eax,[esi*4+0x572988]; test; je; add eax,0x1640; mov dl,8; call
    for (int i = 0; i < n; i++)
        if (g_cars[i])
            g_cars[i]->msg.Post(8);
    for (int i = 0; i < g_numCars; i++)
        if (g_cars[i])
            g_cars[i]->msg.Post(0x10);
}
