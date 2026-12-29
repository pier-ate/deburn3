# Matching notes: include/cg1/statemachine.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

CStateMachine::SetState (0x146E0) as an inline: savegame, eventrecords and the two task modules
(track/championshipchallenge.cpp, track/tournament.cpp) have it inlined; the owner's virtuals are still
called through its vtable. Everything else calls the out-of-line SetState.
esc679: __forceinline (the whole-program link called an out-of-line copy from 0x25050 / 0x26D30;
the game's only out-of-line form is SetState itself).
