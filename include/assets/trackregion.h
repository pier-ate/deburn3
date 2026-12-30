// The helpers for track ids as inline functions. The game has the first five twice, as a plain function that is called (its address
// stands with each) and as an inline that is expanded, so both must stay. The region is the first letter of a track variant's name
// ("US_C1_V1", "EU_C2_V1", "AS_C1_V1"): 'U' 0, 'E' 1, 'A' 2, anything else 3 (ETrackRegion).
//
// Must be used step by step with named locals (`CgsID track = EventTrackOf(ev); int index = TrackIndexOf(track);
// int region = TrackRegionAt(index);`) or through EventTrackRegion, not nested as arguments.
#ifndef ASSETS_TRACKREGION_H
#define ASSETS_TRACKREGION_H

#include "assets/events.h"              // g_trackVariants, kNumTrackVariants
#include "assets/idlist.h"              // ETrackRegion
#include "cg1/cgsid.h"                  // CgsIDToString, CgsIDFromString

// CIdList::Find (0x1575F0): index of an ID in a list, or -1.
static __forceinline int IdListIndexOf(const CIdList *list, CgsID id)
{
    for (int i = 0; i < list->count; i++) {
        if (list->ids[i] == id)
            return i;
    }
    return -1;
}

// FindTrackIndex (0x158640): index of a track variant ID in g_trackVariants, or -1.
static __forceinline int TrackIndexOf(CgsID track)
{
    for (int t = 0; t < kNumTrackVariants; t++) {
        if (g_trackVariants[t] == track)
            return t;
    }
    return -1;
}

// CIdList::GetRegion (0x157630): the region of a track ID, from its first letter.
static __forceinline int TrackIdRegion(CgsID id)
{
    char name[13];
    CgsIDToString(id, name);
    switch (name[0]) {
    case 'A':
        return REGION_AS;
    case 'E':
        return REGION_EU;
    }
    return name[0] == 'U' ? REGION_US : REGION_NONE;
}

// GetTrackRegion (0x1586A0): the region of entry `index` of g_trackVariants.
static __forceinline int TrackRegionAt(int index)
{
    return TrackIdRegion(g_trackVariants[index]);
}

// GetEventTrack (0x1582D0): "0A0000USC3V1" -> "US_C3_V1", the event's track variant.
static __forceinline CgsID EventTrackOf(CgsID event)
{
    char name[13];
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

// The region of a track variant ID (FindTrackIndex + GetTrackRegion).
static __forceinline int TrackVariantRegion(CgsID track)
{
    int index = TrackIndexOf(track);
    return TrackRegionAt(index);
}

// The region of an event's track (GetEventTrack + FindTrackIndex + GetTrackRegion).
static __forceinline int EventTrackRegion(CgsID event)
{
    CgsID track = EventTrackOf(event);
    return TrackVariantRegion(track);
}

#endif
