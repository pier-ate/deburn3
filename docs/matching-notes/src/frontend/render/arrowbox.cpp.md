# Matching notes: src/frontend/render/arrowbox.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

render/arrowbox: the game's source file of row 329 of config/xcu/header_profiles.csv. Part of buttonsprite.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

`const float krArrowWidth = g_sideArrowHeight;`
0x005723DC 15 the up and the down arrow: the side arrow turned (q28x: 0x2B4E60)

## 0x000F24A0 CFeSpriteDef::SetupFlagBox

matching (i3b): the wrapper's two reference parameters count as symbols of DrawFeFlagBox (see its note).

## 0x000F2570 DrawFeFlagBox

FUNCTION: 0x000f2570 DrawFeFlagBox (i3b 6 -> MATCH: which operand VC loads first in `[mem] * [mem]` depends on how many
initialised locals, inline parameters and temporaries the function has, not on the source order of the product: N dead
`int u = 0;` locals flip the products one after the other (N = 22 matches). AddVec2 at the four `c[1] =` sums and the first
product as size * K gives the right number without dead locals. Older notes: w51g 6 unchanged: the third static's x row (`movss xmm0,[0x572438]; mulss xmm0,[esi+8]`, game: K2.x loaded first) is not reachable by source order: a file-local forceinline `r.x = K2.x * size.x; r.y = size.y * K2.y` helper (game's mixed operand order) keeps the size.x-first load and flips later products: 30; w51b 493 -> 6: the five statics are each initialised where they are
declared (own guard bit 1..0x10 of 0x754BE0; the old `static bool s_init` flag gave one guard and a 200-insn shape), from
CVec2 products (`size * K` expression temporaries: the game's [esp+8]/[esp+0xc] copy before the static stores); the
fifth static (0, 0) is written and never read; c is an 8-element array whose c[2..7] the game fills with
(pos.x + off1.x, pos.y) and never reads (frame 0x68; stores kept because c escapes to Draw2DRects); cells 2-4 are
`c[1] = c[0] + size`; w51b 78 -> 6: the six copies are `CVec2(cx, cy)` of two float locals (`cx = pos.x + off1.x`,
`cy = pos.y`; the game loads pos.y first and keeps both in XMM), as one repeated expression 78, a loop 84, a `corner`
CVec2 151, pos + CVec2(..) 39, a `dead[6]` local or a pointer walk: the array is deleted as dead. Left: 2 operand rows,
the first multiply of the third static (the game loads K2.x first and then mulss size.x, ours size first; every
operator form of the product gives the same code, the explicit `CVec2(K2.x * size.x, size.y * K2.y)` 81, a
`CVec2(K2.x, K2.y) * size` 30; the operand order of the products depends on the rest of the function, so re-check
it after any change: build/agent_w51b/combo.py flips them per static)
f38c: the game's dynamic initialisers run K2 (0x572438), K0, K3, K1, so K2 is the first of the four defined in
the original; declaring the externs in that order changes nothing (6). build/agent_w51b/combo2.tsv: all 16
operand-order combinations of the four products score 6, so the source order of `a * b` is not the lever.
Draw callback of SetupFlagBox: ctx points at the four flag bytes (+0x20). The cell geometry is
computed once from the first box drawn (function statics 0x754BB8..0x754BDC, guard 0x754BE0).

`const CVec2 &k = kSideSize;`
matching (p8x): one name more, since the two colours are parts of one object (24 without)
