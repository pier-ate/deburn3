# Matching notes: src/camera/camera_004.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The file's own constants, in the game's order (row 423 of config/xcu/header_profiles.csv; q7x): the twenty goals of the front end.

## 0x00158920 IsRegionAvailable

FUNCTION: 0x00158920
FindTrackIndex and GetTrackRegion (0x158640/0x1586A0) are expanded here: they were header inlines that
the game calls out of line elsewhere (inlining budget, esc9). The expanded copies are
TrackVariantRegion (assets/trackregion.h, esc167); GetEventTrack stays a call.
Whether any unlocked career event, or any unlocked bonus item, belongs to the region (by the
first letter of the track name, or the 7th letter of the item name).

`char *name = buf;`
h5f: a pointer local makes the call opaque to its callers (0x74C60 reloads after it)
