# Matching notes: src/cg1/timer/raceclock.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`const float krTickRange = 4294967300.0f;`
2^32 (q18x: in front of the maths constants, as in rows 542-545)

## 0x001B5A80 CRaceClock::Init

FUNCTION: 0x001b5a80
Returns true (ignored by the only caller): LTCG keeps the return value, and its EAX preference is what
puts the constant 1 in EAX and the zero in EDX (esc17).

## 0x001B5B60 CRaceClock::ApplyRate

The frame clock's globals. (q33x) They were in game/gameobj.cpp, which sets them; both blocks have them here, between the data of cg1/fs and
cg1/online.
