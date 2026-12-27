# Matching notes: src/eaonline/lobbylist.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0021BEC0 LobbyListGrow

FUNCTION: 0x0021BEC0 _LobbyListGrow (static: plain /O2 passes the list in EBX, ea3e; iGrowA clamped to 1, then the
common clamp to 2: the game's `cmp a,1; jl set2` is the threaded constant; the node loop indexes pBlock[iAdded])

## 0x0021BFC0 LobbyListCompare

FUNCTION: 0x0021BFC0 _LobbyListCompare (ea18e: the two record pointers are read into locals first; found by the
permuter)

## 0x0021C200 LobbyListRemove

The entries in the list, shown or not. In the game's image this is 0x1B35F0, one body for some thirty getters of a
field at +0x18: the linker folded this copy (/OPT:ICF) into the first one, which is the game's own (p4x; no FUNCTION
line, the address belongs to src/cg1/fs/filedevice.cpp). tools/ealink.py shows the fold.
