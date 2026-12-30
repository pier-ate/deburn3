// Harness driver for src/world/trafficjunction.cpp.
#include "common/pin.h"
#include "core/conv.h"
#include "world/trafficjunction.h"
#include "world/trafficnode.h"
#include "../../src/world/distancepath.cpp"     // CDistancePath::DistanceBetween (matching)


static void (*volatile g_fp)();
volatile int g_sink;
volatile float g_sinkF;

// 0x1A0B00 stand-in: path=EAX, offset=EDX, car=ESI (used twice after the call).
void UpdateLaneLink(CTrafficPath *path, int offset, CTrafficCar *car)
{
    g_sink = *(int *)path + offset;     // the real body reads through path (esc265, from ddc)
    g_fp();
    car->m_flags |= 4;
    car->exitSide = 0;
}

extern "C" __declspec(dllexport) void HarnessEntry(CTrafficJunction *j, int lane, bool flag, CTrafficCar **out)
{
    j->Update(flag, g_sinkF);
    // 0x19B8B8: xor esi,esi; mov eax,edi; call 0x19C250
    *out = j->FirstCar(0);
    // 0x19B8CF: push flag; push 0; mov eax,edi; call 0x19C2D0
    j->m_secondCrossingCar = j->NextCar(0, flag);
    // 0x19BD55: lane = 2 in EBX, flag in CL, junction pushed
    j->UpdateLane(2, flag);
    j->UpdateLane(3, flag);
    j->UpdateLane(lane, flag);
    // 0x19BAEB: mov eax,-1; mov ecx,edi; call 0x19C4A0
    if (JunctionAllClear(j, -1))
        j->m_secondCrossingCar = 1;
}
