# Matching notes: src/camera/cartables.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The file's own constants, in the game's order (row 424 of config/xcu/header_profiles.csv; q7x). Tables of the cars (index = the car's place in
g_carIds) and of the traffic models (index = place in g_trafficIds). The long ones come from the XBE (tools/gentables.py).
g_carIds is a const array whose initialiser the whole program sees: the game folds g_carIds[0] to immediates (GetCarId below, esc682).

Per car: force and range of the wave a wrecked car sends out (vehicle/entitytable.cpp 0x115130). Steps of 0.5 and 10 over the basic car: the game fills
the table in a start-up function (0x2C1870; it lies in .bss), so every entry is computed from the two constants. (q25x) One entry for every
car: that function stores 3.5 and 45 for the last one too (0x5A8F28, 0x5A8F2C).
