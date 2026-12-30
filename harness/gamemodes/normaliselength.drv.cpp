// Harness driver for src/gamemodes/normaliselength.cpp (CVec4::NormaliseLength; inline_depth(0)
// keeps the calls out of line, as in harness/core/vec4.drv.cpp).
#include "core/consts/unitscale.h"        // the 1.0f: the game's copy comes from a file that has this header (row 53, 0x386194)
#include "core/vec4.h"

CVec4 g_vec[3];
float g_len[3];
float g_cap;

#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry()
{
    // 0xFF27D: three normalises in a row, each length stored.
    g_len[0] = g_vec[0].NormaliseLength();
    g_len[1] = g_vec[1].NormaliseLength();
    float l = g_vec[2].NormaliseLength();
    if (l > g_cap)
        l = g_cap;
    g_len[2] = l;
}
#pragma inline_depth()
