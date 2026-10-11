// Harness driver for src/camera/camera_003.cpp.
#include "camera/screenlayout.h"

const CLayoutPoint g_layoutPoints[32] = { { 1, 2 } };
const CLayoutBox   g_layoutBoxes[32] = { { 1, 2, 3 } };

struct CWidget { char pad[0x254]; int layout; };
CVec2 g_out[8];
void UsePoint(const CVec2 *p, int k) { g_out[k] = *p; }

static __forceinline void StoreEnd(const CVec2 &c, float f)
{
    g_out[2].x = c.x + f;
    g_out[2].y = c.y;
}

// 0xE1300: GetLayoutBoxPos inlined by hand (the caller's inliner did it), then the call.
void DrawBox(int layout, int index, float f)
{
    int i = LayoutBase(layout) + index;
    g_out[4].x = (float)g_layoutBoxes[i].x;
    g_out[4].y = (float)g_layoutBoxes[i].y;
#pragma inline_depth(0)
    StoreEnd(GetLayoutBoxEnd(layout, index), f);
}

#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry(CWidget *w, int i, float f)
{
    // 0xE0139: push index; mov ecx,[esi+0x254]; lea eax,[ebp-0x20]; call; add esp,4; mov ecx,eax
    CVec2 a = GetLayoutPointAt(w->layout, i);
    UsePoint(&a, 0);
    CVec2 a2 = GetLayoutPointAt(w->layout, i + 1);
    UsePoint(&a2, 3);
    // 0xDAF7C: push edi; mov ecx,esi; lea eax,[esp+..]; call; movss xmm0,[eax]; addss
    CVec2 b = GetLayoutBoxPos(w->layout, i);
    g_out[1].x = b.x + f;
    CVec2 b2 = GetLayoutBoxPos(w->layout, i + 2);
    g_out[1].y = b2.x + f;
    DrawBox(w->layout, i, f);
}
#pragma inline_depth()
