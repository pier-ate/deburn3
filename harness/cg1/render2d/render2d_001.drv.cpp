// Harness driver for src/cg1/render2d/render2d_001.cpp.
#include "cg1/spheretree.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_hook)();
static volatile int g_sink;
static volatile int g_ret;

// 0x1B0820 (math_001): node=EAX, query=ESI, out buffer on the stack (caller-pop).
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

extern "C" __declspec(dllexport) void HarnessEntry(int which, CSphereQueryTree *tree, SSphereNode *node, const CVec4 *query,
                                                   SphereQueryFn fn, void *ctx)
{
    switch (which) {
    case 0: tree->RemoveChild(node); break;
    case 1: tree->Query(query, fn, ctx); break;
    }
}
