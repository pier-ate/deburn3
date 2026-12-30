// The base class of every car, racers and traffic (vtable 0x3B1188; slots 2 and 3 are 0x125B30 and 0x125BF0, which
// override CB3CollidingBody::Arm and CB3CollidingBody::Reset), and the traffic car derived from it. Same layout as CCarView
// (traffic/carview.h) but seen as a CB3CollidingBody.
#ifndef TRAFFIC_CARBODY_H
#define TRAFFIC_CARBODY_H

#include "vehicle/collidingbody.h"
#include "gamemodes/carparts.h"

// 0x00122C20 (stdcall, dst then src, returns dst): copies a car's hull (CCarHull, vehicle/carfields.h).
CCarHull *__stdcall CopyCarHull(CCarHull *dst, const CCarHull *src);

// A car that moves by the physics: wheels, damage and a body that others can hit. Every racer has one all the time; a traffic car
// gets one only when it is hit (CPoolCar).
class CB3VehiclePhysics : public CB3CollidingBody
{
public:
    // Slot 2 (0x125B30, ret 8), the car has been crashed by `racer`, and slot 3 (0x125BF0), it is whole again. Must stay declared
    // non-virtual, like CB3CollidingBody's: a real table pointer would move the 16-byte aligned members.
    void Arm(char racer, int unused);
    void Reset();

    CCarHull   m_hullStorage;        // +0x220 the car's own hull
    char          pad820[0xCA0 - 0x820];
    int           m_attachHeightFront;  // +0xCA0 the bits of a float: the wheels' m_restHeight
    char          padCA4[0xCB0 - 0xCA4];
    int           m_attachHeightRear;   // +0xCB0
    char          padCB4[0xCC0 - 0xCB4];
    SCarDefinition      *m_def;                // +0xCC0
    SCarDamage   *m_damage;             // +0xCC4
    char          padCC8[0x1169 - 0xCC8];
    signed char   m_numWheels;          // +0x1169
    char          pad116A;
    char          m_crashSteering;               // +0x116B 1 = a wreck that still steers at a car (UpdateCrashingTraffic, vehicle/crashdirector.cpp)
    float         m_crashStartHeight;               // +0x116C height at which its crash began, to notice a deep fall; 9999 = not crashed

    CCarHull *OwnHull() { return &m_hullStorage; }
};

// The traffic car, vtable 0x3B11EC (6 slots; 64 instances of 0x2430 bytes at 0x60EA00+0x70090). In the game it derives from
// CB3VehiclePhysics (constructed by 0x1A99F0); here it is declared on its own with a real table pointer. Slot 1's body (0x1213A0)
// is also slot 14 of the lobby client's table (cg1/lobbyclient.h): the linker folded the two.
class CB3TrafficPhysics
{
public:
    virtual void Update();
    virtual void Release();
    virtual void StartCrashing();
    virtual void StopCrashingSlot();
    // The slots above are the interface only; the table (world/entitytypes.h g_vtPoolCar) holds these two as slots 1 and 3.
    void ReleaseCrashed();                 // 0x1213A0 (this=ECX): calls slot 3 (jmp [eax+0xC])
    void StopCrashing();                 // 0x1213B0 (this=ECX): when armed, runs CB3VehiclePhysics::Reset

    char m_pad04[0x210 - 4];
    bool m_armed;                       // +0x210 (CB3CollidingBody::m_crashed)
};

#endif
