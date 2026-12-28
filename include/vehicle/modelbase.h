// What the racers of a race have in common: the car model and its driver. The classes are CB3PlayerCar (table
// 0x3B11A0, a local player), CB3NetworkCar (0x3B11C8, a player on another console) and CB3AICar (0x3B1204, the AI).
// Slots 0 to 2 are overridden in every one of them and called qualified from there; they must stay virtual.
// Slots 3, 5 and 6 are inherited by 0x3B11C8 and 0x3B1204, slots 8 and 9 by 0x3B1204 and 0x3B11A0.
#ifndef VEHICLE_MODELBASE_H
#define VEHICLE_MODELBASE_H

#include "core/vec4.h"

// A racer: loads its car model and follows the road.
class CB3RaceCar
{
public:
    virtual bool Prepare();                       // 0x18D0E0 (vehiclemodel.cpp): the .bgv loader, true when done
    virtual void Update();                       // 0x18D790 (vehiclemodel.cpp): follows the car along the road, each frame
    virtual void Release();                       // 0x18DD20 (vehiclemodel.cpp): stops the engine sound, frees the model's memory
    virtual void StartCrashing(int a);                  // 0x18E010 (vehiclemodel.cpp; ret 4)
    virtual void StopCrashing() = 0;
    virtual CVec4 GetPosition();                      // 0x18DFD0 (vehiclemodel.cpp; hidden result pointer on the stack, ret 4): the position +0x40
    virtual int  GetSlice();                       // 0x18E000 (vehiclemodel.cpp): the slice of the track it is in, +0x18D0
    virtual bool PrepareSound() = 0;
    virtual void OnSetActive(bool restart) = 0;       // the car comes into the race (true) or leaves it (false)
};

// The cars that a planner drives, or can take over: the AI's and the local players'.
class CPlannedCar : public CB3RaceCar
{
public:
    virtual void OnSetActive(bool restart);           // 0x171650 (ai/b3aicar.cpp; ret 4)
    virtual void UpdateOutOfRange();                       // 0x170B30 (ai/b3aicar.cpp; aligned frame)
};

#endif
