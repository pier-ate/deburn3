// The constant tables of the cars and the traffic models (src/camera/cartables.cpp; nothing to do with cameras).
// - g_carIds: the 67 player cars' 64-bit ids (base-40 names, see pveh/vlist.bin), 0x39FC90;
// - g_carClass / g_carRank: per car, a class key and a value searched by FindNextCar
//   (0x3A01D8 / 0x3A02E8);
// - g_trafficIds: the ids of the 40 traffic models at 0x3A06F0, indexed into 0x3A08D0 by the caller.
#ifndef CAMERA_CARTABLES_H
#define CAMERA_CARTABLES_H

#include "core/defs.h"                // CgsID

enum { NUM_CARS = 67, NUM_TRAFFIC_IDS = 40, NUM_UNLOCK_EVENTS = 26 };

extern const CgsID g_carIds[NUM_CARS];              // 0x0039FC90
extern const int   g_carClass[NUM_CARS];            // 0x003A01D8
extern const int   g_carRank[NUM_CARS];             // 0x003A02E8
extern const int   g_carTextIds[NUM_CARS];          // 0x0039FFB8 text id of the car's name
extern const CgsID g_trafficIds[NUM_TRAFFIC_IDS];   // 0x003A06F0
extern const int   g_carEarnedTextIds[NUM_CARS];           // 0x003A03F8 text id of how the car is earned ("AWARDED AT ..")

int   FindCarIndex(CgsID id);               // 0x00158A60 (cdecl)
CgsID GetCarId(int index);                  // 0x00158AA0 (index=ECX, ret EDX:EAX)
int   FindTrafficIndex(CgsID id);           // 0x00158AD0 (cdecl)
// 0x00158B10 (cls=EBX, current=EDI, limit on the stack). Must keep the order of the parameters.
int   FindNextCar(int current, int limit, int cls);

#endif
