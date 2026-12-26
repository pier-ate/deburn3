// The virtual function tables of the cars in the entity manager (0x3B1108-0x3B1204, 0x3B1240; constructed by 0x1A99F0, src/debug/debug_r519.cpp).
// q30x: the classes that hold these functions (CVtCar, CVehicle, CPlayerCar, CCarView: views of one object each) have no vptr of their own, because their
// 16-aligned members would pad it to 16 bytes, so the tables are written out with the game's function in every slot. Until then the records had tables of
// empty functions: every compare passed (addresses are masked), and in a linked game no car's update ran (tools/slotcmp.py).
#ifndef VEHICLE_CARTABLES_H
#define VEHICLE_CARTABLES_H

#include "debug/entitymgr.h"            // SVehicleFlags

typedef void (SVehicleFlags::*CarSlot)();
#define CAR_SLOT(f) reinterpret_cast<CarSlot>(&f)
#define CAR_FREE(f) ((const void *)&f)              // a __fastcall function that takes the car in ECX as well

struct CVehicle;
void __fastcall CarGatherContacts(CVehicle *car);                                   // 0x00122D00
void __fastcall PlayerCar_GatherCrashContacts(CVehicle *car);                       // 0x0011BE40
struct SCarNoSlot { void None() {} };                                               // NullFunction 0x00020CD0
// The slots of the AI's and the network players' cars that are written for class CPlayerCar (vehicle/playercar.h). That view has a vptr over a base class
// without one, and VC's member pointers for such a class take 8 bytes, so the functions belong to classes without data; `this` is the CPlayerCar.
struct CPlayerInput;
struct CAICarSlots
{
    void Update(int arg);                           // 0x00104A90 (this=ECX, ret 4; slot 0 of 0x3B1240)
    void Controls();                                // 0x00104D30 (this=ECX; slot 9 of 0x3B1240): per-frame throttle/brake update, then the base's 0x11ECF0
};
struct CNetworkCarSlots
{
    void Update(int arg);                           // 0x0010F370 (this=ECX, ret 4; slot 0 of 0x3B1138): per-frame input/replay step
    bool SetInput(CPlayerInput *in);                // 0x0010EDF0 (this=ECX, ret 4; slot 6)
    void ApplyInput();                              // 0x0010F770 (this=ECX; slot 7)
    void Controls();                                // 0x0010F670 (this=ECX; slot 9)
};

// slots: 0 update, 1 target / tuning released, 2 crash (Arm), 3 crash over (Reset), 4 collect contact triangles, 5 may be left out of the update
struct SPropCarTable { CarSlot slot[6]; };
struct SCarTable { CarSlot update, release, arm, reset; const void *contacts; CarSlot idle; };
struct SPoolCarTable { const void *update; CarSlot release, arm, reset; const void *contacts; CarSlot idle; };
// ... 6 input / racer taken over, 7 input applied, 8 crash jolt, 9 controls
struct SRaceCarTable { SCarTable base; CarSlot setInput, applyInput, jolt, controls; };
struct SLocalCarTable { SPoolCarTable base; CarSlot setInput, applyInput, jolt, controls; };

extern const SRaceCarTable g_vtNetworkCar;          // 0x003B1138 (src/vehicle/vehicle_005.cpp)
extern const SLocalCarTable g_vtLocalCar;           // 0x003B1160 (src/vehicle/C_vt_003B1160.cpp)
extern const SRaceCarTable g_vtAICar;               // 0x003B1240 (src/vehicle/vehicle_001.cpp)

#endif
