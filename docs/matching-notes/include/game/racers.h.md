# Matching notes: include/game/racers.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x001942F0 (score.cpp; this=EDI, y=ESI, bool in AL; a leaf): whether this racer is ahead of y by split, split
fraction, then slot. A member, not a free (x, y) function: only the member form loads both racer pointers
before the slot byte as the game does (esc562); callers write x->RacerAhead(y) (esc564).

Distance covered since lapStart, or 0 if there is no lap start.
Always expanded (esc229): the game expands it everywhere (only 0x164200 calls the plain copy 0x194400).
In the whole-program link LTCG kept it out of line in hud/escapedistance, then hud/hudscore; that COMDAT was folded (ICF)
with GetLapProgress 0x194400, which then left its /ORDER place (0x194400/0x194430 masked-equal).
