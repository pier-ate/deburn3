# Matching notes: include/gamemodes/gamemode.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

All 65 slots in order, so that virtual calls use the game's offsets. Unknown slots are
placeholders V<nn> (the harness stand-ins define them).
q31x: the sixteen tables 0x3A9048 .. 0x3AA240 come from these classes now. A slot every mode overrides is pure; the other
defaults stand in game/gameobj.cpp, the overrides that only return a constant in the classes themselves.

q31x: slots 65 (BothKindZero) and 66 (V66) exist in the slot-pair modes' tables only (CModeSlotsBase, offlinemodes.h); the
online modes' tables end here.

esc56: 0x29B40 and 0x29BF0 are this base's own slot 0 / OnQuit overrides. Every concrete online mode
overrides both slots again and calls these qualified, so the base vtable is dead (neither address
appears in the XBE) but they stay virtual: thiscall (R1), this=ECX, as in the game.

q31x: the slots 0x3A9280, 0x3A9EA0, 0x3A9528 and 0x3AA240 have in common; 0x3A98A0 overrides all four (its own state is at +0x68).

q31x: the slots 0x3A9280, 0x3A9EA0 and 0x3A98A0 have in common (0x3A9528 and 0x3AA240 keep the base's 27 and 57).
Slot 27 sets every racer's +0x13A0 to 30 before the base reset.

`virtual void OnRacerResult(CRacer *racer, const CRaceResult *result);`
q31x: folded into 0x24940 (C_vt_003A9048's)

`virtual int  V10() { return 3; }`
q31x: folded into 0x17740, 0x1F30D0, 0x1E8760, 0x24B90

`virtual int  V12() { return 3; }`
q31x: folded into 0x17740, 0x29800, 0x271E0

`virtual int  V37() { return 4; }`
q31x: folded into 0x1F30D0, 0x29800

`virtual int  Slot13() { return 18; }`
q31x: folded into 0x156B0, 0x297F0, 0x29800

`virtual int  V37() { return 3; }`
q31x: folded into 0x17740, 0x29800
