// 2D UI draw-list update (src/cg1/render2d/render2d_004.cpp, 0x1C0790). Placeholder names.
#ifndef CG1_UILIST_H
#define CG1_UILIST_H

#include "cg1/raceclock.h"
#include "core/vec2.h"

struct SUiItem { CVec2 m_pos; char m_pad[0x20]; };    // 0x28 bytes each (8-aligned: the recursive draw keeps two on its EBP frame)

struct SUiItemList
{
    SUiItem *m_items;                   // +0x00
    int      m_count;                   // +0x04
    int      m_08;                      // +0x08
    int      m_0c;                      // +0x0C
};

struct SUiState
{
    char m_pad[0x10];
    char m_10[1];                       // +0x10 sub-object handed to the item draw
};

struct SUiView
{
    char         m_pad[8];
    int          m_08;                  // +0x08
    SUiItemList *m_list;                // +0x0C
};

extern CRaceClock g_uiClock;            // 0x0049FA98

// 0x1C07F0 (cdecl, recursive: keeps the declared convention; not decompiled)
void DrawUiItem(SUiState *state, SUiView *view, SUiItem *item, int a, void *sub, int c, int d);
// Callees of DrawUiItem, not decompiled yet (placeholder names; item/view/a/state/sub as DrawUiItem's).
bool UiItemIsLeaf(SUiItem *item, int c);                                            // 0x1C0890 (item=EAX, c on the stack)
void UiItemDrawLeaf(SUiItem *item, SUiView *view, int a, SUiState *state, void *sub, int d);   // 0x1C0BD0 (item=EAX, view=ECX, a=EDI)
void UiItemSplit(SUiItem *item, SUiItem *out1, SUiItem *out2);                      // 0x1C09E0 (item=ESI, out1=EDI, out2 on the stack)
// 0x1C0790 (cdecl, reached through a pointer)
void UpdateUiList(SUiState *state, SUiView *view);

// 0x1C0430 (render2d_004; placeholder names): a line segment record of the draw list, 0x30 bytes.
struct SUiSegment
{
    float x, y;                         // +0x00 start
    float dx, dy;                       // +0x08 direction
    float pad10[4];                     // +0x10
    float v;                            // +0x20 texture coordinate along the line
    float pad24[3];                     // +0x24
};
// Builds `count` thick-line quads' two vertex pairs: corners (4 floats per segment) and uvs, offset by
// +/- the unit normal * thickness / 2. segs=EAX, corners=ECX, thickness=XMM3, count and uvs on the stack.
void BuildUiStrip(const SUiSegment *segs, CVec2 *corners, int count, CVec2 *uvs, float thickness);
// 0x1C0680: bounds (max - min) of the four points of every item in the list; list=EDX, out on the stack.
void UiListExtent(const SUiItemList *list, CVec2 *out);

#endif
