# Matching notes: include/vehicle/playercar.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

q30x: the slots as an interface without bodies. A car's table is one of those in vehicle/cartables.h (local 0x3B1160, AI 0x3B1240, network
0x3B1138); the functions of the AI's and the network players' cars are CAICarSlots and CNetworkCarSlots there.

esc83: CCarFields::ZeroForces written as a CPlayerCar member with plain __m128 stores. Stores made
through the base-class `this` (CCarFields::ZeroForces) keep a later vptr load below them; here the
vptr load for a following virtual call can be scheduled above them, as the game does (0x10F8A0).

0x11BE50 is CCarSlot9Base::Func_11BE50 (below, esc680): the car base's own slot 0.

0x11F890 (this=EDI, two stack arguments, ret 8; holds an aligned frame): defined as
CVehicle::Func_11F890 (src/vehicle/playercarphysics.cpp); forwarder, no final-link alias (esc54).

Callees outside this TU (stand-ins in the harness).
0x11A8F0 is CCarSlot9Base::Func_11A8F0 (below, esc681): the car base's own slot 6.
0x11ECF0 is CCarSlot9Base::Slot9 (below, esc680).
0x120470 (v=EAX, this=ECX): CVehicle::SetVelocityRatios (vehiclesim.h, src/vehicle/playercarphysics.cpp)
on the same car object.

esc680: 0x11ECF0 (the drive-force step) is the car family base's own slot 9 (esc56's dead base-class virtual).
Every concrete car overrides slot 9 again (0x104D30 of vtable 0x3B1240, 0x10F670 of 0x3B1138, 0x117F90 of
0x3B1160) and ends in a tail `jmp 0x11ECF0`; the base vtable is discarded, so the address is nowhere in the XBE,
but the function is still virtual and keeps thiscall (this=ECX). As a plain member the whole-program link gave
it another `this` register and the overrides could not tail-jump. Our headers have no common car base, so this
is a VIEW: a class that sees the CPlayerCar fields and declares the one slot. Never instantiated (no vtable);
always call it qualified: ((CCarSlot9Base *)this)->CCarSlot9Base::Slot9().

esc681, slot 6: 0x11A8F0 (this=ECX, in on the stack, ret 4; returns true) is called only by the slot-6
overrides 0x1049A0 (vtable 0x3B1240) and 0x10EDF0 (0x3B1138).

0x104840 (car=EDX; the unused first parameter is dropped by LTCG): sets reset flag 4 and clears the
motion block at +0x160. esc227: a header inline in the game, always called out of line, so a COMDAT:
every caller assumes the full scratch clobber set (car kept in ESI and copied to EDX at each call,
flags or'ed through AL), although the body never writes EDX. Defined in a .cpp, the final link knew
its real clobbers and kept the car in EDX (0x10F770, 0x18E6B0 differed; harness stand-ins hid it
with an opaque call). Annotation: src/vehicle/aicarphysics.cpp.
