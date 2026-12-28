// CVehicleModelSet is no car model: g_vehicleModelSet (0x00734FC0) is the loaded data of the event, CB3GameData in
// world/worldenv.h, here with the fields that draw its markers. "Lights" are the banners that hang over the road at the
// start line, the finish and the checkpoints; "Fx" are the pickups and the boxes at the ramps of a crash event.
#ifndef VEHICLE_VEHICLEMODELSET_H
#define VEHICLE_VEHICLEMODELSET_H

#include "core/matrix.h"

// Two blocks of the event's file in one struct: the header (m_data, CEventHeader), of which only m_stat is read, and the
// CEnvData (m_altData), of which only the numbers are.
struct CVehicleModelData
{
    char  pad000[0x3A0];
    float m_stat[3];            // +0x3A0 the limits of the three medals: in a crash event money, in a lap race percent of a time
    char  pad3AC[0x3EC - 0x3AC];
    int   m_numBrakeLights;     // +0x3EC CEnvData::m_numChecks
    int   m_numRearLights;      // +0x3F0 m_numFinishes
    int   m_numIndicators;      // +0x3F4 m_numPairs (GetAltValue)
    int   m_numFx1;             // +0x3F8 m_numSlots, the pickups
    int   m_numFx2;             // +0x3FC m_numChannels, the ramps
};

// A marker over the road; its first field in memory points to the place. SetColour (0x19AAC0) draws it.
struct CModelLight
{
    void SetColour(int material, const CVec4 *colour);
};

// The marker of a start line or finish.
struct CLightSlot               // 0x10 bytes
{
    CModelLight light;          // +0x00
    char        pad01[3];
    int         altMaterial;    // +0x04 the "check" texture, for a finish that is not yet the last lap's
    int         material;       // +0x08 texture
    bool        on;             // +0x0C
    char        pad0D[3];
};

// The marker of a checkpoint.
struct CLightSlot8              // 8 bytes
{
    CModelLight light;          // +0x00
    char        pad01[3];
    int         material;       // +0x04
};

// A pickup of a crash event (CEnvSlot): Update draws its picture (src/fx/crashpickups.cpp).
struct CModelFx1                // 0x10 bytes; 0x17CBB0 (this=EBX, player pushed, ret 4)
{
    char pad[0x10];
    void Update(int player);
};
// A ramp of a crash event (CEnvChannel): Update draws the box round it with the texture `arg` (src/fx/roadboxes.cpp).
struct CModelFx2                // 0x70 bytes; 0x17D1F0 (this=EDI, arg pushed, ret 4)
{
    char pad[0x70];
    void Update(int arg);
};

// A place on the start grid, in the event's file (CEnvData::m_grid).
struct CStartPlace              // 0x50 bytes
{
    CMatrix m_place;            // +0x00
    int     m_streamSection;    // +0x40 the track section it lies in
    char    pad44[0x50 - 0x44];
};

// The event's data (CB3GameData).
struct CVehicleModelSet
{
    CModelFx1          m_fx1[20];       // +0x000 the pickups
    CModelFx2          m_fx2[5];        // +0x140 the ramps
    CStartPlace       *m_startPlaces[6];    // +0x370 the places on the start grid, by racer slot or as the mode deals them out
    CLightSlot         m_brakeLights[2];    // +0x388 the start markers
    CLightSlot         m_rearLights[2];     // +0x3A8 the finish markers
    CLightSlot8        m_indicators[4];     // +0x3C8 the first of the checkpoint markers (CB3GameData::m_pairs)
    char               pad3E8[0x454 - 0x3E8];
    int                m_boxTexture;           // +0x454 (passed to CModelFx2::Update)
    char               pad458[0x560 - 0x458];
    int                m_loaded;        // +0x560 the memory of the event's file, 0 = none
    CVehicleModelData *m_data;          // +0x564 CEventHeader
    char               pad568[4];
    CVehicleModelData *m_altData;       // +0x56C CEnvData

    // The number of checkpoints. Header inline; out-of-line copy at 0x0018C260 (head of vehicle/modelstats; this in ECX).
    int  GetAltValue() const
    {
        int value = 0;
        if (m_loaded)
            value = m_altData->m_numIndicators;
        return value;
    }
    int  NumBrakeLights() const
    {
        int value = 0;
        if (m_loaded)
            value = m_altData->m_numBrakeLights;
        return value;
    }
    int  NumRearLights() const
    {
        int value = 0;
        if (m_loaded)
            value = m_altData->m_numRearLights;
        return value;
    }
    // Draws the markers for one local player. 0x0018BF70 (vehicle/modellights; this=ESI, player on the stack, ret 4).
    void UpdateLights(int player);
    // The money for the three medals of a crash event.
    void GetStats(int *a, int *b, int *c) const;
};

#include "core/inobject.h"
#define g_vehicleModelSet IN_OBJECT(g_world, 0x1265c0, CVehicleModelSet *)  // 0x00734FC0

#endif
