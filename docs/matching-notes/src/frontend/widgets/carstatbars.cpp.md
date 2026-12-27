# Matching notes: src/frontend/widgets/carstatbars.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#include "frontend/widgetmgr.h"`
g_widgetMgr.m_w60C0 (the lobby cursor, busy flag, pairs; esc71)

q3x: Update and Slot0 read these through g_feTune, one float array over 0x00406A30..0x00406A88 of the game's layout. They are separate
objects; in our link the array ran into the wrong ones (0xBF5F0 took the arrow's offset for its uv, 0xBF7F0 white for the root's place).

## 0x000BEB80 C_vt_003AB578::Init

0x1C1530 CGt2dFrame::AddChild inlined (render2d/sprites's body; esc251: decompdecomp's form of Open's helpers).

m22w: the same for the second player's text, with the font and text stores in front of the scaled width (one shared
order gives 8 or 12 instead of 0).

m22w: t + o, the first text's anchor. o.x is read volatile because the game loads it before the stack copy of t.x
(the only matching form found; a plain read 11).

## 0x000BEC10 C_vt_003AB578::Open

h7w 33 -> 18 (template climb, 682 builds): CursorSetImage copies uv1 as a CVec2 and subtracts `*pivot * *size` as an
expression temporary (fixes both sprite mulss rows); left: the first text's offset.x load / x store order, one
`sw` mulss a row early, and the first CursorFindTexture's `[ebx+edx+8]` base/index.
FUNCTION: 0x000bec10 ?Open@C_vt_003AB578@@ (MATCH since m22w, 18 -> 0: a dead first expansion of one text and one arrow, see the body; m9w's text forms, now without its `one`; two of the 18 were the harness's own: g_carCursorPos ended where g_carCursorArrowPivot began. History: m17w 18 unchanged, 11 builds on m9w's 3: a do-while for either loop, a `const int &` index in either find or the first loop 3; one counter for both loops 119.
m16w 18 unchanged, 18 builds: the forms that turn the first find (71-120) turn the second find and the arrow size's two products with it;
repairing those with a volatile entry pointer, volatile size reads or shared scale locals 71-190. m12w 18 unchanged, 12 forms of the first find on m9w's 3: byte offsets into the entries 3, an own offset counter 88, `i ? i : i` 95-203, a count test in front 146. m10w 18 unchanged, 25 more forms, best still m9w's 3: the first CursorFindTexture's SIB order;
the entry pointer read volatile turns only the second one, equal arms on address or index 98 and up. m9w, not applied, 3 (77 builds): m6x's form with a volatile read of o.x in its add helper, and for the second text `one = 1.0f`, the font and text stores, then `sw = w * one * height`, the size stores, 1 / w. Left: the SIB order of the first CursorFindTexture's `[ebx+edx+8]`; `CTexDict *const &d = g_feTextures` for both finds turns it but costs the mulss order (120). m6x, not applied, 9: the first text's anchor through an add helper of
its own that reads the global volatile, `*(MATCH_VOLATILE const float *)&o.x + t.x`; left then: the second text's mulss one
row early and CursorFindTexture's base/index. h8w 18, no change: 239 forms of the first text's anchor and the arrow sizes, 21 of the inlined SetImage / SetupFontText / Find bodies; w15b 45 -> 33: the first text's anchor is written `pos[0] * scale + offset`
like the second's: the written operand order of CVec2 operator*(a, b) decides which global the first mulss loads, and
it is INVERTED for this site (written `scale * pos[0]` ours loaded pos.x first, the game loads scale first; the
second text's `pos[1] * scale` loads pos first as the game does); the add's written order and a named anchor local
change nothing, a by-value `CVec2(off.x + t.x, t.y + off.y)` builder 262); permuter 400 s: 45; the rest as below.
f5d (33 -> 33): CursorSetImage's `*pivot * *size` compiles to the same code as `*size * *pivot` (VC orders the
two memory operands itself); the first text's x add and SetImage's size.x * pivot.x are the same tie in opposite
directions (one side loads the global first and takes the just-copied stack slot as the memory operand), and the
first CursorFindTexture's `[ebx+edx+8]` has base and index swapped only in the first of two expansions.
esc337 (45, not attempted beyond reading): every
difference is a scheduler/commutative-operand tie: the first text offset's x add takes offset.x as the
register operand (y matches the other way round), two mulss one row late, `[ebx+edx+8]` base/index order,
and SetImage's size.x * pivot.x loads pivot.x before the size store; esc251: decompdecomp's body (CGt2dFrame::AddChild, CTexDict::Find, SetupFontText and SetImage inlined as forceinline helpers; returns true) and its driver (CFeTexDict::Alloc stand-in, Open's globals defined, the call on 0x556358 as OpenCarShow); was a p567 harness build of the mvploop12 draft)
f40b (33, no change): the extern declaration order of the g_carCursor* constants (block reversed, block above
g_carCursorPos, both) gives identical code, so the operand ties do not follow symbol order; the constants as
views of g_feTune (0x406A30, which overlaps ArrowSize..ColourA) score 103 (scale only) to 207 (all).
Opens the widget: two root nodes (+0x34 the sprites' parent, +0x38 the clip of the three layers at
(0,384) 640x32), per player a name text (strings 0x16E/0x170) on layer +0 and two "CarArrow" images
(dim on layer +1, white on layer +2) at g_carCursorPos.

m22w: never runs. VC numbers the values of an inlined expression at its first expansion, and the first expansion
orders its operands differently from the later ones; the game's code is that of later ones throughout. With one text
and one arrow expanded here, the first FindTexture's index order and the arrows' products are the game's (both needed).

## 0x000BF5F0 C_vt_003AB578::Update

`CVec2 sz(kCursorScale.x * kCursorArrowSize.x * v, kCursorScale.y * kCursorArrowSize.y);`
esc62: operand order = the game's loads

Link-only (RULES p572, esc227): the harness escapes both; in the final link Slot0 scheduled its CVec2
copy's first load ahead of the g_feFade.m_progress read (game: after it). /OPT:REF drops the array.

## 0x000BF860 C_vt_003AB578::Release

FUNCTION: 0x000bf860
MATCH i5x: i4w's null test in the root node's unlink. Older notes (w21d: twin 0xD1440 uses the FreeInline of the TexDict (list-shaped, item frees) which already is what the sprite frees here do; the 8 rows are only the two root-free tails (game `mov ecx,[esi]; mov ecx,[ecx+0x10]` ... `mov edx,[esi]`, ours edx then ecx); the matched out-of-line twin 0x1C1610 ends differently (edx, then ecx after `pop esi`), so it does not show the game's inline-copy register choice (esc563 class); two register swaps in the tail of each inlined root-free (4 lines; ecx/edx order); tried: 4 spellings of the tail, shared list helper, harness FeListFree `if (f = block->next = ..)` tail; suspect: the inlined root-free is another header-inline helper, see ltcg-matching.md esc87 free-list push tie; best score 8; esc325 class: register tie (the free-list push re-reads list->heap into ECX then EDX in the game, EDX then ECX here), skipped)

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`CVec2 g_carCursorPos[2];`
0x00570088 (q33x: from core/zerodata.cpp)
