// Harness driver for src/cg1/render2d/render2d_005.cpp.
#include "cg1/fenode.h"
#include "frontend/fesprite.h"
#include "frontend/C_vt_003AB5D8.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_fp)();
static int g_sink;
void *volatile g_esc;

// 0x1C1670: this=ECX, one stack arg (ret 4); the real one has an aligned frame.
void CFeNode::ApplyClip(const CVec2 *clip)
{
    CVec4 aligned;
    g_esc = &aligned;
    g_esc = (void *)clip;
    g_sink = (int)pos.x;
    g_fp();
}
typedef void (CFeNode::*PFN_ApplyClip)(const CVec2 *);
PIN_METHOD(CFeNode, ApplyClip, PFN_ApplyClip);

void Draw2DSprite(CFeSprite *spr, void *ctx) { g_sink = (int)spr; }
#include "frontend/widgets/fe_setimage.h"

PIN_FUNC(FeDrawIconTextAt);
CFeNodeOwner g_owner;
void *volatile harness_escape[] = {&g_owner};

extern "C" __declspec(dllexport) void HarnessEntry(int which, CFeSpriteDef *node, CVec2 *out, CFeIconData *data)
{
    switch (which) {
    case 0: FeFreeRootSprite(node); break;
    case 1: g_owner.SaveRect(); break;
    case 2: FeDrawIconTextAt(out, 0, data); break;
    }
}
