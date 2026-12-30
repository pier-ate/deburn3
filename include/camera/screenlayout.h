// The places of the points and boxes on the map of the navigation screen (nothing to do with cameras).
// Tables of shorts at 0x39F860 (x,y pairs) and 0x39F8D0 (x,y,w triples), one row for each location of the three regions. `layout`
// is the region (ETrackRegion): the US has the rows from 0 on, Europe those from 9 and the Far East those from 21.
//
// The game has each look-up twice, and both must stay: as an inline function, and as an ordinary function (the names ending in
// "At"; src/camera/screenlayout.cpp).
#ifndef CAMERA_SCREENLAYOUT_H
#define CAMERA_SCREENLAYOUT_H

#include "core/vec2.h"
#include "assets/idlist.h"              // ETrackRegion

// The place of a location on the map, in the front end's units.
struct CLayoutPoint { short x, y; };
// A square frame, for example the one of an event's preview picture: its top left corner and its size.
struct CLayoutBox   { short x, y, w; };

extern const CLayoutPoint g_layoutPoints[];     // 0x0039F860
extern const CLayoutBox   g_layoutBoxes[];      // 0x0039F8D0

// First table row of each layout.
inline int LayoutBase(int layout)
{
    int base;
    switch (layout) {
    case REGION_US:
        base = 0;
        break;
    case REGION_EU:
        base = 9;
        break;
    case REGION_AS:
        base = 21;
        break;
    default:
        base = 0;
        break;
    }
    return base;
}

// The place of a point (expanded in 0xE1AF0).
inline CVec2 GetLayoutPoint(int layout, int index)
{
    int i = LayoutBase(layout) + index;
    CVec2 r;
    r.x = (float)g_layoutPoints[i].x;
    r.y = (float)g_layoutPoints[i].y;
    return r;
}

// 0x001587E0 (layout=ECX, return slot=EAX, index on the stack): the same as an ordinary function, called by 0xE0080 and 0xE1F10.
// It does not read `crashJunction`.
CVec2 GetLayoutPointAt(int layout, int index, bool crashJunction);

// 0x001588A0 (layout=ECX, index=EDX, return slot=EAX): GetLayoutBoxEnd below as an ordinary function, called by 0xE12D0.
CVec2 GetLayoutBoxEndAt(int layout, int index);

// GetLayoutBoxPos below as an ordinary function (layout=ECX, return slot=EAX, index on the stack), called by 0xDAED0 and
// 0xDB4E0.
CVec2 GetLayoutBoxPosAt(int layout, int index);     // 0x00158840

// The top left corner of a box (expanded in 0xE0CA0 and 0xE1300).
inline CVec2 GetLayoutBoxPos(int layout, int index)
{
    int i = LayoutBase(layout) + index;
    CVec2 r;
    r.x = (float)g_layoutBoxes[i].x;
    r.y = (float)g_layoutBoxes[i].y;
    return r;
}

// The bottom right corner of a box. The width is scaled by 400/416 horizontally; the two multiplications must stay separate
// statements.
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
