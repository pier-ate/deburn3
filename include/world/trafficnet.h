// The traffic system (g_trafficSystem, 0x006137E0; src/world/trafficmodels.cpp): it owns the drivers, the lane records and the
// traffic lights, starts cars on the roads near the players and takes them away again.
#ifndef WORLD_TRAFFICNET_H
#define WORLD_TRAFFICNET_H

#include "core/inobject.h"
#include <stddef.h>
#include "core/random.h"
#include "traffic/trafficcar.h"
#include "world/trafficlight.h"

inline void ClearSlotBit(unsigned *bits, unsigned char n)
{
    unsigned short word = n >> 5;
    bits[word] &= ~(1 << (n % 32));
}

// Bit n of a bitmap of 32-bit words (the traffic slot and route bitmaps).
inline void SetSlotBit(unsigned *bits, unsigned char n)
{
    unsigned short word = n >> 5;
    bits[word] |= 1 << (n % 32);
}

extern unsigned char g_trafficLaneMask[0x3E80];          // 0x00494F00 (0xFF = free; CB3TrafficSystem::m_laneMask)
extern unsigned char g_edgeBits[];                      // 0x00498D80 (2 bits per lane edge point)

// What CB3TrafficSystem::m_data points to (the level's traffic description).
struct CTrafficData
{
    char m_pad00[0x38];
    int  numLights;                     // +0x38
};

// The traffic system.
class CB3TrafficSystem
{
public:
    CTrafficData   *m_data;                 // +0x00
    char            m_pad0004[0x117CC - 4];
    CTrafficLight   m_lights[1];            // +0x117CC (0x18 bytes each; indexed up to m_numLights)
    char            m_pad117E4[0x127D0 - 0x117E4];
    unsigned char   m_drivers[254][0x180];  // +0x127D0 CB3TrafficVehicle records (g_trafficDrivers; typed through the casts in Init)
    unsigned char   m_cars[254][0x50];      // +0x2A4D0 CTrafficCar records (g_trafficCars)
    char            m_pad2F430[0x343F0 - 0x2F430];
    struct SCarPartModel *m_models[24];     // +0x343F0 the loaded car models (physics/cardamage.h), by CB3TrafficVehicle::m_modelIndex
    char            m_pad34450[0x34454 - 0x34450];
    float           m_racerDist[6][254];    // +0x34454 distance from each racer to each traffic car (g_trafficRacerDist)
    unsigned char   m_racerFlag[6][254];    // +0x35C24
    unsigned char   m_aiNearCarIds[6][0x19];       // +0x36218
    unsigned char   m_nearCarIds[6][8];          // +0x362AE
    char            m_pad362DE[0x362E0 - 0x362DE];
    unsigned        m_freeDrivers[8];       // +0x362E0 bitmap by CB3TrafficVehicle::m_index: set = idle
    unsigned        m_freeRoutes[8];        // +0x36300 bitmap by CTrafficRoute::m_index: set = free
    unsigned        m_controlledGlows[8];             // +0x36320
    unsigned        m_sectionWindow;                // +0x36340
    char            m_pad36344[0x36348 - 0x36344];
    int             m_seedA;                // +0x36348 (g_trafficRandom, 0x00649B28)
    int             m_seedB;                // +0x3634C
    unsigned char   m_numInRange[6];             // +0x36350
    unsigned char   m_numAiNearCars[6];             // +0x36356
    unsigned char   m_numNearCars[6];             // +0x3635C
    char            m_pad36362[0x36364 - 0x36362];
    CB3TrafficVehicle *m_pendingHead;          // +0x36364 queue of drivers waiting to be placed
    CB3TrafficVehicle *m_pendingTail;          // +0x36368
    CTrafficCar    *m_routeCursor;          // +0x3636C head of the free route list (linked through CTrafficCar::behind)
    CB3TrafficVehicle *m_removedHead;          // +0x36370 queue of removed drivers
    CB3TrafficVehicle *m_removedTail;          // +0x36374
    unsigned char   m_removedRing[0x20];    // +0x36378
    char            m_pad36398;
    unsigned char   m_removedRingPos;       // +0x36399
    char            m_pad3639A[0x3639C - 0x3639A];
    unsigned char  *m_laneMask;             // +0x3639C 0x3E80 bytes (g_laneMask, 0xFF = free)
    float           m_nextSectionTime;                // +0x363A0
    unsigned short  m_nextSectionSlice;                // +0x363A4
    unsigned char   m_nextSectionLap;                // +0x363A6
    unsigned char   m_racerSection[2];             // +0x363A7
    unsigned char   m_spansLeft[2];             // +0x363A9
    unsigned char   m_maxDrivers;                // +0x363AB
    unsigned char   m_numPending;           // +0x363AC
    unsigned char   m_numNodes;             // +0x363AD live entries of the node table at +4
    unsigned char   m_363AE;                // +0x363AE
    unsigned char   m_numLights;            // +0x363AF
    unsigned char   m_363B0;                // +0x363B0
    unsigned char   m_section;                // +0x363B1
    char            m_pad363B2[0x363B4 - 0x363B2];
    unsigned char   m_laneChoice[3];        // +0x363B4
    char            m_pad363B7[2];
    unsigned char   m_hasEdgeBits;          // +0x363B9
    char            m_pad363BA[0x363BC - 0x363BA];
    unsigned char   m_movingForward;                // +0x363BC

    void Init();                                        // 0x1A3EA0 (this=EAX)
    void ResetAll();                                    // 0x1A10E0 (this=ESI)
    bool TestEdgeBit(int side, unsigned short index);   // 0x1A4150 (this=EAX, ret 8)
    void QueuePending(CB3TrafficVehicle *d);               // 0x1A41A0 (this=EAX, d=ECX)
    void QueueRemoved(CB3TrafficVehicle *d);               // 0x1A41F0 (this=EAX, d=ECX)
    CB3TrafficVehicle *PopPending();                                // 0x1A38F0 (this=EDX)
    unsigned char RandomLane();                         // 0x1A30B0 (this=ECX)
    CTrafficCar *AdvanceRouteCursor();                          // 0x1A3A10 (this=EAX)
    void FreeRoute(CTrafficCar *route);                 // 0x1A3A80 (this=ECX, route=EAX)
    void ReleaseCar(CB3TrafficVehicle *car, bool restart); // 0x1A3970 (this=ESI, car=EAX, ret 4)
    void SetLaneByKey(struct SLaneKey key, int slot);   // 0x1A2860 (this and the key by value on the stack, ret 0x10)
    bool StepLaneChoice(int value, int idx);            // 0x1A33B0 (this=ESI, ret 8)
    void SetLanesFromData();                            // 0x1A2770 (this=ESI)
    bool UpdateLoad();                                  // 0x1A13F0 (this=EAX): the traffic load state machine (CB3World::Prepare step), true when done
    bool UpdateModelLoad();                             // 0x1A4260 (this on the stack, ret 4): steps the .btv traffic model loads, true when done
    // 0x1A2B20 (this on the stack, ret 0x38).
    CB3TrafficVehicle *SpawnOnLink(int type, int key0, int key1, int mask, int e2, int e3, struct CTrafficPath *path, float pathParam,
                     float nodeValue, float timeValue, unsigned char a0, unsigned char a1, unsigned char a2);
};
typedef char CheckSize_TrafficWorldSeed[offsetof(CB3TrafficSystem, m_seedA) == 0x36348 ? 1 : -1];
typedef char CheckSize_TrafficWorldDist[offsetof(CB3TrafficSystem, m_racerDist) == 0x34454 ? 1 : -1];
typedef char CheckSize_TrafficWorldEnd[offsetof(CB3TrafficSystem, m_movingForward) == 0x363BC ? 1 : -1];
#define g_trafficSystem IN_OBJECT(g_world, 0x4de0, CB3TrafficSystem *)  // 0x006137E0

// 0x00111680: eax = 0x0064B310, ebx = the car.
void RemoveTrafficVehicle(void *mgr, CB3TrafficVehicle *car);
#define g_trafficFrozen2 IN_OBJECT(g_netSession, 0x30dd9, char *)  // 0x005A3759 (selects which queue ReleaseCar uses)
#define g_driverMgr IN_OBJECT(g_world, 0x3c910, char (*)[])  // 0x0064B310

// Qsort comparators of 0x1A4710.
int CompareByKeyByte9(const void *a, const void *b);    // 0x1A46D0
int CompareByFloat4(const void *a, const void *b);      // 0x1A46B0
int CompareByKeyDword12(const void *a, const void *b);  // 0x1A46F0 (the flow-car draw list: the dword at +0xC, never written)
// 0x001A4710 CB3TrafficSystem::Render (stdcall, ret 8): draws the traffic and flow cars of `view`.
void __stdcall RenderTraffic(CB3TrafficSystem *traffic, int view);

#endif
