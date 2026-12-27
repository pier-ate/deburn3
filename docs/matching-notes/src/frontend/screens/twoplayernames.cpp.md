# Matching notes: src/frontend/screens/twoplayernames.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

---- screens_013.cpp until q2x (tools/filemerge.py) ----

## 0x0007A4F0 NameEntryActivate

FUNCTION: 0x0007a4f0 ?NameEntryActivate@@YG_NPAX@Z
esc168: the header is written through a pointer made from the raw screen pointer plus 0x48 (the look-alike
ShowMenu functions' `header = (SMenuHeader *)(p + 0x18)` form). Through view->header the compiler proves the
two word stores can't alias view->name[0] and hoists that load above them (6 operands); through `&view->header`
as a local it changes more (31).
Makes the name entry screen (g_screenMgr+0x3194) the current one: allocates the two name
buffers, fills them with the first two player names and sets up the three-body menu.
