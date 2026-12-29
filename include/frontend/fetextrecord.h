// A text cell of a table, 0x50 bytes: frontend/fegrid.h's CFeStyledCell with
// its first 0x20 bytes named. Must keep its own assignment operator, which copies member by member
// (0x00075950 in scoreboard.cpp, this=EAX, source=ECX); called from
// 0x759F0 (template 0x0056D850 into 0x0056C8F0), 0x96FE0 (into the array at 0x0056C850) and
// 0xCF5F9 (into a local).
#ifndef FRONTEND_FETEXTRECORD_H
#define FRONTEND_FETEXTRECORD_H

#include "core/vec2.h"
#include "core/vec4.h"

struct CFont;

struct CFeTextRecord
{
    // The first three are only for CELLSTYLE_CAPTION: what stands behind the letters (CFeCaptionStyle in
    // cg1/render2d/sprites.cpp).
    CVec4                 m_outlineColour;  // +0x00 in spite of the name the shadow's colour; the outline is always black
    CVec2                 m_shadowOffset;   // +0x10 in pixels
    CVec2                 m_outlineSize;    // +0x18 how far the outline stands off, in pixels
    CVec4                 m_colour;     // +0x20 of the letters
    CVec2                 m_pivot;      // +0x30 (0, 0) left aligned, (1, 0) right aligned
    CVec2                 m_scale;      // +0x38 CELLSTYLE_SHADOW, CELLSTYLE_OUTLINE: how far these stand off, in pixels
    float                 m_height;     // +0x40 of the text
    CFont                *m_font;       // +0x44
    const unsigned short *m_text;       // +0x48
    int                   m_style;      // +0x4C CELLSTYLE_ (frontend/fegrid.h)

    CFeTextRecord &operator=(const CFeTextRecord &o);   // 0x00075950 (this=EAX, o=ECX)
};
typedef char CheckSize_CFeTextRecord[sizeof(CFeTextRecord) == 0x50 ? 1 : -1];

#endif
