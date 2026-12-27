# Matching notes: src/physics/vehicletuning.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00132950 CVehicleTuning::SetDefaults

FUNCTION: 0x00132950
i3p MATCH (25 -> 0): only the order of the assignments decides the store schedule; found by annealing over the order of the
last ~40 (90 bodies per build, build/agent_i3p/st132.py, ~46,000 orders). Before: esc265 47, esc666 30, h12a 25.
Called for each of the six records by 0x110280 (eax = record, the loop keeps ECX/EDX live).
