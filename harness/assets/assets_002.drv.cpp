// Harness driver for src/assets/assets_002.cpp: call sites shaped like the originals.
#include "assets/hull.h"

CHullVec g_axisNegY;  // g_axisNegX: defined in src/assets/assets_002.cpp (tools/datadefs.py)  // g_axisNegZ: defined in src/assets/assets_002.cpp (tools/datadefs.py)  // g_axisPosX: defined in src/assets/assets_002.cpp (tools/datadefs.py)  // g_axisPosY: defined in src/assets/assets_002.cpp (tools/datadefs.py)  // g_axisPosZ: defined in src/assets/assets_002.cpp (tools/datadefs.py)

struct CBoxEntity
{
    char     pad[0x10];
    CHull    hull;
    char     pad2[0x40 - 0x10 - sizeof(CHull)];
    CHullVec mn, mx;
};

// 0x106a94: the caller points the hull at its own buffers, then mov eax,hull; call
extern "C" __declspec(dllexport) void HarnessEntry(CBoxEntity *e, char *buf)
{
    e->hull.verts = (CHullVec *)buf;
    e->hull.edges = (CHullEdge *)(buf + 0x180);
    e->hull.f10 = buf + 0x1a4;
    e->hull.MakeBox(e->mn, e->mx);
    e->mn.x = 0.0f;
}
