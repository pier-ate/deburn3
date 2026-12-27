// Harness driver for src/world/distancepath.cpp.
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

// ---- the driver of world_012.cpp until q2x (tools/filemerge.py) ----
struct CWorldItem
{
    char          m_pad[0x10];
    float         m_10;
    char          m_pad14[0x30 - 0x14];
    float         m_30;
    char          m_pad34[0x46 - 0x34];
    char          m_46;
};

CDistancePath g_path;
CWorldItem    g_item;

extern "C" __declspec(dllexport) void HarnessEntry_world_012(CDistancePath *path, CWorldItem *item, int n, CWorldItem *other)
{
    // 0x19BFAA: a = (float)int, b = item+0x30 pushed, result clamped at 0.
    float d = path->DistanceBetween((float)n, item->m_30);
    if (d < 0.0f)
        d = 0.0f;
    if (item->m_46 == 2)
        item->m_10 = d;
    // 0x1A0BD9: a from another item.
    g_out[0] = path->DistanceBetween(other->m_30, item->m_30);
}
