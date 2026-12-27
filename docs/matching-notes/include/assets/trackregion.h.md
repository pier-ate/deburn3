# Matching notes: include/assets/trackregion.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Inline twins of the track-id helpers (esc165). The game has each of these twice: a plain function
(called from some sites) and a header inline expanded at others, so the expanded copies need their
own inline definitions (R6e). The region is the first letter of a track variant's name
("US_C1_V1", "EU_C2_V1", "AS_C1_V1"): 'U' 0, 'E' 1, 'A' 2, anything else 3 (ETrackRegion).

Write a chain step by step with named locals (`CgsID track = EventTrackOf(ev); int index =
TrackIndexOf(track); int region = TrackRegionAt(index);`) or through EventTrackRegion: nesting the
calls as arguments (`TrackRegionAt(TrackIndexOf(EventTrackOf(ev)))`) gives other registers and a
rematerialised buffer address (CountCourseEvents 0x157CE0: nested 73, named locals MATCH).
