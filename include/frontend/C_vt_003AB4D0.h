// Widget C_vt_003AB4D0 (g_widgetMgr+0x70, size 0x9F0): the event / vehicle picker. It lists
// either career events (g_events) or the unlockable vehicles (g_vehicleIds), split by region
// (0 = US, 1 = EU, 2 = AS). Only the fields used by widgets_005/widgets_006 are named.
// Included by include/frontend/widgetmgr.h.
#ifndef FRONTEND_C_VT_003AB4D0_H
#define FRONTEND_C_VT_003AB4D0_H

#include "core/defs.h"                  // CgsID
#include "frontend/feheap.h"            // CFeWidget
#include "assets/events.h"
#include "assets/vehicledb.h"

// The id of a career event; a group entry (a cup) stands for its first event.
inline CgsID EventFirstId(int event)
{
    CgsID id = g_events[event];
    if (id < kNumEventGroups)
        id = g_eventGroups[id][0];
    return id;
}

class C_vt_003AB4D0 : public CFeWidget
{
public:
    void Slot0(int arg);
    void Release();

    bool  NextEntry(int arg);           // 0xE2480 (this on the stack, ret 4)
    CgsID CurrentTrack();               // 0xE2780 (this EAX)
    CgsID SelectedId();                 // 0xE27E0 (this EAX)
    bool  IsSelectedLocked();           // 0xE2840 (this ECX)

    struct Entry                        // 0x10 bytes
    {
        int  index;                     // event or vehicle index, -1 = none
        char pad04[0xC];
    };

    char   m_0c[0xB0 - 0x0C];
    Entry  m_entries[26];               // +0x0B0
    unsigned short m_sel;               // +0x250
    char   m_252[2];
    int    m_region;                    // +0x254
    int    m_258;
    int    m_index;                     // +0x25C current event / vehicle
    int    m_260;
    int    m_id;                        // +0x264
    int    m_regionId[3];               // +0x268
    bool   m_regionIsVehicle[3];        // +0x274
    char   m_277;
    int    m_last;                      // +0x278
    int    m_pos;                       // +0x27C
    char   m_280[0x57C - 0x280];
    int    m_ids[3][0x1C];              // +0x57C per region
    char   m_6cc[0x710 - 0x6CC];
    float  m_710;                       // +0x710
    char   m_714[0x8E4 - 0x714];
    bool   m_8e4;                       // +0x8E4
    bool   m_8e5;
    bool   m_isVehicle;                 // +0x8E6
    char   m_8e7[0x9F0 - 0x8E7];
};
typedef char CheckSize_C_vt_003AB4D0[sizeof(C_vt_003AB4D0) == 0x9F0 ? 1 : -1];

#endif
