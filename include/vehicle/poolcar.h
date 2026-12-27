// The crashed copy of a traffic car: the entity bank holds 64 of them at +0x33780 (vtable 0x3B11EC). When a traffic car is
// hit, 0x120BA0 fills a free one from it and the copy takes over its entity slot.
#ifndef VEHICLE_POOLCAR_H
#define VEHICLE_POOLCAR_H

#include "physics/cardamage.h"

struct CPoolCar
{
    char           pad000[0x210];       // up to +0x1350 the fields of every car: cast to CVehicle (vehicle/vehiclesim.h)
    char           m_crashed;           // +0x210 in use
    char           pad211[0x1360 - 0x211];
    SCarDefinition m_ownDef;            // +0x1360 the car's m_def points here
    char           pad13C0[0x13E0 - 0x13C0];
    SCarDamage     m_ownDamage;         // +0x13E0 the car's m_damage points here
    int            m_type;              // +0x2420 CB3TrafficVehicle::m_type
    CPoolCar      *m_towPartner;        // +0x2424 the car it tows or is towed by, 0 = none
    char           m_isTrailer;         // +0x2428 1 = the towed one of the two
    unsigned char  m_driver;            // +0x2429 index in g_trafficDrivers
    unsigned char  m_modelIndex;        // +0x242A index in g_trafficCarIds and g_vehicleStats
    signed char    m_racerSlot;         // +0x242B slot of the racer that hit it
    char           m_242C;              // +0x242C it is in the loaded part of the world (m_streamSection is not -1)
};
CARDAMAGE_OFFSET_CHECK(CPoolCar, m_ownDef, 0x1360);
CARDAMAGE_OFFSET_CHECK(CPoolCar, m_ownDamage, 0x13E0);
CARDAMAGE_OFFSET_CHECK(CPoolCar, m_type, 0x2420);
typedef char CheckSize_CPoolCar[sizeof(CPoolCar) == 0x2430 ? 1 : -1];

#endif
