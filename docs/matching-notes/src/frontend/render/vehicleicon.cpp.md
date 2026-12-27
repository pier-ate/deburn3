# Matching notes: src/frontend/render/vehicleicon.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

render/vehicleicon: the game's source file of row 334 of config/xcu/header_profiles.csv, so far only its header constants with their start-up functions
(0x2B5AA0 on). Its function 0xF9170 still stands in iconsprite.cpp, its 6 own constants are here since q37x (q25x; config/xcu/row_functions.csv,
evidence medium).

(q37x) The file's own constants, in the game's order (0x399510): shares of a texture (5/128, 15/64, 3/64). The game reads the last one from here,
in CB3VOptionsSelectComponent::SetItem 0xEF600; for the others no reader is known and the names only number them.
