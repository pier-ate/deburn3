# Matching notes: src/frontend/widgets/widgets_011.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

m31w (rules 200, 208): named constants; the number of names decides the operand order of the row products. Harness: 6
to 8 names 9, 9 to 18 names 29. The link turns the same product between 8 and 9 names (seen in scratch copies; this text's
own score in the link is not measured). p8x: the font as a member of g_graphicsManager counts as one name more (29), so the row
text's height 27.0f is a plain number now (0); with g_feFade as one object the bars' height 28.0f too.
(q15x) krHintTitleHeight, krHintTitleWidth, krHintBarWidth and krHintCapWidth are among the constants above.
(q37x) kHintTitleSpacing is a name of the function: the game's file has no 1.5 among its constants, and a function's name leaves none.

## 0x000EDDC0 Func_EDDC0

FUNCTION: 0x000eddc0 (matched m35x 9 -> 0, 13 builds: the dead read of s_textStep.x in front. Older: m31w 44 -> 9, 60 builds: names, harness pool (common/litpool.h), the text row without its helper. Left, one product: the text row's
x (game a copy of i times s_textStep.x from memory, ours the step loaded first). With 9 or more names x is right and y turns (29). m28w 44 unchanged, 27 builds: `off + base` against `base + off` follows the symbol numbers: one named constant or one pool constant less turns more sums the wrong way (70 / 72), none turns the
text row's; the table as one object per value 132, the text row without the helper 69, other forms of the last row's sum 60-161. m20w 46 unchanged, 23 builds: the last row's product through scale helpers or named factors on m6x's 28 form 49-482. m13w 46 unchanged, 7 builds: table rows by template index or read field by field 57-330. m9w: 42 forms on top of m6x's, none below 28. m6x, not applied, 28: both `product + base` sums through an add helper of their own whose
left operand is a volatile read, `*(MATCH_VOLATILE const float *)&t.x + o.x`; left then: the last row's product and the two
base/index orders. i3x 92 -> 46: the row's end cap is 500 wide, not 110 (behaviour), and the row image's
size comes before its pivot; left: the operand order of `off + base` in the text row and of the row placed again, two
base/index orders; ~600 builds of row helpers, sums and Get(). h16w 275 -> 92: (1) the header sprite is read again from w->m_0C after the loop
(0xEE36B; frees a spill slot: every stack slot is the game's now, 197); (2) the table read as a CVec2 array (140); (3)
the operand order of each row sum on its own (92; it is the source order or the order VC keeps, per site). 1900 builds.
Left: the homes of 1.0 / 0.5 / zero / 1.2 in the loop, y of the text row and x of the final row, two base/index
orders. h14w 346 -> 275: `line` is a reference to the stored slot, re-read at each use; as the text local 362, through an array pointer 382-490; one-step edits below 275 gain 1-5 each, not kept; older: h12w 451 -> 346: (1) `(float)i` at each use instead of a `float f` local gives the
game's `movaps xmm0,xmm4; movaps xmm1,xmm0` copies; (2) the text and pair slots are indexed by i, no walked pointers
in the source; (3) `textLayer` is a local beside `layer`; (4) no CONV_STACK pin. Left: the game reads the layout
step as mulss's memory operand and adds the base from memory (ours loads both first; `step * i + base`, a scalar on
the left or CVec2(i, i) change nothing), XMM homes of the constants, slots. Older: w53a 602 -> 451: (1) the sprite is allocated BEFORE the CVec2 locals it is set up with (text anchor/pivot after `*texts = text`, the header and end images' pivot/size after their Alloc: the game calls Alloc first and builds the constants after, ours computed them ahead of the call; 602 -> 575 -> 503); (2) the clip block copies `CVec2 at = line->pos` beside `sz = line->size` (the game moves both through memory: 503 -> 479); (3) the layout row's bar uv pair is indexed `s_layout[10 + 2 * i]` instead of a walked pointer: the loop test becomes the game's `cmp eax, 0x408820; jl` (a signed int IV) while texts/pairs stay walked (frame 0x100 -> 0x110, still 479 -> 472); (4) pivot/size pairs declared size first (hdr/end/bar/cap), the game's store order (472 -> 451). Left: the game's `movaps xmm0,xmm4; movaps xmm1,xmm0; mulss xmm1,[0x4087c8]` form of f * layout (VC canonicalises every spelling of L2 + L3 * f: CVec2 operator*, CVec2(f,f) * L3, scalar lane forms, a helper with s * v.x / v.y * s all give the same code), 1.2f hoisted into XMM6 in the game (ours reloads it per iteration), the frame (ours 0x110, game 0x100: one extra hoisted pair), the Find/layer slot homes. Older: w49u re-measured 602, no change kept: `L3 * f + L2` and `CVec2(f, f) * L3 + L2` for the row positions are the same code (601-602; VC canonicalises the operand order); the game takes the layout floats as memory operands of copies of f (`movaps xmm0,xmm4; movaps xmm1,xmm0; mulss xmm1,[0x4087C8]`, y: `movss xmm1,[0x4087CC]; mulss xmm1,xmm0`) while ours loads each constant first and multiplies by XMM4; the game's loop test is replaced by the bar-uv IV (`cmp eax, 0x408820; jl`) with i kept in [ebp+0xC], ours tests i. t9 627 -> 602: textScale written as one CVec2 (`*(CVec2 *)&t->textScale = CVec2(1.2f / size.x, 1.2f / size.y)`, the game's divss/movss [tmp]/mov [esi+0x30] pair); w32f 775 -> 627: layout positions as CVec2 operator chains, the bar and cap sprites allocated before their positions, walking pointers in the loop header (docs/research/batches/w32f.md). Earlier: esc567 825 -> 820: the driver no longer escapes &g_textBank (tools/escprune.py); frame0x88 vs the game's 0x100: the game spills every CVec2 operator temporary through memory (movss [ebp-N]; mov r,[ebp-N]) and loads g_feTextureId/g_hudTextures into EBX/ESI at entry with w in EDI; same call sequence, text/image order, layout table and clip block; tried: CONV_STACK(w) (fixed ret 0xC and the stack w), locals copied from the globals at the top)
w61b: re-measured 451 (no change kept). Tried: a separate `int headLayer = layer + 1` for the head Alloc (VC CSEs it:
451 unchanged). xmmclobber.py: 0 differing callee pairs. The game hoists SIX constants into XMM before the loop
(110.0 XMM0, 1.0 XMM2, 0.5 XMM7, zero XMM1, g_fe_571E20 XMM5, 1.2 XMM6; 28.0 / 500.0 are loaded late) and keeps f in
XMM4; ours hoists the same set into other registers (0.5 XMM6, zero XMM7, 571E20 XMM0, 1.2 XMM1) and multiplies the
layout floats as `movss xmm0,[Lx]; mulss xmm0,xmm4` where the game does `movaps xmm0,xmm4; mulss xmm0,[Lx]` (x) and
`movss xmm1,[Ly]; mulss xmm1,xmm0` (y).
Builds the loading screen's hint panel: the header text (kind 2: the whole caption), or a random
caption (kind 0: 14 of three lines from text id 0x2F2, kind 1: 10 from 0x904) / the given one
(textId) as header plus two lines, each with a bar behind it and an end cap.

m35x, needed for the match: a dead read, no code. It gives s_textStep.x a lower symbol number than the row loop would, so the
row's `x * i` takes i first and `y * i` takes y first, as in the game (operand order follows these numbers).

h12w: (float)i is written at each use (no `float f`): the game copies the converted value per product

`CVec2 capSize(krHintCapWidth, 28.0f);`
i3x: 500 wide, like the end image (0xEDF56 loads 0x3A2808), not 110

`CFeSpriteDef *&line = ((CFeSpriteDef **)&w->m_18)[i];`
h14w: a reference, re-read at each use (346 -> 275)

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

---- C_vt_003AB548.cpp until q2x (tools/filemerge.py) ----
esc449: CFeTexDict::Free (0x1C68C0, FeFree) expanded at all seven sites, as the game does: a TU-local
copy of its body (the same as CFeTexDict::FreeInline, frontend/feheap.h).

Frees both blocks of a pair. h18w: a helper of its own, because the game turns the first block's pointer into its
header with `sub eax, 8` (0xEE4C5): VC does that where the freed pointer is not the value the caller tested (with
the frees written out behind the test it is `add eax, -8`: 122 forms).

## 0x000EE490 C_vt_003AB548::Release

FUNCTION: 0x000ee490  (harness match since h18w: FreePair for the first pair; h13w 52 -> 3: FreeInLoop in the pair loop, ReleaseFree for the singles; older notes: esc449 348 -> 52: all seven frees expanded through the TU-local ReleaseFree copy, `upper = layer + 1` named, the pair loop as a pointer walk with a count-down (the game keeps 2 in a slot); left: inside the loop ours hoists (layer << 4) + 4 out of the lea (`add esi, 4`) and a `sub eax, 8` / `add eax, -8` pick; earlier: layer+1 is kept as a value and +4 stays in the lea in the game; here (layer+1)*16 is folded and registers differ. Closer with FeFree as the inline CFeTexDict::Free)
f38n (still 52; docs/research/batches/f38n.md): with a two-pointer ReleaseFree (`slot = &dict->m_layers[layer];
list = &slot->blocks;`, heap accesses through slot->blocks.heap) the pair loop's rows match, but the three
conditional singles behind it then take the slot as base ([esi+8] / [esi+4]): 75. One body gives either the loop
or the straight-line singles (22 forms, build/agent_f38n/both.py). See 0xCD560's note.
Slot 1: free every block. Pair members are freed together when the first one is set.
