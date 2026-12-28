# Matching notes: src/frontend/screens/scoreboard.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#define OWN_g_textBank`
(b6x) config/inobject_keep.txt

g_feBoardCells 0x00467760 (SFeStep[9][5], the board's cell callbacks): frontend/online/boardinput.h
(esc491: was `SCellCb g_feBoardCells[]` here, a third mangling in the full link).
The board's cell texts, 9 rows x 5 cells x 35 characters; row 0 is the header row. f40b: the score cell's
text 0x467AB4 is g_feBoardTexts[0][2] (it had its own extern name: two objects for one in the full link).

The results board's per-row cell tables: five cells of {draw, text size, record} per row in g_feBoardCells
(boardinput.h), their text buffers (35 characters) in g_feBoardTexts and the records at 0x56C850.
Row 0 is the header row in all three, so board row r uses row r + 1. f40b: Slot2 0x755E0 used to index
row-1 views at 0x46779C / 0x467B86 with `n - 1`; with the real 9-row tables indexed `[n]` the three
loop walkers are created in the game's order (4 -> MATCH), and the two extra names for the grids are gone.

operator= of CFeTextRecord, inlined here (the game calls it out of line elsewhere).
Slot2 copies +0x10/+0x18/+0x30 as CVec2 pairs (dword moves) and +0x40 as a float (movss), so the
pairs are copied through CVec2 views here (esc251, decompdecomp's form).

esc600: IntToWStr written in an inline candidate. The aligned Slot2 0x755E0 called it directly, which took its dst
out of EAX for the whole program (sublink string/wstring + this TU; the game keeps EAX). Same rule as worldtime's
RaceMsgDigits (esc598); harness scores unchanged.

## 0x000755E0 C_vt_003ABFC4::Slot2

FUNCTION: 0x000755e0 ?Slot2@C_vt_003ABFC4@@UAEXH@Z
f40b 31 -> MATCH in two steps. (1) 31 -> 4, harness: the driver's opaque IntToWStr stand-in replaced by the real
body as an `extern inline` COMDAT (as wstring.cpp defines it, esc514): the score is loaded into EAX and copied
to ECX after the separator push, as in the whole-program link. The same body as a plain (non-inline) function
scored 136. (2) 4 -> MATCH, source: the cell and text tables are the 9-row grids g_feBoardCells / g_feBoardTexts
indexed `[n]` like the records, not row-1 views indexed `[n - 1]`; that is what orders the three loop walkers'
pre-header loads (cells, texts, records). esc251: CResultEntry view, the template's m_text set before the copy,
CVec2 size stored as a pair; Slot2 pinned (vtable slot), _snprintf in a .nogl.cpp.
Adds a row to the results board, re-sorts it and rebuilds the first and third cell of every
row (name or "Pending", and the score or the "no score" text) with the board's text styles.

## 0x00075950 __declspec

FUNCTION: 0x00075950 ??4CFeTextRecord@@
The three callers (0x759F0 here, 0x96FE0, 0xCF5F9) all call it. A COMDAT in the game (i6o: 0x96FE0 keeps no register
over the call although this leaf leaves EAX alone), so it is inline there with every expansion refused.

## 0x000759B0 CompareResultEntries

esc682 (esc568 wrappers; tools/hubscan.py depth-2 culprit of WStrFormat 0x1B2FF0's EBX): LayoutResultCells
called FormatInt 0x589E0 and FormatWithText 0x2C080 directly.

## 0x000759F0 LayoutResultCells

FUNCTION: 0x000759f0 (m13w 27 -> MATCH, 35 forms: the count stored in each arm, the session's table read before the score is stored, the score
read back volatile in equal arms on `(int)mode > 0`; m15w: the link's 21 came from 0x56D890 as a global of its own; it is
g_feBoardRecordTemplate.m_40, an object whose address is taken). Older: m3c 27 unchanged, 35 forms: the first score taken in equal arms on `screen` gives all 194 instructions with ESI / EDI
swapped (35). The link's 41 is the same rows, plus the place of one cell store / constant load pair and the scratch rotation going on for
one more call: not a separate source problem. m1c 43 -> 27, ~105 forms: the score's first store volatile in place of CONV_EXPOSE(score), the name's
format read in the call. Left: the count in EAX (game ECX, one step of the scratch rotation from there to the first score call)
and `cmp [slot],eax` for the game's load + `cmp ecx,eax`. That compare matches with `int limit = SessionInt(..)` first and `first`
read volatile from the score in both arms of an if (194 of 194 instructions, no missing one), but mode / session then swap ESI / EDI: 35. i3s 43 unchanged, ~450 climbed forms. Best 36 in the harness (no CONV_EXPOSE(score),
no session local, the name's format read in the call), not kept: it scores 50 in the whole-program link where this one
scores 41, and the game's score is memory-resident as here. i2d 43 unchanged, 19 forms (count stored late 46). h10d 55 -> 43: the name's format string is read before the name is set. h7d 55 unchanged (41 in the whole-program link: the score's slot is shared there): ~375 forms of
the count, the compares, the cell store order and the session read; the real FormatInt / Func_ECB60 bodies (95). h4l 55 unchanged, 24 forms: the count as an inlined function with a return per arm
(55, with the + 1 outside 73), stored in each arm 111, as a ?: 55; the compare through a by-value helper, by reference
or with best / current locals 68; zero before size 70. h2l 79 -> 55: Func_ECB60's parameter order (79 -> 73); the score reaches FormatInt by
reference (71); the count stored first, then each cell's y before its x (63: the constant loads interleave as in the
game); the last three vectors in a block of their own, in the order size, zero, box (55: the frame's slots are shared as
in the game). Left: the count is built in EAX (game ECX), `cmp [slot],eax` for the game's load + `cmp ecx,eax`, and
zero / box in each other's slot (zero shares the score's slot in the game). Tried: a helper for the count (no change)
or for the score cell (96), `n` or the count as the loop's own counter (137), a `best` local (70), the compare turned
round (59), other orders (57) and other names (no change) for the three vectors, no CONV_EXPOSE (110).
f43k 134 -> 79: CONV_EXPOSE(score), the score lives in [esp+0x18] (the memory-resident form the notes below describe); w27a 178 -> 134: SResultStyle's +0x10/+0x18/+0x2C pairs are CVec2 and +0x24
an int (the game copies them as dwords, +0x20 as a float, and builds +0x10 through a CVec2 temporary; the
frame is the game's 0x24 now), the name arm stores text before the pivot and the callbacks a, c, b; g_session
read into a local before the score (game: EDI, loaded at 0x75A75); BEHAVIOUR FIX: Func_ECB60 gets
(&box, &size, &zero), not (&zero, &size, &box) (game c = &[0x20] = the box metrics, d = &[0x18] = zero); the
score goes to FormatInt through a by-value wrapper parameter (its copy shares the CVec2 temporaries' slot).
Left: ours keeps the score in EBX and loads `screen` late; the game homes `screen` in EBX at entry and keeps
the score only in its slot (`mov [esp+0x18],eax; call; mov ecx,[esp+0x18]; cmp ecx,eax`), the slot shared
with the name, the CVec2 temporaries and `zero`. Diagnostic (not kept, unfaithful: the game's FormatInt only
reads *value): with a FormatInt stand-in that keeps its pointer and `ResultScoreText(&score)` the score is
memory-resident, EBX/ESI/EDI are the game's and the score is 77 (left: score slot +0xC for +0x18,
`cmp [slot],eax`). Tried: a one-member struct for the score (no change), the format call written in both
arms (385), no __stdcall (plain cdecl, caller-pop: Slot2 31 -> 43), a `best` local (no change).
esc473 361 -> 178: the score is re-read only on the `score < session`
path and an unused board slot jumps straight to the format with the first read (game 0x75CC1 `je 0x75B58`),
written as `if (<) re-read; else if (used) goto withName;` with the name arm last behind `if (0)`, which
also gives the game's arm order; the m_30/m_34 pair as a CVec2 temporary (esc451). Tried: a showScore bool
and a `?:` condition (both keep a sete bool, 355/359). Left: the first score read kept in EDI and copied to
its slot (the game stores the call result straight to [esp+0x18]), the frame 8 smaller than the game's, the
g_session reload hoisted above the 0x467980 stores. Before: 148 of ~290 diff lines; the calls, prologue, vcalls and callee conventions agree; differs: the game lays the main (FormatInt) arm right after the score test and puts the FormatWithText arm last, ours has them swapped; the player count is built in ECX and the g_session reload hoisted above the 0x467980 stores; the cell stores are scheduled differently (game: 40.0/200.0/50.0/5.0/22.0 loads interleaved); tried: one attempt only (|| form with the main arm first))

`*(float *)&g_feBoardRecordTemplate.m_40 = 22.0f;`
m15w: 0x56D890 is the text record template's +0x40 (its height)

esc473: the score is read again only when it is below the session's (game 0x75B4A); with the board
slot unused the game goes straight to the format (0x75CC1 `je 0x75B58`) with the first read.

matching (m13w): the session's function table is read before the score is stored (0x75B33 / 0x75B37), and the
score is read back from its slot once (volatile, 0x75B3E). Both arms are the same read: the condition only counts
as one more use of `mode`, which puts mode in ESI and session in EDI.

(game 0x75B9F: the pair goes through a CVec2 temporary, `movss [t]; mov r,[t]` copy-outs: esc451)

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
