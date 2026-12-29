# Matching notes: src/net/sessionresults.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000FE520 CNetSession::ResetSlots

esc204: the four bytes at +0x14 are cleared through one byte pointer (an array in the
original, probably): that makes +0x16 the loop's anchor as in the game (member stores: 26).

## 0x000FE6F0 CNetSession::IsClockStable

FUNCTION: 0x000fe6f0
An `unsigned char` index stops the 4x unroll. i1n (36 -> 0): the sample test is an inline with three separate
`return false` exits, called as `return Helper(this)` after the owner's early return: its false block then stays
behind the first test. The same body in the function itself, or behind `IsGameOwner() ||`, sinks it to the end.
