// Reference: in which registers and stack slots the original passes the arguments of functions shared by the car
// physics (the linker chose them, so the C++ declarations do not show them), and three small crash helpers.
#ifndef PHYSICS_CARPHYSCALLEES_H
#define PHYSICS_CARPHYSCALLEES_H

#include "physics/cardamage.h"

// ---- small helpers in src/vehicle/crashdirector.cpp (0x17 bytes each, x=EAX, caller-pop) ----
// 0x0010C550: kind byte 0, 1 or 2. Callers 0x111CD0 (twice, x = a slot byte at +0x242A / an EBX record).
bool IsRacerSlot(const unsigned char *kind);
struct SCrashRecord;                    // vehicle/crashdirector.h
// 0x0010C570: hard && side. Caller 0x10DD20 (record=EDI).
bool HitSideOfHeavy(const SCrashRecord *record);
// 0x0010C590: cornerA && cornerB. Caller 0x10DD20 (record=EDI).
bool BothHitAtCorners(const SCrashRecord *record);

// ---- src/vehicle/entitytable.cpp ----
// 0x00114F30: this=EAX, two stack pointers (two stack CVec4 outputs in 0x113960), ret 8.
// 0x00111CD0: x=EAX, one stack dword, ret 4.          0x00110AF0: two stack dwords, ret 8.
// 0x001121F0 / 0x00112E70: stack only, ret 4 / ret 8.  0x00115130 DoCrashBreakerBlast: four stack dwords, ret 0x10.
// 0x00113960: (world, CSlotContact *) on the stack, ret 8 (vehicle/entitycontacts.h).

// ---- src/vehicle/playercarphysics.cpp (car = CVehicle / CPlayerCar) ----
// 0x00121560 (trafficwreck.cpp): this=ESI (the block at car+0x1448), EDI = a flag (0 from 0x11BE50), three
//   stack dwords, ret 0xC. Callers 0x11BED4, 0x11F3D2.
// 0x0011AEF0: this=ECX, caller-pop.   0x00117870 / 0x00119D60: this=ECX, one stack dword, ret 4.
// 0x00118E60: ESI and EDI (CVehicle::m_savedSimState sub-object and the car), caller-pop.
// 0x0011B3F0: EBX, EDI, EBP plus XMM1-3 and a long stack tail, caller-pop (aligned frame).
// 0x0011C7C0 / 0x0011D460: two stack dwords, ret 8.
// 0x00125100 (traffic carbody.cpp; declared in audio/sound3d.h as a member): this=ESI, three stack
//   arguments, ret 0xC. Called 12 times by 0x10DD20, 0x115130, 0x119D60, 0x11BE50.
// 0x00125490 (traffic/carview.h): this=EAX, q=ECX, two stack arguments, ret 8.

// ---- src/fx: 0x0017DD20 (crashcount.cpp): this=EAX (&g_crashScore 0x739C60), ECX = the car, three stack
//   dwords, ret 0xC. Caller 0x11214B (in 0x111CD0).

// ---- src/physics/partdamage.cpp (this = SCarPartFx unless noted) ----
// 0x0012FEE0 Reset: this=EAX, def and damage on the stack, ret 8 (gamemodes/carparts.h SCarPartFx::Reset).
// 0x0012D640: this=EBX, caller-pop.         0x0012B390 / 0x0012EBA0: one stack dword, ret 4.
// 0x0012B590: aligned frame, many registers live from the caller, ret 4.   0x00129770: this=ECX (SCarPartFx).
// 0x001314D0: ESI, two stack dwords, ret 8 (calls 0x127340 and 0x12E4D0's probes; ESI = SPartMesh owner).
// 0x00127340: this=ECX, EAX, one stack pointer (four floats), ret 4 (hull of 16 CVec4 rows).
// 0x0012CDC0: EAX, EDX, EBX, EBP, XMM0/1 and stack, caller-pop (inlined-caller shape; verify at the call).
// 0x001318F0: EAX, two stack dwords, ret 8 (calls Reset 0x12FEE0).
// 0x0012FA40 (vehicledamage.cpp comment): damage=EAX, c=ECX, eleven-dword stack tail, ret 0x2C.

// ---- src/fx/effectsmanager.cpp (EBX = CB3EffectsManager effects manager in most) ----
// 0x00183BD0, 0x00185360: EBX, two stack dwords, ret 8.   0x00186030, 0x001868A0: EBX, one stack dword, ret 4.
// 0x001839E0: EBX (forwarded to 0x183BD0), one stack dword, ret 4.   0x00186E70: ECX, one stack dword, ret 4.
// 0x00182920 FxSpawnImpact: EAX, seven stack dwords, ret 0x1C.        0x0017F7E0: two stack dwords, ret 8.
// 0x00182AB0: many registers + stack, ret 0x1C (aligned frame).
// 0x00183140 SpawnBits (effectsmanager.h): kind=ECX, tbl=EAX, six stack dwords, ret 0x1C.
// 0x00187E40 CCollidingBody::SpawnBodyScrapeSparks (vehicle/looseobjects.h): this=EAX, two stack dwords, ret 8.

#endif
