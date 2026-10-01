// Harness driver for src/world/world_011.cpp.
#include "world/distancetable.h"

struct CPathUser { float m_00; float m_04; };

CDistancePath g_paths[8];
float         g_out[4];

extern "C" __declspec(dllexport) void HarnessEntry(CPathUser *user, int *ids, int k)
{
    // 0x1A5CD0: path = id == 0xFF ? 0 : &paths[id]; distance from user+4.
    int id = ids[k];
    CDistancePath *path = id == 0xFF ? 0 : &g_paths[id];
    float t = path->ParamAt(user->m_04);
    if (id != 0xFF)
        g_out[0] = t;
    g_out[1] = t;
}
