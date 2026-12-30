// The events of the World Tour: the tables (which event, its kind, rank, texts, cup) and the questions the map screen asks about
// them. An event is named by its place in g_events or by its ID, from which its track, region and type follow.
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
#include "core/textids.h"
#include "assets/idlist.h"              // REGION_
#include "assets/events.h"
#include "assets/trackregion.h"     // GetEventTrack/FindTrackIndex/GetTrackRegion inline twins
#include "assets/progressiondata.h"
#include "cg1/cgsid.h"
#include "core/conv.h"
#include "profile/calculateddata.h"

struct CEventText                                       // camera/tracktables.h
{
    int lockedText;                     // how to open the event, "GET BRONZE IN .. TO UNLOCK THIS EVENT."; -1 = it is never locked
    int openText;                       // what its medals give, "BRONZE UNLOCKS NEW EVENTS. .."
    int listText;                       // its name in the map's list, "RACE 1", "BURNING LAP"
};
extern const CEventText g_eventTexts[kNumEvents];
extern const CgsID g_beginnerEvents[];

// The file's own constants, in the game's order: tables of the career events; the index is the event's place in g_events.
// tools/gentables.py writes the long ones from the game's executable.
// The #ifndef: a test build that includes this file behind frontend/satnav.h has the tables from elsewhere.
#ifndef FRONTEND_SATNAV_H
#include "assets/uipaths.h"
extern const CgsID g_events[kNumEvents] = {             // 0x0039DF38 id, or the number of a group (a cup)
#include "events.inc"
};
extern const int g_eventKinds[kNumEvents] = {           // 0x0039E180 EventKindText
#include "eventkinds.inc"
};
extern const char g_eventSelectable[kNumEvents] = {     // 0x0039E2A8 profile/profile.cpp EvaluateTrackUnlocking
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
// The lines that the map screen draws (assets/uipaths.h) lie around the next table.
#include "../core/uipaths_first.inc"                     // 0x003ECA68, 0x003ECAE0
const CgsID *g_eventGroups[kNumEventGroups] = {         // 0x003ED0F8 (the pointers must stay not const)
    g_eventGroup0, g_eventGroup1, g_eventGroup2, g_eventGroup3, g_eventGroup4, g_eventGroup5, g_eventGroup6,
};
#include "../core/uipaths.inc"                           // 0x003ED118: the other 62
extern const int g_eventGroupSizes[kNumEventGroups] = { 3, 3, 3, 3, 4, 4, 4 }; // 0x0039E778
extern const CgsID g_courses[kNumCourses] = {           // 0x0039E798 the courses ("US_C3") of the regions in turn: US 6, EU 8, AS 4
    0xC4BD58A3E8C00000ui64, 0xC4BD93F267800000ui64, 0xC4BD58579D800000ui64, 0xC4BDA5FA30200000ui64,
    0xC4BDA5D40A800000ui64, 0xC4BD587DC3200000ui64, 0x67E5FE341D800000ui64, 0x67E639CEE7800000ui64,
    0x67E5FE5A43200000ui64, 0x67E64BD6B0200000ui64, 0x67E64BB08A800000ui64, 0x67E5FE8068C00000ui64,
    0x67E639F50D200000ui64, 0x67E5FEA68E600000ui64, 0x5053061BE8C00000ui64, 0x5053416A67800000ui64,
    0x505305CF9D800000ui64, 0x505305F5C3200000ui64,
};
// The events with more hints (IsBeginnerEvent), 0-terminated. Must stay defined in this file: IsBeginnerEvent has the first value in its code.
extern const CgsID g_beginnerEvents[] = {                  // 0x0039E828
#include "bonusevents.inc"
};
// The line drawn on the map (frontend/widgets/satnav.cpp) for each location, not for each event: the USA's 6 courses and 3 crash
// courses, then Europe's 8 and 4, then Asia's 4 and 3.
extern SLocationPath g_locationPaths[28];
SLocationPath g_locationPaths[28] = {                          // 0x0041A360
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
    case REGION_US:
        return 0;
    case REGION_EU:
        return 6;
    case REGION_AS:
        return 14;
    }
    return 0;
}

static inline int CourseCount(int region)
{
    switch (region) {
    case REGION_US:
        return 6;
    case REGION_EU:
        return 8;
    case REGION_AS:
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
// Counts the events on each course. GetEventCourse gives the place among the courses of one region, without CourseStart, so the three
// regions are counted together in the first 8 entries (probably a mistake of the original). Nothing reads the counts. `course` must
// stay a local.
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
// The place in g_events of an event, or of the Grand Prix that it is a race of; -1 = none.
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
// The challenge that is made of this event.
CChallengeInfo *FindEventChallenge(int event)
{
    for (int g = 0; g < g_progressionData->numSets; g++) {
        CChallengeSet *challengeSet = &g_progressionData->sets[g];
        for (int c = 0; c < challengeSet->numGroups; c++) {
            CChallengeGroup *group = &challengeSet->groups[c];
            for (int v = 0; v < group->numChallenges; v++) {
                CChallengeInfo *challenge = &group->challenges[v];
                if (FindEvent(challenge->stages->event) == event)
                    return challenge;
            }
        }
    }
    return 0;
}

// FUNCTION: 0x00157f90
// The group that this challenge is in.
CChallengeGroup *FindEventChallengeGroup(int event)
{
    for (int g = 0; g < g_progressionData->numSets; g++) {
        CChallengeSet *challengeSet = &g_progressionData->sets[g];
        for (int c = 0; c < challengeSet->numGroups; c++) {
            CChallengeGroup *group = &challengeSet->groups[c];
            for (int v = 0; v < group->numChallenges; v++) {
                if (FindEvent(group->challenges[v].stages->event) == event)
                    return group;
            }
        }
    }
    return 0;
}

// FUNCTION: 0x00158050
// Race `n` of a Grand Prix; of any other event the event itself.
CgsID GetEventMember(int event, int n)
{
    CgsID entry = g_events[event];
    return (kNumEventGroups > entry) ? g_eventGroups[entry][n] : entry;
}

// FUNCTION: 0x00158080
// Whether the event (a Grand Prix: its first race) is on course number `course` of the region. The ?: must stay, not EventId().
bool IsEventOnCourse(int event, int region, int course)
{
    CgsID e = g_events[event];
    CgsID id = CourseOfTrack(GetEventTrack(e < kNumEventGroups ? g_eventGroups[e][0] : e));
    if (id == g_courses[CourseStart(region) + course])
        return true;
    return false;
}

// FUNCTION: 0x00158120
// The place of an event's course among the region's courses, or -1. `start` and `i` must stay declared in front of the loop.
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
// The heading of the event's panel on the map, "COMPACT SERIES" ..
int EventKindText(int event)
{
    switch (g_eventKinds[event]) {
    case EVENTKIND_COMPACT_SERIES:
        return TEXT_COMPACT_SERIES;
    case EVENTKIND_MUSCLE_SERIES:
        return TEXT_MUSCLE_SERIES;
    case EVENTKIND_COUPE_SERIES:
        return TEXT_COUPE_SERIES;
    case EVENTKIND_SPORTS_SERIES:
        return TEXT_SPORTS_SERIES;
    case EVENTKIND_SUPER_SERIES:
        return TEXT_SUPER_SERIES;
    case EVENTKIND_PREVIEW_LAP:
        return TEXT_PREVIEW_LAP;
    case EVENTKIND_SPECIAL_EVENT:
        return TEXT_SPECIAL_EVENT;
    case EVENTKIND_GOLD_MEDAL_GP:
        return TEXT_GOLD_MEDAL_GP;
    }
    return TEXT_COMPACT;
}

// FUNCTION: 0x00158260
// The class of cars (VCLASS_) whose series this event is the first of: muscle "0A0100USC2V1", coupe "0A0200EUC1V1", sports
// "0E0300EUC3V1", super "0C0400ASC1V2"; 8 for any other event. When it opens, so does the series (UpdateSeriesOpen,
// profile/profile.cpp).
int GetCupType(CgsID id)
{
    if (id == 0x135D866657803A94ui64)
        return VCLASS_MSCL;
    if (id == 0x135D8C5BD7265454ui64)
        return VCLASS_CUPE;
    if (id == 0x13F2954AB82660D4ui64)
        return VCLASS_SPRT;
    if (id == 0x13A819C4006E3455ui64)
        return VCLASS_SUPR;
    return 8;                           // none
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
        return EVENTTYPE_RACE;
    case 'B':
        return EVENTTYPE_ELIMINATOR;
    case 'C':
        return EVENTTYPE_ROAD_RAGE;
    case 'D':
        return EVENTTYPE_FACE_OFF;
    case 'E':
        return EVENTTYPE_BURNING_LAP;
    case 'F':
        return 10;                      // no event has F; the crash events (g_crashEventIds) have G
    case 'G':
        return 11;
    }
    if (name[1] >= '0' && name[1] <= '9')
        type = EVENTTYPE_GRAND_PRIX;
    return type;
}

static inline bool IsEventLocked(int event)
{
    if (event == -1)
        return false;
    return g_calculatedData.m_eventUnlocked[event] == 0;
}

// The profile's medal per event (SProfileRecord::raceMedal, signed bytes at +0x386; PROFILEMEDAL_, 3 = gold). Event -1 reads as gold.
// Must stay int, with its own test for -1, as CB3SatNavComponent's ProfileEntryState (0xD80E0).
static __forceinline int EventResult(SProfileRecord *profile, int event)
{
    if (event == -1)
        return 3;
    return ((signed char *)profile)[0x386 + event];
}

struct SProfileRecord;
bool __stdcall IsNewRace(int best, SProfileRecord *profile, int event);    // 0x0001E1A0 (profile/profile)

// FUNCTION: 0x00158400
// The state of a course on the map (COURSE_), from its unlocked events in order. Without a medal: a grand prix or an event that is
// new (IsNewRace) decides, the later one wins; any other makes it COURSE_OPEN unless one of these came before. With a medal, but
// not gold although it wins a car: COURSE_OPEN, whatever came before. `!(... > 0)` must stay.
int GetRegionCourseStatus(int region, int course, SProfileRecord *profile)
{
    int highestRank = -1;               // of the events that are open
    for (int e = 0; e < kNumEvents; e++) {
        if (g_calculatedData.m_eventUnlocked[e] && g_eventRank[e] > highestRank)
            highestRank = g_eventRank[e];
    }
    int status = COURSE_LOCKED;
    for (int e = 0; e < kNumEvents; e++) {
        CgsID track = GetEventTrack(EventId(e));
        if (region == TrackVariantRegion(track) && IsEventOnCourse(e, region, course) && !IsEventLocked(e)) {
            if (!(EventResult(profile, e) > 0)) {
                if (GetEventType(e) == EVENTTYPE_GRAND_PRIX)
                    status = COURSE_NEW_GRAND_PRIX;
                else if (IsNewRace(highestRank, profile, e))
                    status = COURSE_NEW;
                else if (status != COURSE_NEW && status != COURSE_NEW_GRAND_PRIX)
                    status = COURSE_OPEN;
            } else {
                CChallengeInfo *challenge = FindEventChallenge(e);
                if (challenge && challenge->m_carToWin != 0 && EventResult(profile, e) != 3)
                    status = COURSE_OPEN;
                else if (status == COURSE_LOCKED)
                    status = COURSE_DONE;
            }
        }
    }
    return status;
}

// FUNCTION: 0x001585a0
// Whether it is one of two early races (entries 0 and 4 of g_events) in which the display gives a beginner more hints ("HOLD A TO
// BOOST", "STEER INTO RIVALS ..": hud/hudscore.cpp, hud/buttonprompt.cpp).
bool IsBeginnerEvent(CgsID id)
{
    for (int i = 0; g_beginnerEvents[i]; i++) {
        if (g_beginnerEvents[i] == id)
            return true;
    }
    return false;
}

// FUNCTION: 0x001585f0
// The help line of the map for an event: how a locked one is opened, or what a medal in an open one gives.
int GetEventHelpTextId(int event, bool locked)
{
    if (locked)
        return g_eventTexts[event].lockedText;
    return g_eventTexts[event].openText;
}

int g_courseEventCount[kNumCourses];                     // 0x0047A088
