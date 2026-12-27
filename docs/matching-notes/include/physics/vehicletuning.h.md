# Matching notes: include/physics/vehicletuning.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

(p8x) The bank of the racers' tunings, one object of 0xB10 bytes: AcquireTuning 0x11A810 takes a record by its slot, Release 0x11A8B0
gives it back; the vehicle bank's reset 0x110280 and the race's effect reset 0x1AABD0 clear the slots.
