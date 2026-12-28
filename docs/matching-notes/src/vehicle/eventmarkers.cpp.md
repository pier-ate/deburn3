# Matching notes: src/vehicle/eventmarkers.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

esc426 (esc44 wrapper): CModelFx1::Update takes this in EBX; called straight from UpdateLights' aligned
body it lost the register convention (16-class caller re-homes an EBX param), which also moved our this to EBX.

## 0x0018BF70 CVehicleModelSet::UpdateLights

`CB3GameMode *mode = g_game.current->mode;`
esc524: this local is load-bearing (without it: 10 regalloc)

`lastLap = false;`
redundant, but the game stores it (removing it costs the MATCH: 60)
