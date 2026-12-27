// A 0x50-byte front-end text/sprite record. Must keep its own assignment operator, which copies member by member
// (0x00075950 in scoreboard.cpp, this=EAX, source=ECX); called from
// 0x759F0 (template 0x0056D850 into 0x0056C8F0), 0x96FE0 (into the array at 0x0056C850) and
// 0xCF5F9 (into a local).
#ifndef FRONTEND_FETEXTRECORD_H
#define FRONTEND_FETEXTRECORD_H

#include "core/vec4.h"

struct CFeTextRecord
{
    CVec4       m_00;                   // +0x00
    float       m_10;                   // +0x10
    float       m_14;                   // +0x14
    float       m_18;                   // +0x18
    float       m_1c;                   // +0x1C
    CVec4       m_colour;                   // +0x20 (0x759F0 stores a colour from 0x557890)
    float       m_pivotX;                   // +0x30
    float       m_pivotY;                   // +0x34
    int         m_scaleX;                   // +0x38
    int         m_scaleY;                   // +0x3C
    int         m_height;                   // +0x40
    int         m_font;                   // +0x44
    const char *m_text;                 // +0x48 (0x759F0: the 0x467AB4 buffer)
    int         m_style;                   // +0x4C

    CFeTextRecord &operator=(const CFeTextRecord &o);   // 0x00075950 (this=EAX, o=ECX)
};
typedef char CheckSize_CFeTextRecord[sizeof(CFeTextRecord) == 0x50 ? 1 : -1];

#endif
