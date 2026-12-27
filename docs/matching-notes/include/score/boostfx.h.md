# Matching notes: include/score/boostfx.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x179C90: fills `fx` for racer `racer` (flow=ECX, racer=EDI, view=EBX, fx=ESI, bar on the stack,
ret 4).
esc228: the stack param first, the scratch one (flow) last (SetupBoostFx 79 -> 73).
