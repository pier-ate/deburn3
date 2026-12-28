// c1x (Opus): the REAL src/ai/aiplanner.cpp in place of the stand-ins of ai/aiavoidance's road callees (OutsideFlags 0x174050, Point 0x174740,
// AILaneTotalWidth 0x1742F0, AILanePoint 0x175390, AILaneRight 0x174880, ClearAhead 0x173C60, GetRightVector, SegLength 0x1748D0, StepSeg 0x175250).
// With the stand-ins the row pointers that CheckCrashingTraffic 0x16EC70 hands to AIAddSweptBox 0x16D420 escaped; they do not in the
// whole-program link. 0x16EC70: 34 with the stand-ins, 179 with the real bodies and in the link. All MATCHes of the TU are kept.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../src/ai/aiplanner.cpp"
