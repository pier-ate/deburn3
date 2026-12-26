// Career event table queries (config/tu_split.csv tu 429, 0x157C20-0x1585A0).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "assets/events.h"
#include "assets/trackregion.h"     // GetEventTrack/FindTrackIndex/GetTrackRegion inline twins
#include "assets/vehicledb.h"
#include "cg1/cgsid.h"
#include "core/conv.h"
#include "profile/calculateddata.h"

struct CEventText                                       // camera/tracktables.h
{
    int title;
    int subtitle;
    int pad;
};
extern const CEventText g_eventTexts[kNumEvents];
extern const CgsID g_bonusEvents[];

// The file's own constants, in the game's order (row 418 of config/xcu/header_profiles.csv; q7x). Tables of the career events; the index is the
// event's place in g_events. The long ones come from the XBE (tools/gentables.py).
// The harness of the navigation screen brings tables of its own (C_vt_003AB4D0.d80e0.cpp: storage the compiler must not see through).
#ifndef FRONTEND_C_VT_003AB4D0_H
#include "assets/uipaths.h"
extern const CgsID g_events[kNumEvents] = {             // 0x0039DF38 id, or the number of a group (a cup)
#include "events.inc"
};
extern const int g_eventKinds[kNumEvents] = {           // 0x0039E180 EventKindText
#include "eventkinds.inc"
};
extern const char g_eventSelectable[kNumEvents] = {     // 0x0039E2A8 profile/profile_001.cpp Profile_1C9D0
#include "eventselectable.inc"
};
extern const signed char g_eventRank[kNumEvents] = {     // 0x0039E2F8
    0, 1, 1, 1, 2, 3, 2, 3, 2, 3, 5, 5, 6, 7, 6, 7, 7, 8, 8, 8, 7, 8, 9, 11, 11, 12, 13, 13, 14, 12, 13, 14, 15, 14, 15,
    15, 16, 18, 18, 20, 21, 21, 22, 19, 19, 20, 22, 21, 22, 23, 22, 23, 23, 24, 26, 26, 27, 27, 28, 28, 29, 29, 31, 30,
    30, 30, 30, 31, 31, 32, 32, 33, 33,
};
extern const CEventText g_eventTexts[kNumEvents] = {    // 0x0039E348 text ids
#include "eventtexts.inc"
};
extern const CgsID g_eventGroup0[3] = {                 // 0x0039E6B8 the events of each cup
    0x11E8F907AF5840D5ui64, 0x120E39C5EF64E654ui64, 0x12337A842F583454ui64,
};
extern const CgsID g_eventGroup1[3] = {                 // 0x0039E6D0
    0x11E8FEFF78A03455ui64, 0x120E3FBDB8A040D4ui64, 0x1233807BF8A9F854ui64,
};
extern const CgsID g_eventGroup2[3] = {                 // 0x0039E6E8
    0x11E904F5EC6A6715ui64, 0x120E45B42C6A5454ui64, 0x123386726C6A5A94ui64,
};
extern const CgsID g_eventGroup3[3] = {                 // 0x0039E700
    0x11E90AEEA9E30655ui64, 0x120E4BACE9E01E95ui64, 0x12338C6B29E01854ui64,
};
extern const CgsID g_eventGroup4[4] = {                 // 0x0039E718
    0x11E910E5664BF854ui64, 0x120E51A3BF041854ui64, 0x12339261FF041E94ui64, 0x1258D320A05DF854ui64,
};
extern const CgsID g_eventGroup5[4] = {                 // 0x0039E738
    0x11E916D6FCA9F855ui64, 0x120E5794DB501855ui64, 0x123398531B501E95ui64, 0x1258D9114297F855ui64,
};
extern const CgsID g_eventGroup6[4] = {                 // 0x0039E758
    0x11E916D7F0D0E654ui64, 0x120E579630D0EC94ui64, 0x123398540F770654ui64, 0x1258D9124F770C94ui64,
};
// The paths of the marker on the satellite navigation screen lie around the next table (q31x: from core/gamedata.cpp).
#include "../core/uipaths_first.inc"                     // 0x003ECA68, 0x003ECAE0
const CgsID *g_eventGroups[kNumEventGroups] = {         // 0x003ED0F8 (q18x: .data, so the pointers are not const)
    g_eventGroup0, g_eventGroup1, g_eventGroup2, g_eventGroup3, g_eventGroup4, g_eventGroup5, g_eventGroup6,
};
#include "../core/uipaths.inc"                           // 0x003ED118: the other 62
extern const int g_eventGroupSizes[kNumEventGroups] = { 3, 3, 3, 3, 4, 4, 4 }; // 0x0039E778
extern const CgsID g_courses[kNumCourses] = {           // 0x0039E798 the first event course of each region's courses: US 6, EU 8, AS 4
    0xC4BD58A3E8C00000ui64, 0xC4BD93F267800000ui64, 0xC4BD58579D800000ui64, 0xC4BDA5FA30200000ui64,
    0xC4BDA5D40A800000ui64, 0xC4BD587DC3200000ui64, 0x67E5FE341D800000ui64, 0x67E639CEE7800000ui64,
    0x67E5FE5A43200000ui64, 0x67E64BD6B0200000ui64, 0x67E64BB08A800000ui64, 0x67E5FE8068C00000ui64,
    0x67E639F50D200000ui64, 0x67E5FEA68E600000ui64, 0x5053061BE8C00000ui64, 0x5053416A67800000ui64,
    0x505305CF9D800000ui64, 0x505305F5C3200000ui64,
};
// The bonus events, 0-terminated. The game folds g_bonusEvents[0] to immediates in IsBonusEvent (`mov esi,0x768040D4 / mov ecx,0x135D8070`), so
// the table needs its initialiser here (esc682, g2).
extern const CgsID g_bonusEvents[] = {                  // 0x0039E828
#include "bonusevents.inc"
};
// The marker's path to each event on the satellite navigation screen (frontend/widgets/C_vt_003AB4D0.cpp).
extern SPickList2 g_fe_41A360[28];
SPickList2 g_fe_41A360[28] = {                          // 0x0041A360
#include "eventpaths.inc"
};
#endif

// The ID of an entry (the first event of a group entry).
static inline CgsID EventId(int event)
{
    CgsID id = g_events[event];
    if (id < kNumEventGroups)
        id = g_eventGroups[id][0];
    return id;
}

// First of the region's courses in g_courses, and how many it has.
static inline int CourseStart(int region)
{
    switch (region) {
    case 0:
        return 0;
    case 1:
        return 6;
    case 2:
        return 14;
    }
    return 0;
}

static inline int CourseCount(int region)
{
    switch (region) {
    case 0:
        return 6;
    case 1:
        return 8;
    case 2:
        return 4;
    }
    return 0;
}

// "US_C3_V1" -> "US_C3": the first five characters.
static inline CgsID CourseOfTrack(CgsID track)
{
    return track / CGSID_POW40_7 % CGSID_POW40_5 * CGSID_POW40_7;
}

// FUNCTION: 0x00157ce0
// esc165: matched by EventTrackRegion (assets/trackregion.h: GetEventTrack, FindTrackIndex and
// GetTrackRegion expanded, the chain through named locals) and the course in its own local (inside the
// subscript, `g_courseEventCount[GetEventCourse(..)]++` keeps the element address in a register).
// Counts the events on each course.
void CountCourseEvents()
{
    for (int c = 0; c < kNumCourses; c++)
        g_courseEventCount[c] = 0;
    for (int e = 0; e < kNumEvents; e++) {
        int course = GetEventCourse(e, EventTrackRegion(EventId(e)));
        g_courseEventCount[course]++;
    }
}

// FUNCTION: 0x00157e60
int FindEvent(CgsID id)
{
    for (int e = 0; e < kNumEvents; e++) {
        CgsID entry = g_events[e];
        if (entry < kNumEventGroups) {
            for (int i = 0; i < g_eventGroupSizes[entry]; i++) {
                if (g_eventGroups[entry][i] == id)
                    return e;
            }
        } else if (entry == id) {
            return e;
        }
    }
    return -1;
}

// FUNCTION: 0x00157ed0
// The vehicle an event awards.
CVehicle *FindEventVehicle(int event)
{
    for (int g = 0; g < g_vehicleDb->numGroups; g++) {
        CVehicleGroup *group = &g_vehicleDb->groups[g];
        for (int c = 0; c < group->numClasses; c++) {
            CVehicleClass *cls = &group->classes[c];
            for (int v = 0; v < cls->numVehicles; v++) {
                CVehicle *veh = &cls->vehicles[v];
                if (FindEvent(veh->info->id) == event)
                    return veh;
            }
        }
    }
    return 0;
}

// FUNCTION: 0x00157f90
CVehicleClass *FindEventClass(int event)
{
    for (int g = 0; g < g_vehicleDb->numGroups; g++) {
        CVehicleGroup *group = &g_vehicleDb->groups[g];
        for (int c = 0; c < group->numClasses; c++) {
            CVehicleClass *cls = &group->classes[c];
            for (int v = 0; v < cls->numVehicles; v++) {
                if (FindEvent(cls->vehicles[v].info->id) == event)
                    return cls;
            }
        }
    }
    return 0;
}

// FUNCTION: 0x00158050
CgsID GetEventMember(int event, int n)
{
    CgsID entry = g_events[event];
    return (kNumEventGroups > entry) ? g_eventGroups[entry][n] : entry;
}

// FUNCTION: 0x00158080
// The event lookup written out with a ternary as the argument (EventId's
// if-assign shape put event in EAX instead of ECX).
bool IsEventOnCourse(int event, int region, int course)
{
    CgsID e = g_events[event];
    CgsID id = CourseOfTrack(GetEventTrack(e < kNumEventGroups ? g_eventGroups[e][0] : e));
    if (id == g_courses[CourseStart(region) + course])
        return true;
    return false;
}

// FUNCTION: 0x00158120 (matched: `int start = CourseStart(region); int i;` declared before the loop, indexed g_courses[start + i])
int GetEventCourse(int event, int region)
{
    CONV_STACK(region);
    CgsID e = g_events[event];
    CgsID id = CourseOfTrack(GetEventTrack(e < kNumEventGroups ? g_eventGroups[e][0] : e));
    int start = CourseStart(region);
    int i;
    for (i = 0; i < CourseCount(region); i++) {
        if (id == g_courses[start + i])
            return i;
    }
    return -1;
}

// FUNCTION: 0x001581f0
int EventKindText(int event)
{
    switch (g_eventKinds[event]) {
    case 0:
        return 0xBDA;
    case 1:
        return 0xBDB;
    case 2:
        return 0xBDC;
    case 3:
        return 0xBDD;
    case 4:
        return 0xBDE;
    case 5:
        return 0xC28;
    case 6:
        return 0x9A9;
    case 7:
        return 0xB2E;
    }
    return 0x15E;
}

// FUNCTION: 0x00158260
// Which cup a group's first event opens ("0A0100USC2V1" ...), 8 for none.
int GetCupType(CgsID id)
{
    if (id == 0x135D866657803A94ui64)
        return 1;
    if (id == 0x135D8C5BD7265454ui64)
        return 2;
    if (id == 0x13F2954AB82660D4ui64)
        return 3;
    if (id == 0x13A819C4006E3455ui64)
        return 4;
    return 8;
}

// FUNCTION: 0x001582d0
// "0A0000USC3V1" -> "US_C3_V1" (rewritten in place).
CgsID GetEventTrack(CgsID event)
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
    return CgsIDFromString(name);
}

// FUNCTION: 0x00158340
// The event type from its second character: A-G, or a digit.
int GetEventType(int event)
{
    char name[16];
    CgsIDToString(EventId(event), name);
    int type = 0;
    switch (name[1]) {
    case 'A':
        return 1;
    case 'B':
        return 6;
    case 'C':
        return 7;
    case 'D':
        return 8;
    case 'E':
        return 9;
    case 'F':
        return 10;
    case 'G':
        return 11;
    }
    if (name[1] >= '0' && name[1] <= '9')
        type = 2;
    return type;
}

static inline bool IsEventLocked(int event)
{
    if (event == -1)
        return false;
    return g_calculatedData.m_eventUnlocked[event] == 0;
}

// Placeholder: the profile's per-event result (signed bytes at +0x386; 3 = ?).
// As C_vt_003AB4D0's ProfileEntryState (0xD80E0 MATCH): event -1 reads as 3.
static __forceinline int EventResult(SProfileRecord *profile, int event)
{
    if (event == -1)
        return 3;
    return ((signed char *)profile)[0x386 + event];
}

struct SProfileRecord;
bool __stdcall Func_1E1A0(int best, SProfileRecord *profile, int event);    // 0x0001E1A0 (profile_001)

// FUNCTION: 0x00158400
// esc376: MATCH (94 -> 23 -> 0). The won test is the int-returning EventResult with its own `event == -1`
// guard (C_vt_003AB4D0's ProfileEntryState form, 0xD80E0): the game's `movsx eax,...; test eax,eax; jg` and,
// through the extra profile weight, profile in EBP with best spilled. Written `!(r > 0)` (`r < 1` gives
// `cmp eax,1; jge`; swapping the arms reorders the blocks: 110).
// Progress over the events on one course: 0 none open, 1 open, 2 one can be won now,
// 3 a type-2 event is open, 4 all won (placeholder reading).
int GetRegionCourseStatus(int region, int course, SProfileRecord *profile)
{
    int best = -1;
    for (int e = 0; e < kNumEvents; e++) {
        if (g_calculatedData.m_eventUnlocked[e] && g_eventRank[e] > best)
            best = g_eventRank[e];
    }
    int status = 0;
    for (int e = 0; e < kNumEvents; e++) {
        CgsID track = GetEventTrack(EventId(e));
        if (region == TrackVariantRegion(track) && IsEventOnCourse(e, region, course) && !IsEventLocked(e)) {
            if (!(EventResult(profile, e) > 0)) {
                if (GetEventType(e) == 2)
                    status = 3;
                else if (Func_1E1A0(best, profile, e))
                    status = 2;
                else if (status != 2 && status != 3)
                    status = 1;
            } else {
                CVehicle *veh = FindEventVehicle(e);
                if (veh && *(unsigned __int64 *)((char *)veh + 0x10) != 0 && EventResult(profile, e) != 3)
                    status = 1;
                else if (status == 0)
                    status = 4;
            }
        }
    }
    return status;
}

// FUNCTION: 0x001585a0
bool IsBonusEvent(CgsID id)
{
    for (int i = 0; g_bonusEvents[i]; i++) {
        if (g_bonusEvents[i] == id)
            return true;
    }
    return false;
}

// FUNCTION: 0x001585f0
int GetEventTextId(int type, bool title)
{
    if (title)
        return g_eventTexts[type].title;
    return g_eventTexts[type].subtitle;
}

int g_courseEventCount[kNumCourses];                     // 0x0047A088 (q33x: from core/gamedata.cpp)
