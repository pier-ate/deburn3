// Alignment propagation for the menu-flow harness cases (wave 4, W4A).
//
// In the game a flow state's OnMessage often has `push ebp; mov ebp,esp; and esp,-8` with a spare
// `push ecx` slot, although it has no aligned local of its own. The cause is below it: some callee
// (directly or through plain functions) has an 8-aligned local and omits its own `and esp`
// because every caller keeps the stack aligned (`tools`-style check: a callee chain reaching an
// EBP frame without `and`, e.g. 0x977D0, 0xC9240, 0xD3AF0). VC 7.1 /GL reproduces it when
//   - the stand-ins that stand for such callees hold a named CVec2 whose address escapes, and
//   - they share a leaf (W4aAlignedLeaf) that also holds one, so every caller is known aligned.
// Use W4A_NEEDS_ALIGNED() at the top of a stand-in whose original callee reaches an aligned frame.
#ifndef HARNESS_W4A_ALIGN_H
#define HARNESS_W4A_ALIGN_H

#include "core/vec2.h"

static CVec2 *volatile g_w4aAlignPtr;
static float g_w4aAlignF[4];

static __declspec(noinline) void W4aAlignedLeaf()
{
    CVec2 v(g_w4aAlignF[0], g_w4aAlignF[1]);
    g_w4aAlignPtr = &v;
    g_w4aAlignF[2] = v.x;
}

#define W4A_NEEDS_ALIGNED() \
    do { CVec2 w4a_v(3.0f, 4.0f); g_w4aAlignPtr = &w4a_v; W4aAlignedLeaf(); } while (0)

#endif
