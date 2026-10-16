// Event / vehicle picker C_vt_003AB4D0 (g_widgetMgr+0x70): the backwards seek to the nearest
// unlocked entry (config/tu_split.csv tu 317, 0xE21D0-0xE2480, no XCU segment).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/randomunlock.h"
#include "camera/tracktables.h"
#include "cg1/cgsid.h"
#include "core/conv.h"

bool IsOnCourse(int region, int entry, int course);   // 0x1579A0 (assets_010: region=EAX, entry=ECX, course on the stack)

// FindTrackIndex (0x158640) expanded: the game's copies fall through to `or ecx,-1` with the loop
// counter as the index, i.e. the function's own return form (esc120).
static __forceinline int FindTrackIndexInl(CgsID track)
{
    for (int t = 0; t < kNumTrackVariants; t++) {
        if (g_trackVariants[t] == track)
            return t;
    }
    return -1;
}

// GetEventTrack (0x1582D0), FindTrackIndex (0x158640) and GetTrackRegion (0x1586A0) expanded:
// "0A0000USC3V1" -> "US_C3_V1" -> its index in g_trackVariants -> the region of that variant.
static __forceinline int EventRegionOf(CgsID event)
{
    char name[16];
    CgsIDToString(event, name);
    name[0] = name[6];
    name[1] = name[7];
    name[2] = '_';
    name[3] = name[8];
    name[4] = name[9];
    name[5] = '_';
    name[6] = name[10];
    name[7] = name[11];
    name[8] = 0;
    CgsID track = CgsIDFromString(name);
    int index = FindTrackIndexInl(track);
    char vname[16];
    CgsIDToString(g_trackVariants[index], vname);
    switch (vname[0]) {
    case 'A':
        return REGION_A;
    case 'E':
        return REGION_E;
    }
    return vname[0] == 'U' ? REGION_U : REGION_OTHER;
}

// Parks the picker on entry `index` of the course `course` at list position `pos`.
static __forceinline void SelectEntry(C_vt_003AB4D0 *w, int region, int pos, bool isVehicle, int index, int course)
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

// FUNCTION: 0x000e21d0 ?PrevEntry@C_vt_003AB4D0@@QAE_NXZ
// esc120: matched by FindTrackIndex in its return form (FindTrackIndexInl), m_region read once inside a
// `pos >= 0` guard (the game loads it after the js; a plain `for` hoists it above the guard, a
// `return false` guard duplicates the exit), and the vehicle-region cases written `if (c == X) break;
// continue;` as in NextEntry 0xE2480.
// Walks the region's list of courses backwards from the current position; for each course it
// looks for an event (then a vehicle) on that course that is unlocked, and parks the picker on it.
bool C_vt_003AB4D0::PrevEntry()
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
                if (region == EventRegionOf(event) && IsEventOnCourse(i, region, course) && !IsEventLocked(i)) {
                    SelectEntry(this, region, pos, false, i, course);
                    return true;
                }
            }
            for (i = 0; i < kNumVehicleIds; i++) {
                char name[16];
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
