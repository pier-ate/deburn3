// The traffic manager object at 0x006137E0 (g_trafficNet; world/trafficmodels, 0x19EBA0-0x1A6B40).
// traffic/trafficcar.h's CTrafficNet is a method-only view of the same object. Names are
// placeholders; only fields the decompiled functions touch are declared.
#ifndef WORLD_TRAFFICNET_H
#define WORLD_TRAFFICNET_H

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

extern unsigned char g_edgeBits[];                      // 0x00498D80 (2 bits per lane edge point)

// What CTrafficWorld::m_data points to (the level's traffic description).
struct CTrafficData
{
    char m_pad00[0x38];
    int  numLights;                     // +0x38
};

class CTrafficWorld
{
public:
    CTrafficData   *m_data;                 // +0x00
    char            m_pad0004[0x117CC - 4];
    CTrafficLight   m_lights[1];            // +0x117CC (0x18 bytes each; indexed up to m_numLights)
    char            m_pad117E4[0x362E0 - 0x117E4];
    unsigned        m_freeDrivers[8];       // +0x362E0 bitmap by CTrafficDriver::m_index: set = idle
    unsigned        m_freeRoutes[8];        // +0x36300 bitmap by CTrafficRoute::m_49: set = free
    char            m_pad36320[0x36348 - 0x36320];
    int             m_seedA;                // +0x36348 (g_trafficRandom, 0x00649B28)
    int             m_seedB;                // +0x3634C
    char            m_pad36350[0x36364 - 0x36350];
    CTrafficDriver *m_pendingHead;          // +0x36364 queue of drivers waiting to be placed
    CTrafficDriver *m_pendingTail;          // +0x36368
    CTrafficCar    *m_routeCursor;          // +0x3636C head of the free route list (linked through CTrafficCar::behind)
    CTrafficDriver *m_removedHead;          // +0x36370 queue of removed drivers
    CTrafficDriver *m_removedTail;          // +0x36374
    unsigned char   m_removedRing[0x20];    // +0x36378
    char            m_pad36398;
    unsigned char   m_removedRingPos;       // +0x36399
    char            m_pad3639A[0x363AC - 0x3639A];
    unsigned char   m_numPending;           // +0x363AC
    char            m_pad363AD[0x363B4 - 0x363AD];
    unsigned char   m_laneChoice[3];        // +0x363B4
    char            m_pad363B7[2];
    unsigned char   m_hasEdgeBits;          // +0x363B9

    bool TestEdgeBit(int side, unsigned short index);   // 0x1A4150 (this=EAX, ret 8)
    void QueuePending(CTrafficDriver *d);               // 0x1A41A0 (this=EAX, d=ECX)
    void QueueRemoved(CTrafficDriver *d);               // 0x1A41F0 (this=EAX, d=ECX)
    void PopPending();                                  // 0x1A38F0 (this=EDX)
    unsigned char RandomLane();                         // 0x1A30B0 (this=ECX)
    void AdvanceRouteCursor();                          // 0x1A3A10 (this=EAX)
    void FreeRoute(CTrafficCar *route);                 // 0x1A3A80 (this=ECX, route=EAX)
    void ReleaseCar(CTrafficDriver *car, bool restart); // 0x1A3970 (this=ESI, car=EAX, ret 4)
    void SetLaneByKey(int keyA, int keyB, int slot);    // 0x1A2860 (this on the stack, ret 0x10)
    bool StepLaneChoice(int value, int idx);            // 0x1A33B0 (this=ESI, ret 8; p84_world)
    void SetLanesFromData();                            // 0x1A2770 (this=ESI; p136_world)
    bool UpdateModelLoad();                             // 0x1A4260 (this on the stack, ret 4): steps the .btv traffic model loads, true when done
    // 0x1A2B20 (not decompiled; this on the stack, ret 0x38).
    void SpawnOnLink(int type, int key0, int key1, int mask, int e2, int e3, struct CTrafficPath *path, float pathParam,
                     float nodeValue, float timeValue, unsigned char a0, unsigned char a1, unsigned char a2);
};
extern CTrafficWorld g_trafficWorld;                    // 0x006137E0 (same object as g_trafficNet)

// 0x00111680 (not decompiled): eax = 0x0064B310, ebx = the car.
void RestartDriver(void *mgr, CTrafficDriver *car);
extern char g_trafficFrozen2;                           // 0x005A3759 (selects which queue ReleaseCar uses)
extern char g_driverMgr[];                              // 0x0064B310

// Qsort comparators of 0x1A4710.
int CompareByKeyByte9(const void *a, const void *b);    // 0x1A46D0
int CompareByFloat4(const void *a, const void *b);      // 0x1A46B0

#endif
