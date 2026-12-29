// The constant tables of the cars and the traffic models (src/camera/cartables.cpp; nothing to do with cameras).
// - g_carIds: the 67 player cars' 64-bit ids (base-40 names, see pveh/vlist.bin), 0x39FC90;
// - g_carUnlockKind / g_carUnlockArg: how each car is unlocked (CARUNLOCK_, profile/calculateddata.h) and the number that this takes: so many
//   points or takedowns, or the place in g_carUnlockEvents. Neither has to do with the car's class or rank;
// - g_trafficIds: the ids of the 40 traffic models. The place in it is also the place in the tables of their names.
#ifndef CAMERA_CARTABLES_H
#define CAMERA_CARTABLES_H

#include "core/defs.h"                // CgsID

enum { NUM_CARS = 67, NUM_TRAFFIC_IDS = 40, NUM_UNLOCK_EVENTS = 26 };

extern const CgsID g_carIds[NUM_CARS];              // 0x0039FC90
extern const int   g_carUnlockKind[NUM_CARS];            // 0x003A01D8
extern const int   g_carUnlockArg[NUM_CARS];             // 0x003A02E8
extern const int   g_carTextIds[NUM_CARS];          // 0x0039FFB8 text id of the car's name
extern const CgsID g_trafficIds[NUM_TRAFFIC_IDS];   // 0x003A06F0
extern const int   g_carEarnedTextIds[NUM_CARS];           // 0x003A03F8 text id of how the car is earned ("AWARDED AT ..")

int   FindCarIndex(CgsID id);               // 0x00158A60 (cdecl)
CgsID GetCarId(int index);                  // 0x00158AA0 (index=ECX, ret EDX:EAX)
int   FindTrafficIndex(CgsID id);           // 0x00158AD0 (cdecl)
// 0x00158B10 (cls=EBX, current=EDI, limit on the stack): among the cars unlocked in the way `cls`, the number that has just been
// reached, else the next one to reach, else -1. Must keep the order of the parameters.
int   FindNextCar(int current, int limit, int cls);

#endif
