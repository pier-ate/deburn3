// The race events of the career (World Tour) and the tracks they are on (src/assets/events.cpp); the crash events are in
// assets/progressiondata.h. An event is one of the 73 entries of g_events. An entry is either the event's ID or, when below
// kNumEventGroups, the index in g_eventGroups of the three or four races of a Grand Prix.
//
// An ID is a name of 12 characters in base 40 (CgsID, cg1/cgsid.h), here "0C0301EUC4V1", a road rage of the sports cars:
//   [0]      0; 1 for a crash event
//   [1]      the type: A race, B eliminator, C road rage, D face-off, E burning lap, G crash event; a digit = that race of a Grand
//            Prix, counted from 0 (GetEventType)
//   [2..3]   the series, 00 compact to 04 super, 05 special events, preview laps and the two special Grand Prix
//   [4..5]   the number in the series, hexadecimal; that of a crash event goes from 00 to 0J
//   [6..11]  the track, EU_C4_V1: course C4 in Europe, first variant (GetEventTrack). A course is a place on the map
#ifndef ASSETS_EVENTS_H
#define ASSETS_EVENTS_H

#include "core/defs.h"                  // CgsID

enum
{
    kNumEvents        = 73,
    kNumEventGroups   = 7,
    kNumTrackVariants = 36,
    kNumCourses       = 18,
};

// GetEventType: the kind of race. The map's texts "NEW RACE EVENT" .. are chosen by it (CB3SatNavComponent::BuildSlots).
enum EEventType
{
    EVENTTYPE_RACE        = 1,
    EVENTTYPE_GRAND_PRIX  = 2,
    EVENTTYPE_ELIMINATOR  = 6,
    EVENTTYPE_ROAD_RAGE   = 7,
    EVENTTYPE_FACE_OFF    = 8,
    EVENTTYPE_BURNING_LAP = 9
};

// GetRegionCourseStatus and GetCourseStatus: what there is to do at a location of the map.
enum ECourseStatus
{
    COURSE_LOCKED         = 0,          // nothing is open there
    COURSE_OPEN           = 1,          // something is still to be done
    COURSE_NEW            = 2,          // it has a new event
    COURSE_NEW_GRAND_PRIX = 3,          // an open grand prix without a medal, new or not; races only
    COURSE_DONE           = 4
};

// g_eventKinds: the series an event belongs to, for the line of text about it (EventKindText).
enum EEventKind
{
    EVENTKIND_COMPACT_SERIES = 0,
    EVENTKIND_MUSCLE_SERIES  = 1,
    EVENTKIND_COUPE_SERIES   = 2,
    EVENTKIND_SPORTS_SERIES  = 3,
    EVENTKIND_SUPER_SERIES   = 4,
    EVENTKIND_PREVIEW_LAP    = 5,
    EVENTKIND_SPECIAL_EVENT  = 6,
    EVENTKIND_GOLD_MEDAL_GP  = 7
};

extern const CgsID  g_events[kNumEvents];              // 0x0039DF38
extern const CgsID *g_eventGroups[kNumEventGroups]; // 0x003ED0F8
extern const int    g_eventGroupSizes[kNumEventGroups]; // 0x0039E778
extern const int    g_eventKinds[kNumEvents];           // 0x0039E180
// How far on in the tour an event is, 0 to 33. The map marks as "NEW" the open events without a medal that have the highest rank of
// all open ones, and those that the race just driven has opened (IsNewRace, profile/profile.cpp).
extern const signed char g_eventRank[kNumEvents];       // 0x0039E2F8
extern const CgsID  g_trackVariants[kNumTrackVariants]; // 0x0039EBC0 "US_C1_V1" ...
extern const CgsID  g_courses[];                        // 0x0039E798 [kNumCourses] US (6), EU (8), AS (4)
extern int          g_courseEventCount[kNumCourses];    // 0x0047A088 no reader found (and counted wrongly, see CountCourseEvents)
// Which entries are open: g_calculatedData.m_eventUnlocked (profile/calculateddata.h).

// Powers of 40: dividing an ID by 40^7 cuts off its last 7 characters and leaves the first 5; the remainder by 40^5 keeps the last 5.
#define CGSID_POW40_5 102400000ui64
#define CGSID_POW40_7 163840000000ui64

int        CrashEventHelpTextId(int event);                          // 0x00157C20 (eax)
void       CountCourseEvents();                         // 0x00157CE0
int        FindEvent(CgsID id);                         // 0x00157E60 (cdecl)
struct CChallengeInfo;
struct CChallengeGroup;
CChallengeInfo  *FindEventChallenge(int event);         // 0x00157ED0 (cdecl)
CChallengeGroup *FindEventChallengeGroup(int event);    // 0x00157F90 (cdecl)
CgsID      GetEventMember(int event, int n);            // 0x00158050 (ecx, edx)
bool       IsEventOnCourse(int event, int region, int course);  // 0x00158080 (ecx; 2 stack)
int        GetEventCourse(int event, int region);       // 0x00158120 (ecx; 1 stack)
int        EventKindText(int event);                    // 0x001581F0 (eax)
int        GetCupType(CgsID id);                        // 0x00158260 (cdecl)
CgsID      GetEventTrack(CgsID event);                  // 0x001582D0 (cdecl)
int        GetEventType(int event);                     // 0x00158340 (ecx)
struct SProfileRecord;
int        GetRegionCourseStatus(int region, int course, SProfileRecord *profile);  // 0x00158400 (cdecl)

int        FindTrackIndex(CgsID id);                    // 0x00158640 (cdecl; camera/tracktables.h)

// Text ids of the track variants' names (0x0039ECE0, parallel to g_trackVariants). Only read
// inline: CB3HSelectComponent::BuildList (0xCB36B) and 0xB46AE.
extern const int        g_trackVariantNameIds[kNumTrackVariants];  // 0x0039ECE0
inline int GetTrackVariantNameId(int index)
{
    if (index > -1)
        return g_trackVariantNameIds[index];
    return 0x4EA;                       // TEXT_UNKNOWN_TRACK_CAPITALS
}

#endif
