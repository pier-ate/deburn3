# Matching notes: include/camera/flowtimercamera.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

(q30x) The camera interface of the player flow's timer (CPlayerFlow+0x920, table 0x3AA0C4). CFlowTimer (race/playerflow.h) stays without a
virtual function, because CPlayerFlow holds it by value and its constructor does not store this table; game/gameobj.cpp does.
