# Matching notes: src/frontend/widgets/crashtally.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#include "core/assign.h"`
AssignRef (esc631/esc636)

the parent store comes first in the game, right after `add eax,8` (as [n+0x48]); a named slot gives that
(esc612: 23 -> 6; the block-relative store (esc254) went before the add, a plain n->parent after pos.y)

matching (esc636, the esc631/esc633 dead-tuple lever): the discarded reference result of AssignRef is still a
tuple when the block is scheduled; it raises this 0.0f store's height, so the `xorps` that makes the zero is
scheduled before Open's 320.0 load as in the game (6 -> MATCH; same on any of the later size/colour stores,
none on pos.x or the parent store)

The CVec2 is an expression temporary, not a named local (f38x): a named 8-aligned local makes Open a function
its aligned caller (C_vt_003AC0A4::Slot0 0x72CC0) aligns for, so in the whole-program link Open lost its own
`and esp,-8` and gave CFeTallyObj::Init 0xB79A0 an aligned entry too; a temporary is aligned on the frame but
asks nothing of the callers (the game realigns in both).

`list->used = block->next ? block->next : 0;`
i4w: the null test sets the ECX / EDX order of the push

## 0x000B5770 C_vt_003AB488::Open

FUNCTION: 0x000b5770 ?Open@C_vt_003AB488@@QAE_NXZ
esc636 6 -> MATCH: AssignRef on FeAddChildInline's pos.y zero store moves the xorps above the 320.0 load.
f38x whole-program MATCH (was 114 in the link: no `and esp,-8`, locals off EBP): FeSetPos / FeSetSize build
their CVec2 as a temporary (see there), and CFeTallyObj::Init 0xB79A0 does the same; relink f38x_final +2, 0 lost.
History (esc612 23 -> 6: FeAddChildInline's parent store
through a named slot (`CGt2dFrame **par = &n->parent; *par = parent;` before the pos stores) lands right after
`add eax,8` like the game's; left: the 320.0 load is hoisted above the xorps (game: after it); FeSetPos through a
CVec2 pointer 80. Earlier: best 23 (esc254 from ddc, was 92): the index texture loop, the row clear indexed from +0xC4/+0xCC reusing `layer` as the inner counter, m_layer read after the flag stores, n0 reused for the third node, and the inlined AddChild's parent store through the block (+0x50) fixed the frame and loops; left only scheduling: the parent store lands before `add eax,8` (game: right after, as [n+0x48]; a typed/n-based store goes after pos.x/y, 30) and the 320.0 load order; tried before: inline AddChild with block local, early-return FeTakeBlock, pointer-walk texture loops, cc[row-2] pointer-IV row clear; esc304: n->parent first through n (30: lands after pos.y like the out-of-line AddChild 0x1C1530), block store after pos.y (59: n gets its own register); score 23)
Builds the tally widget: the tally sub-object, three nodes (root at (320,170) scaled 0.8 and two
markers at (35,344) and (565,344)), the eight HUD_crash_* textures, and clears the sprite rows.

`FeSetPos(n0, krTallyX, 170.0f);`
literal: the value's address is the pool's (q24x)

## 0x000B5A40 C_vt_003AB488::Slot0

FUNCTION: 0x000b5a40
The `push ebp; and esp,-8; push ecx` frame: a deleted CVec2 (CONV_ALIGN_OBJ) in a virtual that calls the
aligned-entry 0xB7E60 (esc34).
Slot 0: update the tally and advance the clock of every row sprite.

## 0x000B5AE0 C_vt_003AB488::Release

FUNCTION: 0x000b5ae0 ?Release@C_vt_003AB488@@UAEXXZ (i4w 11 -> MATCH: the null test in FeFreeNodeInline's unlink, `nodes++, row++`. Older: only register choice: game keeps the heap pointer chain in ECX/EDX swapped in the node unlink and in the row sprites' [layers + layer*16 + 4] address (ecx=layer<<4, edx=layers); structure, `sub eax,8` header step and the loop all match; tried: FreeBlockAt/FreeInline/(int)mem-8 row helpers, block-before-list order, integer SIB arithmetic, sv48_10: FreeRows' matched FreeBlockAt row form (same 11), freeList head local (same), list-before-block in the node free (31), indexed node read (29), row pointer local (42); suspect: whole-function ECX/EDX colouring tie, not a source shape; best score 11)
Widget slot 1: frees the root node, the two marker nodes, both rows of sprites and the tally.
esc326 class: register tie (ECX/EDX swapped across the list unlinks, one SIB order); skip class.
w20c (still 11): twin 0xB69E0 FreeRows is already ported (sv48_10); the two diff blocks are the same list->heap
ECX/EDX tie as 0xC3620 plus the row address's ecx/edx and the loop counter's ecx/edx: one colouring decision.

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

Type 8's prompt. l2x: a helper of its own, so its text is read before its parent as in the game (39 -> 36).

Types 19 and 20: the points total in the centre row. l2x: expanded in both cases, not shared after the switch (36 -> 1): VC
joins the two copies, but only after they have advanced the EAX / ECX / EDX rotation.

## 0x000B5D80 TallyStartRow

FUNCTION: 0x000b5d80 ?TallyStartRow@@
l2x 39 -> MATCH: the two helpers above, and cases 5 and 17 share `textL` (the slot case 17 reads unset). History:
k2x 59 -> 39: case 17's mode has no first value (945 insns as the game); k1x 175 -> 59: case 6's counter is a struct
member, see there; the notes on `imul i,0x27E0` below are answered by that.
i4x 191 -> 175 (case 6's idx set first, replaced under the flag); before: score 279 (w51h: the whole remaining diff is case 6 and what follows it (945 vs 944 insns, so every later jump / jump-table operand is shifted by 2: ~78 of the rows are only that); the cause is the game's EBX zero register, created before the loop (`xor ebx,ebx; xor esi,esi`, then `cmp esi,ebx`, `cmp ecx,ebx`, and after the loop `cmp eax,ebx`, `mov [edi+0x50],ebx`): with EBX taken, ESI = i has no free partner for a pointer IV, hence the `imul i,0x27E0`; ours has no zero register until after the loop (`test`, then `xor edx,edx`) and so strength-reduces; nothing in the source (index, accessor, row reference) changes that, see ltcg-matching esc50/esc192 on when a zero register exists); (f26a, was 340: FeTallySetMode declared (t, parent, text, ..): the game evaluates the text before the layer at all 9 sites), was 1525 before esc255's port of ddc's body (the 0x3B1684 pivot load in ShowPrompt, the case 4 `add edi,0x20` anim pointer, faithful sfx bodies + an aligned provider chain in the harness): entry convention, frame, case layout and the shared 19/20 tail follow the game; left: case 6 strength-reduces racerPool[i] into a pointer IV (game keeps `imul` and EBX=0 as a zero register; f26a: for-loop, an inline accessor, explicit `i * 0x27e0`, a copied index are all neutral), case 17 homes mode in EBX/text in [ebp+8] (game the reverse: mode stays in extra's home [ebp+8], text in EBX and read from [ebp-0x10] on the unset path; f26a: writing `extra` in place 406, a function-level text shared with case 5 / 18 neutral, mode declared at the top 411, mode before text neutral, a default arm 289), the register copies `mov ecx,esi; mov eax,ebx` at the last FeTallySetMode site are swapped ((parent, .., t) 371 and (parent, t, text) 314 do not fix it), register-allocation ties in cases 4, 9-11, 13)
i3x 279 -> 191: case 17's mode exposed (CONV_EXPOSE), case 18 with one text variable. Left: case 6's
`imul i,0x27E0` (~100 rows with the shifted jumps). ~75 more loop forms tried (goto, while, break, unsigned, enum,
index copies, two increments, __int64 / struct / pointer copies, folded arithmetic): all are strength-reduced. An
index VC cannot reduce proves the cause: with `racerPool[i & 1]` the whole case follows the game but for the extra
`and eax,1` and the function scores 92; not used, the game has no `and`.
Starts a tally row of type `type` on the tally widget w: stamps the row clock (+0xD4 time, +0xD8 duration)
and then, per type, sets the prompt text and sprites of the tally (FeTallySetMode / Rebuild / RebuildPair)
and plays the cue. arg and extra are the two counts/modes the caller (0x72FE0) reads from its row queue.
Declared (type, w, arg, extra): see frontend/crashtally.h. Case 17's default arm passes an unset text
(the game reads an uninitialised local, [ebp-0x10]).

matching (k1x 175 -> 59): the player counter is the second member of a pair. VC does not strength-reduce an
index built from a struct member (at an offset other than 0), so racerPool[i] stays `imul i,0x27E0`.

`int mode;`
k2x: unset for other awards too (59 -> 39): it lives in extra's stack

`const wchar_t *text;`
i3x: one variable for all three arms (ESI), no buffer local

## 0x000B6BB0 FeTallyAwardRows

FUNCTION: 0x000b6bb0
(esc123: matched by fixing the callee 0xB6D00's body, which now takes this=ECX, first=AL.)
Adds a tally row for each non-zero mode (A to the first column, B to the second, both with the
points step of mode A), plays the row cue and then the cue for each mode (4..7).

Calls Setup from a frame with no aligned object (keeps Setup's this=EAX register entry, esc44).

## 0x000B6D00 C_vt_003AB488::AddTallyRow

FUNCTION: 0x000b6d00
(esc123: this=ECX/first=AL once `this` is last used by the slot address, after the layer read:
layer local after parent, slot after the CVec2s (48 -> 12); col before sign in each arm (-> MATCH).
The convention fix also matches the caller 0xB6BB0.)
Adds a row sprite to the first or second tally column (the column's counter steps up).

## 0x000B6E70 C_vt_003AB488::AddPoints

`CVec2 pivot(g_k3B1684, 0.0f);`
the game loads its 0.5 from 0x3B1684 (esc255 from ddc)
