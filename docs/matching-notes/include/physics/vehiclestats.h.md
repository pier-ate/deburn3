# Matching notes: include/physics/vehiclestats.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Mass and suspension: the nine values both CVehicleStats and CVehicleTuning register.
SetDefaults reads the damping default from the named constant 0x3A3408 (f39d): the game's inlined copy in
CB3TrafficSystem::UpdateLoad loads it at 0x1A1770, and all 12 game users of 5000.0 read that one object. With
a literal here the whole-program link represents 5000.0 by a pool literal (UpdateLoad is the first function
compiled that uses the value) and re-routes every named read to it (CBreakerState::AwardTotal 0x17DBE0).
