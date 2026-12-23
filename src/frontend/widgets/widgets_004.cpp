// Event / vehicle picker CB3SatNavComponent (g_widgetMgr+0x70): the backwards seek to the nearest
// unlocked entry (config/tu_split.csv tu 317, 0xE21D0-0xE2480, no XCU segment).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/randomunlock.h"
#include "camera/tracktables.h"
#include "cg1/cgsid.h"
#include "core/conv.h"
#include "assets/trackregion.h"      // EventTrackRegion: GetEventTrack + FindTrackIndex + GetTrackRegion expanded

bool IsOnCourse(int region, int entry, int course);   // 0x1579A0 (assets_010: region=EAX, entry=ECX, course on the stack)

// Parks the picker on entry `index` of the course `course` at list position `pos`.
static __forceinline void SelectEntry(CB3SatNavComponent *w, int region, int pos, bool isVehicle, int index, int course)
{
    w->m_pos = pos;
    w->m_isVehicle = isVehicle;
    w->m_index = index;
    w->m_regionId[region] = course;
    w->m_regionIsVehicle[w->m_region] = w->m_isVehicle;
    if (w->m_pos != w->m_last) {
        w->m_710 = 0.0f;
        w->m_8e4 = true;
    }
    w->m_id = course;
}

// FUNCTION: 0x000e21d0 ?PrevEntry@CB3SatNavComponent@@QAE_NXZ
// esc120: matched by FindTrackIndex in its return form (now TrackIndexOf in assets/trackregion.h, esc167), m_region read once inside a
// `pos >= 0` guard (the game loads it after the js; a plain `for` hoists it above the guard, a
// `return false` guard duplicates the exit), and the vehicle-region cases written `if (c == X) break;
// continue;` as in NextEntry 0xE2480.
// Walks the region's list of courses backwards from the current position; for each course it
// looks for an event (then a vehicle) on that course that is unlocked, and parks the picker on it.
bool CB3SatNavComponent::PrevEntry()
{
    CONV_STACK_THIS();
    int pos = m_pos - 1;
    if (pos >= 0) {
        int region = m_region;
        for (; pos >= 0; pos--) {
            int *pc = &m_ids[region][pos];
            int course = *pc;
            int i;
            for (i = 0; i < kNumEvents; i++) {
                CgsID event = EventFirstId(i);
                if (region == EventTrackRegion(event) && IsEventOnCourse(i, region, course) && !IsEventLocked(i)) {
                    SelectEntry(this, region, pos, false, i, course);
                    return true;
                }
            }
            for (i = 0; i < kNumVehicleIds; i++) {
                char name[13];
                CgsIDToString(g_vehicleIds[i], name);
                switch (region) {
                case 0:
                    if (name[6] == 'U')
                        break;
                    continue;
                case 1:
                    if (name[6] == 'E')
                        break;
                    continue;
                case 2:
                    if (name[6] == 'A')
                        break;
                    continue;
                default:
                    continue;
                }
                if (IsOnCourse(region, i, course) && !IsLocked(i)) {
                    SelectEntry(this, region, pos, true, i, course);
                    return true;
                }
            }
        }
    }
    return false;
}
