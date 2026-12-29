// C_vt_003AB4D0 extra (c1x, Opus): the REAL tracktables.cpp: GetTrackMapMarks 0x1586F0, GetStartFlagAngle 0x158770, GetTrackPoint 0x158790. The old
// GetStartFlagAngle stand-in stored into a volatile, so the call could not move over the stores in front of SetText in UpdateEntryView 0xDB4E0:
// 89 with it, 159 with the real body and in the whole-program link (same instructions in both). No MATCH lost.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../../src/camera/tracktables.cpp"
