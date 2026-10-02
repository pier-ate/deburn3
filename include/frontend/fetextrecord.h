// A 0x50-byte front-end text/sprite record (placeholder name and fields). Copied with a
// user-written, non-inline operator= (0x00075950 in screens_008.cpp, this=EAX, source=ECX; a
// compiler-generated one would be inlined everywhere under /Ob1), called from
// 0x759F0 (template 0x0056D850 into 0x0056C8F0), 0x96FE0 (into the array at 0x0056C850) and
// 0xCF5F9 (into a local). It copies member by member: movaps for the vectors, dword moves for the
// rest.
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
    CVec4       m_20;                   // +0x20 (0x759F0 stores a colour from 0x557890)
    float       m_30;                   // +0x30
    float       m_34;                   // +0x34
    int         m_38;                   // +0x38
    int         m_3c;                   // +0x3C
    int         m_40;                   // +0x40
    int         m_44;                   // +0x44
    const char *m_text;                 // +0x48 (0x759F0: the 0x467AB4 buffer)
    int         m_4c;                   // +0x4C

    CFeTextRecord &operator=(const CFeTextRecord &o);   // 0x00075950 (this=EAX, o=ECX)
};
typedef char CheckSize_CFeTextRecord[sizeof(CFeTextRecord) == 0x50 ? 1 : -1];

#endif
