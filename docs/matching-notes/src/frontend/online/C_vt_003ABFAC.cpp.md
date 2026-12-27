# Matching notes: src/frontend/online/C_vt_003ABFAC.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

A field of widget `w` by offset. A macro, not CFeWidget::Raw<T>: in a function this large VC stops expanding the
template member and calls it out of line, the game has none of those calls (i6o).

`CFeTexDict &dict = g_feFade.m_texDict;`
p8x: here and in NewSprite (Activate 5 without: base / index order of the layer address)

CFeSpriteSetup::SetupBar (0xFB810) expanded in place. The reciprocals are taken from the parameters, not from
`size`: the game loads 1.0 afresh for each of the two divisions (0x91562, 0x915ED; 82 -> 22).

m56x: one assignment, as in SetupBar itself. g_barHeight is escaped in the whole-program link (SetupBar matches only
like that), so a read of it behind the store of invSize.x is a second load there: 64 (m39x's word-by-word copy).

`float *lo = (float *)&bar->m_28;`
m39x: a store through a pointer of its own stays in front of the later ones

m56x: a pointer of its own again: every earlier store gets one more successor in the scheduler, which puts the store of
invSize.x (priority 26 -> 27) in front of the second division (26), as in the game (6 without it).

`&g_feFade.m_white);`
m20s: 0x557990 under the name the rest of this file uses (16 -> 14)

## 0x00090FC0 COnlineScreen3ABFAC::Activate

m4p (16): the bar's stores through a range pointer 25, AssignRef 33, other orders 76-164, eight places for BLOCK_BORDER 62-95.
m10l (16): 46 more forms of SetupBarHere's stores and arguments (volatile, border, AssignRef, order) 16-164.
FUNCTION: 0x00090fc0 ?Activate@COnlineScreen3ABFAC@@ (MATCH m39x 14 -> 0, three changes in SetupBarHere computed with
tools/schedorder.py: priority = height + number of successors, ties by source order. NOT in the whole-program link:
64 there (14 before), the two loads of 1.0f are joined in XMM7; cause open, not the symbol pad (0 at all 64). History: i6o 918 -> 16, with one behaviour fix (the down
arrow's y): the set-up of the matched Setup 0xE2D80, block takes with the early return, the row sprite through a
pointer array, no Raw<T> calls, the box width by value, the reciprocals from the parameters; harness: the real
SetupTextBox (XMM0-5 only) and Func_E3140's clobbers. Then left, both in the bar: the place of `divss xmm6,xmm5`
and of `[eax+0x28] = a`. Older: 942 (w34a, was 1133; skeleton 366 -> 314, insns 533 -> 579, game 613): SetupPanelEx (ShowPromptBox) and SetupBar (SetupBarHere) expanded in place as the game does (1133 -> 1042), the five-text heap loop as `int n = 0; do {..} while (n < 5)` (a for loop is fully unrolled, the game's stays rolled `mov esi,5 .. dec esi; jne`: 1042 -> 982), the six list items through their own `SItem *` locals (950), the row sprites through a `CFeSpriteDef **` base (the game indexes [edi*4+abs], not a walked pointer: 942); left: the heap-loop / list-pos stores order (game stores m_pos/m_count first), `lea eax,&m_pos` before `lea ecx,m_items`, the first arrow image's colour/y evaluation order, the shared panel tail of the two ShowPromptBox arms. Earlier: structure, callees, conventions, frame (and esp,-16, sub esp,0x28), the five inlined Allocs and both text-box arms follow the disassembly; ~590 diff lines are register homes/schedule (game: heap loop counter in ESI, widget constants hoisted into XMM5/XMM1 before the Alloc loop, `this` fields written in a different order); tried: heap pointer local vs += form, inline Alloc stand-in + -inlT90 harness link, two ShowTextPanel arms; esc625: `g_feFade.m_strings.m_next += 0x20` on the global (esc624) gives the game's copy-then-add in both heap blocks, 1188 -> 1133)
Makes this the current screen: the five room names (from the lobby, or the account form's name when `a`),
the list widget over them and the text box on its panel (`b` picks the prompt text). this = EBX.

i6o behaviour fix: the down arrow sits below the LAST row, no `* 0.0f` as for the up arrow (0x91447: mulss pitch;
addss [+0x40]; addss [0x57190C]); the draft put it over the top row (the same slip as esc473's in Setup).

## 0x00092140 COnlineScreen3ABFAC::CloseCursor

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
