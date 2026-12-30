// Curved lines of the 2D library: a panel draws a list of Bezier segments as textured strips, splitting each until it is
// flat enough.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/smallranges.h"
#include "cg1/uilist.h"
#include "cg1/twod.h"
#include "core/vec2.h"
#include "core/maths.h"
#include "core/conv.h"
#include "core/rdataconst.h"
#include "camera/cameratuning.h"
#include <math.h>

// FUNCTION: 0x001c0430 ?BuildUiStrip@@YAXPBUSUiSegment@@PAUCVec2@@H1M@Z
// Builds the two edges of a textured strip: for every point of the line the point plus and minus its normal, half of `thickness`
// long, with the texture coordinates. The segment must be read through a reference, and `j` must be stepped between the two.
void BuildUiStrip(const SUiSegment *segs, CVec2 *corners, int count, CVec2 *uvs, float thickness)
{
    CONV_STACK(count);
    CONV_STACK(uvs);
    thickness *= 0.5f;
    for (int i = 0; i < count; i++) {
        const SUiSegment &s = segs[i];
        CVec2 n(0.0f - s.dy, s.dx);
        float inv = 1.0f / Sqrt(n.x * n.x + n.y * n.y);
        n.x *= inv;
        n.y *= inv;
        int j = i * 2;
        corners[j] = CVec2(n.x * thickness + s.x, s.y + n.y * thickness);
        uvs[j].x = s.v;
        uvs[j].y = 0.0f;
        j++;
        corners[j] = CVec2(s.x - n.x * thickness, s.y - n.y * thickness);
        uvs[j].x = s.v;
        uvs[j].y = 1.0f;
    }
}
void UpdateUiList(SUiState *state, SUiView *view);
void UiListExtent(const SUiItemList *list, CVec2 *out);

// FUNCTION: 0x001c0520
// Sets the panel up: places the list's extent on the screen, with the point `pivot` of it (0 to 1) at `anchor`, and starts the
// clock that moves the texture (a CGtTexture *, or 0) with `speed`.
void SUiPanel::Init(const CVec2 *anchor, const CVec2 *pivot, const CVec4 *color, float speed, int texture, SUiItemList *list)
{
    CVec2 ext;
    UiListExtent(list, &ext);
    // Restart the UI clock (CRaceClock::Init open-coded).
    g_uiClock.m_startFrame = g_frameCount;
    g_uiClock.m_lastFrame = 0;
    g_uiClock.m_lastElapsed = 0;
    g_uiClock.m_stoppedFrames = 0;
    g_uiClock.m_ticks = 0;
    g_uiClock.m_subTicks = 0;
    g_uiClock.m_rate = 1;
    g_uiClock.m_newRate = 1;
    g_uiClock.m_tickTime = g_frameStep;
    g_uiClock.m_running = false;
    g_uiClock.m_time = 0.0f;
    g_uiClock.Update();
    g_uiClock.m_running = true;
    m_texture = texture;
    // The list must be stored through a pointer of its own.
    SUiItemList **listSlot = &m_list;
    *listSlot = list;
    CVec2 inv(1.0f / ext.x, 1.0f / ext.y);
    m_speed = speed;
    m_invExtent = inv;
    CVec2 off = *pivot * ext;
    m_origin = *anchor - off;
    m_extent = ext;
    // ONLY-MATCHING: the address of `color` must be taken, for a caller's sake (0xDAED0)
    const CVec4 *const &c = color;
    m_color = *c;
    m_update = UpdateUiList;
}

// FUNCTION: 0x001c0680
// Size of the box around the control points of all curves. The largest values start at 0, so the coordinates must not all be negative.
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

// FUNCTION: 0x001c0790
// The panel's draw callback: draws every item of the view's list. view->m_list must be read again in every round.
// (The harness links the driver first for this function: `// HARNESS-ORDER: drv-first` in
// harness/cg1/render2d/uilist.drv.cpp.)
void UpdateUiList(SUiState *state, SUiView *view)
{
    g_uiClock.Update();
    for (int i = 0; i < view->m_list->m_count; i++)
        DrawUiItem(state, view, &view->m_list->m_items[i], view->m_texture, state->m_colour, view->m_list->m_flatness, view->m_list->m_thickness);
}

// FUNCTION: 0x001c07f0
// Draws one item; a non-leaf item is split into two halves that are drawn recursively. `colour` is not read: the panel's is used.
void DrawUiItem(SUiState *state, SUiView *view, SUiItem *item, CGtTexture *texture, void *colour, float flatness, float thickness)
{
    if (UiItemIsLeaf(item, flatness)) {
        UiItemDrawLeaf(item, view, texture, state, state->m_colour, thickness);
        return;
    }
    SUiItem second, first;
    UiItemSplit(&first, item, &second);
    DrawUiItem(state, view, &first, texture, state->m_colour, flatness, thickness);
    DrawUiItem(state, view, &second, texture, state->m_colour, flatness, thickness);
}

// FUNCTION: 0x001c0890
// True when both inner control points of the curve lie within `tolerance` of the line from p0 to p3 (the curve is
// flat enough to draw as one piece). dir must be scaled y first, with the 1.0f from kUnity.
bool UiItemIsLeaf(SUiItem *item, float tolerance)
{
    const CVec2 *p = (const CVec2 *)item;
    CVec2 dir = p[3] - p[0];
    float invLen = kUnity / Sqrt(dir.x * dir.x + dir.y * dir.y);
    dir.y *= invLen;
    dir.x *= invLen;
    float normalX = 0.0f - dir.y;
    float normalY = dir.x;
    CVec2 edge1 = p[1] - p[0];
    CVec2 edge2 = p[2] - p[3];
    float offset1 = Abs(edge1.x * normalX + edge1.y * normalY);
    float offset2 = Abs(edge2.x * normalX + edge2.y * normalY);
    return tolerance > MaxF(offset1, offset2);
}

// ---- 0x001C09E0 curve split ----------------------------------------------------------------------
// An item is a cubic Bezier segment: four control points (CVec2, +0x00..+0x1F) and the texture
// coordinate range along it (CVec2 at +0x20). SUiItem (uilist.h) only models the first point.
struct SUiCurve
{
    CVec2 pt[4];
    CVec2 range;
};

// FUNCTION: 0x001c09e0
// Cuts a curve item in two, a de Casteljau split at t = 0.5: the left half goes to out1, the right half to out2 (the two
// 4x4 split matrices are 0x417FE0 / 0x418020).
void UiItemSplit(SUiItem *out1, SUiItem *item, SUiItem *out2)
{
    const SUiCurve *in = (const SUiCurve *)item;
    SUiCurve *l = (SUiCurve *)out1;
    SUiCurve *r = (SUiCurve *)out2;
    CVec4 px, py, lx, ly;
    px.x = in->pt[0].x; px.y = in->pt[1].x; px.z = in->pt[2].x; px.w = in->pt[3].x;
    py.x = in->pt[0].y; py.y = in->pt[1].y; py.z = in->pt[2].y; py.w = in->pt[3].y;
    lx = TransformVec4(&g_uiSplitLeft, &px.x);
    ly = TransformVec4(&g_uiSplitLeft, &py.x);
    l->pt[0].x = lx.x; l->pt[0].y = ly.x;
    l->pt[1].x = lx.y; l->pt[1].y = ly.y;
    l->pt[2].x = lx.z; l->pt[2].y = ly.z;
    l->pt[3].x = lx.w; l->pt[3].y = ly.w;
    l->range = CVec2(in->range.x, LerpF(in->range.x, in->range.y, 0.5f));
    lx = TransformVec4(&g_uiSplitRight, &px.x);
    ly = TransformVec4(&g_uiSplitRight, &py.x);
    r->pt[0].x = lx.x; r->pt[0].y = ly.x;
    r->pt[1].x = lx.y; r->pt[1].y = ly.y;
    r->pt[2].x = lx.z; r->pt[2].y = ly.z;
    r->pt[3].x = lx.w; r->pt[3].y = ly.w;
    r->range = CVec2(l->range.y, in->range.y);
}

// FUNCTION: 0x001c0bd0
// Draws one flat curve item as a single quad between its two end points, square to the curve at each, scaled by the view and
// the panel extent and placed at the panel origin. The texture coordinate scrolls with the UI clock.
// The four corners must stay four statements, the last three through a pointer.
void UiItemDrawLeaf(SUiItem *item, SUiView *view, CGtTexture *texture, SUiState *state, void *colour, float thickness)
{
    CONV_STACK(state);
    CONV_STACK(colour);
    CONV_STACK(thickness);
    CONV_ALIGN16_OBJ();
    const SUiCurve *it = (const SUiCurve *)item;
    SUiSegment segs[2];
    CVec2 corners[4], uvs[4];
    CVec2 sc = *(const CVec2 *)&view->m_scaleX * *(const CVec2 *)&state->m_extentX;
    *(CVec2 *)&segs[0].x = it->pt[0];
    *(CVec2 *)&segs[1].x = it->pt[3];
    *(CVec2 *)&segs[0].dx = it->pt[1] - it->pt[0];
    *(CVec2 *)&segs[1].dx = it->pt[3] - it->pt[2];
    float scroll = g_uiClock.m_time * view->m_speed;
    if (view->m_speed < 0.0f) {
        scroll -= (float)(int)scroll;
        segs[0].v = it->range.x + scroll;
        segs[1].v = it->range.y + scroll;
    } else {
        scroll -= (float)(int)scroll;
        segs[0].v = 2.0f - (it->range.x + scroll);
        segs[1].v = 2.0f - (it->range.y + scroll);
    }
    BuildUiStrip(segs, corners, 2, uvs, thickness);
    // Scale each corner by the view / panel scale and move it to the panel origin.
    const CVec2 &origin = *(const CVec2 *)&state->m_originX;
    corners[0] = origin + corners[0] * sc;
    CVec2 *corner = &corners[1];
    *corner = origin + *corner * sc;
    corner++;
    *corner = origin + *corner * sc;
    corner++;
    *corner = origin + *corner * sc;
    if (texture) {
        Set2DTextureAddress(1);
        Set2DTexture(texture);
        CVec2 zero(0.0f, 0.0f);
        Draw2DTexturedStrip((const CVec4 *)colour, &zero, corners, 4, uvs);
    } else {
        CVec2 zero(0.0f, 0.0f);
        Draw2DStrip((const CVec4 *)colour, &zero, corners, 4);
    }
}

// ==== data this file owns (values and order from the XBE) ====
CRaceClock g_uiClock;                                    // 0x0049FA98
// ==== end of data ====
