# Matching notes: src/frontend/screens/tracksetup.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00078D90 COption::InitRange

TrackAvailable with CIdList::IsEnabled / Find and FindTrackIndex written out, as 0x78DD0 has them inlined
(esc251: decompdecomp's form).

## 0x00078DD0 CScreenView2A08::Func_78DD0

FUNCTION: 0x00078dd0 ?Func_78DD0@CScreenView2A08@@QAE_NH@Z
h15d 17 -> 0: both inlined name buffers are 13 bytes (15; one alone changes nothing), and each track loop has its own
counter (0). The older notes' "8 bytes that follow the convention" were the buffers' rounding.
(Older history: esc629: the unused frame dword comes from the
first (vehicle) do-while: without the loop the frame is the game's 0x28, and dropping only the `text` store (one register
less in the loop) also gives 0x28, while every text form (ternary, if/else, inline Txt helper, no i<0 arm) and a
two-dword CgsID copy keep 0x30: a spill home reserved under register pressure and never used, so the source differs in
what the loop keeps live (0 in ESI, 1 in EDX, 0x2CB in EDI across it), not in the loop body; esc582: 17, the unused dword is at
[esp+0xc] (frame +0); the CgsIDToString/PickRandomTrackA DIFF conv lines are probe noise (same bodies); no change
from a `mode` copy, an outer CgsID id, no screen local; text as a ternary / if-else 26, switch stores 100, v as an
if 78; replacing TrackListEnabled / IdListIndexOf / TrackIndexOf by calls keeps the 17 slot rows; permuter 600 s; esc251: 610 -> 17 with decompdecomp's body (TrackAvailableInl: CIdList::IsEnabled/Find and the variant search written out; FindTrackIndex as an inline j loop; region/t declared once for both loops; the text id as an if) and the driver escaping g_feFade.m_screen/55927F/timer/phase (41 without it). esc291: only the frame is left: the game's 0x28 frame (3 pushes) holds region at +0x0, t at +0x4 and the two 16-byte name buffers at +0x8/+0x18 (four inlined CgsIDToString buffers share them); ours is 0x30 with an unused dword at +0x0 (region +0x8, buffers +0xC/+0x1C, then 4 bytes of rounding): some 4-byte local keeps a slot it never uses; no change from region/t declaration order or placement (top, after i, for-scoped region), a `CgsID *pid` copy, `const CgsID &id` (187), no id local (142), for-scoped t (25). Older note: logic follows the disassembly; this arrives on the stack (the game has this=EBX direct, value=EAX, no `and esp`) so the whole frame and every home differ; tried: unrolled for vs do-while (rolled, 651 -> 615 diff lines), TrackAvailable forceinline helper)
esc669: 17, no change: the vehicle loop's counter shared with `region` or with `t` (one variable for both
loops), and `text` as one function-scope variable for both loops (alone or with either sharing): identical code.
f4d: 17 kept (58 variants). Two separate facts about the frame. (1) Slot ORDER: the game has region at +0 and t at
+4; ours has t at +4 and region at +8. With one block-scoped counter per track loop (`for (int t1 ..)` in the
region loop, `for (int t2 ..)` in the else arm, either or both) the two counters share one slot BEHIND region
(region +4, t +8), the game's relative order; scored 25 only because all rows then sit 4 higher, so the function-
scope `t` stays until (2) is solved. (2) The extra 8 bytes (dword at +0, 4 at the top): esc629's "0x28" variants (no
vehicle loop, no text store, no id copy) are NOT the game's frame: each also changes the convention to `this` on the
stack (`push ebx; mov ebx,[esp+0x30]`, ret 4), 4 pushes + 0x28. Every variant that keeps this=EBX has 0x30: text
before the copy, IsLocked written out, continue form, list-Add member helper (68), SId2 struct / memcpy / local
CgsID copy, `this` instead of `p`, no `screen` local, a `mode` copy, other constants at each store after the loop
(the 0 / 1 / 0x2CB register constants are not it), no region loop, no else arm, no switch, no variant search, the
driver passing a global like the game's caller 0x6C8B0. So the 8 bytes follow the register-`this` convention
itself, not a local of this body. Untested (needs flowviews.h + flow/twoplayer): the function as a non-member / static
member taking the view pointer.
Sets the screen up (this=EBX, value=EAX = the mode): lists the unlocked cars, one random track per
region (US, EU, AS) and the tracks of the chosen region, then builds the menu for the mode.

## 0x00079590 C_vt_003AC0F8::Func_79590

FUNCTION: 0x00079590 ?Func_79590@C_vt_003AC0F8@@
The `profile` local must come before `region`: IsTrackOpen never uses its `this`, so the game keeps only a dead
load and spill of g_profile in front of the random pick (h2l / h4l).
Left/right on the selected row of the event-setup screen (this on the stack, ret 4): changes the
row's value (wrapping), refreshes its item and, for the track row, rebuilds the track list.

## 0x00079BF0 PickRandomTrackA

`count = 0;`
the pick counter reuses count: two variables would swap its stack slot with i (esc46)

The region of a track id (CIdList::GetRegion 0x157630, first letter of its name) is TrackIdRegion in
assets/trackregion.h (esc167 replaced this TU's private copy).

## 0x00079DB0 PickRandomTrackAInRegion

`count = 0;`
the pick counter reuses count: two variables would swap its stack slot with i (esc46)
