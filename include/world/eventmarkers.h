// CEventMarkers: the markers of the event about to be played: check, finish and split lines, pickups and ramps. It is another
// view of the same object as CB3GameData g_gameData (world/eventdata.h), at 0x00734FC0.
#ifndef WORLD_EVENTMARKERS_H
#define WORLD_EVENTMARKERS_H

struct CVec4;

// The numbers of the event's data (CEventPlaces, world/eventdata.h): how many markers of each kind there are.
struct CEventDataView
{
    char  pad000[0x3A0];
    float m_stat[3];            // +0x3A0..+0x3A8: three amounts of money of a crash event, stored in reverse order
    char  pad3AC[0x3EC - 0x3AC];
    int   m_numChecks;          // +0x3EC
    int   m_numFinishes;        // +0x3F0
    int   m_numSplitMarkers;    // +0x3F4
    int   m_numPickups;         // +0x3F8
    int   m_numRamps;           // +0x3FC
};

// The textured board drawn over a line (0x19AAC0).
struct CMarkerBoard
{
    void Draw(int material, const CVec4 *colour);
};

// A check or finish line.
struct CLineMarkerSlot               // 0x10 bytes
{
    CMarkerBoard board;         // +0x00
    char        pad01[3];
    int         altMaterial;    // +0x04 used while flags 0x18 are set
    int         material;       // +0x08
    bool        on;             // +0x0C
    char        pad0D[3];
};

// A split line.
struct CSplitMarkerSlot              // 8 bytes
{
    CMarkerBoard board;         // +0x00
    char        pad01[3];
    int         material;       // +0x04
};

// A pickup and a ramp, updated each frame (fx/crashcount).
struct CPickupMarker                // 0x10 bytes; 0x17CBB0 (this=EBX, player pushed, ret 4)
{
    char pad[0x10];
    void Update(int player);
};
struct CRampMarker                // 0x70 bytes; 0x17D1F0 (this=EDI, arg pushed, ret 4)
{
    char pad[0x70];
    void Update(int arg);
};

struct CEventMarkers
{
    CPickupMarker      m_pickupMarkers[20]; // +0x000
    CRampMarker        m_rampMarkers[5];    // +0x140
    void              *m_startPlaces[6];    // +0x370 per racer slot: a matrix (row 3 = position), where the car starts
    CLineMarkerSlot    m_checkMarkers[2];   // +0x388
    CLineMarkerSlot    m_finishMarkers[2];  // +0x3A8
    CSplitMarkerSlot   m_splitMarkers[4];   // +0x3C8
    char               pad3E8[0x454 - 0x3E8];
    int                m_boxTexture;           // +0x454 (passed to CRampMarker::Update)
    char               pad458[0x560 - 0x458];
    int                m_loaded;        // +0x560
    CEventDataView *m_data;          // +0x564
    char               pad568[4];
    CEventDataView *m_places;       // +0x56C

    // Header inline; out-of-line copy at 0x0018C260 (head of vehicle/modelstats; this in ECX).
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
    // 0x0018BF70 (vehicle/eventmarkers; this=ESI, player on the stack, ret 4).
    void DrawMarkers(int player);
    void GetStats(int *a, int *b, int *c) const;
};

#include "core/inobject.h"
#define g_eventMarkers IN_OBJECT(g_world, 0x1265c0, CEventMarkers *)  // 0x00734FC0

#endif
