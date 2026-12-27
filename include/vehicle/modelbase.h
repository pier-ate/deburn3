// What the racers of a race have in common: the car model and its driver. The classes are CB3PlayerCar (table
// 0x3B11A0, a local player), C_vt_003B11C8 (0x3B11C8, probably a network player) and CB3AICar (0x3B1204, the AI).
// Slots 0 to 2 are overridden in every one of them and called qualified from there; they must stay virtual.
// Slots 3, 5 and 6 are inherited by 0x3B11C8 and 0x3B1204, slots 8 and 9 by 0x3B1204 and 0x3B11A0.
#ifndef VEHICLE_MODELBASE_H
#define VEHICLE_MODELBASE_H

#include "core/vec4.h"

// A racer: loads its car model and follows the road.
class CModelBase
{
public:
    virtual bool Slot0();                       // 0x18D0E0 (vehiclemodel.cpp): the .bgv loader, true when done
    virtual void Slot1();                       // 0x18D790 (vehiclemodel.cpp): per-frame tracking of the road key
    virtual void Slot2();                       // 0x18DD20 (vehiclemodel.cpp): stops the voice, frees the slot
    virtual void Slot3(int a);                  // 0x18E010 (vehiclemodel.cpp; ret 4)
    virtual void Slot4() = 0;
    virtual CVec4 Slot5();                      // 0x18DFD0 (vehiclemodel.cpp; hidden result pointer on the stack, ret 4): the position +0x40
    virtual int  Slot6();                       // 0x18E000 (vehiclemodel.cpp): the int at +0x18D0
    virtual bool Slot7() = 0;
    virtual void Slot8(bool restart) = 0;
};

// The cars that a planner drives, or can take over: the AI's and the local players'.
class CPlannedCar : public CModelBase
{
public:
    virtual void Slot8(bool restart);           // 0x171650 (ai/C_vt_003B1204.cpp; ret 4)
    virtual void Slot9();                       // 0x170B30 (ai/C_vt_003B1204.cpp; aligned frame)
};

#endif
