// Shared stand-ins for the vehicle debug-display TUs (vehicle_006/007/008).
#ifndef HARNESS_VEHICLE_DEBUGDRAW_STANDINS_H
#define HARNESS_VEHICLE_DEBUGDRAW_STANDINS_H

#include "assets/skeldebug.h"
#include "common/conv.h"

static void (*volatile g_ddFp)();
static volatile int g_ddSink;
static int g_ddCount;

// 0x00014090: this=EDI (never written), colour on the stack, ret 4; clobbers EAX/ECX/EDX.
void CLine3D::Draw(const CColourF *colour)
{
    CONV_STACK(colour);
    g_ddSink = (int)colour;
    for (int k = g_ddCount; k < 3; k++)
        g_ddFp();
    a.x = b.y;
    g_ddFp();
    b.x = a.y;
}

#endif
