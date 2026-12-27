# Matching notes: src/gamemodes/burninglap.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003A9048: the game's source file of row 38 of config/xcu/header_profiles.csv. Part of crashmode.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).
Game-mode rules: small per-mode overrides (config/tu_split.csv tu 39, 0x243D0-0x27CC0).

## 0x00024940 C_vt_003A9048::OnRacerResult

q31x: slot 18 of 0x3A9528 and 0x3AA240, the same body once more; the linker folds the two.
