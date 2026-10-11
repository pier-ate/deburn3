// Harness driver for src/cg1/online/online_010.cpp.
#include "cg1/spheretree.h"

static int (*volatile g_pick)();
volatile int g_sink;

// math_001 0x1B0650 (outer=EAX, inner=ECX), a leaf.
int SphereClassify(const CVec4 &inner, const CVec4 &outer)
{
    float d = LengthSq(Vec4Sub(inner, outer));
    float s = inner.w + outer.w;
    if (d > s * s)
        return 0;
    float t = outer.w - inner.w;
    if (t < 0.0f || t * t <= d)
        return 1;
    return 2;
}

CPackedTable *g_table;
CPool g_pool;
char g_memory[0x1000];

// 0x14733 (table in EAX); 0x1C188E etc. (pool in ESI, size in EBX, align in EAX, three pushes).
extern "C" __declspec(dllexport) void HarnessPool(int size, int count, const void *init)
{
    g_pick();
    g_table->Fixup();
    CPool *pool = &g_pool;
    int align = g_pick();
    pool->Init(align, size, count, init, g_memory);
    pool->RebuildFreeList();
}

// 0x163EC5 (tree in ECX) and 0x1650B0 (tree in EBX).
extern "C" __declspec(dllexport) int HarnessTree(CSphereTree *tree)
{
    if (!tree->Init())
        return 0;
    g_pick();
    tree->Update();
    return 1;
}
