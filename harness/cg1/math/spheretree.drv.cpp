// Harness driver for src/cg1/math/spheretree.cpp.
#include "cg1/spheretree.h"
#include "cg1/twod.h"
#include "common/conv.h"
#include "common/pin.h"

static int (*volatile g_pick)();
extern volatile int g_sink;

// math/intersection 0x1B0650 (outer=EAX, inner=ECX), a leaf.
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
// esc156: the game's four Init sites all pass EAX = 0x10 and a constant EBX (0x50 at 0x1C188E, 0x40 at
// 0x1C66AB, 0x3B0 at 0x1C9B6A, 0x198 at 0x1CBE32), count/init/memory vary: two driver sites like them.
static __declspec(noinline) void PoolSiteA(CPool *pool, int count, const void *init, void *mem)
{
    pool->Init(0x10, 0x50, count, init, mem);   // 0x1C188E: push ebp; push [esi+0x14]; push ecx
}
static __declspec(noinline) void PoolSiteB(CPool *pool, int count, void *mem)
{
    pool->Init(0x10, 0x198, count, 0, mem);     // 0x1CBE32: push eax; push 0; push edi
}
extern "C" __declspec(dllexport) void HarnessPool(int size, int count, const void *init)
{
    g_pick();
    g_table->Fixup();
    CPool *pool = &g_pool;
    PoolSiteA(pool, count, init, g_memory);
    PoolSiteB(pool, size, g_memory);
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

// ---- the driver of from spherequery.cpp (tools/filemerge.py --move) ----
static void (*volatile g_hook)();
static volatile int g_sink;
static volatile int g_ret;

// 0x1B0820 (math/intersection): node=EAX, query=ESI, out buffer on the stack (caller-pop).
int SphereTest(SSphereNode *node, const CVec4 *query, SSphereHit *out)
{

    CONV_STACK(out);
    g_sink = (int)node;
    g_hook();
    g_sink = (int)query;
    g_hook();
    out->a.x = query->x;
    return g_ret + (int)query;
}

CSphereQueryTree g_tree;
C2DTexture *g_2dBoundTexture;
void *volatile harness_escape[] = { &g_2dBoundTexture };

extern "C" __declspec(dllexport) void HarnessEntry_render2d_001_1BF590(int which, CSphereQueryTree *tree, SSphereNode *node, const CVec4 *query,
                                                   SphereQueryFn fn, void *ctx)
{
    switch (which) {
    case 0: tree->RemoveChild(node); break;
    case 1: tree->Query(query, fn, ctx); break;
    case 2: Reset2DRenderState(); break;
    }
}
