// The common base of the model/driver vtable family (0x3B11A0, 0x3B11C8, 0x3B1204; esc56).
// Only slot 2 is known: 0x18DD20, the shared reset. Every class of the family overrides slot 2 again
// (0x18C6C0, 0x18C3C0, 0x170990) and calls this one qualified, and the base is never instantiated, so its
// vtable is discarded and 0x18DD20's address appears nowhere in the XBE. Being virtual, it keeps thiscall
// (R1: this=ECX, as in the game); declared as a plain member it would get a custom convention.
#ifndef VEHICLE_MODELBASE_H
#define VEHICLE_MODELBASE_H

class CModelBase
{
public:
    virtual bool Slot0();
    virtual void Slot1();
    virtual void Slot2();                       // 0x18DD20 (vehiclemodel.cpp): stops the voice, frees the slot
};

#endif
