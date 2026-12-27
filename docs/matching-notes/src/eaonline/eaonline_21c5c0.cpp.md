# Matching notes: src/eaonline/eaonline_21c5c0.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

(p4x) initialised: the zero data then stand in definition order, as in the game

## 0x0021C750 EaNetPoll

FUNCTION: 0x0021C750 _EaNetPoll (l2s 43 -> 0: the lock count is incremented in both arms of the owner test)

`g_EaPollLock.uCount++;`
counted in each arm: the merged tail is a block of its own (l2s)
