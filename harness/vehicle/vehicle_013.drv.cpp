// Harness driver for src/vehicle/vehicle_013.cpp.
#include "vehicle/carcontrols.h"
#include "vehicle/netsnapshot.h"

int            g_sink;
unsigned char  g_byte;
CControlPacket g_packets[4];
CSnapshotBuffer g_snapshot;
void *volatile harness_escape[] = { &g_snapshot };
extern "C" __declspec(dllexport) void HarnessEntry(CCarControls *c, int k)
{
    c->PackFull(&g_packets[k], 0);      // 0x1187D5: push 0; lea esi,[esp+..]; call
    c->Pack(&g_packets[k + 1], 0);
    g_byte = c[1].Unpack(&g_packets[0]);    // 0x118823: mov ecx,edi; lea eax,[esp+..]
    g_byte = c[2].Receive(&g_snapshot, 0);  // 0x1180F2: push 0; push &g_snapshot; mov eax,ebx
}
