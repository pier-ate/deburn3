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
struct __declspec(align(16)) CAligned { float v[4]; };
CAligned g_al;
struct CPicker { char pad[0x10]; int m_region; int m_pos; void Draw(float f); };
CPicker g_picker;
// esc195 wrapper form (R11): a direct call from Draw's aligned body limits GetLayoutBoxEndAt to two
// register params (index went to the stack); through this wrapper it keeps layout=ECX, index=EDX.
static __forceinline CVec2 BoxEndAt(int layout, int index)
{
    return GetLayoutBoxEndAt(layout, index);
}
void CPicker::Draw(float f)
{
    CAligned tmp = g_al;
    CVec2 pos = GetLayoutBoxPos(m_region, m_pos);
    CVec2 end = BoxEndAt(m_region, m_pos);
    tmp.v[0] += pos.x;
    tmp.v[1] += end.x;
    tmp.v[2] += end.y + pos.y;
    tmp.v[3] = f;
    g_al = tmp;
}

#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry(CWidget *w, int i, float f)
{
    // 0xE0139: push index; mov ecx,[esi+0x254]; lea eax,[ebp-0x20]; call; add esp,4; mov ecx,eax
    CVec2 a = GetLayoutPointAt(w->layout, i, false);
    UsePoint(&a, 0);
    CVec2 a2 = GetLayoutPointAt(w->layout, i + 1, true);
    UsePoint(&a2, 3);
    // 0xDAF7C: push edi; mov ecx,esi; lea eax,[esp+..]; call; movss xmm0,[eax]; addss
    CVec2 b = GetLayoutBoxPosAt(w->layout, i);
    g_out[1].x = b.x + f;
    CVec2 b2 = GetLayoutBoxPosAt(w->layout, i + 2);
    g_out[1].y = b2.x + f;
    g_picker.Draw(f);
}
#pragma inline_depth()
