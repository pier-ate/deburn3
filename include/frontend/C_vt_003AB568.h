// Widget C_vt_003AB568 (g_widgetMgr+0x6EF0 = 0x556E20, size 0x690): a "< name >" selector that
// cycles through the tracks of a region (mode 0) or the vehicles of a region (modes 1 and 2),
// drawn as two "CarArrow" sprites around a text sprite. Code in
// src/frontend/widgets/C_vt_003AB568.cpp (0xCAE70-0xCB37F). Driven by the screen at 0x80790.
// Included by include/frontend/widgetmgr.h.
#ifndef FRONTEND_C_VT_003AB568_H
#define FRONTEND_C_VT_003AB568_H

#include "core/defs.h"                  // CgsID
#include "frontend/feheap.h"            // CFeWidget
#include "frontend/C_vt_003AB5D8.h"     // CFeSprite

class C_vt_003AB568 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0x249B0 (shared, an empty `ret 4`)
    void Release();                     // 0xCAEF0

    enum { kMaxTracks = 36, kMaxVehicles = 100 };

    // 0xCAE70: this=EDX, mode=EAX, region=ECX, index on the stack (ret 4).
    bool  Init(int mode, int region, int index);
    // 0xCB010 (this EAX): the next entry, wrapping round.
    CgsID Next();       // returns Refresh()'s id (p52_hot: was void; the caller 0x80AF4 reads EDX:EAX)
    // 0xCB040 (this EBX): lays the arrows and the name out; returns the shown id (EDX:EAX).
    CgsID Refresh();
    // 0xCB1F0 (this on the stack, ret 4): fills the lists for the mode and region; returns
    // the number of entries.
    int   BuildList();

    int    m_mode;                      // +0x0C 0 = tracks, 1/2 = vehicles
    int    m_region;                    // +0x10
    int    m_count;                     // +0x14
    int    m_index;                     // +0x18
    int    m_1C;
    CgsID  m_tracks[kMaxTracks];        // +0x020
    int    m_trackText[kMaxTracks];     // +0x140 text ids of the names
    CgsID  m_vehicles[kMaxVehicles];    // +0x1D0
    int    m_vehicleText[kMaxVehicles]; // +0x4F0
    CFeSprite *m_left;                  // +0x680 left arrow (layer + 1)
    CFeSprite *m_right;                 // +0x684 right arrow
    CFeSprite *m_name;                  // +0x688 text
    int    m_68C;
};
typedef char CheckSize_C_vt_003AB568[sizeof(C_vt_003AB568) == 0x690 ? 1 : -1];

#endif
