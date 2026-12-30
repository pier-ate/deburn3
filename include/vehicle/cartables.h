// The virtual function tables of the cars, loose parts and props in the entity manager (0x3B1108, 0x3B1120, 0x3B1138, 0x3B1160, 0x3B1188,
// 0x3B11EC, 0x3B1240; the objects are constructed by 0x1A99F0, src/world/b3world.cpp).
// The classes that hold these functions (CB3CollidingBody, CVehicle, CPlayerCar, CCarView: views of one object each) have no table
// of their own, because their 16-aligned members would pad the table pointer to 16 bytes, so the tables are written out
// by hand with the game's function in every slot.
#ifndef VEHICLE_CARTABLES_H
#define VEHICLE_CARTABLES_H

#include "world/entitymgr.h"            // SStreamedBody

typedef void (SStreamedBody::*CarSlot)();
#define CAR_SLOT(f) reinterpret_cast<CarSlot>(&f)
#define CAR_FREE(f) ((const void *)&f)              // a __fastcall function that takes the car in ECX as well

struct CVehicle;
void __fastcall CarGatherContacts(CVehicle *car);                                   // 0x00122D00
void __fastcall PlayerCar_GatherCrashContacts(CVehicle *car);                       // 0x0011BE40
class CPlayerCar;
void __fastcall PlayerCarUpdate(CPlayerCar *car, int, int arg);                     // 0x00117870 (vehicle/localplayercar.cpp)
// The function for a slot that does nothing.
struct SCarNoSlot { void None() {} };                                               // NullFunction 0x00020CD0
// The slots of the AI's and the network players' cars that are written for class CPlayerCar (vehicle/playercar.h). That view has a vptr over a base class
// without one, and VC's member pointers for such a class take 8 bytes, so the functions belong to classes without data; `this` is the CPlayerCar.
struct CPlayerInput;
// A car that the computer drives.
struct CAICarSlots
{
    void Update(int arg);                           // 0x00104A90 (this=ECX, ret 4; slot 0 of 0x3B1240)
    void Controls();                                // 0x00104D30 (this=ECX; slot 9 of 0x3B1240): per-frame throttle/brake update, then the base's 0x11ECF0
};
// The car of a player on another console, driven by the controls that arrive from there.
struct CNetworkCarSlots
{
    void Update(int arg);                           // 0x0010F370 (this=ECX, ret 4; slot 0 of 0x3B1138): each frame, takes over a state that has arrived, then the physics
    bool SetInput(CPlayerInput *in);                // 0x0010EDF0 (this=ECX, ret 4; slot 6)
    void SetUpCollisionBools();                     // 0x0010F770 (this=ECX; slot 7): no collisions while it is out of the race or not simulated here
    void Controls();                                // 0x0010F670 (this=ECX; slot 9)
};

// slots: 0 update, 1 target / tuning released, 2 crash (Arm), 3 crash over (Reset), 4 collect contact triangles,
// 5 (`outsideStream`) it has left the loaded part of the track (vehicleflags.cpp)
struct SPropCarTable { CarSlot slot[6]; };
// The same six with names, for a car; the second one takes a plain function as its update (a crashed traffic car, a player's own car).
struct SCarTable { CarSlot update, release, arm, reset; const void *contacts; CarSlot outsideStream; };
struct SPoolCarTable { const void *update; CarSlot release, arm, reset; const void *contacts; CarSlot outsideStream; };
// ... 6 (`setInput`) tied to its racer, 7 (`setUpCollisionBools`) which collisions it takes part in (m_collisionOff; for an
// AI car the slot does nothing), 8 the crashed car explodes (DoCrashBreaker), 9 controls
struct SRaceCarTable { SCarTable base; CarSlot setInput, setUpCollisionBools, crashBreaker, controls; };
// The same for the car of a player on this console.
struct SLocalCarTable { SPoolCarTable base; CarSlot setInput, setUpCollisionBools, crashBreaker, controls; };

// How a compiler defines a class's table: any file may have it, the linker keeps one.
#define CLASS_TABLE extern __declspec(selectany)

// All are defined in src/world/b3world.cpp.
extern const SRaceCarTable g_vtNetworkCar;          // 0x003B1138
extern const SLocalCarTable g_vtLocalCar;           // 0x003B1160
extern const SRaceCarTable g_vtAICar;               // 0x003B1240

#endif
