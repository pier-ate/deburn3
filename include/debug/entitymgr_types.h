// Private record types of the CEntTypeE block of the entity manager (0x1A99F0, this=EBX; 0xEE950 bytes at
// mgr+0x3C910). Included only by src/debug/debug_r519.cpp: putting these classes in the widely included
// debug/entitymgr.h changed LTCG codegen of unrelated functions (0x5F4A0 SetupMultiRace).
// The block constructs 2 + 5 + 5 + 0x40 wheel-bearing vehicle records (base vtable 0x3B1188 while its arrays are
// built; 0x1A9C40, return this, is the element constructor) and 0x20 + 0x40 vtable-only records.
#ifndef DEBUG_ENTITYMGR_TYPES_H
#define DEBUG_ENTITYMGR_TYPES_H

#include "vehicle/cartables.h"          // q30x: the tables of the records' virtual functions
#include "vehicle/vtcar.h"
#include "vehicle/vehiclesim.h"
#include "traffic/carview.h"
#include "traffic/c_vt_003b1188.h"

struct SEntRec { SEntRec *Init() { return this; } SEntRec() {} };
struct SEntRecC0 : SEntRec { char d[0xC0]; };
struct SEntRec20 : SEntRec { char d[0x20]; };
struct SEntRec40 : SEntRec { char d[0x40]; };

void __fastcall PoolCarUpdate(CCarView *self, int, float dt);                       // 0x00120F30

// The tables of the classes that need no CPlayerCar (hud/racestate.h has another class of that name): src/debug/debug_r519.cpp. The other three are
// in vehicle/cartables.h.
extern const SPropCarTable g_vtPropCar40;                                           // 0x003B1108
extern const SPropCarTable g_vtPropCar20;                                           // 0x003B1120
extern const SCarTable g_vtCarBase;                                                 // 0x003B1188
extern const SPoolCarTable g_vtPoolCar;                                             // 0x003B11EC

struct SCarVptr { const void *m_table; SCarVptr(const void *table) : m_table(table) {} };

struct SEntCarBase                      // vtable 0x3B1188
{
    SCarVptr  vt;
    char      pad004[0x820 - 4];
    SEntRecC0 wheels[6];                // +0x820
    char      padA[0x40];
    SEntRecC0 wheelsB[6];               // +0xCE0
    char      padB[0x10];
    SEntRec20 pairs[2];                 // +0x1170
    char      padC[0x20];
    SEntRec40 parts[6];                 // +0x11D0
    SEntCarBase() : vt(&g_vtCarBase) {}
};
struct SEntCarA : SEntCarBase { char x[0x4AD0 - 0x1350]; SEntCarA() { vt.m_table = &g_vtLocalCar; } };      // 0x3B1160, stride 0x4AD0
struct SEntCarB : SEntCarBase { char x[0x1580 - 0x1350]; SEntCarB() { vt.m_table = &g_vtAICar; } };         // 0x3B1240
struct SEntCarC : SEntCarBase { char x[0x1560 - 0x1350]; SEntCarC() { vt.m_table = &g_vtNetworkCar; } };    // 0x3B1138
struct SEntCarD : SEntCarBase { char x[0x2430 - 0x1350]; SEntCarD() { vt.m_table = &g_vtPoolCar; } };       // 0x3B11EC
struct SEntSimple20 { SCarVptr vt; char d[0x780 - 4]; SEntSimple20() : vt(&g_vtPropCar20) {} };             // 0x3B1120
struct SEntSimple40 { SCarVptr vt; char d[0x4E0 - 4]; SEntSimple40() : vt(&g_vtPropCar40) {} };             // 0x3B1108
struct SEntTypeEBody
{
    char          pad0000[0x1CB80];
    SEntCarA      a[2];                 // +0x1CB80
    SEntCarB      b[5];                 // +0x26120
    SEntCarC      c[5];                 // +0x2CCA0
    SEntCarD      d[0x40];              // +0x33780
    SEntSimple20  e[0x20];              // +0xC4380
    SEntSimple40  f[0x40];              // +0xD3380
    char          tail[0x12B260 - 0x3C910 - 0xE6B80];
    SEntTypeEBody();                    // 0x1A99F0
    static void *operator new(size_t, void *p) throw() { return p; }
};

#endif
