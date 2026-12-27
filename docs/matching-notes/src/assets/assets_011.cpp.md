# Matching notes: src/assets/assets_011.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The file's own constants, in the game's order (row 418 of config/xcu/header_profiles.csv; q7x). Tables of the career events; the index is the
event's place in g_events. The long ones come from the XBE (tools/gentables.py).
The harness of the navigation screen brings tables of its own (C_vt_003AB4D0.d80e0.cpp: storage the compiler must not see through).

The paths of the marker on the satellite navigation screen lie around the next table (q31x: from core/gamedata.cpp).

`const CgsID *g_eventGroups[kNumEventGroups] = {`
0x003ED0F8 (q18x: .data, so the pointers are not const)

The bonus events, 0-terminated. The game folds g_bonusEvents[0] to immediates in IsBonusEvent (`mov esi,0x768040D4 / mov ecx,0x135D8070`), so
the table needs its initialiser here (esc682, g2).

## 0x00157CE0 CountCourseEvents

FUNCTION: 0x00157ce0
esc165: matched by EventTrackRegion (assets/trackregion.h: GetEventTrack, FindTrackIndex and
GetTrackRegion expanded, the chain through named locals) and the course in its own local (inside the
subscript, `g_courseEventCount[GetEventCourse(..)]++` keeps the element address in a register).
Counts the events on each course.

## 0x00158340 GetEventType

Placeholder: the profile's per-event result (signed bytes at +0x386; 3 = ?).
As C_vt_003AB4D0's ProfileEntryState (0xD80E0 MATCH): event -1 reads as 3.

## 0x00158400 GetRegionCourseStatus

FUNCTION: 0x00158400
esc376: MATCH (94 -> 23 -> 0). The won test is the int-returning EventResult with its own `event == -1`
guard (C_vt_003AB4D0's ProfileEntryState form, 0xD80E0): the game's `movsx eax,...; test eax,eax; jg` and,
through the extra profile weight, profile in EBP with best spilled. Written `!(r > 0)` (`r < 1` gives
`cmp eax,1; jge`; swapping the arms reorders the blocks: 110).
Progress over the events on one course: 0 none open, 1 open, 2 one can be won now,
3 a type-2 event is open, 4 all won (placeholder reading).

## 0x001585F0 GetEventTextId

`int g_courseEventCount[kNumCourses];`
0x0047A088 (q33x: from core/gamedata.cpp)
