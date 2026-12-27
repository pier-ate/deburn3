# Matching notes: src/physics/vehiclephysics.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Registers one float: the "<id>/<group>" key is formatted (and unused) before each call, as in the game.
A macro, not an inline function: with 32 or more inline expansions in one function VC gives the record
parameter ECX instead of EAX (f4a: the flip is at exactly 32 of the 64, whatever the helper's body holds).
It uses the caller's `key` buffer.

## 0x00132D10 RegisterTuning

FUNCTION: 0x00132d10 ?RegisterTuning@@YAXPAUCVehicleTuning@@PAUCVehicle@@@Z
f4a: 14 -> MATCH with TuneFloat as a macro (it was a __forceinline function). The record arrived in ECX and
the racer load was scheduled above it; cutting the 64 registrations down showed the flip at exactly 32 inline
expansions (31: EAX, the game's prologue), with or without the sprintf or the record use in the helper.
Fills one tuning record (record=EAX, car=EBX; the one caller is AcquireTuning 0x11A810): the record's id and
.cfg path from the car's racer, then 64 floats registered in Unregister's order (min = max = count = flags = 0).

## 0x00134DA0 CVehicleStats::Unregister

---- physics_005.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x00134da0
