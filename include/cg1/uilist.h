// 2D UI draw-list update (src/cg1/render2d/render2d_004.cpp, 0x1C0790). Placeholder names.
#ifndef CG1_UILIST_H
#define CG1_UILIST_H

#include "cg1/raceclock.h"
#include "core/vec2.h"
#include "core/vec4.h"

struct SUiItem { CVec2 m_pos; char m_pad[0x20]; };    // 0x28 bytes each (8-aligned: the recursive draw keeps two on its EBP frame)

struct SUiItemList
{
    SUiItem *m_items;                   // +0x00
    int      m_count;                   // +0x04
    float    m_08;                      // +0x08 strip thickness (UiItemDrawLeaf's last argument)
    float    m_0c;                      // +0x0C flatness tolerance
};

struct SUiState
{
    float m_originX, m_originY;         // +0x00 (SUiPanel::m_origin)
    float m_extentX, m_extentY;         // +0x08 (SUiPanel::m_extent)
    char m_10[1];                       // +0x10 sub-object handed to the item draw
};

struct SUiView
{
    float        m_scaleX, m_scaleY;    // +0x00 draw scale (times the panel extent)
    struct CTexture *m_08;              // +0x08 texture, null = untextured
    SUiItemList *m_list;                // +0x0C
    float        m_speed;               // +0x10 texture scroll speed (times the UI clock)
};

extern CRaceClock g_uiClock;            // 0x0049FA98

// 0x1C07F0 (cdecl, recursive: keeps the declared convention; not decompiled)
void DrawUiItem(SUiState *state, SUiView *view, SUiItem *item, struct CTexture *a, void *sub, float c, float d);
// Callees of DrawUiItem, not decompiled yet (placeholder names; item/view/a/state/sub as DrawUiItem's).
bool UiItemIsLeaf(SUiItem *item, float tolerance);                                  // 0x1C0890 (item=EAX, tolerance on the stack; render2d_004)
void UiItemDrawLeaf(SUiItem *item, SUiView *view, struct CTexture *a, SUiState *state, void *sub, float d);   // 0x1C0BD0 (item=EAX, view=ECX, a=EDI)
struct CMatrix;
#include "core/vec4init.h"
// (q33x) Matrices with numbers: the game has them among the constant vectors, so they are made from their rows (audio/audio_r577.cpp by their
// address, row 577).
extern CVec4F g_uiSplitLeftRows[4];                                                 // 0x417FE0
extern CVec4F g_uiSplitRightRows[4];                                                // 0x418020
#define g_uiSplitLeft ((CMatrix &)g_uiSplitLeftRows)
#define g_uiSplitRight ((CMatrix &)g_uiSplitRightRows)
void UiItemSplit(SUiItem *out1, SUiItem *item, SUiItem *out2);                      // 0x1C09E0 (out1=EDI, item=ESI, out2 on the stack; the declaration order makes LTCG home them so)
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

// 0x1C0520 (render2d_004; placeholder names): a 0x40-byte draw-list panel, this=ESI.
struct __declspec(align(16)) SUiPanel
{
    CVec2        m_origin;              // +0x00 placement: origin - scale * extent
    CVec2        m_extent;              // +0x08 size of the list (max - min)
    CVec4        m_color;               // +0x10
    CVec2        m_invExtent;           // +0x20 1 / extent
    int          m_count;               // +0x28
    SUiItemList *m_list;                // +0x2C
    float        m_30;                  // +0x30
    char         m_pad34[8];            // +0x34
    void       (*m_update)(SUiState *, SUiView *);   // +0x3C = UpdateUiList

    // 0x1C0520 (this=ESI, list=EDI, five stack args, ret 0x14): also restarts the global UI clock.
    void Init(const CVec2 *origin, const CVec2 *scale, const CVec4 *color, float f, int count, SUiItemList *list);
};

#endif
