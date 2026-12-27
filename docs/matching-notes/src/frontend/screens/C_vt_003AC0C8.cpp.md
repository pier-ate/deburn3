# Matching notes: src/frontend/screens/C_vt_003AC0C8.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00085170 C_vt_003AC0C8::Activate

FUNCTION: 0x00085170 ?Activate@C_vt_003AC0C8@@ (w20d 15 -> 4 -> MATCH: it returns bool (the game's `mov al,1`); the body is in the shape of the matched twin 0x85440 (screens_023.cpp): the count through its own `unsigned short *`, a local `items` pointer, `&view->m_list` at the Setup call: that moves both Setup pointer LEAs late as the game has them; earlier tried (no effect): list/items locals taken early, direct this->m_cursor stores, view->m_list stores)
Becomes the current screen, fills in the four rows, lays the list out and opens the fader.
