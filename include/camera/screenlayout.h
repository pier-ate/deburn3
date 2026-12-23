// Per-split-screen-layout screen positions (provisional).
// Tables of shorts at 0x39F860 (x,y pairs) and 0x39F8D0 (x,y,w triples); each layout's rows start
// at 0 (layout 0), 9 (layout 1) or 21 (layout 2). Used by the front end / HUD at 0xDAxxx-0xE2xxx.
//
// All of these are header inlines: 0xE1323 inlines GetLayoutBoxPos and then calls
// GetLayoutBoxEnd with the same layout (ECX) and index (EDX). The out-of-line copies sit at
// 0x1587E0-0x15891C (src/camera/camera_003.cpp).
#ifndef CAMERA_SCREENLAYOUT_H
#define CAMERA_SCREENLAYOUT_H

#include "core/vec2.h"

struct CLayoutPoint { short x, y; };
struct CLayoutBox   { short x, y, w; };

extern const CLayoutPoint g_layoutPoints[];     // 0x0039F860
extern const CLayoutBox   g_layoutBoxes[];      // 0x0039F8D0

// First table row of each layout.
inline int LayoutBase(int layout)
{
    int base;
    switch (layout) {
    case 0:
        base = 0;
        break;
    case 1:
        base = 9;
        break;
    case 2:
        base = 21;
        break;
    default:
        base = 0;
        break;
    }
    return base;
}

// 0x001587E0 (layout=ECX, return slot=EAX, index on the stack)
inline CVec2 GetLayoutPoint(int layout, int index)
{
    int i = LayoutBase(layout) + index;
    CVec2 r;
    r.x = (float)g_layoutPoints[i].x;
    r.y = (float)g_layoutPoints[i].y;
    return r;
}

// Two definitions of the point lookup (RULES R6e): GetLayoutPoint above is the header inline
// expanded in place (0xE1AF0); GetLayoutPointAt is the plain function at 0x001587E0
// (camera_003.cpp), called by 0xE0080 (keeps XMM1/XMM7 across it) and 0xE1F10 (esc40/esc41).
// It does not read `vehicle` (h15w: 0xE0080 stores the flag's address for it).
CVec2 GetLayoutPointAt(int layout, int index, bool vehicle);

// Plain twin of GetLayoutBoxEnd below, the out-of-line call at 0x1588A0 made by 0xE12D0 (p499_fe;
// layout=ECX, index=EDX, return slot=EAX). Defined in the picker's harness; the final link
// needs a plain definition next to GetLayoutBoxEnd in camera_003.cpp.
CVec2 GetLayoutBoxEndAt(int layout, int index);

// Plain twin of GetLayoutBoxPos below, the out-of-line calls at 0x158840 (i6w: 0xDB4E0 keeps XMM1 / XMM2 across
// them, so the callee is no COMDAT copy; layout=ECX, return slot=EAX, index on the stack). Defined in camera_003.cpp.
CVec2 GetLayoutBoxPosAt(int layout, int index);     // 0x00158840

// For the sites the game expands inline (0xE0CA0, 0xE1300); it has no copy of its own in the game.
inline CVec2 GetLayoutBoxPos(int layout, int index)
{
    int i = LayoutBase(layout) + index;
    CVec2 r;
    r.x = (float)g_layoutBoxes[i].x;
    r.y = (float)g_layoutBoxes[i].y;
    return r;
}

// 0x001588A0 (layout=ECX, index=EDX, return slot=EAX). The width is scaled by 400/416
// horizontally; the two multiplies are separate statements (one expression folds them).
inline CVec2 GetLayoutBoxEnd(int layout, int index)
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

#endif
