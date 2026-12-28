# Matching notes: src/frontend/screens/lapboard.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003ABEA4: the game's source file of row 237 of config/xcu/header_profiles.csv. Part of posteventpage.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
(q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.

The game's `and esp,-16` frame of 0x88890 without a dead CVec4 written in the body itself: in the body it
made Func_88890 an __m128 holder in the whole program (esc591/esc593); a call-free forceinline helper keeps
the realigned frame.

The board's cell tables (same layouts as src/frontend/online/crashboard.cpp).
SFeStep / g_feBoardCells 0x00467760: frontend/online/boardinput.h (esc491: was a local SFeStep026)

esc44 wrapper (esc73): Slot2's own CVec2 locals limited FormatTime 0x63FD0 -> FormatArgs 0x641C0 to two
EAX/ECX/EDX params in the whole program (R11; the game's FormatArgs takes a, b, c in EAX, ECX, EDX).

esc600: the same for IntToWStr: Slot2's direct call took its dst out of EAX for the whole program (sublink
string/wstring + this TU; the game keeps EAX). Harness scores unchanged.

`extern float g_boardCellSizes[9];`
0x003EAFF4 (b6x: a table of its own, not g_fe_3EAFEC's [2]-[10])

`rec.m_00 = tmpl.m_00;`
operator=, not .v (h1l: decides the order of the held template stores)

## 0x00088890 Func_88890

esc112: the layer numbers are separate member reads, +1 first; the stores in Open's order (m_64 after m_style).

## 0x00088CF0 C_vt_003ABEA4::Slot2

FUNCTION: 0x00088cf0 ?Slot2@C_vt_003ABEA4@@UAEXH@Z
(i2d 26 -> MATCH: the name cell's colour set in every arm, chosen by the name (r.m_34), so loop 1's row pointer is based at +0x34. h13d 43 -> 26:the score's sign test reads the member again, which bases loop 4's row pointer at +0x10 as in the game. Left: loop 1 walks row+0, the game row+0x34 (the name, read once: a helper by value / reference, a pointer to it, a second named read 26; the row through g_onlineBoard[row] 77). h11d 490 -> 43 (behaviour fix: the TEMPLATE takes colour and text before the copy, and the (0.5, 0.5) pivot only in the first time column; the draft copied first and set the pivot in all three number columns); CopyBoardCell in CVec2 pairs; cells through the global path. Left: loops 1 and 4 walk row+0, the game row+0x34 / +0x10. Older: w52d 496, no gain: tried and reverted (score identical, IV base still row+0 in loop 1 where the game's is row+0x34 = m_player; loops 2-4 already match theirs row+0xC/+8/+0x10 = the member read twice): a `player` local / pointer-to-member / raw-cast read of r.m_player before or inside the used test; BoardNumberCell taking centre as two floats (the Start/7C210 scalar lever) -> identical. w49q 513 -> 496: BoardNumberCell stores the template's centre/colour/text before the record's own fields (the game interleaves tmpl.m_30, rec.m_20, rec.m_30, tmpl.m_34, ...). Tried, no gain: CVec2 pair copies in CopyCellRecord (568: paired `ld,ld` loads like the game but a worse schedule overall), one function-scope `int j` for the four column loops (517: moved cur to 0x1c, idx still highest), the game's exact interleave order (499). Same findings as BoardApply 0x8BFF0: the game bases the board-row pointer on the 2nd member (+0x34 / +0xC / +8) and slot order is idx < cur. Older: frame size 0x44 now equal, call sequence/set-up equal; ~330 of ~830 diff lines: the game walks the board rows through &row.m_player (cl,[eax-0x34]) with the loop counter/pointer in [esp+0x10]/[esp+0x14] and stores 0.0/0.5 centre once before loop A, hoists g_feFade.m_selected into XMM0 and schedules the template-record copy loads differently; ours indexes rows from the row base and spills the counters elsewhere; tried: shared BoardNumberCell helper with centre local per loop vs by reference, CVec4 operator= vs .v copies (the =-temporary cost the 0x10 frame), CONV_ALIGN16_OBJ in the call-free copy helper (needed for and esp,-16 once .v copies are used), template stores before vs after the record copy (after: frame matched), centre hoisted above loop A; esc281: `value = -value` before the minus-sign store, 536 -> 530)
w59d (496 unchanged): the loop's IV base is the member with the MOST references counted before dead-code removal / CSE, ties
to the first: a probe reading r.m_player twice (second read stored to a global, 508, +4 insns) gives base row+0x34 = the game's
`mov cl,[eax-0x34]`; a dead second read (`(void)`) or the SBoardRowReset overlay (m_34) changes nothing. Fixing the base alone
gains ~0 (the probe's 12 extra points are its own store), so the 168 `moved` rows (template-copy schedule) are not that.
The rec array's own IV base is row+0x18 in the game (esi = 0x56CA48 = [1][1] + 0x18), ours +0x14; reordering the
CopyCellRecord int stores (m_18 first) does not move it. Slot 2 of the online list screens (C_vt_003ABEA4): applies the change, re-sorts the eight records and
lays the four columns of the board out: names, two times (or --) and the scores.

i2d: named and unnamed rows get the same colour, one store per arm (merged by the compiler). The
game walks this loop from &row.m_34, so its source reads the member a second time in this arm.

`value = -value;`
before the store: the game's `neg` fills the load-use gap (esc281)

## 0x00089330 Func_89330

FUNCTION: 0x00089330 ?Func_89330@@YGXPAVC_vt_003ABEA4@@@Z (h2l MATCH 6 -> 0: Func_ECB60 declared (c, b, a, d, flag, e, f), so `a` is evaluated before the size's address. h1l 119 -> 6: a plain for loop over the rows with full member paths, CVec4 operator= in the record copy, m_18 / m_1c as ints. SUPERSEDED history: f43d 130 -> 119: the rank loop's bases are the game's now: CopyCellRecordNA copies m_10 / m_18 as CVec2 pairs (record base row + 0x18, f42h's rule), `step->c = (int)row` is the LAST step store in the source (base step->c; the store is still emitted before a / b), and the ids are walked by a pointer stepped as the body's last statement (the game's `mov edx,[esp+0x18]; add edx,4; mov [esp+0x18],edx`; `*id++` in the index 123, `id++` after the m_30 store 127); tried and worse: `(int)g_feBoardRecords[i]` for c (125), the template's m_40 copied last (208), f43b's sweep best `step->b` above the colour store (127 on the old body); left: the register-held template stores m_00 / m_18 / m_10 / m_20 sit right after the m_1c store in the game, ours behind the whole EDI chain with m_00 through the `lea edx` row pointer; the count in EDX (ours EAX). w49q 353 -> 130: (1) the header blocks store `rec.m_text = strings[..]` BEFORE the centre ints m_30/m_34 and test `rec.m_text` afterwards: the game reloads the text from memory after the two intervening stores (353 -> 142); (2) the rank rows indexed (`g_feBoardRecords[i][0]`, `kBoardRankIds[i - 1]`, do-while on the separate counter n) instead of walked row/step/id pointers: stores to indexed globals keep the template loads in registers (142 -> 136); (3) the three Func_ECB60 CVec2 locals declared size, zero2, anchor (emit order is the reverse of declaration; 136 -> 130). Left: the loop's pointer bases (game row+0x18 / step->c, ours row+0x14 / step->b) and the register/schedule of the loop's template loads (game reloads edi/ebx at the back edge), a=EAX/b=ECX swapped at the ECB60 call. Older: esc474 401 -> 353: the tail's screen-rect/ECB60 locals in their own block (frame 0x24 now equal: function-scope locals never share slots with the loop's), the template's m_40 copied as a float (the game's `movss xmm3,[0x56d890]`, kept in XMM3 across all four copies; the header's int m_40 is right for operator= 0x75950); fieldcheck's [eax+8] vs [eax+0xc] at +0x4b1 is NOT a wrong field: the game's loop pointer is row+0x18, ours row+0x14, every offset is shifted by 4 (m_20 both); ALIGN_NEED in the three callee stand-ins changed nothing (the function is entered aligned, so the provider rule does not apply; the dead CONV_ALIGN16_OBJ stays); left: which template fields are held in registers (game esi/edi/ebx = +0x10/+0x14/+0x18 and ecx = +0x38, ours +0x10/+0x14/+0x1c/+0x38) and the copy schedule; earlier notes: ops and call sequence follow the disassembly, `and esp,-16` realign and rolled loop equal; was frame 0x34 vs the game's 0x24, and the template-record copy is scheduled differently (the game hoists the template loads into esi/edi/ebx/ecx/xmm2/xmm3/edx once and interleaves the cell-constant stores with them); tried: CopyCellRecord with and without CONV_ALIGN16_OBJ (without it the `and esp` is lost), counted for-loop (unrolled x4) vs do-while over row/step pointers)
Lays the leaderboard screen's widgets out: the cell sizes, the header row (four prompts, the
rank labels in column 0 of the rows below) and the panel (Func_ECB60 + Func_ED6C0).

Rows indexed with full member paths: a row or step local moves the loop's pointer bases (h1l).
