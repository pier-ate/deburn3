# Matching notes: include/vehicle/vehiclesim.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x00109560: Func_109560(float dt) below (esc491: the old int view is gone; 0x106D00 calls the float one
and stays MATCH: the game passes dt with `mov edx,[ebp+8]; push edx` at 0x106E5F, a plain float copy).
0x00120470 (this=ECX, velocity vector in EAX): sets the velocity, then each wheel's ratio.

`void SuspensionStep(float dt);`
Func_123FD0's body (forceinline, src/vehicle/playercarrumble.cpp; esc490)

`void IntegrateStep(float dt);`
0x00109560's body (forceinline, src/vehicle/C_vt_003B1108.cpp; esc681): see CVehicleBaseView

esc681: the rigid-body base class's own virtual slots (esc56's dead base-class virtuals). The vehicle objects
(vtables 0x3B1108 / 0x3B1120) override slots 0 and 4, and the overrides call the base versions qualified:
0x109560 from the slot-0 overrides 0x106D00 / 0x11A330 (and 0x11BE50, 0x11C490, 0x123704), 0x109EA0 from the
slot-4 overrides 0x1072A0 / 0x11A490 (and 0x122F81). The base vtable is discarded, so neither address is in the
XBE, but a virtual function keeps thiscall (this=ECX) in the whole-program link; as plain members they got EAX
or the stack there. CVehicle / CVtCar are non-virtual structs (a vptr would shift their 16-aligned members), so
this is a VIEW of the vptr only: never instantiated, always called qualified,
`((CVehicleBaseView *)car)->CVehicleBaseView::Func_109560(dt)`. Each body is a forceinline member of the
struct that has the fields (CVehicle::IntegrateStep, CVtCar::BodyContactStep), expanded in the virtual.

`extern struct CTuningBank g_tuningBank;`
0x00478A50 (p8x) the six registered tuning records: physics/vehicletuning.h

`void CopyTuning(CVehicleTuning *record, CVehicle *car);`
record=ECX, car=EAX (esc262: R9 order)

0x001084E0 (matrix copy=EAX, b=EDX, c=ECX, three stack arguments, caller-pop, returns AL): box-box test
(src/vehicle/C_vt_003B1108.cpp). esc225: declared (a, b, c): callers set up c, b, a (R9), 0x108EF0 MATCH.
