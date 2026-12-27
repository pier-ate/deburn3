# Matching notes: src/net/sessionreset.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

net/sessionreset: the game's source file of row 350 of config/xcu/header_profiles.csv. Part of resetmessages.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x000FBF50 CNetSession::ResetMessages

FUNCTION: 0x000fbf50
m7c 15 -> 0: messages 0 and 1 written out with a block border after message 0's first two stores. i7s 42 -> 15: the others
are reset in two loops that VC unrolls (2..9 and 10..19). Without the border no form of about 1,500 did better than 2
(all ten stores volatile): the constant stores of one long run are sorted by the scheduler, zeros first.

The first two messages are written out: the game writes both `dest` and both `stamp` fields after everything else.
m7c: the block border keeps the zero bytes of message 1 from moving in front of message 0's -1 stores (15 without it).
