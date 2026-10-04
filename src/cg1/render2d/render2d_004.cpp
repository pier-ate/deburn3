// 2D UI rendering library (config/tu_split.csv tu 546, 0x1C0430-0x1C0F50): the draw-list update.
#include "cg1/uilist.h"
#include "core/vec2.h"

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
