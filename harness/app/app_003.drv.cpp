// Harness driver for src/app/app_003.cpp: call sites shaped like the originals.
#include "game/input.h"

volatile float g_timeNow;                       // 0x004AE200 (timer TU)

struct CPlayerSlot { char pad0[0x28930]; CPad *pad; char pad2[0x2894c - 0x28934]; float active; };
struct CCarInput
{
    char  pad[0x1404];
    float brake;                        // +0x1404
    float steer;                        // +0x1408
    char  pad2[0x1414 - 0x140c];
    float accel;                        // +0x1414
};
struct CCarCtrl { char pad[0x2470]; CPad **pads; };

CPlayerSlot g_slot;
CPad        g_pads[4];
CCarInput   g_car;
volatile int g_sink;
void NullFunction();
void (*volatile g_nullFn)() = NullFunction;

extern "C" __declspec(dllexport) void HarnessEntry(CCarCtrl *ctrl, int i)
{
    // 0x16b21: mov eax,[ebp+0x28930]; call; test al,al
    if (g_slot.pad->AnyButton())
        g_slot.active = g_timeNow;
    for (int n = 0; n < 4; n++)                      // 0x18184 loop over the pads
        if (g_pads[n].AnyButton())
            g_pads[n].lastActive = g_timeNow;

    // 0x82dc8: push 1; call; test al,al
    if (g_pads[i].Button12(true))
        g_sink = 4;

    // 0x117fe7: player car reads its pad
    CPad *pad = *ctrl->pads;
    g_car.accel = pad->Accelerate();
    g_car.brake = pad->Brake();
    g_car.steer = pad->SteerX();
    g_nullFn();
}
