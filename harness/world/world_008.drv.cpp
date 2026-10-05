// Harness driver for src/world/world_008.cpp.
#include "common/pin.h"
#include "core/conv.h"
#include "world/trafficjunction.h"
#include "world/trafficnode.h"
#include "../../src/world/world_012.cpp"        // CDistancePath::DistanceBetween (matching)

CTrafficCar    g_trafficCars[254];      // 0x0063DCB0
CTrafficPath   g_trafficPaths[64];      // 0x0060EC2C
unsigned char *g_laneCars;              // 0x00649B7C
CLaneEntry     g_laneEntries[8];        // 0x00625BAC

static void (*volatile g_fp)();
volatile int g_sink;
volatile float g_sinkF;

// 0x1A0B00 stand-in: path=EAX, offset=EDX, car=ESI (used twice after the call).
void UpdateLaneLink(CPathLanes *path, int offset, CTrafficCar *car)
{
    g_sink = (int)path + offset;
    g_fp();
    car->m_flags |= 4;
    car->m_4C = 0;
}

// 0x19BF30 stand-in (this and lane on the stack, ret 8).
void CTrafficJunction::StepLane(int lane)
{
    CONV_STACK_THIS();
    CONV_STACK(lane);
    g_sink = lane + (int)m_queued[0];
    g_fp();
}

extern "C" __declspec(dllexport) void HarnessEntry(CTrafficJunction *j, int lane, bool flag, CTrafficCar **out)
{
    j->Update(flag, g_sinkF);
    // 0x19B8B8: xor esi,esi; mov eax,edi; call 0x19C250
    *out = j->FirstCar(0);
    // 0x19B8CF: push flag; push 0; mov eax,edi; call 0x19C2D0
    j->m_18 = j->NextCar(0, flag);
    // 0x19BD55: lane = 2 in EBX, flag in CL, junction pushed
    j->UpdateLane(2, flag);
    j->UpdateLane(3, flag);
    j->UpdateLane(lane, flag);
    // 0x19BAEB: mov eax,-1; mov ecx,edi; call 0x19C4A0
    if (JunctionAllClear(-1, j))
        j->m_18 = 1;
}
