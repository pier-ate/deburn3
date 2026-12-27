// The whole world object (0x0060EA00, "entity manager" in the game) as far as its constructor 0x1A9930 (this=ESI) sets it up: the
// vehicle records (debug/entitymgr_types.h), the Crash Breaker state and the racers. The members must have their real classes, whose
// tables 0x3B122C, 0x3B11A0, 0x3B1204 and 0x3B11C8 the constructor stores.
#ifndef DEBUG_ENTITYLAYOUT_H
#define DEBUG_ENTITYLAYOUT_H

#include "debug/entitymgr.h"
#include "vehicle/vehiclemodel.h"       // CB3PlayerCar 0x3B11A0, CB3NetworkCar
#include "ai/aidriver.h"                // CB3AICar 0x3B1204
#include "fx/breakerstate.h"            // CB3CrashScore

struct CEntTypeE { char data[0x12B260 - 0x3C910]; CEntTypeE() { EntityMgr_InitBuffers(this); } };
struct SEntNetworkRacer { CB3NetworkCar racer; char pad[0x1AB0 - sizeof(CB3NetworkCar)]; };
struct SEntityLayout
{
    char             pad0000[0x3C910];
    CEntTypeE        e;                 // +0x3C910
    CB3CrashScore    breakers;          // +0x12B260 (g_breakerState 0x739C60)
    char             pad12B75C[0x12B7D0 - 0x12B260 - sizeof(CB3CrashScore)];
    CB3PlayerCar     players[2];        // +0x12B7D0 (two single members share one register for the table's address)
    CB3AICar         ai[5];             // +0x130790
    SEntNetworkRacer net[5];            // +0x13BDC0
    SEntityLayout();                    // 0x1A9930
};
typedef char CheckOff_SEntityLayout[sizeof(SEntNetworkRacer) == 0x1AB0 && sizeof(SEntityLayout) == 0x13BDC0 + 5 * 0x1AB0 ? 1 : -1];

#endif
