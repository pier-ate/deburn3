// 2D UI rendering library (config/tu_split.csv tu 546, 0x1C0430-0x1C0F50): the draw-list update.
#include "cg1/uilist.h"
#include "core/vec2.h"
#include "core/maths.h"
#include "core/conv.h"
#include <math.h>

// FUNCTION: 0x001c0790 (NONMATCHING the original pushes ECX (4-byte pad/local) plus EBX/EBP/ESI/EDI at entry and keeps the whole body in one frame, ours pushes EBP/EDI only inside the loop guard; body/loads otherwise equivalent; tried: while/do-while/index forms, dead CVec2 local, dead asm-addressed int local, aligned-frame callers and stand-ins (CVec4/CVec2 in Update, DrawUiItem, 2 noinline callers, HarnessEntry), real CRaceClock::Update/ApplyRate bodies as callee)
void UpdateUiList(SUiState *state, SUiView *view)
{
    g_uiClock.Update();
    for (int i = 0; i < view->m_list->m_count; i++) {
        SUiItemList *l = view->m_list;
        DrawUiItem(state, view, &l->m_items[i], view->m_08, state->m_10, l->m_0c, l->m_08);
    }
}

// FUNCTION: 0x001c07f0
// Draws one item; a non-leaf item is split into two halves that are drawn recursively.
void DrawUiItem(SUiState *state, SUiView *view, SUiItem *item, int a, void *sub, int c, int d)
{
    if (UiItemIsLeaf(item, c)) {
        UiItemDrawLeaf(item, view, a, state, state->m_10, d);
        return;
    }
    SUiItem second, first;
    UiItemSplit(item, &first, &second);
    DrawUiItem(state, view, &first, a, state->m_10, c, d);
    DrawUiItem(state, view, &second, a, state->m_10, c, d);
}

// FUNCTION: 0x001c0430 (NONMATCHING mine gets an `and esp,-8` frame with thickness in XMM4 and the loop uses unrolled index addressing; the original is an entry-aligned EBP frame, thickness in XMM3, pointer-walk with segs+4/uvs+4 bases and the count param slot reused; tried: sqrtf vs Sqrt asm, CVec2 uv temps vs raw floats, CONV_STACK count/uvs, aligned helper caller in the driver)
void BuildUiStrip(const SUiSegment *segs, CVec2 *corners, int count, CVec2 *uvs, float thickness)
{
    CONV_STACK(count);
    CONV_STACK(uvs);
    float half = thickness * 0.5f;
    for (int i = 0; i < count; i++, segs++, corners += 2, uvs += 2) {
        float nx = 0.0f - segs->dy;
        float ny = segs->dx;
        float inv = 1.0f / Sqrt(ny * ny + nx * nx);
        float ox = nx * inv * half;
        float oy = ny * inv * half;
        corners[0] = CVec2(segs->x + ox, segs->y + oy);
        uvs[0].x = segs->v;
        uvs[0].y = 0.0f;
        corners[1] = CVec2(segs->x - ox, segs->y - oy);
        uvs[1].x = segs->v;
        uvs[1].y = 1.0f;
    }
}

// FUNCTION: 0x001c0680
void UiListExtent(const SUiItemList *list, CVec2 *out)
{
    float maxX = 0.0f, minX = 3.402823466e+38f, maxY = 0.0f, minY = 3.402823466e+38f;
    for (int i = 0; i < list->m_count; i++) {
        const CVec2 *p = (const CVec2 *)((const char *)list->m_items + i * 0x28);
        for (int j = 0; j < 4; j++) {
            CVec2 pt = p[j];
            maxX = MaxF(maxX, pt.x);
            maxY = MaxF(maxY, pt.y);
            minX = MinF(minX, pt.x);
            minY = MinF(minY, pt.y);
        }
    }
    *out = CVec2(maxX - minX, maxY - minY);
}
