// Curved lines drawn as thick strips with a texture that moves along them (src/cg1/render2d/uilist.cpp). A curve is
// split in halves until each piece is flat enough to draw.
#ifndef CG1_UILIST_H
#define CG1_UILIST_H

#include "cg1/raceclock.h"
#include "core/vec2.h"
#include "core/vec4.h"

// A Bezier curve: four control points, of which m_pos is the first, and the texture coordinates at its ends (SUiCurve in uilist.cpp).
struct SUiItem { CVec2 m_pos; char m_pad[0x20]; };    // a curve, 0x28 bytes

// The curves of one drawing, for example the outline of a track on the map screen, and how thick and how fine they are drawn.
struct SUiItemList
{
    SUiItem *m_items;                   // +0x00
    int      m_count;                   // +0x04
    float    m_thickness;                      // +0x08 strip thickness (UiItemDrawLeaf's last argument)
    float    m_flatness;                      // +0x0C flatness tolerance
};

// Where on the screen a drawing goes and in which colour: the start of its SUiPanel.
struct SUiState
{
    float m_originX, m_originY;         // +0x00 (SUiPanel::m_origin)
    float m_extentX, m_extentY;         // +0x08 (SUiPanel::m_extent)
    float m_colour[4];                  // +0x10 (SUiPanel's colour)
};

// What is drawn there: the curves, the texture that runs along them, and its speed.
struct SUiView
{
    float        m_scaleX, m_scaleY;    // +0x00 draw scale (times the panel extent)
    struct CTexture *m_texture;              // +0x08 texture, null = untextured
    SUiItemList *m_list;                // +0x0C
    float        m_speed;               // +0x10 texture scroll speed (times the UI clock)
};

extern CRaceClock g_uiClock;            // 0x0049FA98

// 0x1C07F0 (cdecl, recursive): draws one curve.
void DrawUiItem(SUiState *state, SUiView *view, SUiItem *item, struct CTexture *texture, void *colour, float flatness, float thickness);
// What DrawUiItem is made of.
bool UiItemIsLeaf(SUiItem *item, float tolerance);                                  // 0x1C0890 (item=EAX, tolerance on the stack; render2d/uilist)
void UiItemDrawLeaf(SUiItem *item, SUiView *view, struct CTexture *texture, SUiState *state, void *colour, float thickness);   // 0x1C0BD0 (item=EAX, view=ECX, texture=EDI)
struct CMatrix;
#include "core/vec4init.h"
// The two matrices UiItemSplit halves a curve with. Must stay arrays of vectors, defined in audio/memstream.cpp.
extern CVec4F g_uiSplitLeftRows[4];                                                 // 0x417FE0
extern CVec4F g_uiSplitRightRows[4];                                                // 0x418020
#define g_uiSplitLeft ((CMatrix &)g_uiSplitLeftRows)
#define g_uiSplitRight ((CMatrix &)g_uiSplitRightRows)
void UiItemSplit(SUiItem *out1, SUiItem *item, SUiItem *out2);                      // 0x1C09E0 (out1=EDI, item=ESI, out2 on the stack); must keep the order of the parameters
// 0x1C0790 (cdecl, reached through a pointer)
void UpdateUiList(SUiState *state, SUiView *view);

// What 0x1C0430 (BuildUiStrip) takes: a point of a line with the line's direction there, 0x30 bytes.
struct SUiSegment
{
    float x, y;                         // +0x00 the point
    float dx, dy;                       // +0x08 direction
    float pad10[4];                     // +0x10
    float v;                            // +0x20 texture coordinate along the line
    float pad24[3];                     // +0x24
};
// Builds a thick line through `count` points: two corners and two uvs for each point, offset by
// +/- the unit normal * thickness / 2. segs=EAX, corners=ECX, thickness=XMM3, count and uvs on the stack.
void BuildUiStrip(const SUiSegment *segs, CVec2 *corners, int count, CVec2 *uvs, float thickness);
// 0x1C0680: bounds (max - min) of the four points of every item in the list; list=EDX, out on the stack.
void UiListExtent(const SUiItemList *list, CVec2 *out);

// A list of curves with its place and colour on the screen, 0x40 bytes.
struct __declspec(align(16)) SUiPanel
{
    CVec2        m_origin;              // +0x00 placement: anchor - pivot * extent
    CVec2        m_extent;              // +0x08 size of the list (max - min)
    CVec4        m_color;               // +0x10
    CVec2        m_invExtent;           // +0x20 1 / extent
    int          m_count;               // +0x28 not a number: the texture (SUiView::m_texture)
    SUiItemList *m_list;                // +0x2C
    float        m_speed;                  // +0x30
    char         m_pad34[8];            // +0x34
    void       (*m_update)(SUiState *, SUiView *);   // +0x3C = UpdateUiList

    // 0x1C0520 (this=ESI, list=EDI, five stack args, ret 0x14): also restarts the global UI clock.
    void Init(const CVec2 *anchor, const CVec2 *pivot, const CVec4 *color, float speed, int texture, SUiItemList *list);
};

#endif
