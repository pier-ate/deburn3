// Harness driver for src/world/world_012.cpp.
#include "world/distancetable.h"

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
float         g_out[4];

extern "C" __declspec(dllexport) void HarnessEntry(CDistancePath *path, CWorldItem *item, int n, CWorldItem *other)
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
