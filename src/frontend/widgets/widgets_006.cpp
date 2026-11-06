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

// FUNCTION: 0x000e2780  (NONMATCHING: esc582: 19; (int)/(unsigned) group index, `*g_eventGroups[id]`, a CgsID pointer
// walk 32, a reference + one ternary call 28; permuter 600 s reached 6 only by dropping the group id's high word
// (`& 0xFFFFFFFF`, wrong behaviour): without the hi load the event arm takes the game's index ECX / id EAX:ECX; the game loads m_index per arm, event index in ECX with id lo/hi in EAX/ECX; ours hoists m_index into EAX above the jne and the halves swap; tried: one-call if/else and ternary, vehicle-first, index locals, raw-offset load in one arm, split return of group id, 32-bit split compare; esc294: EventFirstId(m_index), switch on m_isVehicle, pointer locals into the tables, `m_isVehicle == true` first, the vehicle arm's index through another struct view or an unsigned lvalue (the load is still hoisted: cl matches the address, not the expression); suspect: register choice in the event arm, the hoist follows from it; best score 19)
// The track of the current event (or vehicle) entry.
CgsID CB3SatNavComponent::CurrentTrack()
{
    if (!m_isVehicle) {
        CgsID id = g_events[m_index];
        if (id < kNumEventGroups)
            id = g_eventGroups[id][0];
        return GetEventTrack(id);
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
        if (g_eventUnlocked[index] == 0) {
            return true;
        } else {
            return false;
        }
    }
    if (g_unlocked[index]) {
        return false;
    } else {
        return true;
    }
}
