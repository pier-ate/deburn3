// Career event table queries (config/tu_split.csv tu 429, 0x157C20-0x1585A0).
#include "assets/events.h"
#include "assets/vehicledb.h"
#include "cg1/cgsid.h"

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

// Index of a track variant ID ("US_C1_V1"), or -1.
static inline int FindTrackVariant(CgsID track)
{
    for (int v = 0; v < kNumTrackVariants; v++) {
        if (g_trackVariants[v] == track)
            return v;
    }
    return -1;
}

// Region of a track variant from its first letter (AS 2, EU 1, US 0, else 3).
static inline int TrackRegion(int variant)
{
    char name[16];
    CgsIDToString(g_trackVariants[variant], name);
    switch (name[0]) {
    case 'A':
        return 2;
    case 'E':
        return 1;
    case 'U':
        return 0;
    }
    return 3;
}

// FUNCTION: 0x00157c20
// Text ID for a cup number (0-99).
int EventText(int cup)
{
    switch (cup) {
    case 0: case 6: case 14: case 20: case 26: case 34: case 40: case 46: case 54: case 60:
    case 66: case 74: case 80: case 86: case 94:
        return 0xA79;
    case 5: case 25: case 45: case 65: case 85:
        return 0xA7B;
    case 13: case 33: case 53: case 73: case 93:
        return 0xA7C;
    case 19: case 39: case 59: case 79: case 89:
        return 0xA7D;
    case 99:
        return 0xA7E;
    }
    return 0xA7A;
}

// FUNCTION: 0x00157ce0  (NONMATCHING: first draft. The original zeroes the counts with 18 separate stores, inlines GetEventTrack and keeps the region switch inline)
// Counts the events on each course.
void CountCourseEvents()
{
    for (int c = 0; c < kNumCourses; c++)
        g_courseEventCount[c] = 0;
    for (int e = 0; e < kNumEvents; e++) {
        int v = FindTrackVariant(GetEventTrack(EventId(e)));
        g_courseEventCount[GetEventCourse(e, TrackRegion(v))]++;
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

// FUNCTION: 0x00158080  (NONMATCHING: event arrives in EAX here, ECX in the original; the rest is the same code with EAX/ECX swapped. Parameter order and the GetEventMember shapes did not change it; r3b tried: idx hoisted, single-expression return, swapped compare, inlined GetEventMember shape, GetEventMember call (not inlined); GetEventType/GetEventMember match with ECX but no source difference found that moves this one)
bool IsEventOnCourse(int event, int region, int course)
{
    CgsID id = CourseOfTrack(GetEventTrack(EventId(event)));
    if (id == g_courses[CourseStart(region) + course])
        return true;
    return false;
}

// FUNCTION: 0x00158120  (NONMATCHING: event in EAX instead of ECX, as 0x158080, and the loop's course-count switch is laid out differently)
int GetEventCourse(int event, int region)
{
    CgsID id = CourseOfTrack(GetEventTrack(EventId(event)));
    const CgsID *courses = &g_courses[CourseStart(region)];
    for (int i = 0; i < CourseCount(region); i++) {
        if (id == courses[i])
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
    return g_eventUnlocked[event] == 0;
}

// Placeholder: the profile's per-event result (signed bytes at +0x386; 3 = ?).
static inline signed char &EventResult(SProfileRecord *profile, int event)
{
    return ((signed char *)profile)[0x386 + event];
}

static inline bool HasWonEvent(SProfileRecord *profile, int event)
{
    if (event == -1)
        return true;
    if (EventResult(profile, event) > 0)
        return true;
    return false;
}

struct SProfileRecord;
bool __stdcall Func_1E1A0(int best, SProfileRecord *profile, int event);    // 0x0001E1A0 (profile_001)

// FUNCTION: 0x00158400  (NONMATCHING: first draft)
// Progress over the events on one course: 0 none open, 1 open, 2 one can be won now,
// 3 a type-2 event is open, 4 all won (placeholder reading).
int GetRegionCourseStatus(int region, int course, SProfileRecord *profile)
{
    int best = -1;
    for (int e = 0; e < kNumEvents; e++) {
        if (g_eventUnlocked[e] && g_eventRank[e] > best)
            best = g_eventRank[e];
    }
    int status = 0;
    for (int e = 0; e < kNumEvents; e++) {
        int v = FindTrackVariant(GetEventTrack(EventId(e)));
        if (region == TrackRegion(v) && IsEventOnCourse(e, region, course) && !IsEventLocked(e)) {
            if (!HasWonEvent(profile, e)) {
                if (GetEventType(e) == 2)
                    status = 3;
                else if (Func_1E1A0(best, profile, e))
                    status = 2;
                else if (status != 2 && status != 3)
                    status = 1;
            } else {
                CVehicle *veh = FindEventVehicle(e);
                if (veh && *(unsigned __int64 *)((char *)veh + 0x10) != 0 && e != -1 &&
                    EventResult(profile, e) != 3)
                    status = 1;
                else if (status == 0)
                    status = 4;
            }
        }
    }
    return status;
}
