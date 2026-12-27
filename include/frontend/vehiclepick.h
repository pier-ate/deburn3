// The crash junction picked on the screen CB3CrashJunctionSelectPage (g_screenMgr+0x3304, 0x55C694;
// src/frontend/screens/crashselect.cpp): the screen's first fields. The code calls the junctions vehicles.
#ifndef FRONTEND_VEHICLEPICK_H
#define FRONTEND_VEHICLEPICK_H

#include "core/defs.h"

struct SCrashEventPick
{
    void *vtbl;                         // +0x00
    int   m_index;                      // +0x04 0 = random, else 1 + vehicle index (or the vehicle when !m_random)
    bool  m_random;                     // +0x08 false: m_index is a vehicle index directly
};

// 0x74640 (picker=EAX, CgsID in EDX:EAX).
CgsID GetPickedCrashEvent(const SCrashEventPick *picker);

#endif
