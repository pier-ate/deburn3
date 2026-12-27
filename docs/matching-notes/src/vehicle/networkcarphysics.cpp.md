# Matching notes: src/vehicle/networkcarphysics.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The gravity 0x109560, 0x109EA0 and 0x126520 read (dp1: here by its address, behind this file's header vectors; this file does not read it).

## 0x0010EDF0 CNetworkCarSlots::SetInput

`((CCarSlot9Base *)this)->CCarSlot9Base::Func_11A8F0(in);`
0x11A8F0: the base's slot 6 (esc681)

## 0x0010EEF0 CPlayerCar::FUN_10EEF0

FUNCTION: 0x0010eef0 (esc49: SetMasterMatrix 0xFFBF0 declared (h, src) so src=ECX is set up before h=EDX, as at all three game call sites)

## 0x0010EFB0 CPlayerCar::FUN_10EFB0

FUNCTION: 0x0010efb0 (harness MATCH since esc370: WorldSectionAt 0x1AD4A0 only reads memory, so LTCG keeps the
m_matrix load across the call; the game's EDI is that second read (`mat` declared after the call), and the
argument address is a separate lea. Needs a read-only WorldSectionAt stand-in (harness/vehicle/networkcarphysics.standins.cpp);
with the old g_clob stand-in every form scored 15 or worse)

## 0x0010F200 CPlayerCar::FUN_10F200

FUNCTION: 0x0010f200 (w61c: MATCH with maths.h Abs; only the Min call goes through the depth-0 wrapper above)

esc44-style wrapper: the aligned body calls CSlotCar::Func_10DD20 (this=EBX) through a helper with no aligned object.

`((CCarSlot9Base *)this)->CCarSlot9Base::Func_11BE50(arg);`
0x11BE50: the base's slot 0 (esc680)

## 0x0010F370 CNetworkCarSlots::Update

q30x: the network car's virtual functions are members of a class without data (vehicle/cartables.h says why); each has its body as a CPlayerCar member.
FUNCTION: 0x0010f370 (the CSlotCar::Func_10DD20 call goes through CallSlotCarStep: this=EBX kept)

## 0x0010F7E0 CPlayerCar::FUN_10F7E0

FUNCTION: 0x0010f7e0
Resets the car's motion state: wheel contact flags, velocities, forces; then the slot-7 update.
esc296: the float pointer to m_B0..m_BC is declared before the m_1524 store (declared after it,
the `xorps xmm0` for the vector zeros came after the m_1524 store: score 6).

## 0x0010F8A0 CPlayerCar::FUN_10F8A0

q30x: the network car's virtual functions, written out (vehicle/cartables.h).
