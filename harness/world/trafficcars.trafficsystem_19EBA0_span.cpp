#if 0   // superseded: StepLaneSpan (0x1A3470) is now defined in src/world/trafficsystem.cpp
// Stand-in for 0x1A3470 (StepLaneSpan, not decompiled): span in EAX, four stack arguments (ret 0x10).
#include "world/trafficsystem.h"
#include "world/trafficnode.h"
#include "core/conv.h"

static void (*volatile g_fpSpan)();
static volatile int g_spanSink;

struct CLaneSpan;
struct CTrafficWorldView;
void __stdcall StepLaneSpan(const CLaneSpan *span, CTrafficWorldView *world, int a, int b, int racer)
{
    CONV_STACK(world); CONV_STACK(a); CONV_STACK(b); CONV_STACK(racer);
    g_spanSink = (int)span;
    g_fpSpan();
    g_spanSink = (int)world + a + b + racer;
}

#endif
