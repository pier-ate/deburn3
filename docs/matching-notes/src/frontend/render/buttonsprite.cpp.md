# Matching notes: src/frontend/render/buttonsprite.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

matching (o3x): a call that VC drops (every caller passes false). LTCG gives the UV set-up 0xF2010 the frame of a function whose caller
keeps the stack 8-aligned, but its only call left in the game (0x63050) does not align. So I take it that the original program had
a second reference to it in a function with an aligned frame, and that this one left no code; where it stood is not known. By rule
R7b any function with an aligned frame can hold it; SetupButton (CB3Button2dObject::Prepare in the PS2 map) is the one tested.

o3x: written after the PS2 map's CB3MenuImageUVs::_CalculateUV(float x 6, unsigned int); the map does not say what the parameters are
or that 0xF2010 calls it. The flag tests fold away only after VC has decided about unrolling, so the plain `for` loop of 0xF2010
stays rolled (without them: 449 instructions). The two constants have the PS2 map's names, the values are the game's.

## 0x000F2010 InitFeGlyphUvs

FUNCTION: 0x000f2010 InitFeGlyphUvs (MATCH o3x, 6 -> 0, harness and whole-program link. PS2 map: CB3Button2dObject::Construct())
matching (o3x): the game saves ESI at the entry (`xor eax,eax; push esi; xor ecx,ecx`) because LTCG made this function an aligned entry:
it keeps its saves at the entry and trusts the caller's stack. That takes two things (rule R7b): an 8-aligned object of its own, here
`imageSize`, which leaves no code, and a caller with an aligned frame, here RebuildGlyphUvs at the top of this file. KEEP BOTH: the only
call left in the game, 0x63050, has a plain frame, and an 8-aligned local without the second caller scores 0 in this harness (aligned
driver) but 49 in the whole-program link (`and esp,-8`; measured with a dead CVec2, m8r). Without the local the push stands one row late
(6) in all the spellings tried, about 57,000 (docs/research/batches/n10x.md). The loop: a plain `for` over 11 is unrolled (449
instructions) unless the body has a branch when VC decides about it; the flag tests of CalculateUV are such branches.
Converts the glyph pixel rectangles (position + size, 128x64 texture) to UVs. One caller (0x63050).

Literals (q24x): folding the load of a named constant already gives its value the constant's address in the whole program; the game
reads 128 at another file's constant (0x395BE0) and 64 in D3D's part (0x35BF1C).

## 0x000F2140 CFeSpriteDef::SetupButton

FUNCTION: 0x000f2140 ?SetupButton@CFeSpriteDef@@QAEXPBUCVec2@@0H@Z
History (f38c MATCH: the inverse size and the glyph index are the two members of the callback context at +0x20,
written through one `CFeButtonCtx *`, scale first; a context local copied whole 67, glyph first 44). Earlier notes: w21c (twins 0xFB810 SetupBar / 0xC7F10: SetupBar stores `*(float *)&m_28 = a` after invSize exactly like ours, so the twin does not show the early store; 8 unchanged); esc601: an EXTRA early `m_28` store through an `int *` slot right after the glyph
copy (or `int *idSlot = &m_28` before it), with the late plain store kept, puts that early store exactly where the
game's single store is (4, one extra instruction: not a form to keep); with only the early store in any spelling
(slot pointer, char* offset, `spr` copy, const-ref glyph) the glyph/temp slots move (44); permuter 540 s mix: 7 only
via a dead duplicate draw store (rejected); esc573 16 -> 8: invSize stored through a `CVec2 *inv` local; left: the m_28 store,
game right after the glyph loads, ours after the invSize stores; tried esc573: an int pointer for m_28 (16, 8 with
inv too), m_28 before the inv store / at the top / between glyph and inv (44-51: slots), after pos (14), a named
r copied through inv (8); before: esc528 46 -> 16: `m_28 = id` written after the invSize store gives the game's glyph slots ([esp+8]) and temp slots; left: the game schedules the m_28 store right after the two glyph loads, ours between the invSize.x/.y stores; tried esc528: m_28 between glyph and invSize (51), at the end (worse), after pos/colour, invSize per component, inv temp, CVec2(1,1)/glyph (same), glyph decl+assign; esc334 tried glyph copy before the m_28 store (51), copy-construct, a pointer to the table entry, named inv/pos temporaries (46); stack-slot layout only. The game puts the glyph copy at esp+8 and the 1/size temporary at esp+0x10 (the harness swaps them) and computes 1/size.x before loading size.y; convention and stores match; esc46 tried: glyph declared before the m_28 store, glyph = assignment, invSize per component, named inv temp)
7 callers (0xD406E ... 0xD45CD).

The bytes at +0x20 are the draw callback's context (DrawFeButtonSprite reads them as a CFeButtonCtx).
matching (f38c): both members written through one context pointer, scale first; the game then schedules
the glyph store right after the glyph loads and keeps the copy at [esp+8] (8 -> MATCH)

`RebuildGlyphUvs(false);`
matching (o3x): see the helper

## 0x000F2220 DrawFeButtonSprite

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
(q31x: from core/vecdata.cpp; made by constructors, so that they lie in the block of the constant vectors as in the game)

`CFeUvRect g_feGlyphUvB[11];`
0x00572218 (q33x: these two from core/zerodata.cpp)
