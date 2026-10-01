// Harness driver for src/core/random.cpp. this in EAX; the ST0 result feeds x87 multiplies at
// the call sites (0x10CFAE, 0x1217CF).
#include "core/random.h"

float   g_k1 = 1.2f, g_k2 = 0.6f;
CRandom g_rng[2];
float   g_out[4];

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    g_out[0] = g_rng[i].Float() * g_k1;
    g_out[1] = g_rng[1].Float() * 1.2f;
    g_out[2] = g_out[2] - g_rng[0].Float() * g_k2;
}
