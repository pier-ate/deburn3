# Matching notes: src/frontend/widgets/buddydisplay.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The two header captions (+0xDA0, 0x50 apart; not a member yet: the last one's tail overlaps m_nameA).
A macro: a helper returning the reference costs 12 (i1x, 32 -> 44).

Inlined twin of WStrCmp 0x1B3150 (wstring.cpp, same results; esc164: the do-while keeps the loop
unrotated like the game's). esc166: written with one walked pointer and a byte offset to the other
string, because c2 always keeps the SECOND string's pointer as the loop's induction variable when it
merges the two (`a++; b++` -> b walked, a = [off + b]; walk.cpp lab, 10 forms) and 0xBBB90 walks the
first (the name). The out-of-line WStrCmp and 0xEAC60's copies walk b as usual.

m45x: the same test in two equal arms, needed for the MATCH of 0xBBB90 only. The compiler merges them and drops the outer compare
after it has chosen the registers, but both raise the key of c above that of off (EDX and ESI in the game).

## 0x000BAB00 CB3BuddyDisplayComponent::Func_BAB00

h7w 178 -> 120 (template climb, 498 builds): the panel's data slots through one `inv` pointer (the game's 1/x, flags,
1/y order), m_table.cells stored after cols, the three 10.0f widths as a chained assignment, header cell 2 before
cell 3.
i1x (122 -> 0, ~150 builds): no reference locals for the row's records, every member by its full indexed path (67); each
white as the result of a helper (61); the header captions indexed instead of through a pointer (49); m_nameB[i] in a
local read after the state's colour (53 -> 38 with `name` at function scope); the column and row sizes entry by entry
(32); the cells as cell[j] inside the arms of j, m_states' m_2C before its pivot (0). The notes below are history.
FUNCTION: 0x000bab00 ?Func_BAB00@CB3BuddyDisplayComponent@@QAE_NH@Z MATCH
w50e (178, no change): the panel's invSize through a named `CVec2 *invSize = &panel->invSize` with x then y statements (the SetRowType esc610 form) 203: the game spills 1/x to [esp+0x18] and reloads it into EDX BEFORE dividing y, stores x, m_28, m_2C, then y through [esp+0x1c]/ECX (a CVec2 temporary copied with int moves, as the other 1/x,1/y pairs), so the pointer form that stores x directly is worse.
w19d (178, no change): the game has no call to CFeSpriteSetup::SetupPanelEx (0xFAD30) here, the panel fields are
written inline; calling the real body (a stand-in copy in the harness) stays an out-of-line call here (386), so the
game's panel block is hand-written source or inlined under another threshold; the m_28/m_2C stores before the
invSize assignment: 188. The game stores invSize.x, m_28, m_2C and only then invSize.y (spilled to [esp+0x1c] and
reloaded after them); ours stores y before x and both before m_28.
esc162 (691 -> 254). Fixed: returns bool (true), the list anchor is (0, 1) and the
name/state pivots (0, 0.5) (were 0), name[0x10], the second root reset through m_root, a white
CVec4 local per icon (hoisted temporaries + movaps), the used-list link through a local, the panel
in SetupPanelEx's order. Left: (1) the panel's invSize temporary order (game: 1/x stored and
copied out before 1/y is divided; CVec2(a, b), CVec2(1,1) / size and a named local all divide y
first); (2) stack slots (ours keeps one white CVec4 at esp+0x10 below the CVec2 temporaries, the
game puts both at 0x50/0x60; block-scoped, loop-body and function-scope whites are the same);
(3) the strength-reduction bases of the row loop (game: names+0x20 height, icons+0x30 texture,
rows+0x28; ours +0x24, +0x30, +0) and the game's EBX zero re-materialised per j iteration; a
`nb = m_nameB[i]` local kills the reload but makes EBX a function-wide zero (323).
esc192 (250 -> 178): `*m_nameB[i] = (unsigned short)st.m_2C` (the terminator from the field just stored)
makes the second m_nameB[i] load the walker's last use: the walker is spilled across the j loop and j
takes ESI as in the game (stack-slot rows 54 -> 1). Not the original form (the game loads m_nameB[i] once:
`mov esi,[esi]`); an nb local or `*(unsigned short *)st.text = 0` give 308, chained `= st.m_2C = 0` 250,
nm.m_2C 185, `!j` 178. Left: the inner loop's zero register (game `cmp esi,ebx` and `mov [..],ebx` for
both draw = 0, re-zeroed at the loop head; ours `test esi,esi` and j copy-propagated into the j == 0 arm,
an immediate in the j == 1 arm), the cell-table strength-reduction bases (ecx 4 lower), the panel
invSize order. Lab build/agent_esc192/lab2.cpp: the zero register and `cmp j,zero` appear once the
row body holds >= 2 more dword zero stores besides the word store; const-int/null-local forms are folded.
esc184 (254 -> 250): the list pivot/anchor in a `{ }` block (their slots now ascend like the game's).
The frame difference left is one slot: the game spills the &m_nameB[i] walker to [esp+0x10] across the
j loop (j in ESI, a CSE'd zero in EBX re-zeroed at the inner loop head, `cmp esi,ebx` for j == 0), so the
icon white cannot share 0x10 and sits at 0x50; ours keeps the walker in ESI, spills j instead and packs
the white at 0x10 (every other temporary is then 0x10 higher). Ours copy-propagates j into the j == 0
arm's `draw = 0` (`mov [edx],ebx` with ebx = j) and tests j with `test`, so no zero is CSE'd. Tried
without gain: whites block/loop/function scope or declared first (254), invSize flags first (264) or
between (259), a named inv (254), `!j` (254), r.cell[j] (254), a cell pointer (309), r hoisted out of the
j loop (254), nb local (323, slots right but EBX function-wide), list pair anchor first (254) or at
function scope (294).
h9w (122, no change; 256 builds): the cells through a setter by reference / by pointer (a null argument included), the
state text's buffer in a local or a helper storing text, 0 and the terminator, the row pointer outside the j loop, the
column widths in another order.
The cell table rows (draw 0x1C3750/0x1C4750, icons 0x1C4A00) follow the disassembly.
Activate: lays the nine name buffers out in `arg`, builds the root, the panel and the table of
icon/name/state cells, then fills the first page from the buddy library.

`CVec2 *inv = &panel->invSize;`
h7w: the panel's data slots (+0x20..+0x2C) through one pointer

esc347: literals, not ddc03's g_k3A7F34 reads (219 -> 178): the game's movss loads of 9.0/10.0/155.0
from .rdata are ordinary literal-pool loads, and an opaque global changes the scheduling

i1x: every row member by its full path, no reference locals (122 -> 61 with the two whites as results)

## 0x000BBB90 CB3BuddyDisplayComponent::Func_BBB90

FUNCTION: 0x000bbb90 ?Func_BBB90@CB3BuddyDisplayComponent@@QAEX_N@Z
m45x (9 -> 0, 35 builds): `off` had key 68 and `c` 64, so `off` took EDX. The equal arms in WStrCmpInline give c more than off; then
m_scroll follows: `sub ecx,[m_scroll]` is split after the colouring, its register comes from the ring of rule 238 (EAX ECX EDX ESI ..,
counted from the block's end): `sub esi,eax` takes EDX, the next one ESI. Below: history from before that.
m31w: 9 unchanged, 6 builds: other spellings of `row` on m4x's 2, one variable for m_scroll and the offset 14.
m21w: 9 unchanged, 11 builds: m_scroll and the string offset in one variable, the offset set under a test on a memset zero, does put it in ESI
(56: the test stays); no test found that folds late enough (`!keepCursor`, a bool local 14).
m17w: 9 unchanged, on m4x's: the compared characters kept live into the loop (45, 69) do not push m_scroll out of EDX.
m16w: 5 builds; one variable for m_scroll and then the string offset, on top of m4x's: 4 by reference, 14 with the compare taking the offset.
m12w: 35 more forms on top of m4x's, none below 2: m_scroll in EDX when read once, in EAX when used in equal arms, never in ESI.
m9w: 25 more forms on top of m4x's, none below 2.
m4x: `WStrCmpInline(i ? m_nameB[row] : m_nameB[row], saved)` gives 2 (not applied: only m_scroll's register is left, game ESI,
ours EDX; 30 forms on top of it, none below 2).
esc579: 9 kept: no row local, row hoisted out of the if (88), bool result, `!Cmp`, `&& this` all 9; permuter 363
variants 9.
f15a: 9 kept, 12 more forms: the compare's parameters swapped in the signature (saved evaluated first), a copy of
the walked pointer, `keepCursor == false`, __forceinline, off declared after c/d, `const UTF16 (&b)[16]`, a bool
result local, a names-table pointer local, a `const int &` view of m_scroll, `c = a[0]` / `c == 0` (all 9); the
offset computed at the call and passed in (WStrCmpAt(name, off)), also with one int reused for m_scroll and the
offset: 16.
f4d: 9 kept, 12 more forms of the inlined compare. ESI is the function's zero register, re-made by `xor esi,esi`
at the page loop's bottom, so inside the loop it is a free scratch: the game puts m_scroll and then the string
offset in it and the name's character in DX, ours m_scroll EAX, offset EDX, character SI. The same
`mov esi,[edi+0xe80]; mov ecx,ebx; sub ecx,esi; mov eax,[edi+ecx*4+0xe44]` sequence in front of the
Utf8ToUnicode(name, m_nameB[..]) call (0xBC031, where EAX/EDX are the call's argument registers) matches in ours.
f38k (9 kept, 29 forms of the plain two-pointer body, build/agent_f38k/bbb90_a.py .. bbb90_c.py): with `a++; b++`
c2 always walks `saved` (the stack array) and reaches the name through the offset, 61, whatever the increment
order or spelling, pointer copies in either order, the signature (b, a) with the call swapped, name / saved
locals in front of the call, forceinline, `!Cmp(..)`, and however often *a is read (c re-read at the compares,
no c local 73, neither local 69). In that form the offset is ESI as in the game; only the walked string differs.
Same code (9): the offset kept in the `b` parameter, an `unsigned` / `const char *` offset, no row local with
`newPos = i - m_scroll`, name / saved pointer locals before the call. Worse: element offset `a[off]` 39, int c/d
47, `b[k]` with an index beside the walked name 79-82, `b[a - a0]` 115, `*(b + (a - a0))` in bytes 96.
NONMATCHING (esc162: 713 -> 70; esc164: 70 -> 61; esc166: 61 -> 9, register choice only: the game
keeps m_scroll and the string offset in ESI and the name's character in DX, ours EAX/EDX and SI.
esc166: the loop-head padding was a side effect of ours being 2 bytes longer before the loop (c2 pads
a loop head to 16 only when <= 8 bytes are needed; the game's head needs 10); walking the name with a
byte offset to `saved` (WStrCmpInline) removed the extra `mov` and the pad. Tried for the registers:
off declared before/after c,d, `UTF16 d, c`, int-cast offset, `i - m_scroll` inline (all 9); the
swapped call WStrCmpInline(saved, name) with the two-pointer body 40; esc168: a `nm = m_nameB[row]` local
before the call, `UTF16 d; UTF16 c;` as two declarations: 9). Older notes: everything but the name comparison at the end of
the page loop matches up to jump offsets. esc164: the comparison is WStrCmpInline (WStrCmp 0x1B3150's
matching do-while body): the loop is now unrotated like the game's, the `== 0` folds to the game's
`cmp word [mem],0`. Left: (a) c2 pads the loop head (`jmp; lea ebx,[ebx]`, the game does not align
it) and (b) ours walks `saved` with the name as an offset, the game walks the name (eax) with saved
as the offset (esi). Tried for (a)/(b): hand do-while loop 61, d loaded before the c test 64-66
(no pad, right walk, but the hoisted d load and a neg/sbb or test dx), ternary `d ? -1 : 0` 66-69,
a bool WStrEq twin 71, index form 74, q/p copies, increment and declaration order (all 61). Before
esc164: pointer and index WStrCmp twins, result variable, while/goto, an index k. What made the rest:
the real GetBuddyState body in the stand-in (this=ECX), keepCursor bool, WStrNCpy inline, the
IsMuted / status-text inlines, `i - m_scroll` written at every use, the state==0 arm as the
last `else`, and the count clamp as if/else (shares the `= 9` store).
Refreshes the roster page: the nine visible entries (name, state text, colour) from the buddy
library, the online count (with a sound cue when it changes), the list cursor and the scroll.
`keepCursor` false: follow the entry that had the cursor by its name.

## 0x000BC490 CB3BuddyDisplayComponent::Func_BC490

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`CVec2 g_fe_406780(544.0f, 272.0f);`
0x00406780 (q31x: these three from core/vecdata.cpp)

`CVec4F g_unread4067A0(0.0f, 0.0f, 0.0f, 0.25f);`
0x004067A0 (q38x: a quarter black; nothing reads it)
