# Matching notes: src/frontend/online/C_vt_003ABF84.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#define OWN_g_textBank`
(b6x) config/inobject_keep.txt

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
(q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.

---- C_vt_003AC084.cpp before the merge (tools/filemerge.py) ----
The online screens' shared per-frame update (0x8A730: this=EAX, the active player's input record
in EDI) and the title text box.

esc682 (esc568 wrapper; tools/hubscan.py depth-4 culprit of WStrFormat 0x1B2FF0's EBX, path Slot0 ->
UpdateOnlineScreen -> PollCountdown -> FormatTextNumber -> FormatInt). Wrappers at the three lower levels
(in C_vt_003ABF04) did not give EBX back; only this one at the aligned holder did.

## 0x00096B30 COnlineScreen3ABF84::Slot3

`((C_vt_003ABF04 *)this)->C_vt_003ABF04::Slot3(arg);`
0x8A2F0: a sibling's slot 3 (`this` unused; b4x: was ApplyIncrease, defined nowhere)

## 0x00096B60 CompareOnlineRows

The caption uses a cell of the board (q33x: until now two objects of their own, inside the two tables).

## 0x00096BA0 Func_96BA0

FUNCTION: 0x00096ba0 ?Func_96BA0@@YGXPAVCOnlineScreen3ABF84@@@Z (k2o 19 -> MATCH: the two layouts written out in both arms. History: i9o 42 -> 19:the totals flag read into a local before the four stores. Left: 0.0 in XMM0 before the stores, the flag in CL (ours AL), the colour's register over the row loop. i4o 253 -> 42, 215 = 215 instructions: a `draw` flag set by the cases and tested after the switch gives the shared clear block and the block layout; the template copy is BoardRowText's CopyRowRecord; `size` before `zero` in both panel arms; the colour read before the loop. Left: in the head the game's 0.0 register is live from before the 150.0 store (150/40/140/5 in XMM1), ours loads 5.0 first; zero / five locals, a cell setter and written-out loops tried. Older: w55c (313, unchanged; layout read): the game lays out dispatch, case 0's clear block, the loop latch, the post-loop panel arm A, THEN cases 1-6 (all jumping back into case 1's m_text store) and arm B; ours puts the latch after the cases. Case 0 and case 6's else-arm SHARE one clear block in the game (case 6 jumps to +0x1AE after its own m_text=0 store) and `i` is not constant-folded into it (`imul eax,edx,0x3C`); ours folds i=0 / i=6 into absolute addresses in each copy. tried: `int n = i` copies (copy-propagated, same), a static function for the clear (a call: 337; as __forceinline: 313 again); the template-record copy, hoisted constants, jump table and both panel arms follow the disassembly; differs in: the game keeps the loop increment/test right after case 0's clear block (others jump back to it) where ours puts it last, ebx is also hoisted with template+0x4C (game: only +0x38/+0x3C/+0x40/colour), the early m_49 test uses the zero register of the loop counter (cmp cl,dl), and the mid-function scheduling of the constants/m_49 loads; tried: copy orders (the listed one hoists the closest set), rec reference vs direct array expressions after the copy (direct is right), per-case text locals not tried)
Lays the board's seven text rows out (a copy of the template record per row, its text id by row, the
cell and step tables), then places the board's panel (two layouts, by the totals flag) and refreshes it.

Both layouts are written out in full: the compiler moves the equal stores above the test, behind the
shared 0.0 it has already loaded there (k2o: 19 -> 0).

i6o: the copy goes through its own references, the fields set afterwards through the full table path. One
reference for both let VC drop the template's m_10 / m_20 / text stores, which the game keeps.

esc600: IntToWStr written in an inline candidate. Func_96FE0 and Refresh 0x97520 realign (CVec2 locals) and
each called IntToWStr directly, which took its dst out of EAX for the whole program (sublink string_001 + this
TU: both calls must go through the helper; the game keeps EAX). Same rule as worldtime's RaceMsgDigits (esc598).

`value = -value;`
before the store: the game's `neg` fills the load-use gap (esc281)

## 0x00096FE0 Func_96FE0

FUNCTION: 0x00096fe0 ?Func_96FE0@@YGXHH@Z (i6o MATCH 389 -> 0: template copies in helpers with their own references, everything after them through the full table paths, the text copy as an inline, no pin on `column`; needs CFeTextRecord::operator= 0x75950 to be a COMDAT (the game keeps &rec in a stack slot over that call although it is in EAX all the time))
w55c: BoardNumber expanded per case 1/2/4, so VC cross-jumps the tail after jump-threading.
Lays out column `column` of the board for seven rows: the player's name (a prompt-styled cell), then
the numbers (kills, ..., score) as fit-to-cell text records. An unused entry gets the placeholder text
(row 0) or an empty record.

w55c: every field is read as g_onlineBoard[row].f (the game's `[edi+disp]` off one row offset); a hoisted
row reference / pointer local made the base a pointer register (492 -> 397 with the BoardNumber copies).

esc682 (esc568 wrapper; tools/hubscan.py depth-2 culprit of WStrFormat 0x1B2FF0's EBX): the aligned Refresh
called FormatWithText 0x2C080 directly.

## 0x00097520 COnlineScreen3ABF84::Refresh

m1l 9 -> 0: the source was right (it matched in the whole-program link); the driver's SetPromptText 0x5AA60 stand-in was not
(now harness/common/setprompttext_real.h). The forms listed below were tried against the wrong stand-in.
FUNCTION: 0x00097520 ?Refresh@COnlineScreen3ABF84@@QAEXXZ (MATCH, m1l. History: esc275: the prompt block is
C_vt_003AB550::BuildText's a10 arm (textpanel.h, same code, still 9; the link-only dead-arm callees are in
harness/.../C_vt_003ABF84.textpanel.cpp); tried esc275 (9 or worse): pos as two field stores, flags before
pivot (16), layer local (15), sprite through the member (9), pos before pivot (22), pivot/pos at the arm top
(62), nested pos scope (9), height local passed as a8 (9); esc252 15 -> 9 (ddc's form): the name and the pivot/pos/sprite statements each in their own block (only the two blocks together; the name block alone stays 15); left: the game pushes Alloc's root between the pos.x load and its store, ours after the store; `int root` before pos no change; esc122 tried (all 15 or worse): CONV_ALIGN_OBJ at the top / in either arm / at the end, COnlineName temporary for the name, name in a block, `rec.m_20.v = ..v`, CONV_ALIGN16_OBJ before centre, a CVec4 colour local (113-118); esc116 94 -> 15: the text record's m_40 is copied as a float (game movss) and the copy is written in the game's store order; left: the game leaves the frame's lowest 8 bytes (q+8) unused and puts centre/name at q+0x10 sharing pivot's slot (ours q+8), and pushes Alloc's root before the pos stores; tried esc116: name in its own scope, pivot/pos declared first (69), centre at arm/function top (78), root before/between pivot and pos (15), pos after the widget flags (22), a dead CVec2 local (15); earlier: pointer loops with int-cast compares, int-typed copies of +0x10..+0x1C, if/else for the m_49 search; esc325: pos.x read from the .rdata pool object g_k396EB0 (the game's 320 is 0x396EB0): 9, same)
w54a: pos/pivot as expression temporaries (a forceinline wrapper taking `const CVec2 &`, called with
CVec2(320, 340) / CVec2(0.5, 0.5)): 9, same rows (the push of Alloc's root stays one slot late).
f38u: a TU-local copy of BuildText's prompt arm gives the same 9, also with the flags through a nested inline,
root read first, pos / pivot through a SetVec2(CVec2 &, x, y) inline, a `layer` local after root, root read
in the caller above the vectors; worse: flags in the caller 16, layer local first 15, root inline in the
Alloc call or passed from the caller 28, the vectors inside the helper 16 / after the Alloc 56.
Lays the sorted table out: the local player's row is shown first, and with the totals flag the
caption gets the sum of the first two scores, otherwise the first two players' names.

esc275: the game's code is BuildText's prompt-text arm (mode false, a10 set), as the other
online screens expand it; a8/a9 are unused on that arm.

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

(q33x: the leaderboard's cells and rows, from core/zerodata.cpp, screens_026.cpp, C_vt_003ABF04.cpp and C_vt_003ABEA4.cpp. g_fe_4682E8 was a
second name for the inside of g_fe_467A28.)
