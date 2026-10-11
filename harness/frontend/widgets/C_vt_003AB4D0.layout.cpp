// 0x1587E0 GetLayoutPointAt (camera_003.cpp): the plain twin of GetLayoutPoint (R6e, esc41), real body.
#include "../../../src/camera/camera_003.cpp"

// 0x1588A0 GetLayoutBoxEndAt (layout=ECX, index=EDX, return slot=EAX): the plain twin of the header
// inline GetLayoutBoxEnd (0xE12D0 calls it out of line, p499_fe); the body of the inline.
CVec2 GetLayoutBoxEndAt(int layout, int index)
{
    int i = LayoutBase(layout) + index;
    float x = (float)g_layoutBoxes[i].x;
    float y = (float)g_layoutBoxes[i].y;
    float w = (float)g_layoutBoxes[i].w;
    float sw = w * 400.0f;
    CVec2 r;
    r.x = sw * (1.0f / 416.0f) + x;
    r.y = w + y;
    return r;
}
