// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/cg1/math/spherequery.cpp.
#include "cg1/spheretree.h"
#include "cg1/twod.h"
#include "common/conv.h"
#include "common/pin.h"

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

extern "C" __declspec(dllexport) void HarnessEntry(int which, CSphereQueryTree *tree, SSphereNode *node, const CVec4 *query,
                                                   SphereQueryFn fn, void *ctx)
{
    switch (which) {
    case 0: tree->RemoveChild(node); break;
    case 1: tree->Query(query, fn, ctx); break;
    case 2: Reset2DRenderState(); break;
    }
}
