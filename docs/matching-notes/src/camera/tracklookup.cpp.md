# Matching notes: src/camera/tracklookup.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The file's own constants, in the game's order (row 420 of config/xcu/header_profiles.csv; q7x): twenty of each, for the crash events (two
per place) and what they give. No function of this file reads them; the readers are in the front end.

## 0x00158680 GetTrackNameId

FUNCTION: 0x00158680
The result is written through a pointer: LTCG then does not treat the call as pure (h17d: 0x81BB0 11 -> 0 in the link).

## 0x001586A0 GetTrackRegion

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
==== end of data ====
