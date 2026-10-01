// Loaded vehicle model set (provisional), global g_vehicleModelSet at 0x00734FC0.
// Built by the .bgv loader 0x18D0E0; queried by the front end's car-stats screen (0xC4E15).
#ifndef VEHICLE_VEHICLEMODELSET_H
#define VEHICLE_VEHICLEMODELSET_H

struct CVehicleModelData
{
    char  pad000[0x3A0];
    float m_stat[3];            // +0x3A0..+0x3A8: front-end stat bars, stored in reverse order
    char  pad3AC[0x3F4 - 0x3AC];
    int   m_3f4;                // +0x3F4
};

struct CVehicleModelSet
{
    char               pad000[0x560];
    int                m_loaded;        // +0x560
    CVehicleModelData *m_data;          // +0x564
    char               pad568[4];
    CVehicleModelData *m_altData;       // +0x56C

    int  GetAltValue() const;
    void GetStats(int *a, int *b, int *c) const;
};

extern CVehicleModelSet g_vehicleModelSet;   // 0x00734FC0

#endif
