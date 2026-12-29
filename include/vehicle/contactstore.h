// The shared contact list that the m_contacts of every body (cars, loose parts, props) points to: the head and, behind it, the room for 96 triangles (0x40
// bytes each: three corners and the plane's normal, as CMatrix) and their surface ids (g_contactStoreTris, g_contactStoreIds).
// Must stay one object with constructed vectors, which places it among the start-up objects at 0x5A3AA0.
#ifndef VEHICLE_CONTACTSTORE_H
#define VEHICLE_CONTACTSTORE_H

#include "core/vec4.h"

// The triangles of the track, ramps and walls near the body that is being moved. One list serves all bodies, so it only holds good
// while one of them is being moved.
struct CContactStore
{
    int   m_count;                          // +0x0000 number of contacts
    char *m_triList;                          // +0x0004 = m_tris
    char *m_idList;                          // +0x0008 = m_ids
    CVec4 m_tris[64][6];                // +0x0010 0x60 triangles of 4 vectors (the same 0x1800 bytes)
    short m_ids[0x60];                  // +0x1810
};
typedef char CheckSize_CContactStore[sizeof(CContactStore) == 0x18D0 ? 1 : -1];
extern CContactStore g_contactStore;        // 0x005A3AA0 (src/vehicle/collidingbody.cpp)
#define g_contactStoreTris ((char *)g_contactStore.m_tris)     // 0x005A3AB0
#define g_contactStoreIds ((char *)g_contactStore.m_ids)      // 0x005A52B0

#endif
