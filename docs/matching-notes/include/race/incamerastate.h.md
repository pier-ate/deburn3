# Matching notes: include/race/incamerastate.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Private header of src/race/incamerastate.cpp and its harness driver: the in-race flow state (vtable 0x3A9398).
Keep it out of widely included headers (it has a vtable; RULES p534b).
