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

// Text ids of an event type (12-byte records; the third word is unused here).
struct CEventText
{
    int title;
    int subtitle;
    int listText;                       // in the World Tour map's list
};

// Per-track record copied out whole by GetTrackInfo (40 bytes; contents unknown).
struct CTrackInfo
{
    int data[10];
};

extern const CgsID      g_bonusEvents[];                // 0x0039E828 (0-terminated)
extern const CEventText g_eventTexts[];                 // 0x0039E348
extern const CgsID      g_specialEvents[NUM_SPECIAL_EVENTS];    // 0x0039E880
extern const CgsID      g_trackVariants[NUM_TRACKS];         // 0x0039EBC0
extern const int        g_trackNameIds[NUM_TRACKS];     // 0x0039EE00
extern const CTrackInfo g_trackInfo[NUM_TRACKS];        // 0x0039EF00
extern const float      g_trackValues[NUM_TRACKS];      // 0x0039F4A0
extern const CVec2      g_trackPoints[NUM_TRACKS];      // 0x0039F5C0

bool  IsBonusEvent(CgsID id);                   // 0x001585A0 (cdecl)
int   GetEventTextId(int type, bool title);     // 0x001585F0 (type=EAX, title=CL)
bool  IsSpecialEvent(CgsID id);                 // 0x00158610 (cdecl)
int   FindTrackIndex(CgsID id);                 // 0x00158640 (cdecl), -1 if unknown
int   GetTrackNameId(int index);                // 0x00158680 (index=EAX)
int   GetTrackRegion(int index);                // 0x001586A0 (index=EAX)
void  GetTrackInfo(CgsID id, CTrackInfo *out);  // 0x001586F0 (out=ESI, id on the stack)
float GetTrackValue(CgsID id);                  // 0x00158770 (cdecl, ret XMM0)
const CVec2 *GetTrackPoint(CgsID id);           // 0x00158790 (cdecl)
bool  IsRegionAvailable(int region);            // 0x00158920 (cdecl)

// Index -1 means "none" and is never locked (as frontend/randomunlock.h's IsLocked).
inline bool IsEventLocked(int index)
{
    if (index == -1)
        return false;
    return g_calculatedData.m_eventUnlocked[index] == 0;
}

#endif
