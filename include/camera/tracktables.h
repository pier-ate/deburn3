// The constant tables of the tracks and events, and the functions that look things up in them (src/camera/tracklookup.cpp,
// tracktables.cpp; nothing to do with cameras).
// Track ids are 64-bit base-40 names (include/cg1/cgsid.h).
#ifndef CAMERA_TRACKTABLES_H
#define CAMERA_TRACKTABLES_H

#include "core/defs.h"                  // CgsID
#include "core/vec2.h"
#include "assets/idlist.h"             // ETrackRegion
#include "assets/events.h"         // g_trackVariants (0x39EBC0), g_events
#include "profile/calculateddata.h"

enum { NUM_TRACKS = kNumTrackVariants, NUM_SPECIAL_EVENTS = 10 };

// ETrackRegion is assets/idlist.h's (CIdList::GetRegion, 0x157630); the names used here alias it.
const ETrackRegion REGION_U     = REGION_US;    // track name starts with 'U'
const ETrackRegion REGION_E     = REGION_EU;    // 'E'
const ETrackRegion REGION_A     = REGION_AS;    // 'A'
const ETrackRegion REGION_OTHER = REGION_NONE;

// The text ids of an event of g_events.
struct CEventText
{
    int lockedText;                          // how to open the event, "GET BRONZE IN .. TO UNLOCK THIS EVENT."
    int openText;                       // what its medals give, "BRONZE UNLOCKS NEW EVENTS. .."
    int listText;                       // its name in the World Tour map's list, "RACE 1"
};

// The marks of a track on the World Tour map (satnav.cpp): five points, x and y as floats (-1 = none). The first is the start flag,
// the others are takedown icons.
struct CTrackMapMarks
{
    int data[10];
};

extern const CgsID      g_beginnerEvents[];                // 0x0039E828 (0-terminated)
extern const CEventText g_eventTexts[];                 // 0x0039E348
extern const CgsID      g_specialEvents[NUM_SPECIAL_EVENTS];    // 0x0039E880
extern const CgsID      g_trackVariants[NUM_TRACKS];         // 0x0039EBC0
extern const int        g_trackNameIds[NUM_TRACKS];     // 0x0039EE00
extern const CTrackMapMarks g_trackInfo[NUM_TRACKS];        // 0x0039EF00
extern const float      g_startFlagAngle[NUM_TRACKS];      // 0x0039F4A0 the direction of the start flag, degrees
extern const CVec2      g_trackPoints[NUM_TRACKS];      // 0x0039F5C0 where the panel with the event's name opens on the map

bool  IsBeginnerEvent(CgsID id);                   // 0x001585A0 (cdecl)
int   GetEventHelpTextId(int event, bool locked);   // 0x001585F0 (event=EAX, locked=CL)
bool  IsSpecialEvent(CgsID id);                 // 0x00158610 (cdecl)
int   FindTrackIndex(CgsID id);                 // 0x00158640 (cdecl), -1 if unknown
int   GetTrackNameId(int index);                // 0x00158680 (index=EAX)
int   GetTrackRegion(int index);                // 0x001586A0 (index=EAX)
void  GetTrackMapMarks(CgsID id, CTrackMapMarks *out);  // 0x001586F0 (out=ESI, id on the stack)
float GetStartFlagAngle(CgsID id);                  // 0x00158770 (cdecl, ret XMM0): g_startFlagAngle
const CVec2 *GetTrackPoint(CgsID id);           // 0x00158790 (cdecl): g_trackPoints
bool  IsRegionAvailable(int region);            // 0x00158920 (cdecl)

// Index -1 means "none" and is never locked (as frontend/randomunlock.h's IsCrashEventLocked).
inline bool IsEventLocked(int index)
{
    if (index == -1)
        return false;
    return g_calculatedData.m_eventUnlocked[index] == 0;
}

#endif
