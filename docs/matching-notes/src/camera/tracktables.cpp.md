# Matching notes: src/camera/tracktables.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The file's own constants, in the game's order (row 421 of config/xcu/header_profiles.csv; q7x): tables by track variant, 36 of each. The
functions of tracklookup.cpp read them too.

## 0x00158770 GetTrackValue

FUNCTION: 0x00158770
m33x: written through a pointer, as GetTrackNameId 0x158680: LTCG then does not treat the call as pure. Its only caller
0xDB4E0 159 -> 89 (the game calls it in front of the argument pushes, 0xDC059); same bytes here.
