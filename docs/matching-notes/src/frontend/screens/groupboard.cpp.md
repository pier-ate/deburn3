# Matching notes: src/frontend/screens/groupboard.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`static const int kBoardRankIds[6] = { 0x24b, 0x24c, 0x24d, 0x24e, 0x24f, 0x250 };`
at 0x003926E4: text ids of the ranks (lapboard.cpp has its own copy; static since q24x: two extern ones were one in the link)

## 0x0008B210 Func_8B210

esc112: the two layer numbers are separate member reads, +1 first (the game's `lea eax,[ecx+1]; add ecx,2`).

## 0x0008B440 BoardRowText

FUNCTION: 0x0008b440 ?BoardRowText@@YAXXZ (h16d MATCH 194 -> 0: the id table starts at its first id, 0x3926E4, indexed [i - 1] and [i - (nA + 1)]; nA + 1 written out at every use; nA declared before nB. SUPERSEDED history: h14d 200 -> 194: nA + 1 as one local, both row loops on one `i` from 1 (the game's loop tests and unroll count). Left: the remainder of the first row loop counts down and walks &g_fe_3926E0[i] in the game (66 forms: `i - nA` 199, own counters 402+, a pointer 305, text id by reference no change), nA in EDI and nA + 1 in EBX (ours ECX / EDI), the vector slot. h11d 453 -> 200:CopyRowRecord in CVec2 pairs, every later field through the full global path (no rec / step pointers), the first row loop counts from 0. Left: the game keeps nA + 1 in EBX across the function. Older: w61a 453 kept: the m10..m1c copy as `int m10[4]` in a for / do-while loop 1154 (VC keeps the loop); the jmp + lea esp,[esp]; nop before the unrolled loop is loop-head padding; w52j 477 -> 453: FillBoardCell writes the step a, b, c (the step pointer's base moves to &step->c: the game's `[ecx-8]/[ecx-4]/[ecx]`; the old a, c, b order based it at +4); tried w52j: step store orders (6: 453 / 463 / 465 / 475 / 477 / 479), the m10/m14/m18/m1c copy order x the three best step orders (72; best stays m10, m18, m14, m1c), CVec2 pairs for the dword copies (530+), an inlined CFeTextRecord operator= copy (float members copy through XMM: 817), 50 random orders of the copy block (best 532), the racer counting loop as bool / char / int local, ptr local, while / do-while, `nB += f; nA += !f` (429 but setcc, not the game's branches: not kept), declaration orders of nA/nB/n (no change); the game's BL flag load and the m14-before-m18 store order remain; w51c 477 unchanged: the racer flag read straight in the `if` (no `char finished` local) is the same code; the game's BL load + `test bl,bl` takes EBX, which is why its counts are EDI/ECX; the base of the REMAINDER copies (m10 at [eax+0x188] = game) is rec+0x18 in the game but rec+0x14 in ours even with m18 copied second, and the scheduler loads m1c before m18 there; copy order m10, m14, m1c, m18: 575; structure, frame (0x24), loop shape, callbacks and table indices agree; differs in register allocation: the game keeps the racer counts in EDI/ECX (ours EBX/EDX) and loads the racer flag into BL before the test, the template/caption hoists are in a different order (game: caption XMM0, m3c ESI, m40 XMM1; ours m40 first) and the unrolled loop's pointer base is rec+0x14 (game rec+0x18), which shifts every store offset; tried: CFeTextRecord fields (float copies), SBoardRec with CVec2 pairs, all-int fields, m3c/m40 last in the copy, caption local const / assigned, m18-first copy order (base follows the first copied dword: next try m14 first); esc478 586 -> 477: the base is the offset of the SECOND dword
copied (m10,m14 -> rec+0x14; m14,m10 -> +0x10; m18,m10 -> +0x10; m10,m18 -> +0x18 = game), so m18 is copied second;
m10..m1c before v00 moves the movaps (607). Left: the m14/m18 store order, the remainder loop (game: a count-down `dec edi`
walking &g_fe_3926E0[i]), BL racer flag, nA+1 kept in EBX)
Lays out the board's text rows: the grid column widths from the finished / unfinished racer counts, a
record per row copied from the template (one text id per row), and the two group header rows.

## 0x0008BD20 BoardShow

FUNCTION: 0x0008bd20 ?BoardShow@@YGXPAVC_vt_003ABF04@@@Z (h2l MATCH 17 -> 0: Func_ECB60's parameter order (6) and BoardApply taking a bool, so the
call is `push 1` (11). h1l 82 -> 17: full member paths instead of the rec / dst / src locals, the record copy as CVec2
pairs, b before a in every cell constant pair, the corner block with its own locals. SUPERSEDED history: f43b: eight orders of the last six member copies (m_44 m_48 m_38 m_3c m_40 m_4c) give 82-89, none makes the loop hoist m_38 / m_3c and reload m_4c as the game does; f10d: the game hoists only m_38/m_3c (EDI/ESI) and m_40 (XMM1) and reloads m_4c per row through EBX, ours hoists m_4c too (ESI) and takes EBX for m_38; the cell constants: the game loads 110/120/140 up front and 5.0/80 when XMM1/XMM2 are free again, ours loads 110, 5.0, 80 first (same store order). Tried f10d: the record as sub-structs (quad +0x10, pair +0x30, triple +0x44) with `*dst = *src` (134) or per-member struct copies (139: block copies through lea, m_38/m_3c no longer hoisted), 110/120/140 as float locals (86), the 9.b/11.b/12.b stores first (86, the other loads still lead). Older draft note:frame (and esp,-16; sub esp,0x24) matches; the game hoists the template loads (esi/edi/xmm1-3) and copies the record in a different order, the cell constants are stored in a different order, and the three CVec2 temporaries behind Func_ECB60's pointers are guessed; tried: split names for the row fields (g_fe_56C880/84/98) to stop store forwarding, flat SFeStep stride.
esc472: 241 -> 86: the record copy through SBoardRecordBits (dword fields, float +0x40, CVec4 operator= for the vectors,
game emission order), the row's +0x30 pair as a CVec2 local declared inside the loop (hoisted after the guard),
g_feBoardCells[0][row] direct stores, the corner values as float locals feeding CVec2 temporaries, cell 13 b before a.
Left: every temp/zero-pair slot is 8 lower than the game's (an 8-byte object below them in the game's frame), the loop
hoists m_38/m_3c/m_4c into EBX/EDI/ESI (game: m_3c ESI, m_38 EDI, EBX temp) and 5.0 loads before 120/140)
Lays the results board out: the grid constants, one record per row copied from the template (rows
3 and 4 get their title text, the others none) with the row's cell callbacks, then the screen's
two corner points and the board widget's set-up.

The 0x20-byte head (pos, size, colour) of the sprite record the draw callback reads: the game's second local
is no bigger than this; a whole CFeSprite makes the frame 0x20 too large (0x114 vs the game's 0x104: w49ag).

`#define g_fe_4608F4 ((struct CTexture *)g_strikePipLayers[1])`
0x004608F4 the icon texture (b6x)

esc600: IntToWStr written in an inline candidate. The aligned BoardApply called it directly, which took its dst
out of EAX for the whole program (sublink string/wstring + this TU; the game keeps EAX). Same rule as worldtime's
RaceMsgDigits (esc598); harness scores unchanged.

esc665: the same for FormatTime 0x63FD0: BoardApply's direct call took FormatArgs 0x641C0's `b` out of ECX in the
whole-program link (game a/b/c = EAX/ECX/EDX). One of two edges; the other is CFeFrontEnd::AddTime 0xE3AF0
(widgets/postevent.cpp, FeAddFormatTime). Either alone leaves FormatArgs wrong (esc663 had only this one).

## 0x0008BFF0 BoardApply

FUNCTION: 0x0008bff0 ?BoardApply@@YGX_N@Z (m59x 30 -> 0, MATCH, plain C++. The time / status cell's text and context are stored once BEHIND the
two arms: the compiler copies such a short common tail into both, and only then keeps `text` in EAX from its reload behind FormatTime to the
join; written out in each arm it is loaded twice (30-48). The icon strip's stores go callback, pivot, context. What brought it here (h11d
611 -> 33): rows as g_onlineBoard[pos].member with an int position, cells through the full global path at every store, one function-scope
idx / pos for all loops, the text copy as an inlined function; the name loop's copy written twice (w33a).)
Fills the results board's cells: how many rows are still racing (racers not finished, board entries
not yet done), then for each board row the name cell (column 2), the time / status cell (column 3)
and the score cell (column 4), each a copy of the record template plus its draw callback.

m59x: written once behind the two arms; the compiler copies these two statements into both.

`g_feBoardCells[idx][3].a = (int)BoardIconStrip;`
m59x: callback, record field, context, as in the other arm

## 0x0008C670 BoardIconStrip

FUNCTION: 0x0008c670
h1l (73 -> MATCH): `at` as one sum ending in `+ CVec2(index * size.x, 0.0f)`: the shift is evaluated between the step
products and y is copied without an add (9); (float)i in a local (6), in redundant parentheses (0, permuter). Older notes:
w49ak (73, unchanged): `pivot * *scale` and `*scale * pivot` compile to the same code (VC loads the second operand first here; the
game's xmm1 / edx order comes from its xmm0 being busy with (float)i * size.x, hoisted between the two step multiplies); the shift as a
named local before step / after base (88, the scheduler leaves cvtsi2ss after the base temps in both), `size.x * (float)i` and
`(float)i * size.x + base.x` (73): no change.
w49ag 193 -> 73 (frame 0x104 and every slot but the step/base temporaries match): (1) the second sprite record is
a 0x20-byte {pos, size, colour} (SBoardQuad, cast for the callback), not a whole CFeSprite (frame 0x124); (2) `at`
lives in an inner block around the SetImage call, with spr declared before the block (the game's `at` slot sits
above `one`, ours was the lowest slot: block scope moves an address-taken local, f34a); left: the game computes
`(float)i * size.x` between the two step multiplies and keeps it live (ours after the base temps; `float shift`
before/after step = 88), step.x = scale.x * pivot.x loads scale first (ours pivot first; operand order, scalar
CVec2(a*b, c*d) builder 167).
w27b (193, unchanged): the game computes `(float)i * size.x` (xmm0) right after the first step multiply and keeps
it live while step/base go through xmm1; ours sinks it below the base temps and works in xmm0 throughout. Tried:
`float shift` as the first statement and after `step`, step/base through Vec2(..) builders (196 each, reverted).
esc555 275 -> 193: `out` first takes spr's pos/size/colour and the placement then works on out's own fields
(the game copies [spr] -> [out] with int moves and re-reads out.pos for the multiply), at = CVec2(..) assigned
from a constructed temporary, step = *scale * pivot; left: frame 0x114 vs 0x104 (slots only below the call) and
the i * size.x conversion the game schedules between the step multiplies. Older note:
Differs: frame (game sub esp,0x104, ours 0xf4) and the order of the CVec2 temporaries: the game builds step, base and
the sprite position as named locals through return slots ([0x48]->[0x60], [0x58]->[0x70], ...), copies the sprite
position/size into a second record and passes `one` and the product by pointer to Vec4Min.
Tried: scalar vs CVec2-operator forms (pivot*scale vs scale*pivot), Vec4Min with named product, CVec4 field-wise `one`.
Draws ctx->count copies of the icon, one every ctx->size.x to the right of origin + scale * pivot,
each through the placement `tint` (position, scale and a colour multiplied in, clamped to 1).

`float index = ((float)i);`
the parentheses decide the load order of the tint sum below (h1l)

`SBoardIconSlot g_feBoardIconRows[8];`
0x0056DB60 (q33x: from core/zerodata.cpp)
