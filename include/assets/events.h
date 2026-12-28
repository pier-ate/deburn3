// The events of the career (World Tour) and the tracks they are on (src/assets/events.cpp). 73 entries at 0x0039DF38; an entry is either an event
// ID (base-40 CgsID like "0A0000USC3V1": type letter at [1], track at [6..11] = "USC3V1") or,
// when below kNumEventGroups, the index of a group of events (a Grand Prix) in g_eventGroups.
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

extern const CgsID  g_events[kNumEvents];               // 0x0039DF38
extern const CgsID *g_eventGroups[kNumEventGroups]; // 0x003ED0F8
extern const int    g_eventGroupSizes[kNumEventGroups]; // 0x0039E778
extern const int    g_eventKinds[kNumEvents];           // 0x0039E180
extern const signed char g_eventRank[kNumEvents];       // 0x0039E2F8
extern const CgsID  g_trackVariants[kNumTrackVariants]; // 0x0039EBC0 "US_C1_V1" ...
extern const CgsID  g_courses[];                        // 0x0039E798 [kNumCourses] US (6), EU (8), AS (4)
extern int          g_courseEventCount[kNumCourses];    // 0x0047A088
// Which entries are open: g_calculatedData.m_eventUnlocked (profile/calculateddata.h).

// Base-40 digits: the first n characters of an ID (12 - n characters cut off the end).
#define CGSID_POW40_5 102400000ui64
#define CGSID_POW40_7 163840000000ui64

int        EventText(int event);                          // 0x00157C20 (eax)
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
    return 0x4EA;
}

#endif
