// The common bases of the model/driver vtable family (0x3B11A0 CB3PlayerCar, 0x3B11C8 C_vt_003B11C8, 0x3B1204 CB3AICar; esc56).
// Slots 0 to 2 (0x18D0E0, 0x18D790, 0x18DD20, the shared reset) are overridden in every class of the family and called
// qualified, and the base is never instantiated, so its vtable is discarded and their addresses appear nowhere in the
// XBE. Being virtual, they keep thiscall (R1: this=ECX, as in the game); declared as plain members they would get a custom convention.
// q30x: slots 3, 5 and 6 are inherited by 0x3B11C8 and 0x3B1204 (the same addresses in both tables), slots 8 and 9 by 0x3B1204 and 0x3B11A0.
#ifndef VEHICLE_MODELBASE_H
#define VEHICLE_MODELBASE_H

#include "core/vec4.h"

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
