# Matching notes: include/vehicle/cartables.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The virtual function tables of the cars in the entity manager (0x3B1108-0x3B1204, 0x3B1240; constructed by 0x1A99F0, src/debug/debug_r519.cpp).
q30x: the classes that hold these functions (CVtCar, CVehicle, CPlayerCar, CCarView: views of one object each) have no vptr of their own, because their
16-aligned members would pad it to 16 bytes, so the tables are written out with the game's function in every slot. Until then the records had tables of
empty functions: every compare passed (addresses are masked), and in a linked game no car's update ran (tools/slotcmp.py).
