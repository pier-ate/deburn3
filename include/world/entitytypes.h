// The world's block of vehicle records as its constructor sets it up (0x1A99F0, this=EBX; 0xE9CB0 bytes at mgr+0x3C910).
// Must stay out of world/entitymgr.h, which many files include: there it changes the code of unrelated functions (0x5F4A0).
// The block constructs 2 + 5 + 5 + 0x40 wheel-bearing vehicle records (base vtable 0x3B1188 while its arrays are
// built; 0x1A9C40, return this, is the element constructor) and 0x20 + 0x40 vtable-only records.
#ifndef WORLD_ENTITYTYPES_H
#define WORLD_ENTITYTYPES_H

#include "vehicle/cartables.h"          // the tables of the records' virtual functions
#include "vehicle/entitytable.h"        // CEntitySlot
#include "vehicle/collidingbody.h"
#include "vehicle/vehiclesim.h"
#include "traffic/carview.h"
#include "traffic/carbody.h"

struct SBankRecord { SBankRecord *Init() { return this; } SBankRecord() {} };
struct SBankRecordC0 : SBankRecord { char d[0xC0]; };
struct SBankRecord20 : SBankRecord { char d[0x20]; };
struct SBankRecord40 : SBankRecord { char d[0x40]; };

void __fastcall PoolCarUpdate(CCarView *self, int, float dt);                       // 0x00120F30

// The tables of the classes that need no CPlayerCar: src/world/b3world.cpp. The other three are in vehicle/cartables.h.
extern const SPropCarTable g_vtPropCar40;                                           // 0x003B1108
extern const SPropCarTable g_vtPropCar20;                                           // 0x003B1120
extern const SCarTable g_vtCarBase;                                                 // 0x003B1188
extern const SPoolCarTable g_vtPoolCar;                                             // 0x003B11EC

struct SCarVptr { const void *m_table; SCarVptr(const void *table) : m_table(table) {} };

struct SBankCarBase                      // vtable 0x3B1188
{
    SCarVptr  vt;
    char      pad004[0x820 - 4];
    SBankRecordC0 wheels[6];                // +0x820
    char      padA[0x40];
    SBankRecordC0 wheelsB[6];               // +0xCE0
    char      padB[0x10];
    SBankRecord20 pairs[2];                 // +0x1170
    char      padC[0x20];
    SBankRecord40 parts[6];                 // +0x11D0
    SBankCarBase() : vt(&g_vtCarBase) {}
};
struct SBankPlayerCar : SBankCarBase { char x[0x4AD0 - 0x1350]; SBankPlayerCar() { vt.m_table = &g_vtLocalCar; } };      // 0x3B1160, stride 0x4AD0
struct SBankAICar : SBankCarBase { char x[0x1580 - 0x1350]; SBankAICar() { vt.m_table = &g_vtAICar; } };         // 0x3B1240
struct SBankNetworkCar : SBankCarBase { char x[0x1560 - 0x1350]; SBankNetworkCar() { vt.m_table = &g_vtNetworkCar; } };    // 0x3B1138
struct SBankPoolCar : SBankCarBase { char x[0x2430 - 0x1350]; SBankPoolCar() { vt.m_table = &g_vtPoolCar; } };       // 0x3B11EC
struct SBankLooseProp { SCarVptr vt; char d[0x780 - 4]; SBankLooseProp() : vt(&g_vtPropCar20) {} };             // 0x3B1120
struct SBankBodyPart { SCarVptr vt; char d[0x4E0 - 4]; SBankBodyPart() : vt(&g_vtPropCar40) {} };             // 0x3B1108
struct SVehicleBankLayout                    // CVehicleBank in vehicle/vehiclebank.h is the same block
{
    char          pad0000[0x70];
    CEntitySlot   m_slots[0x4C8];       // +0x70 everything that can be hit (g_entitySlots)
    char          padE5F0[0x1CB70 - 0xE5F0];
    int           m_numSlots;           // +0x1CB70
    char          pad1CB74[0x1CB80 - 0x1CB74];
    SBankPlayerCar      m_localCars[2];                 // +0x1CB80
    SBankAICar      m_aiCars[5];                 // +0x26120
    SBankNetworkCar      m_networkCars[5];                 // +0x2CCA0
    SBankPoolCar      m_trafficWrecks[0x40];              // +0x33780
    SBankLooseProp  m_looseProps[0x20];              // +0xC4380
    SBankBodyPart  m_bodyParts[0x40];              // +0xD3380
    struct CPoolCar *m_crashedCars[0x40];   // +0xE6B80 those of m_trafficWrecks that are in use
    int           m_numCars[3];         // +0xE6C80 how many of m_localCars, m_aiCars and m_networkCars are in use
    int           m_numCrashedCars;     // +0xE6C8C
    char          padE6C90[0xE9CB0 - 0xE6C90];
    SVehicleBankLayout();                    // 0x1A99F0
    static void *operator new(size_t, void *p) throw() { return p; }
};
typedef char CheckSize_SEntTypeEBody[sizeof(SVehicleBankLayout) == 0xE9CB0 ? 1 : -1];

#endif
