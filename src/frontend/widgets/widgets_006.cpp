// Event / vehicle picker helpers (CB3SatNavComponent, g_widgetMgr+0x70) (config/tu_split.csv tu 319,
// 0xE2780-0xE2880, .CRT$XCU segment 302: headers H1 H2 H3 H5 H4 H6). The scroll bar's Init
// (0xE2880) and SetupArrow (0xE2A60) head the scroll bar's TU, src/frontend/widgets/C_vt_003AB5D8.cpp
// (consolidation4 moved them there; wave3-frontend-1.md).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/randomunlock.h"
#include "core/conv.h"

// FUNCTION: 0x000e2780
// esc584: 19 -> MATCH with the group lookup as a ternary inside the call argument (the event id stays unchanged
// on the non-group path instead of being reassigned: `id = groups[id][0]` merged a reassigned id, which put its
// low half in ECX and hoisted m_index above the branch). `if (id >= 7) ev = id; else ev = group` gives 7.
// The track of the current event (or vehicle) entry.
CgsID CB3SatNavComponent::CurrentTrack()
{
    if (!m_isVehicle) {
        CgsID id = g_events[m_index];
        return GetEventTrack(id < kNumEventGroups ? g_eventGroups[id][0] : id);
    }
    return GetEventTrack(g_vehicleIds[m_index]);
}

// FUNCTION: 0x000e27e0
CgsID CB3SatNavComponent::SelectedId()
{
    unsigned long index = m_entries[g_widgetMgr.m_w0070.m_sel].index;
    return m_isVehicle ? g_vehicleIds[index] : EventFirstId(index);
}

// FUNCTION: 0x000e2840
bool CB3SatNavComponent::IsSelectedLocked()
{
    int index = m_entries[g_widgetMgr.m_w0070.m_sel].index;
    if (index == -1) {
        return false;
    }
    if (!m_isVehicle) {
        if (g_calculatedData.m_eventUnlocked[index] == 0) {
            return true;
        } else {
            return false;
        }
    }
    if (g_calculatedData.m_crashUnlocked[index]) {
        return false;
    } else {
        return true;
    }
}
