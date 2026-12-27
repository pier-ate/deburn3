# Matching notes: src/frontend/widgets/onscreenkeyboard.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

esc692: the calls to the three this=EBX members (Func_CDAD0 0xCDAD0, Func_CFDE0 0xCFDE0, Func_CFCC0 0xCFCC0)
go through inline candidates in their plain callers (Func_CDDD0, SetText, Func_CFA90, Func_CF2E0), which are
reached from aligned screen functions in other objects: esc568 cuts below every caller.

## 0x000CD7D0 CFeIdPair::Is

`{`
m55x: one by-value pair: 0xCF2E0 pushes the named pairs (kFeKeyShift ..) from memory, never folded

`return type == o.type && index == o.index;`
h13w: `return a && b` of a bool gives the game's `mov eax,1` (an if form `mov al,1`)

5 rows (0x407960..0x4079FF): g_feGlyphSize follows at 0x407A00 (mvploop42; a 6th zero row overlapped it).
(q33x) CVec2 with its constructor: the three tables lie in the block of the constant vectors.
(q35x) Defined at the end of the file, behind g_feKbIconColourData, as in the game.

## 0x000CD7F0 CB3OnScreenKeyboardComponent::Func_CD7F0

FUNCTION: 0x000cd7f0 ?Func_CD7F0@CB3OnScreenKeyboardComponent@@QAE_NXZ (MATCH i8x 69 -> 0: a helper per glyph that copies the two corners as pairs, called in a loop of three and once more for the last glyph (a loop of four: 69; one struct copy: 69). History: h11w 69 unchanged:the language cases are in the order of the game's jump-table arms now, 58 further forms neutral; older: prologue/switch/heap carve match; glyph UV blocks now unrolled per entry, y declared before x (x gets XMM4 as in the game); remaining diff: game keeps mn.x in a stack temp at [ebp-0x10] and interleaves the g_feGlyphUv stores with the computations, ours puts mn.x at -8; tried: loop with x/y locals, x*iw vs iw*x, y-first (kept, 208->184), ih-first, fully direct stores into g_feGlyphUv, CVec2 temporaries assigned directly, scalar mnx/mny/mxx/mxy locals, max-before-min, mx-before-mn, SFeGlyphUv local + struct copy; best score 184. Now a 4-pass loop (score 69): the first three unrolled passes agree; only the last differs, where the game reads x (o[6]) into XMM1, adds the glyph size to x (`addss xmm1,[g]`, the earlier passes do g + x), computes both reciprocals first and copies each uv field to g_feGlyphUv[3] right after it is computed (min.x, max.x, min.y, max.y); esc345 tried (x + g) in the loop (69, canonicalised) and a 3-pass loop plus an explicit 4th block in the game's order (72))
f11b (69, no change): the statement order of the loop body is right for passes 1-3 (min.x and max.x adjacent, in
either reciprocal order: 209 / 218). No change (69): the size read into locals, `x += g; max.x = x * iw`, named
x1/y1 sums, min/max copied as two CVec2s; worse: pointer walk over o/size/atlas/uv (92), CVec2 mn/mx locals (94).
The 4th pass differs only in the scheduler's order and the commuted `x + g`, which follow from nothing coming after it.
Builds the keyboard glyph UV rects for the current language and carves the widget's text
buffers (two 64-char strings and 5 x 15 short key labels) out of the front-end text heap.

## 0x000CE080 CB3OnScreenKeyboardComponent::Func_CE080

FUNCTION: 0x000ce080 ?Func_CE080@CB3OnScreenKeyboardComponent@@QAEXXZ
j1x MATCH (53 -> 0): the arms only set the index and share ONE call at the end; VC copies that short tail into every
arm (so each arm of the game has its own call) and shares the constants 1 / 12 over all of them. A call written in
each arm never gives this. History: (i2x 73 -> 53: Func_CF0D0 takes the page id as ONE by-value CFeIdPair (the game copies m_page after the index store: `mov edx,[esi+0x14]` / `mov edx,eax`, push, push), the 8 through a pair pointer, `> 1`. Left: the game has the constant 1 in EAX from the first test on, ours from the third arm. `> 1` only stands for one more use of that 1 (the game compares with 2); ~200 climbed forms; h1i 76 -> 73: the else arm's last call plain; ~90 forms (assignments as arguments, a struct copy, forced-inline GoTo / Set / SetIndex helpers, a pair pointer) never keep the constant 1 in EAX as the game does. f42d 83 -> 76: the else arm's skip test through a pointer local, as Func_CE200 (the type is re-read after the index store); `Func_CF0D0(true, m_page.type, m_page.index = 1)` in the third arm on top 77, without the pointer 84; esc537 96 -> 83: the per-arm calls take m_page BY VALUE through the forceinline ShowPage (the game stores the constant index, then reloads index AND type from memory for the pushes: a struct copy after the store); left: the game keeps the constant 1 in EAX from the top (mov eax,1 after cmp ecx,3) and uses it for AL, the arm-3 store and `cmp [esi+0x14],eax`, ours emits immediates and `mov al,1` per call; ShowPage in Func_CE140's single call: 80, same; older: same family as Func_CE200: orig caches the type in ECX, keeps the constant 1 in EAX from the top and reloads index from memory after each constant store (no fold); mine folds the stores into the pushes; tried: volatile store, int* store, struct copy of m_page; esc376: the game's third arm forwards the 1 from EAX (`mov edx,eax`, the store sunk after the pushes) while arms 1/2 store the immediate and reload it, i.e. the forwarded value must be in a register; assignment-expression arguments `Func_CF0D0(yes, m_page.type, m_page.index = 8)` build identically (96); best score 96)
Step the page back one: type 3 / 4 sub-pages jump to their group starts, otherwise the index
decrements (skipping 0xB on type 2) and wraps to 0xE.

## 0x000CE140 CB3OnScreenKeyboardComponent::Func_CE140

FUNCTION: 0x000ce140 ?Func_CE140@CB3OnScreenKeyboardComponent@@QAEXXZ
j1x MATCH (34 -> 0): one shared call at the end, as Func_CE080. History: (i4x/i5x 48 -> 34: the 12 arms pass a pair built by MakePage, the first two type tests share a local, the 8 arm and the last arm go through the page pointer. Left: the game keeps the 12 in EDX for both `< 12` tests and re-reads the type in the merged 12 body; ours has two half-shared copies. `<= 11` in the first test is a stand-in: `< 12` there scores 68, `>= 2` for `> 1` in the 8 arm 46 (the game has both). 30 forms of one `||` test 78 and up; i2x 50 -> 48: Func_CF0D0 takes a by-value CFeIdPair, see Func_CE080; ~190 climbed forms; h1i 50, ~130 forms, no change: with a by-value pair copy in both 12 arms VC keeps the 12 in EDX and merges the arms, but into the second copy (70), the game into the first. Same as Func_CE080: orig reloads index after each constant store and caches the type; not retried beyond the CE080 variants; esc369: the game keeps type in EAX (re-read from memory at every later use: +2b, +5f, `cmp [esi+0x10],2`, +ad), index in ECX, the constant 12 in EDX (`cmp ecx,edx` twice, stored from EDX, pushed as edx), a call in each arm with the two "= 12" arms cross-jumped into one body (+4b jl +0x2b), and `mov ecx,0xF; idiv ecx` (ours EBX, because ours keeps type live in ECX); tried: calls per arm with `bool yes` (CE080 form), the two 12 arms as one || condition, CFeIdPair *p for the tests / for everything, type/index locals, call-per-arm only for the 8 arm: none better than 80; suspect: why ours caches type in ECX (the game rematerialises it from memory); best score 80)
f42d 80 -> 50: (1) a call in each arm; the 8 arm and the else arm pass m_page by value (ShowPage: both fields
re-read after the store), the two 12 arms pass the assignment's value (`Func_CF0D0(true, m_page.type,
m_page.index = 12)`): the 12 becomes a register value shared with the two `< 12` compares (the game's
`mov edx,0xc` at the top, `cmp ecx,edx`, `push edx`, `mov [esi+0x14],edx`); (2) the skip test through a pointer
local as Func_CE200 / Func_CE250 (`p->type == 2 && p->index == 0xB`): the type is re-read after the index store
and the second `(index + 1) % 15` is no longer folded to 12 (the game computes it: lea / cdq / idiv). With (1)
and (2) the type sits in EAX, index in ECX, 15 in ECX for idiv, as the game. Left (50): the game re-reads the
type (`mov eax,[esi+0x10]`) before the pushes of the 12 body and cross-jumps the second 12 arm into the first;
ours pushes the cached EAX and keeps two copies of the body (the arms know type == 3 / == 4, so the two bodies
differ before allocation). Tried on top: `int v = m_page.index = 12` + (type, v) 50, store then (type, 12) 50,
the two arms as one `||` 68, goto into one body 68 / 76, type through a pointer local 79, the store through a
pointer local 70, a by-value copy with its index set 86, ShowPage in the 12 arms 70 (the index is reloaded).
Step the page forward one: the counterpart of Func_CE080 (wraps modulo 15 to 1).

## 0x000CF640 FeDrawScaledText

FUNCTION: 0x000cf640 ?FeDrawScaledText@@ (esc224 declaration: (pos, style, scale, text), register params after the stack ones with the EAX one last; ddc's rect schedule)
Lays the text out at pos + scale * pivot (SetupText), then calls the sprite's draw callback with a rectangle
whose position, size and colour have the style's offset/scale/colour applied (colour clamped to 1).

`void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count);`
0x1C7C90 (game order, esc100)

## 0x000CF820 FeDrawArrowCell

FUNCTION: 0x000cf820 (MATCH i6x 33 -> 0: the three points are set at the head of BOTH arms, so VC hoists the copies
after the `test al,al`; the flag in a bool local. History: h1i 111 -> 33, the frame is the game's 0x74 now: position and tint are one SFeIconRect local, and the tip starts as a copy of its position (`tip = rect.pos; tip += scale * size`). Left: scheduling only, the game loads pointsRight into AL between the tip.x sum and its store and orders the pts stores differently; tried: a `bool right` local at four places, all six pts orders, chained / looped pts assignment, an arrow helper by reference, permuter 540 s. Older note, before h1i: structure, branch layout, calls and the pointsRight arms match; ours has frame 0x94 against 0x74 (game shares [esp+0x20..] between the clamped colour / pos*scale / size*arrowScale temporaries and [esp+0x40] between the tint and the points) and a different load order of the products; the 0xCF640 callee arrives with text in EDX (its own NONMATCHING); tried: tint in an inner block, pts brace-init, unnamed scaled/base, tint inline in Vec4Min)
A draw callback (no direct callers): draws the cell, then its small arrow triangle.

`if (right) {`
i6x: each arm sets the three points (VC hoists the common copies)

## 0x000CFA90 CB3OnScreenKeyboardComponent::Func_CFA90

h15w: WStrNCat takes (dst, size, src), so the size is evaluated after the source; that was the open load schedule below.
FUNCTION: 0x000cfa90 ?Func_CFA90@CB3OnScreenKeyboardComponent@@QAEXG@Z (h15w MATCH 29 -> 0; before: only the load schedule of the two WStrNCat/WStrNCpy tails in cases 8 and default: the game loads text, n, lea ecx, then max and pushes it, and pushes max before loading the dst for the final WStrNCpy; ours loads max first; everything else (prologue, case order, calls, conventions) matches; tried: arguments inline, rest local, room local, text/n/room locals, sv25_08: char*/int address arithmetic for rest, unsigned size, nested NCpy-in-NCat call (all no better); suspect: scheduler tie, maybe a size expression the game computed differently; best score 32; esc325: now 29 in the current context with these Raw<> reads, the same as esc323's one-view-pointer form (no gain, not applied); left: the game computes WStrNCat's src into ECX and loads n into EDX right before its push, ours loads n into ECX first and pushes early; tried int/char address arithmetic, index-first, Raw/view mixes, `*end = 0` before the rest address, max/text locals (29-32))
One key press of the text entry (this=ESI): a fresh entry (flag +0x1D) is cleared by any key but
Enter; Enter (10) reports the event and empties the text, Backspace (8) deletes the character
before the cursor, a printable key is inserted at the cursor while there is room.

## 0x000CFDE0

FUNCTION: 0x000cfde0 ?Func_CFDE0@CB3OnScreenKeyboardComponent@@QAEXXZ
Shows one more character of the text (scrolling the window start on by up to ten when the
cursor sat at its end), then shortens the start of the window until the line fits the limit.
this=EBX. The trim loop reads and writes the window through one view pointer: with Raw<>() at
each access the cursor is kept in its own register (`lea edx,[eax+2]`, esc323).

## 0x000CFF40 CB3OnScreenKeyboardComponent::Func_CFF40

esc294: the side panel sits at (48, 200) and is 561 x 184 (0xCDB12: SetupPanelEx divides by ECX's (561, 184), ESI's (48, 200) is the anchor).
q25x: Func_CDAD0 reads the constants at the top of the file (0x570DE4-0x570E6C), not a second set of its own.

## 0x000CDAD0 CB3OnScreenKeyboardComponent::Func_CDAD0

FUNCTION: 0x000cdad0 ?Func_CDAD0@CB3OnScreenKeyboardComponent@@QAE_ND@Z (esc604: matches once Func_CE2B0 has its real body and takes this=EDI, caller-pop, as in the game; the notes below are history. esc573 8 -> 6:the m_18/m_19 xor load order fixed by an early dead copy of the m_3208 store (permuter dp; `m_19 = m_18 = false` and swapped stores alone: 8); left: only the Func_CE2B0 call (this pushed vs the game's EDI: our CE2B0 is an MVP draft); best score 8 (esc319: 15 -> 8, the 0x4B-byte fill of 1 at +0x3080 is a byte loop, not memset: it gives the game's `lea edi` before `mov ecx`/`mov eax,0x01010101`; left: Func_CE2B0 this on the stack instead of EDI and the m_18/m_19 xor load order); esc294: behaviour fix, the panel's anchor is (48, y) and its size 561 x 184, the old body swapped them; size declared first then pivot, anchor gives the game's slots and stores); left: Func_CE2B0 is called with this on the stack (game EDI: our CE2B0 is a short MVP draft, so LTCG homes it differently; needs its real body), which also moves `lea edi,[+0x3080]`, and the m_18/m_19 load order of the xor (both operand orders and != compile the same); older notes:`int root = g_feTexDict.m_textureId;` loaded first (before the m_active stores) and reused for both Allocs took 49 -> 25; only slots/scheduling: frame 0x28, calls, conventions and all stores match; the game places the first block's CVec2 locals ascending (anchor, pivot, size at S+8/+0x10/+0x18) and the second block's as pivot, size, anchor, colour, ours reverses them; `push edi` goes after `inc eax` in the game; `lea edi,[+0x3080]` comes before the two ecx/eax loads of the 0x4B-byte fill; flag xor loads [+0x18] into DL first; tried: scoped blocks, member-wise stores, declaration orders, local array v[3] (worse), xor operand order)
Builds the music-player panel: a 48-wide side panel and a 512x150 bar (the variant for arg
is a little shorter / higher), resets the text editing state and the page selection.

matching (esc573, permuter dp): an early copy of the m_3208 store below (dead, removed by VC) gives the
game's m_18-first load order in the closing `m_19 ^ m_18` (8 -> 6)

## 0x000CED80 CB3OnScreenKeyboardComponent::Func_CED80B

The shift key's new state (m55x: an int from two returns; the game has `xor ecx,ecx` in front of this one `sete` only).

## 0x000CF2E0 CB3OnScreenKeyboardComponent::Func_CF2E0

FUNCTION: 0x000cf2e0 ?Func_CF2E0@CB3OnScreenKeyboardComponent@@QAEXUCFeIdPair@@@Z (MATCH m55x 156 -> 0, plain C++: (1) the special keys are named pairs, not elements of an array: only then are their loads free of the store `m_18 = false`, which lands behind the pushes in the joined tail; (2) Is() takes the pair by value (loads, never folded constants); (3) m_18 is a byte: the shift state is the raw xor, and the shift key's toggle an int from two returns (`xor ecx,ecx; sete cl`), whose block gives EBX to the zero. Keep the pair by value (g5: two ints read through &type lost the parameter) and the drop-shift step after each call, behind the typing (esc472).)
A key cell (type = key group, index = key in it) was pressed on the on-screen keyboard.
Shift/caps cells toggle the modifier flags, the special cells edit the shown text, any other
cell types its character (CFA90); the modifier/key caption cells are rebuilt when the flags
changed and the cursor cell is redrawn. this=EAX; `type` and `index` are the two words of a
CFeIdPair passed by value (the pair's address is taken for Is()).
g5: was (int type, int index) with the pair read through (CFeIdPair *)&type: undefined, and the compiler
stored altState over the low byte of `index`'s slot, so the symbols and cursor keys were not recognised.

The game types the key FIRST, then drops a one-shot shift (esc472 behaviour fix: the draft
reset the shift and redrew the shift cells before typing, so the key came out unshifted).
Each arm types and then drops the shift (the game repeats the shift test after each call).

## 0x000CF510 FeKeyCellDraw

FUNCTION: 0x000cf510
esc661 (28 -> MATCH): three callee-side causes, none in this body. (1) FeVec4Equal 0xCD780 is declared (b, a) and
(2) DrawFeIconAnchored 0x1C4510 (xf, icon, ..): the game loads the EAX argument before the ECX one at both sites
of each (R9); (3) FeVec4Equal is a COMDAT (`extern inline __declspec(noinline)`): its body never writes ECX, yet
the game keeps &cell->box in EDI across the call instead of ECX (esc514/esc516's clobber-all signature).
Draw callback of a key cell: the background box (or, for a text-only cell, the scaled text
record), then the key's label and the blinking cursor string.

`Utf8ToUnicode("|", cursor, 2);`
0x003AC6C8 (q37x: a string of the function, it stands among the strings)

## 0x000CF0D0 CB3OnScreenKeyboardComponent::Func_CF0D0

m55x: the keyboard's own arrays as members. The game's compiler knew that the stores of the grid header lie apart; through Raw<T>(offset) each
store waits for the one before it and the header comes out in another order.

m55x: the button icons' cells are named pairs too, like the special keys (compared with plain numbers the compiler folds the whole cell index away).

(q18x) both tables behind the pairs, in the game's order

## 0x000CE2B0 CB3OnScreenKeyboardComponent::Func_CE2B0

FUNCTION: 0x000ce2b0 ?Func_CE2B0@CB3OnScreenKeyboardComponent@@QAEXXZ (MATCH m55x 134 -> 0, plain C++: the cell index is written out everywhere (KeyIndex(key), no `row` and no index variable: the compiler's own common
subexpression is what the game has in EBX and [esp+0x14]), the cells are compared with NAMED pairs, the arrays are members (SKbLayout), and the four texture names are one char[4][9]. m28w's named floats are not needed any more.
Lays the keyboard out: the 5 x 15 grid (row/column metrics, per-cell callbacks), the four button-icon cells of column 0
(L / R / black / white), the arrow cells (4,12) / (4,14) and every key cell's defaults; row 0 is the text field (cell (0,1), 516 wide, with the cursor).

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`CVec2 g_unread407940(29.0f, 29.0f);`
0x00407940 (q38x: a glyph size; nothing reads it)
