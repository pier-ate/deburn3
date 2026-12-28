# Matching notes: src/assets/vehiclelist.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

---- assets_006.cpp before the merge (tools/filemerge.py) ----
Five sub-tables carved out of one vehicle data block (0x157190, called on owner+0x220 at
0x12EB61). Placeholder names.

## 0x00157300 GetVehicleClass

b3x: 0x157321..0x157425 call 0x244BB1 = _strnicmp (the harness masks it; strncmp is 0x2439B0)

## 0x001575A0 CIdList::IsEnabled

---- assets_007.cpp before the merge (tools/filemerge.py) ----
FUNCTION: 0x001575a0
IDs that are not in the list count as enabled.

## 0x00157680 CheckVehicleDb

---- assets_008.cpp before the merge (tools/filemerge.py) ----
FUNCTION: 0x00157680
Start-up consistency check of the player-vehicle group (group 1). The results only fed
asserts, which are compiled out of the retail build; the loops remain.

## 0x00157720 FindVehicleIndex

FUNCTION: 0x00157720
A plain function in the game, not the out-of-line copy of an inline: its callers know which
registers it leaves alone (0xE1CA0 keeps XMM0 across the call; f40a). The two lookups that
expand the search use VehicleIdIndex (assets/progressiondata.h). The loop is written out here:
`return VehicleIdIndex(id)` is expanded only in a small harness program, the whole-program link
calls it (inliner budget).

## 0x00157850 FindVehicleClass

(q22x) assets_009.cpp before the merge: it reads g_vehicleIds, which this file owns (row 416).
FUNCTION: 0x00157850

---- assets_010.cpp before the merge (tools/filemerge.py) ----
0x0039D870: the vehicle ids by save/unlock slot. Defined nowhere before esc682, so every reader was
unresolved in the whole-program link. The values come from the XBE through tools/gentables.py.

The rest of the file's own constants, in the game's order (row 416 of config/xcu/header_profiles.csv; q7x).

(q33x) Two objects of the vehicle picker (read in satnav.cpp only) that the game has among this file's constants.

m56x: the three helpers below name the buffer through a pointer, as IsRegionAvailable 0x158920 does (h5f). It makes no code, but for the callers
LTCG then counts these functions as possible writers of any memory: 0xD8530 reads its region again after IsOnCourse, and 0x1E5C0's
`flag` is a value of its own in front of 0x1E3D0, which reaches IsInRegion (whole-program link: 158 and 8 with a plain array).

## 0x00157940 IsInRegion

FUNCTION: 0x00157940
Other modules call this copy (entry=EAX); GetCourseStatus below expands IsInRegionB, its twin
with each case as an `if` (esc331: the game branches straight to the loop's continue).
Returns char, not bool: a bool return zero-extends (xor eax,eax before sete) here.

## 0x00157A60 GetCourse

Placeholder: the profile's per-entry completion counts (signed bytes at +0x3CF).
The int-returning form with its own guard, as assets/events's EventResult (esc376).

## 0x00157B40 GetCourseStatus

FUNCTION: 0x00157b40 GetCourseStatus
g9: MATCH (37 -> 0) with three changes that only work together: the int-returning CompletedCount with its own
guard (esc376, as assets/events's EventResult: the game's `movsx eax,..; test eax,eax; jg`), the sibling
GetRegionCourseStatus's parameter order (region, course, profile) (alone it changed nothing, with the accessor
profile takes EBX and region is reloaded from its slot every iteration), and IsInRegionB's cases written
AS, EU, US (the game's `cmp 'A'; je; jmp`: in US, EU, AS order the AS test jumps into the US case's jne).
Earlier note (formerly not matching: the original keeps profile in EBX (caller sets ebx; not a declared register param) and region/course on the stack ([+4],[+8]); ours homes region in EBX and the inlined IsInRegion bool tail-merges into sete/test where the game branches on the switch. tried: CONV_STACK on region / course / both (both and region-only 100, course-only 77 = kept), a named region copy and a profile copy (77 each), nested IsInRegion guard (77); esc265: every test as its own nested if (ddc's shape), no CONV_STACK, Func_1E2B0's result in a local: 77 -> 40 (ddc's 36 tests `status != 2` before the Func_1E2B0 result: not the game's logic, which sets 2 whenever 0x1E2B0 is true (0x157BE7), not ported); an int local for the +0x3CF byte (for the game's movsx) also 40, reverted; suspect: the switch in IsInRegion is branch-tested in the game but tail-merged here; best score 40. esc331: the IsInRegionB twin (each case an `if ... return true; break;`) branches like the game: 40 -> 37 (the shared IsInRegion body in that form breaks the out-of-line 0x157940: 39). Left: register-param choice only: LTCG gives region EBX (ours) where the game gives profile EBX and reloads region from [esp+0x2c] each iteration; declaration order (region, course, profile) with the driver updated 37 (no effect = body cause, esc224), CONV_STACK region+course 62 (region still cached in EBX), int local for the +0x3CF byte 37. Class: param-register tie. f9c (37 holds, no source form tried): the conv line reports SAME (regs[ebx]) but EBX is profile in the game and region in ours; the game's `movsx eax, byte [esi+ebx+0x3cf]; test eax,eax; jg` (ours `mov cl; test cl,cl`) says the completed byte is used as an int. tools/variants.py cannot build this TU (the scratch copy does not find the relative `vehicleids.inc` include))
Status of a course over the entries that run on it: 0 none, 1 some open, 2 one complete,
4 all done (placeholder reading).
