// An AI behaviour/task record (placeholder name) embedded at +0x170 in its owner (0x175A10 passes
// `lea ecx,[esi+0x170]` and the owner's +4 in EAX).
#ifndef AI_AIBEHAVIOUR_H
#define AI_AIBEHAVIOUR_H

#include "core/vec4.h"

struct __declspec(align(16)) CAIBehaviour
{
    int    m_state;                     // +0x00 (5 after Start)
    char   m_pad04[0x10 - 0x04];
    CVec4  m_10;                        // +0x10
    bool   m_20;                        // +0x20
    bool   m_21;                        // +0x21
    bool   m_22;                        // +0x22
    bool   m_23;                        // +0x23 (1 after Reset)
    bool   m_24;                        // +0x24
    char   m_pad25[0x28 - 0x25];
    float  m_28;                        // +0x28 (-1)
    float  m_endTime;                   // +0x2C (-1 = none)
    float  m_startTime;                 // +0x30 (-1 = none)
    float  m_34;                        // +0x34
    float  m_38;                        // +0x38
    float  m_3c;                        // +0x3C
    bool   m_40;                        // +0x40
    bool   m_41;                        // +0x41
    bool   m_42;                        // +0x42
    char   m_pad43[0x44 - 0x43];
    void  *m_owner;                     // +0x44
    int    m_48;                        // +0x48
    float  m_4c;                        // +0x4C
    float  m_50;                        // +0x50
    int    m_54;                        // +0x54
    bool   m_58;                        // +0x58

    inline void Reset();
    bool Start(void *owner);            // 0x169490 (ai_002; this=ECX, owner=EAX, ret AL)
};

#endif
