# Matching notes: src/camera/trackdata.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

camera/trackdata. Part of enginecurves.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

The file's own constants, in the game's order (row 425 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
(q37x) At least two objects: the numbers begin at 4 mod 8, and an array of 64 bytes or more stands on 8 bytes. Where they are divided is not known.
