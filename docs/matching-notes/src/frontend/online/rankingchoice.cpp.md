# Matching notes: src/frontend/online/rankingchoice.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000B2860 COnlineScreen3ABE84::Func_B2860

FUNCTION: 0x000b2860 ?Func_B2860@COnlineScreen3ABE84@@QAEXXZ
(esc253, from ddc: CgsID copies, the stored +0x10 id passed to GetEventTrack, timer locals, the +0x14 store
through a pointer copy, and the two back paths written differently so they are not tail-merged.)
Slot 0's case 0: the options menu's input. Accept on an enabled column 1/2 stores the chosen value
(columns 1 and 2 index the tables at +0x80 and +0x178) and leaves the screen (phase 3, confirm
jingle); back / MenuPressed10 leave with phase 4 and the back jingle; up/down move the highlighted
column and refresh the description widget's flag; left/right change the column's value (0xB2B90).
