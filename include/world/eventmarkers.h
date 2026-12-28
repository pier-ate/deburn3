// CEventMarkers: g_eventMarkers (0x00734FC0) is the loaded data of the event, CB3GameData in world/eventdata.h, here with the
// fields that draw its markers: the banners that hang over the road at the start line, the finish and the checkpoints, and the
// pickups and the boxes at the ramps of a crash event.
#ifndef WORLD_EVENTMARKERS_H
#define WORLD_EVENTMARKERS_H

#include "core/matrix.h"

// Two blocks of the event's file in one struct: the header (m_data, CEventHeader), of which only m_stat is read, and the
// CEventPlaces (m_places), of which only the numbers are.
struct CEventDataView
{
    char  pad000[0x3A0];
    float m_stat[3];            // +0x3A0 the limits of the three medals: in a crash event money, in a lap race percent of a time
    char  pad3AC[0x3EC - 0x3AC];
    int   m_numChecks;          // +0x3EC start markers
    int   m_numFinishes;        // +0x3F0 finish markers
    int   m_numSplitMarkers;    // +0x3F4 checkpoint markers (NumSplitMarkers)
    int   m_numPickups;         // +0x3F8
    int   m_numRamps;           // +0x3FC
};

// A marker over the road; its first field in memory points to the place. Draw (0x19AAC0) draws it.
struct CMarkerBoard
{
    void Draw(int material, const CVec4 *colour);
};

// The marker of a start line or finish.
struct CLineMarkerSlot               // 0x10 bytes
{
    CMarkerBoard board;         // +0x00
    char        pad01[3];
    int         altMaterial;    // +0x04 the "check" texture, for a finish that is not yet the last lap's
    int         material;       // +0x08 texture
    bool        on;             // +0x0C
    char        pad0D[3];
};

// The marker of a checkpoint.
struct CSplitMarkerSlot              // 8 bytes
{
    CMarkerBoard board;         // +0x00
    char        pad01[3];
    int         material;       // +0x04
};

// A pickup of a crash event (CB3CrashPickup): Update draws its picture (src/fx/crashpickups.cpp).
struct CPickupMarker                // 0x10 bytes; 0x17CBB0 (this=EBX, player pushed, ret 4)
{
    char pad[0x10];
    void Update(int player);
};
// A ramp of a crash event (CB3CrashRamp): Update draws the box round it with the texture `arg` (src/fx/roadboxes.cpp).
struct CRampMarker                // 0x70 bytes; 0x17D1F0 (this=EDI, arg pushed, ret 4)
{
    char pad[0x70];
    void Update(int arg);
};

// A place on the start grid, in the event's file (CEventPlaces::m_grid).
struct CStartPlace              // 0x50 bytes
{
    CMatrix m_place;            // +0x00
    int     m_streamSection;    // +0x40 the track section it lies in
    char    pad44[0x50 - 0x44];
};

// The event's data (CB3GameData).
struct CEventMarkers
{
    CPickupMarker      m_pickupMarkers[20]; // +0x000 the pickups
    CRampMarker        m_rampMarkers[5];    // +0x140 the ramps
    CStartPlace       *m_startPlaces[6];    // +0x370 the places on the start grid, by racer slot or as the mode deals them out
    CLineMarkerSlot    m_checkMarkers[2];   // +0x388 the start markers
    CLineMarkerSlot    m_finishMarkers[2];  // +0x3A8 the finish markers
    CSplitMarkerSlot   m_splitMarkers[4];   // +0x3C8 the first of the checkpoint markers (CB3GameData::m_splitMarkers)
    char               pad3E8[0x454 - 0x3E8];
    int                m_boxTexture;           // +0x454 (passed to CRampMarker::Update)
    char               pad458[0x560 - 0x458];
    int                m_loaded;        // +0x560 the memory of the event's file, 0 = none
    CEventDataView *m_data;          // +0x564 CEventHeader
    char               pad568[4];
    CEventDataView *m_places;       // +0x56C CEventPlaces

    // The number of checkpoints. Header inline; out-of-line copy at 0x0018C260 (head of vehicle/modelstats; this in ECX).
    int  NumSplitMarkers() const
    {
        int value = 0;
        if (m_loaded)
            value = m_places->m_numSplitMarkers;
        return value;
    }
    int  NumChecks() const
    {
        int value = 0;
        if (m_loaded)
            value = m_places->m_numChecks;
        return value;
    }
    int  NumFinishes() const
    {
        int value = 0;
        if (m_loaded)
            value = m_places->m_numFinishes;
        return value;
    }
    // Draws the markers for one local player. 0x0018BF70 (vehicle/eventmarkers; this=ESI, player on the stack, ret 4).
    void DrawMarkers(int player);
    // The money for the three medals of a crash event.
    void GetStats(int *a, int *b, int *c) const;
};

#include "core/inobject.h"
#define g_eventMarkers IN_OBJECT(g_world, 0x1265c0, CEventMarkers *)  // 0x00734FC0

#endif
