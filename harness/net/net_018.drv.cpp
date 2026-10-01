// Harness driver for src/net/net_018.cpp. The float is pushed (`mov edx,[esp+x]; push edx`),
// the result read from XMM0, and the caller pops the argument.
#include "core/maths.h"

float g_in[2], g_out[2];

#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry()
{
    float a = ACosDeg(g_in[0]);
    if (g_in[1] > 0.0f)
        a = a * 2.0f;
    g_out[0] = a;
    g_out[1] = ACosDeg(g_in[1] * g_out[1]);
}
#pragma inline_depth()
