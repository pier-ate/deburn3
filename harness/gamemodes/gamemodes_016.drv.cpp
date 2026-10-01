// Harness driver for src/gamemodes/gamemodes_016.cpp.
#include "core/vec4.h"

float NormaliseLength(CVec4 &vec);

CVec4 g_vec[3];
float g_len[3];
float g_cap;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    // 0xFF27D: three normalises in a row, each length stored.
    g_len[0] = NormaliseLength(g_vec[0]);
    g_len[1] = NormaliseLength(g_vec[1]);
    float l = NormaliseLength(g_vec[2]);
    if (l > g_cap)
        l = g_cap;
    g_len[2] = l;
}
