// The whole entity manager (0x0060EA00) as far as its constructor 0x1A9930 (this=ESI) sets it up: the vehicle records (debug/entitymgr_types.h), the
// Crash Breaker state and the racers. q30x: the members have the game's classes, so the constructor stores their real tables 0x3B122C, 0x3B11A0,
// 0x3B1204 and 0x3B11C8; before, they were placeholder classes with empty slots, and no racer did anything in a linked game (tools/slotcmp.py).
#ifndef DEBUG_ENTITYLAYOUT_H
#define DEBUG_ENTITYLAYOUT_H

#include "debug/entitymgr.h"
#include "vehicle/vehiclemodel.h"       // CB3PlayerCar 0x3B11A0, C_vt_003B11C8
#include "ai/aidriver.h"                // CB3AICar 0x3B1204
#include "fx/breakerstate.h"            // C_vt_003B122C

struct CEntTypeE { char data[0x12B260 - 0x3C910]; CEntTypeE() { EntityMgr_InitBuffers(this); } };
struct SEntNetworkRacer { C_vt_003B11C8 racer; char pad[0x1AB0 - sizeof(C_vt_003B11C8)]; };
struct SEntityLayout
{
    char             pad0000[0x3C910];
    CEntTypeE        e;                 // +0x3C910
    C_vt_003B122C    breakers;          // +0x12B260 (g_breakerState 0x739C60)
    char             pad12B75C[0x12B7D0 - 0x12B260 - sizeof(C_vt_003B122C)];
    CB3PlayerCar     players[2];        // +0x12B7D0 (two single members share one register for the table's address)
    CB3AICar         ai[5];             // +0x130790
    SEntNetworkRacer net[5];            // +0x13BDC0
    SEntityLayout();                    // 0x1A9930
};
typedef char CheckOff_SEntityLayout[sizeof(SEntNetworkRacer) == 0x1AB0 && sizeof(SEntityLayout) == 0x13BDC0 + 5 * 0x1AB0 ? 1 : -1];

#endif
