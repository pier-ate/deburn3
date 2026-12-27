# Matching notes: src/gamemodes/takedownslots.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

gamemodes/takedownslots: the game's source file of row 44 of config/xcu/header_profiles.csv. Part of crashmode.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).
Game-mode rules: small per-mode overrides (config/tu_split.csv tu 39, 0x243D0-0x27CC0).

SetAIControlled 0x18CB60 (src/vehicle/vehiclemodel.cpp) as LTCG expands it into Release with on = false. The
`on` arm is dead there, but its CVec4 store still costs the game's push/pop of EDI, so the twin keeps
the whole body (esc140).

## 0x000276C0 CModeSlots::V09

FUNCTION: 0x000276c0
ResetSlots: CModeSlots's own slot 9 (esc56: base vtable dead; the concrete modes' V09 call it qualified).

## 0x00027700 CModeSlots::V02

FUNCTION: 0x00027700 ?V02@CModeSlots@@UAEXXZ
CModeSlots's own slot 2 (esc56: base vtable dead; the concrete modes' V02 call it qualified).

`g_game.fe2E1E0 = 0;`
esc62: 0x4D5380, not feLocalPlayer (0x4D537C)

## 0x000278B0 CModeSlotsBase::V23

FUNCTION: 0x000278b0 ?V23@CModeSlotsBase@@UAEXPAUCRacer@@0@Z (esc601 MATCH: the driver's RecordGoals
stand-in now reads `this` (convverdict DIFF: ours regs[-], game ECX), body unchanged; history, formerly not matching: callee-saved reg rotation: this=EDI/b=ESI vs orig this=ESI/b=EDI, the slot-65 `test al` matches since BothKindZero returns bool, esc20; tried: early-return form, nested ifs, no player local = 36, slot pointer local = 54, local copy of m_slots = 35, condition order; suspect: the BothKindZero/RecordGoals stand-ins or the driver's call `OnRaceEvent with racer,racer` give the use-count tie to b; esc574: the driver's call with distinct a/b (`racer, (CRacer *)car`) instead of `racer, racer`: 14, reverted; permuter 600 s mix 14; best score 14)
esc680: the slot-pair base's own slot 23 (offlinemodes.h): virtual, so thiscall + ret 8 in the whole program too.
