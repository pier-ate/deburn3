// The lists of the game's cars and tracks: the class, region and file path that follow from an ID. Then the 100 crash events:
// their IDs, lookups in the progression data (assets/progressiondata.h), and which of them is on which course.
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
#include <string.h>
#include "assets/idlist.h"
#include "cg1/cgsid.h"
#include "assets/progressiondata.h"
#include "assets/events.h"              // COURSE_
#include "frontend/randomunlock.h"

// A car's own copy of its collision hull (CHull, assets/hull.h) with room for the parts behind it: after the copy (0x12EB61,
// physics/partdamage.cpp) Init points it at its own triangles, planes, vertices, edges and the bone
// weights of the vertices (CSkinWeight, assets/skin.h), in this order.
struct CVehicleTables
{
    char *tris;                           // +0x00 -> +0x01C
    char *planes;                           // +0x04 -> +0x0A0
    char *verts;                           // +0x08 -> +0x320
    char *edges;                           // +0x0C -> +0x480
    char *weights;                           // +0x10 -> +0x4F8
    char  data[0x4F8 - 0x14];

    void Init();
};

// FUNCTION: 0x00157190
void CVehicleTables::Init()
{
    planes = &data[0xA0 - 0x14];
    tris = &data[0x1C - 0x14];
    verts = &data[0x320 - 0x14];
    edges = &data[0x480 - 0x14];
    weights = &data[0x4F8 - 0x14];
}

// FUNCTION: 0x001571c0
bool CIdList::Contains(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return true;
    }
    return false;
}

// FUNCTION: 0x00157210
// "pveh/" + the class (first four characters) + "/" + the rest of the name.
void CIdList::GetVehiclePath(char *out, CgsID id)
{
    char name[16];
    strcpy(out, "pveh/");
    CgsIDToString(id, name);
    for (int i = 4; i < CGSID_MAX_CHARS; i++) {
        if (name[i] == ' ') {
            name[i] = 0;
            break;
        }
    }
    strncat(out, name, 4);
    strcat(out, "/");
    strcat(out, name + 4);
}

// FUNCTION: 0x001572c0
int CIdList::IndexOf(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return i;
    }
    return 0;
}

// FUNCTION: 0x00157300
// The vehicle class is the first four characters of the vehicle's ID.
int GetVehicleClass(CgsID id)
{
    char name[16];
    CgsIDToString(id, name);
    // 0x157321..0x157425 call 0x244BB1, _strnicmp (strncmp is 0x2439B0)
    if (_strnicmp(name, "COMP", 4) == 0)
        return VCLASS_COMP;
    if (_strnicmp(name, "MSCL", 4) == 0)
        return VCLASS_MSCL;
    if (_strnicmp(name, "CUPE", 4) == 0)
        return VCLASS_CUPE;
    if (_strnicmp(name, "SPRT", 4) == 0)
        return VCLASS_SPRT;
    if (_strnicmp(name, "SUPR", 4) == 0)
        return VCLASS_SUPR;
    if (_strnicmp(name, "HSPC", 4) == 0)
        return VCLASS_HSPC;
    if (_strnicmp(name, "HEVY", 4) == 0)
        return VCLASS_HEVY;
    if (_strnicmp(name, "TRAF", 4) == 0)
        return VCLASS_TRAF;
    if (_strnicmp(name, "TSPC", 4) == 0)
        return VCLASS_TSPC;
    return VCLASS_NONE;
}

// FUNCTION: 0x00157440
// The n-th (0-based) vehicle of a class, or 0.
CgsID CIdList::GetNthOfClass(int cls, int n)
{
    for (int i = 0; i < count; i++) {
        CgsID id = ids[i];
        if (GetVehicleClass(id) == cls) {
            if (n == 0)
                return id;
            n--;
        }
    }
    return 0;
}

// FUNCTION: 0x001574a0
int CIdList::CountOfClass(int cls)
{
    int found = 0;
    for (int i = 0; i < count; i++) {
        CgsID id = ids[i];
        if (GetVehicleClass(id) == cls)
            found++;
    }
    return found;
}

// FUNCTION: 0x001574f0
// "tracks/" + region + "/" + track + "_" + variant + "/", from an ID like "US_C1_V1".
void CIdList::GetTrackPath(char *out, CgsID id)
{
    char name[16];
    strcpy(out, "tracks/");
    CgsIDToString(id, name);
    strncat(out, name, 2);
    strcat(out, "/");
    strncat(out, name + 3, 2);
    strcat(out, "_");
    strncat(out, name + 6, 2);
    strcat(out, "/");
}

// FUNCTION: 0x001575a0
// The flag of an entry: a vehicle that can be offered, but a track that has no laps (CIdList::flags). True for IDs that are not in
// the list.
bool CIdList::IsFlagged(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return flags[i] != 0;
    }
    return true;
}

// FUNCTION: 0x001575f0
int CIdList::Find(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return i;
    }
    return -1;
}

// FUNCTION: 0x00157630
// The region is the first letter of a track ID: "AS...", "EU...", "US...".
int CIdList::GetRegion(CgsID id)
{
    char name[16];
    CgsIDToString(id, name);
    switch (name[0]) {
    case 'A':
        return REGION_AS;
    case 'E':
        return REGION_EU;
    case 'U':
        return REGION_US;
    }
    return REGION_NONE;
}

// FUNCTION: 0x00157680
// Start-up consistency check of the crash events' challenges (set 1). The results only fed
// asserts, which are compiled out of the retail build; the loops remain.
void CheckProgressionData()
{
    CChallengeSet *sets = g_progressionData->sets;
    for (int i = 0; i < kNumCrashEventIds; i++) {
        int place = i;                  // in the group
        for (int c = 0; c < sets[1].numGroups; c++) {
            if (place < sets[1].groups[c].numChallenges)
                break;
            place -= sets[1].groups[c].numChallenges;
        }
    }
    CChallengeSet *crashSet = &sets[1];
    for (int c = 0; c < crashSet->numGroups; c++) {
        CChallengeGroup *group = &crashSet->groups[c];
        for (int v = 0; v < group->numChallenges; v++) {
            CgsID id = group->challenges[v].stages->event;
            for (const CgsID *p = g_crashEventIds; (int)p < (int)(g_crashEventIds + kNumCrashEventIds); p++)
                if (*p == id)
                    break;
        }
    }
}

// FUNCTION: 0x00157720
// The same search as CrashEventIndexOf (assets/progressiondata.h). ONLY-MATCHING: must stay written out, not call it.
int FindCrashEventIndex(CgsID id)
{
    for (int i = 0; i < kNumCrashEventIds; i++)
        if (g_crashEventIds[i] == id)
            return i;
    return -1;
}

// FUNCTION: 0x00157760
// The challenge of a crash event, by its index in g_crashEventIds.
CChallengeInfo *FindCrashEventChallenge(int index)
{
    for (int g = 0; g < g_progressionData->numSets; g++) {
        CChallengeSet *challengeSet = &g_progressionData->sets[g];
        for (int c = 0; c < challengeSet->numGroups; c++) {
            CChallengeGroup *group = &challengeSet->groups[c];
            for (int v = 0; v < group->numChallenges; v++) {
                CChallengeInfo *challenge = &group->challenges[v];
                CgsID id = challenge->stages->event;
                if (CrashEventIndexOf(id) == index)
                    return challenge;
            }
        }
    }
    return 0;
}

// FUNCTION: 0x00157850
// The group that the crash event's challenge is in.
CChallengeGroup *FindCrashEventChallengeGroup(int index)
{
    for (int g = 0; g < g_progressionData->numSets; g++) {
        CChallengeSet *challengeSet = &g_progressionData->sets[g];
        for (int c = 0; c < challengeSet->numGroups; c++) {
            CChallengeGroup *group = &challengeSet->groups[c];
            for (int v = 0; v < group->numChallenges; v++) {
                CgsID id = group->challenges[v].stages->event;
                if (CrashEventIndexOf(id) == index)
                    return group;
            }
        }
    }
    return 0;
}

// 0x0039D870: the ids of the crash events, in the order of the profile's medals and unlocks. tools/gentables.py writes the .inc from the game's executable.
extern const CgsID g_crashEventIds[kNumCrashEventIds] = {
#include "vehicleids.inc"
};
// The rest of the file's own constants, in the game's order.
extern const int g_crashEventRegion[kNumCrashEventIds] = {     // 0x0039DB90 1 for the first 40, 2, then 3; not the events' regions now, perhaps once; no reader found
#include "crasheventregion.inc"
};
extern const signed char g_rankTable[20] = {             // 0x0039DD20 the rank of each in a group of 20 crash events (HighestCrashEventRank)
    0, 1, 1, 2, 2, 3, 4, 5, 5, 6, 6, 7, 7, 8, 9, 10, 10, 11, 11, 12,
};
extern const CgsID g_courseIds[10] = {                   // 0x0039DD38 the crash courses, grouped by region
    0xC4BD58A3E8C00000ui64, 0xC4BD58579D800000ui64, 0xC4BD587DC3200000ui64, 0x67E5FE341D800000ui64,
    0x67E5FE5A43200000ui64, 0x67E5FE8068C00000ui64, 0x67E5FEA68E600000ui64, 0x5053061BE8C00000ui64,
    0x505305CF9D800000ui64, 0x505305F5C3200000ui64,
};
extern const int g_courseCrashEvents[10] = {                // 0x0039DD88 the number of crash events on each course (as g_crashEventIds has them); no reader found
    9, 10, 11, 11, 9, 10, 10, 11, 11, 8,
};
#ifndef FRONTEND_SATNAV_H                         // a harness that includes this file and the picker's header has no use for the paths
#include "assets/uipaths.h"
extern SLocationPath g_satNavPaths[46];
SLocationPath g_satNavPaths[46] = {                       // 0x00419A20 paths on the navigation screen; no reader found
#include "uipathlist.inc"
};
extern SCrashEventPath g_crashEventPaths[kNumCrashEventIds];
SCrashEventPath g_crashEventPaths[kNumCrashEventIds] = {               // 0x00419B90 the line drawn on the map for each crash event (frontend/widgets/satnav.cpp)
#include "vehiclepaths.inc"
};
#endif
// Two objects of the screen that picks an event (read in satnav.cpp only) that the game has among this file's constants.
#include "core/vec2.h"
CVec2 g_satNavMovieSize(144.0f, 108.0f);                        // 0x004131C0 the size of the film
CVec2 g_satNavPanelOffsets[4] = {                                  // 0x004131C8 where the film stands, by SCrashEventPath::moviePlace
    CVec2(120.0f, 180.0f), CVec2(290.0f, 180.0f), CVec2(120.0f, 310.0f), CVec2(290.0f, 310.0f),
};

// ONLY-MATCHING: the three helpers below must use the buffer through a pointer (`name`), as IsRegionAvailable 0x158920 does. The
// compiler then takes them for functions that may write any memory, which the callers 0xD8530 and 0x1E5C0 need.

// The course of a crash event: "US_C3" from characters 6 to 9 of its name "1G0000USC3V1". Here and below `entry` is a place in
// g_crashEventIds.
static __forceinline CgsID CourseOf(int entry)
{
    char buf[16];
    char *name = buf;
    char course[12];
    CgsIDToString(g_crashEventIds[entry], name);
    course[0] = name[6];
    course[1] = name[7];
    course[2] = '_';
    course[3] = name[8];
    course[4] = name[9];
    course[5] = 0;
    return CgsIDFromString(course);
}

// FUNCTION: 0x00157940
// Whether the crash event is in the region. Must stay char, not bool. GetCourseStatus below uses its twin IsInRegionB.
char IsInRegion(int entry, int region)
{
    char buf[16];
    char *name = buf;
    CgsIDToString(g_crashEventIds[entry], name);
    switch (region) {
    case REGION_US:
        return name[6] == 'U';
    case REGION_EU:
        return name[6] == 'E';
    case REGION_AS:
        return name[6] == 'A';
    }
    return false;
}

// FUNCTION: 0x001579a0
// Whether the crash event is on course `course` of the region. The numbers go on from the region's race courses (g_courses, events.cpp):
// US 6 to 8, EU 8 to 11, AS 4 to 6.
bool IsOnCourse(int region, int entry, int course)
{
    int start, first;
    switch (region) {
    case REGION_US:
        start = 0;
        first = 6;
        break;
    case REGION_EU:
        start = 3;
        first = 8;
        break;
    case REGION_AS:
        start = 7;
        first = 4;
        break;
    }
    CgsID id = CourseOf(entry);
    if (id == g_courseIds[start - first + course])
        return true;
    return false;
}

// FUNCTION: 0x00157a60
// The number of a crash event's course in the region (as in IsOnCourse), or -1.
int GetCourse(int region, int entry)
{
    int start, first, count;
    switch (region) {
    case REGION_US:
        start = 0;
        first = 6;
        count = 3;
        break;
    case REGION_EU:
        start = 3;
        first = 8;
        count = 4;
        break;
    case REGION_AS:
        start = 7;
        first = 4;
        count = 3;
        break;
    }
    CgsID id = CourseOf(entry);
    for (int i = 0; i < count; i++) {
        if (id == g_courseIds[start + i])
            return i + first;
    }
    return -1;
}

struct SProfileRecord;

// IsInRegion for GetCourseStatus. ONLY-MATCHING: must stay a copy, with an `if` per case and the cases in this order.
static __forceinline bool IsInRegionB(int entry, int region)
{
    char buf[16];
    char *name = buf;
    CgsIDToString(g_crashEventIds[entry], name);
    switch (region) {
    case REGION_AS:
        if (name[6] == 'A')
            return true;
        break;
    case REGION_EU:
        if (name[6] == 'E')
            return true;
        break;
    case REGION_US:
        if (name[6] == 'U')
            return true;
        break;
    }
    return false;
}

// The profile's medal for a crash event (SProfileRecord::crashMedal, signed bytes at +0x3CF; PROFILEMEDAL_, 3 = gold). -1 reads
// as gold. Must stay int, with its own test for -1, as assets/events's EventResult.
static __forceinline int CrashEventMedal(SProfileRecord *profile, int entry)
{
    if (entry == -1)
        return 3;
    return ((signed char *)profile)[0x3CF + entry];
}

int  HighestCrashEventRank();                                              // 0x0001E050 (profile/profile)
bool __stdcall IsNewCrashEvent(SProfileRecord *profile, int crashEvent, int bestRank); // 0x0001E2B0 (profile/profile)

// FUNCTION: 0x00157b40 GetCourseStatus
// The state of a crash course on the map (COURSE_, assets/events.h), from its open crash events: new if one of them is, open if
// one has no medal but none is new, done if all have a medal.
int GetCourseStatus(int region, int course, SProfileRecord *profile)
{
    int status = COURSE_LOCKED;
    int highestRank = HighestCrashEventRank();
    for (int i = 0; i < kNumCrashEventIds; i++) {
        if (IsInRegionB(i, region)) {
            if (IsOnCourse(region, i, course)) {
                if (!IsCrashEventLocked(i)) {
                    if (!(CrashEventMedal(profile, i) > 0)) {
                        bool isNew = IsNewCrashEvent(profile, i, highestRank);
                        if (isNew) {
                            status = COURSE_NEW;
                        } else if (status != COURSE_NEW) {
                            status = COURSE_OPEN;
                        }
                    } else {
                        if (status == COURSE_LOCKED) {
                            status = COURSE_DONE;
                        }
                    }
                }
            }
        }
    }
    return status;
}
