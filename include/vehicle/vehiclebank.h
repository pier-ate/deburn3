// The whole of the entity table at 0x64B310 (g_world+0x3C910) with its pools of cars, loose props and loose car parts.
#ifndef VEHICLE_VEHICLEBANK_H
#define VEHICLE_VEHICLEBANK_H

#include <stddef.h>
#include "vehicle/entitytable.h"
#include "vehicle/entitycontacts.h"
#include "vehicle/poolcar.h"

// The cars of the AI racers and of the players over the network: a CVehicle up to +0x1550. The two differ in what follows.
struct CBankCarA { char m_car[0x1580]; };
struct CBankCarB { char m_car[0x1560]; };

// One end of a slot's extent on an axis: the bank's three lists have a min and a max entry for each slot.
struct SAxisEnd
{
    float          value;               // +0x00 where it is on the axis (the sort key)
    unsigned short id;                  // +0x04 the slot
    char           isMin;               // +0x06 1 = the lower end, 0 = the upper one
    char           pad07;
};

// CEntityTable (vehicle/entitytable.h) is the beginning of this object, up to m_numSlots.
struct CVehicleBank
{
    unsigned char m_near[6][0x10];      // +0x00 per racer: the crashed cars near it, as places in m_crashed (BuildNearLists); no reader found
    unsigned char m_numNear[0x10];      // +0x60 how many
    CEntitySlot m_slots[0x4C8];         // +0x70
    SAxisEnd    m_sweep[3][0x990];      // +0xE5F0 one list for x, y and z (only the one for x is sorted and searched)
    int         m_numSlots;             // +0x1CB70
    int         m_numSweep;             // +0x1CB74 entries in each list
    char        pad1CB78[0x1CB80 - 0x1CB78];
    char        m_localCars[2][0x4AD0];   // +0x1CB80 the local players' cars
    CBankCarA   m_aiCars[5];            // +0x26120 the AI racers' cars
    CBankCarB   m_networkCars[5];            // +0x2CCA0 the network players' cars
    CPoolCar    m_trafficWrecks[0x40];          // +0x33780 crashed traffic cars
    CCrashObj   m_looseProps[0x20];     // +0xC4380 props knocked loose; DynamisePropBody uses only the first 16
    CLooseBodyPart m_bodyParts[0x40];   // +0xD3380 loose car parts
    CPoolCar   *m_crashed[0x40];        // +0xE6B80 the cars of m_trafficWrecks in use
    int         m_numCars[4];           // +0xE6C80 used records of m_localCars, m_aiCars, m_networkCars; [3]: of m_crashed
    CSlotContact m_contacts[0x100];     // +0xE6C90 the pairs of slots whose boxes overlap in this step (UpdateEntityPhysics 0x110AF0)
    int         m_numContacts;          // +0xE9C90
    char        padE9C94[4];
    union {
        struct {
            unsigned __int64 m_usedParts;   // +0xE9C98 a bit per record of m_bodyParts in use
            unsigned __int64 m_usedProps;   // +0xE9CA0 the same for m_looseProps
        };
        int     m_usedBits[4];
    };
    unsigned char m_blastIds[4];        // +0xE9CA8 the traffic cars that have already made a shock wave (0xFF = free)
};
typedef char CheckOff_VehicleBank[offsetof(CVehicleBank, m_usedParts) == 0xE9C98 && offsetof(CVehicleBank, m_bodyParts) == 0xD3380 ? 1 : -1];

#endif
