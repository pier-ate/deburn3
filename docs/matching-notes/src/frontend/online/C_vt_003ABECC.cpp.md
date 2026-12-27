# Matching notes: src/frontend/online/C_vt_003ABECC.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000995F0 OpenOnlineScreen995F0

FUNCTION: 0x000995f0 ?OpenOnlineScreen995F0@@YG_NPAX0_N@Z
i2o 292 -> MATCH: `break` (not `return true`) after the two pick tails and the last Func_9BF20 call, the region search as a
plain for loop with the hit inside, both ids built from their two dwords, the screen globals stored through references.
Opens the online game-setup screen for the lobby game record `request` (EAX); `screen` and `flag` are on the
stack (ret 8). flag: host / join caption and result code. Returns true.

SetCurrentScreen (frontend/screenmgr.h) written out: the title buffer is taken between its two halves, and the
four stores go through references, which keeps them in this order in front of the title store (i2o).

## 0x00099E20 COnlineScreen3ABECC::Func_99E20

FUNCTION: 0x00099e20 ?Func_99E20@COnlineScreen3ABECC@@
The pair copy goes through a COptionPair ev local + COptionSink *sink local; the timer store in the
accept tail through a float* local (esc138).
Option list input (the other modes): like 0x99B90, but the accept stores a second pair table and the
event track of the picked entry; left/right open the picker 0x9A8D0.

OnlineScreenAccept written out, the timer stored through a pointer local: that keeps
the g_feFadeDuration load below OrMid's byte store (esc138).

## 0x0009A0D0 COnlineScreen3ABECC::Func_9A0D0

Whether item `mode` of a menu body is flagged disabled (inlined at each use).
esc153: the game passes 0x405300 as the panel anchor (ESI) and 0x405308 as its size (ECX), box height =
size.x - 16 (the same pair as 0x98BC0's 0x405180/0x405188).

`extern CVec2 g_fe_4A2F90;`
0x004A2F90 (0, 0) the panel pivot (esc153: not 0x4A3000)

The same test with the table (and the mode) in locals: only the base / index order of the last load differs
(i2o, Func_9B530 4 -> MATCH).

esc575: Func_9A3A0 and Func_9A8D0 sit under aligned callers; their direct g_sfx calls carried the aligned context
down to FindSound 0x1C9E50 (EBX param lost in the whole-program link; ltcgfull sublink audioengine + C_vt_003AD188 +
C_vt_003ABECC). A call written in a forceinline helper carries none (esc500).

esc602: the CVec2 temporary in a call-free inline helper (R11). Written in Func_9A3A0/Func_9A8D0's bodies it made
them aligned-class callers of Func_D5DA0, and AddHint 0xD3F30 / Func_D45E0 0xD45E0 lost their EBX `this` for the
whole program (keep-ddmin round 4 named this object; sublink with the helper: both EBX = game). Same as
OnlineEnterWait's WaitTextBoxOffset (C_vt_003ABE34).

## 0x0009A3A0 COnlineScreen3ABECC::Func_9A3A0

FUNCTION: 0x0009a3a0 ?Func_9A3A0@COnlineScreen3ABECC@@
The `profile` local comes before `region`, as in 0x79590: IsTrackOpen never uses its `this`, so only a dead load and
spill of g_profile is left of it (h2l / h4l).
Left/right on one option column of page 1 (the column picked by m_list.pos, seven of them): steps the
value with wrap-around, redraws the item and, on the first two columns, rebuilds the dependent track
list, then shows the matching description text box and the select/disabled hint.

ShowTextPanel (frontend/textpanel.h) written out: the header inline is declined here (esc153: called
out of line, 186 vs 223 instructions).
esc153: the texture is read twice (ShowTextPanel's root for the panel, BuildText's for the box): the
copy `mov ebx,ecx` keeps the panel's in EBX and the text takes EDI.

## 0x0009A8D0 COnlineScreen3ABECC::Func_9A8D0

FUNCTION: 0x0009a8d0 ?Func_9A8D0@COnlineScreen3ABECC@@
(esc153: MATCH from the written-out ShowTextPanel reading the texture twice (root for the panel, then BuildText's
own read for the box: `mov ecx,[tex]; mov ebx,ecx`), SetupTextBox through the m_30 member, the anchor/size
statics swapped to the game's 0x405300 anchor / 0x405308 size, pivot 0x4A2F90, and case 2 taking sel first)
Left/right on one option column (the page picked by m_list.pos): steps the value with wrap-around,
redraws the item and (on the first column) re-rolls the dependent pair, then shows the matching
description text box and the select/disabled hint.

ShowTextPanel (frontend/textpanel.h) written out: the header inline is declined here (esc153: called
out of line, 186 vs 223 instructions).

## 0x0009AC40 PickRandomTrackB

The region of a track id (CIdList::GetRegion 0x157630, first letter of its name) is TrackIdRegion in
assets/trackregion.h (esc167 replaced this TU's private copy).

## 0x0009AFE0 COnlineScreen3ABECC::Func_9AFE0

FUNCTION: 0x0009afe0 ?Func_9AFE0@COnlineScreen3ABECC@@
i2o 76 -> MATCH: the row and body 0 are read through one base (m_list / p + 8) and written through another (header /
body), so VC neither drops the unchanged row's store nor forwards the stored style; SetItemEnabled once per arm.
Rebuilds the five-column option menu of the track page (mode 0 of the first column): the region list
(one entry per region that has an open track, at +0xFC / +0x10C, count +0x11C), the header and the five
bodies, then redraws the item values and sets the hint. Called from 0x995F0, 0x9A8D0 and 0x9AA39.

## 0x0009B530 COnlineScreen3ABECC::Func_9B530

FUNCTION: 0x0009b530 ?Func_9B530@COnlineScreen3ABECC@@
i2o 131 -> MATCH: the ID search and the open test through the inlined list helpers (the zero then takes ESI and the
loops re-read count), row 0 written through `p + 8` and read back through `body` (no forwarding of its style), the column
count stored in both arms of the clamp (keeps 7 in ECX), SetItemEnabled once per arm.
Rebuilds the seven-column option menu of the track page (region list as in 0x9AFE0, then the header and
the seven bodies, the item values and the hint). Called from 0x995F0, 0x9A3A0 and 0x9A8D0.

## 0x0009BBA0 COnlineScreen3ABECC::Func_9BBA0

FUNCTION: 0x0009bba0 ?Func_9BBA0@COnlineScreen3ABECC@@
i2o 121 -> MATCH: the bodies as in 0x9AFE0, the column count stored in both arms of the row clamp (that third use
keeps the 4 in ECX), the vehicle id copied as one CgsID.
Rebuilds the four-column option menu of the vehicle page (modes 2-4): the unlocked-vehicle table, the
header and the four bodies, then redraws the item values and sets the hint for the current mode.

## 0x0009BF20 Func_9BF20

m4p (2): id compare helpers, equal arms and loop heads, 19 forms, 2-45.
m10l (2): the id copied out with memcpy, whole or by halves 2; compared as two ints 45; operands swapped 44; 8 forms.
m17s (14 forms, 2 holds): dead sums and compares of the id, the id through equal arms 2; volatile halves 46-94.
FUNCTION: 0x0009bf20 ?Func_9BF20@@YGXPAVCOnlineScreen3ABECC@@_K@Z (MATCH m50x 2 -> 0, 30 builds: a volatile read of the id's low half in the region loop, see there. The rest is history. i2o 214 -> 2: every search through the inlined list helpers, bottom-tested track loop, bool table. Left: before the last loop the game loads id's low half (EBX) first, ours the high half (EDI); 100 compare / helper forms neutral. Before that, w34b:the game's tail is CIdList::IsEnabled expanded (`return enabled[i] != 0` in the find loop, `return true` when absent: setne al / test al,al / je, no `idx < 0` test); writing it that way (forceinline helper or a bool flag) gives the tail's shape but moves the zero into EBX and the track loop's i/count into registers: 214 -> 258, reverted; `list[i]` instead of the walked pointer in the first loop 233. Older: esc424: the harness's conv DIFF on CgsIDToString 0x1AECC0 (ours regs[edx ebx edi]) is a false positive: our real body reads EDX/EBX after __aulldvrm, which returns the remainder in EBX:ECX; not a stand-in lever. In the track loop the game loads tid (esi/ebx) before the count and does not pad the inner find loop's head (ours: count first, `jmp` over a pad into the loop). Older: path-2 loop: the game loads count first and computes the pair pointer after the id loads, and the track loop's count reload / loop entry differ (ours hoists the count load and jumps into the find loop); tried: pointer walks, CgsID compare, hoisted tid/i, guard+do-while (worse))
m13l (2, unchanged): left is the load of id's high half two rows early. Copies of id by halves / memcpy, inline compare
helpers, const references, nested equal arms 2; a volatile low half swaps EBX / EDI (6), a shifted key 63.
w55b (214 unchanged; its score is mostly branch-offset rows): `g_game.trackList.Find(tid) < 0` for the find loop
calls CIdList::Find out of line (331, the game expands the loop); the head difference of the track loop is that
ours keeps i/count in registers across the back edge (jumps into the loop after the reloads) where the game
reloads both from [esp+0x2c] / [0x4d3004] at the loop head.
Selects the screen's entries for one track id: in modes 0/1 the region slot (m_6e8) that matches the track's
region, then rebuilds the list of listed, open tracks of that region (pairs at +0x120, text ids at +0x1c0,
count at +0x210) and re-selects the entry holding `id`; in the other modes it only finds `id` in the pair table
at +0x218 (count +0x6e0). Callers 0x99a0e, 0x99acd (OpenOnlineScreen995F0), ret 0xc.

m50x: only needed for the match: the id's low half read from memory in every round. The last part of the function then loads that half
for itself and only the high half is split off this loop's value, which puts the low half first in front of the last loop.

The game's loop is bottom-tested with both the index and the count reloaded at its head (i2o: a `for` keeps them
in registers across the back edge).

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
