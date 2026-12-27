# Matching notes: src/frontend/widgets/C_vt_003AB5C8.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`const float krMeterBoxLastY = krBoxY + krPanelRise;`
0x00571160 336 (q28x: the second term is loaded first, 0x2AC980)

o5x: the crash cell by value: as a reference 0xD2D50 loads its first number in front of the region's (two registers exchanged, 16).

## 0x000D2C40 C_vt_003AB5C8::BuildPanel

FUNCTION: 0x000d2c40
Builds the settings panel: a textured background sprite with a right-aligned title text above it.
esc122: the title text is read in the argument list (a `text` local loads it before the pushes, into ECX),
and the SetText stand-in reads *pivot (without that, the tpivot stores were scheduled before the pushes).

esc692: SetupMeter 0xFA4E0 (one argument in EBX in the game) through an inline candidate: LayoutMeters is
reached from the aligned Show 0x80290 / Slot0 0x804D0 of C_vt_003ABF44 through SetValue and Layout (esc568).

## 0x000D2D50 C_vt_003AB5C8::LayoutMeters

FUNCTION: 0x000d2d50
h10w 63 -> 0 (MATCH): the cells are SRegionCount {byLevel[4], total}, so the first number read sits at +4 of its
table and not at the table's own address. VC sorts the terms of `total - a - b - c` by symbol and offset: with a at
offset 0 of the symbol two of the nine arms subtracted a last and the shared tail broke up. History: (f43f 70 -> 63: the counter is declared and zeroed BEFORE the pivot (`int i = 0; CVec2 pivot(..); for (; i < 3; i++)`: the game stores i at [ebp-0x14] in front of the two pivot stores). The rest getter again: all nine game arms leave b in EDX and c in ECX and share `sub eax,edx; sub eax,ecx` (0xD2FE9), ours shares only `sub eax,ecx`; tried: one switch copying the whole CSettingCell to a local and `d - a - b - c` behind it (289), a rest getter whose arms set r = d - a and two out-values b, c with `return v - b - c` and `default: return 0` (228; both change the registers of the whole function); kept CellRestm. Before: w50c 350 -> 70:the four getters are Open's per-row merged forms (CellCm / CellBm / CellAm / CellRestm: each row's column switch yields one value, the arms jump to one store), not the per-arm-return CellC..CellRest; frame 0x30, counter spill, conv (SetupMeter d in EBX) and every row up to the d - a - b - c getter now agree (the earlier note's "d on the stack" was the old getters' frame). Left: the rest getter's row-0 arms. The game's 9 arms all load d, a, b, c, subtract a in the arm (row 0 reuses the a the a-getter preloaded into EBX/EDX/ECX) and share one tail `sub eax,edx; sub eax,ecx` (b in EDX, c in ECX in every arm); ours folds b as a memory operand / swaps ECX and EDX in the row-0 arms, so the tail is only `sub eax,ecx` and those arms subtract everything themselves (+8 instructions, 5 regalloc rows); tried: plain per-arm-return CellRest for d (320), d - a / b / c as three merged out-values x - y - z (420, VC folds the nine arms to 222 instructions), SEL_REST as Restm (70, kept))
// Builds the three meter sprites (one per row): each shows the cell's c, b, a and d - a - b - c.

## 0x000D3060 C_vt_003AB5C8::Layout

FUNCTION: 0x000d3060 (m26w MATCH 6 -> 0: the columns through their own member arrays, `value` named before `label`: the order of the references picks the array VC bases the loop pointer on. History: m15w 6 unchanged, 32 builds: `cell = &m_b[row]` inside the loop puts the lea in the game's place but bases it on m_f (31-33). m8w 6 unchanged, 10 forms: BLOCK_BORDERs and equal arms 11-127. h18w 15 -> 6: the value text's end point named. Left: `lea ebx,[esi+0x1c]` (cell)
stands one row early, in front of the store of row * 3's zero; 40 loop / declaration-order forms, an explicit
row * 3 counter 65-87, a do-while 139. h16w 26 -> 15: SetupFontText takes the height first; h6w 114 -> 26: the driver escapes g_graphicsManager.m_font / g_hudFontTextDraw (100), one walking pointer on m_b's row for all columns, stepped before `row` (73), the value text's position as a sum of two CVec2 temporaries, the indent first (26). Left: `lea ebx` one row early and which XMM register takes the y sum. Tried: 45 forms of that sum and of the scale stores. Before: w32e 114 unchanged; the value text's position as three statements `y = rowY + top + 14; x = size.x + g571174 + rowX; k = size.y * 0.4f; pos = (k + x, y + k)` gives equal instruction counts (307 = 307) but 147: VC still loads rowY after x and the sum order differs; the textScale pair store order (game x then y in every block, ours y then x in blocks 2 and 3 only) and the base register (m_b vs m_f) are the real remaining differences; w25c 114 -> 114 (frame 0xD0, conventions and every call set-up agree; written through the named m_a..m_g arrays now, same code as the `&m_b[row]` pointer walk): the game's loop base register is `lea ebx,[esi+0x1c]` = &m_b[0] (Allocs at [ebx], +0xc, -0xc, +0x30, +0x3c) where ours takes &m_f[0] (esi+0x4c), which shifts every [ebx+..] displacement (about 20 operand rows); the base follows neither the first access, the access order, nor the label/value references (direct m_f[row]/m_g[row] reads: 196); the value text's `k` and pos sums are scheduled differently (game: rowY, size.x, size.y*0.4 loaded first into xmm0/1/2; k inlined twice: 354) and the textScale stores of blocks 2 and 3 are x-last in ours (game x first); esc571 132 -> 114: the four textScale stores through a named `CVec2 *` local (esc569's punned-store form; the first alone: 124). Before: first draft, 1 compile (harness stand-ins for SetFontText/Setup are new, the Layout stand-in is gone); the game keeps ~25 locals in the frame (0xD0) with the three CVec2 per bar built in the prologue, we have not matched the frame or the XMM homes; logic follows the disassembly: per row five Allocs (m_b, m_c, m_a at layer + 1, m_f, m_g at + 2), three CFeBarSprite::Setup bars under the meter, then label/value text laid out twice (left aligned, then centred as a pair); not tried: register homes, local CVec2 scopes, the bar locals shared between calls)
Lays out the rows of the settings box: for each of the three rows the meter bars and the label /
value text pair (this on the stack).

m26w: matching: `value` before `label` puts the loop's pointer on m_b's row, as in the game (label first: m_f)

the label's end plus an indent of 0.4 of its height each way
h18w: a named end point, its x before the indent and its y after it (15 -> 6)

## 0x000D3AD0 C_vt_003AB5C8::SetValue

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
