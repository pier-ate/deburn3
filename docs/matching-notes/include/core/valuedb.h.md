# Matching notes: include/core/valuedb.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Drops the registration of a variable (the unregister functions are runs of this).
esc678: __forceinline. The game has no out-of-line copy; as plain `inline` the whole-program link called one
28 times from Func_14B600 0x14B600 (a harness MATCH, where it was expanded).
