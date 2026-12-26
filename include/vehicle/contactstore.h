// The shared contact list every car's m_contacts (+0x200) starts with: the head and, behind it, the room for 64 triangles and their
// surface ids. One object (q34x): its vectors' constructor puts it into LTCG's block of start-up objects at 0x5A3AA0; as three
// objects the head and the two pools lay in the block of plain globals.
#ifndef VEHICLE_CONTACTSTORE_H
#define VEHICLE_CONTACTSTORE_H

#include "core/vec4.h"

struct CRumbleHead
{
    int   m_0;                          // +0x0000 number of contacts
    char *m_4;                          // +0x0004 = m_tris
    char *m_8;                          // +0x0008 = m_ids
    CVec4 m_tris[64][6];                // +0x0010 (0x60 bytes each)
    short m_ids[0x60];                  // +0x1810
};
typedef char CheckSize_CRumbleHead[sizeof(CRumbleHead) == 0x18D0 ? 1 : -1];
extern CRumbleHead g_rumbleHead;        // 0x005A3AA0 (src/vehicle/vehicle_r366.cpp)
#define g_rumblePoolA ((char *)g_rumbleHead.m_tris)     // 0x005A3AB0
#define g_rumblePoolB ((char *)g_rumbleHead.m_ids)      // 0x005A52B0

#endif
