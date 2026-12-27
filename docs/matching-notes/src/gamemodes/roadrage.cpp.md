# Matching notes: src/gamemodes/roadrage.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003A99A8: the game's source file of row 41 of config/xcu/header_profiles.csv. Part of crashmode.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).
Game-mode rules: small per-mode overrides (config/tu_split.csv tu 39, 0x243D0-0x27CC0).

`#define OWN_g_slotCars`
(b6x) config/inobject_keep.txt

The time is an argument (q19x): a helper that reads krStartCountdown itself is compiled before every other reader
of 4.5 and makes this file's constant the program's address of the value; the game's is a literal's (0x3B1AB4).

`#pragma inline_depth(0)`
esc550: the game calls Min (0x114E0) and Max (0x11510) out of line here

## 0x00025970 C_vt_003A99A8::V25

`CRacer *a = (CRacer *)racerA;`
q31x: slot 25 hands the offline modes racers

## 0x00025CC0 C_vt_003A99A8::Func_25CC0

FUNCTION: 0x00025cc0 ?Func_25CC0@C_vt_003A99A8@@QAEXPAUCRacer@@0@Z (m48x 18 -> MATCH, plain C++, 25 builds: see `local` below)
Releases a racer (counts it out of the active racers and drains its boost to 0); a human racer
retires (and ends the mode), and the opponent's counter +0x113C goes up. Each local racer
that is the opponent then collects the award for its combo step, scaled by the mode's score flags.

m48x (18 -> 0): the racer looked up again, not through r. The stores through r in this loop make the compiler share
two reads of the step made through r; read through the pool they stay two loads, as in the game.
