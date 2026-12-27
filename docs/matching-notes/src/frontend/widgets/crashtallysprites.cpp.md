# Matching notes: src/frontend/widgets/crashtallysprites.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`extern const char kStrikeTexture[] = "HUD_Strikeout";`
0x00395580 (p5x: a constant array in the game)

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
(q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.

Calls Setup from a frame with no aligned object (keeps Setup's this=EAX register entry, esc44).

## 0x000B6ED0 CFeTallySprite::Setup

FUNCTION: 0x000b6ed0
f3b 6 -> MATCH: all five tail stores (x, y, time, state, flags) go through ONE pointer to the sprite's +0x20 block
typed as its own struct (STallyData); with the pair pointer for x/y only and the sprite's own m_28/mode/kind
members the invX store came before `xor cl,cl`. 120 permutations of the five tail statements on the old form: none
below 6. History (NONMATCHING esc573 8 -> 6: invX/invY through one int-pair pointer local (colour, then draw)
puts the draw store after the xorps like the game; left: the invX store before `xor cl,cl` (game after); tried
esc573: three separate pointer locals (11), with draw after colour (7) / last (12), y first (9), m_28 pointer only
(8), pair + m_28 pointer / pair at the top (6), pair y-first (9), pair by value (8), `mode = kind = 0` (8), mode/kind
first (21) / between the pair stores (20), m_28 between (10); permuter 600 s on the old form: 8. Before: score 8,
only the draw (+0x3C) store's slot differs: the game stores it after xorps, before invY; draw after colour puts it after invY, draw before colour (current) puts it before the colour movaps; sv46: also tried draw first/last, after invX/invY, after m_28, invY before invX (all worse, 3-7 lines vs 2); esc274: SetupScaledRect's shape (pos local + fn local, 8), no CONV_STACK (8), m_28 before draw / invY first (worse), the real SetupRect body linked for cross-file inlining (29); suspect: the store run is the inlined sprite-init shape of another helper, scheduler tie; esc324: not re-tried (class: scheduler tie; game order colour, xorps, draw, invY, invX, m_28); best score 8. Earlier notes: this arrived on the stack once (ret 0xc), now EAX/ret 8 OK; esc81: +0x28 is stored as a float (xorps; was an int 0); tried: ALIGNED_FRAME callers for AddTallyRow/Rebuild in the driver (no change), draw/m_28 stores first or last, CONV_STACK on invX/invY on and off, named white vs c.x=c.y=.., static vs extern draw callback)
w20c (still 6): the twin 0x4B1C0 InitGlow has no inverse-size/byte stores, so nothing to port; also tried x stored
last (21), pair around m_28 (19), int[] pair with mode between (17); stmtsweep 0xB6ED0: 39 variants, none below 6
(8-9 worse). Only the xor cl,cl row vs the invX store differs (game: invY, xor, invX).
A sprite record at anchor - pivot * size, white, with the caller's inverse size words.

matching (f3b): the whole +0x20 block through one typed pointer (see the note above)

esc602: IntToWStr through an inline candidate. DrawTallySprite's direct call took IntToWStr 0x1B2EF0's dst out of
EAX for the whole program (keep-ddmin round 2 named this object, stubbing named this function). esc600's rule.

The digits' size on screen: a returned value, which gives the text part the game's slots (m19w).

The sum of two vectors that are both in memory, the first one loaded first, as the game does (m21w, 0xB6F90).

## 0x000B6F90 DrawTallySprite

FUNCTION: 0x000b6f90 (MATCH m21w 147 -> 0, 39 builds: g_font read volatile at the glyph loop and at the last texture, there as `tf ? tf : tf`, which takes it out of the EAX / ECX / EDX
rotation; `(sc.x * one)` in the cos and the bit-4 products; the ring fade's store after col1's; AddFirst; the glyph offset as `gl * offset`; `step` declared early. m19w: the glyph scale from an inlined helper.
History, all of it before the match: m10w 196 -> 190, 40 builds: glowOn is set before the two glow sizes. No change: the 2.5 product as a statement
of its own, ScaleRef for the fades; half / centre / offset / rect / uv locals split 190-458. m4x 199 -> 196: 2.5 read from g_k3A2D50. m2x 217 -> 199, ~135 builds: the first character read in each arm, the glyph scale as ts, product,
product * 0.7 component by component, `step + off`. Left: (1) slots: the game has `off` at [40] sharing with the head's `size * 0.5f`
temporary and ctr at [58], ours the other way round plus one slot more; its text buffer lies behind all 16-byte vectors; gl shares
sc's slot; (2) g_graphicsManager.m_font is loaded only where it is used in the game, ours hoists the loads of the glyph loop and of the texture onto the
loop's edges (both read through a volatile pointer: 194, not kept); the loop as an inlined TallyRects helper 429-527;
(3) sc.x * k and the two fades of bit 0x40. k3x 241 -> 217: the character is a plain local (no CONV_STACK), the text pointer set after the glyph scale, the font re-read per glyph; i7x 282 -> 241, ~620 forms: the text's drop as a named CVec2 before the sum, Cos through ScaleRef, a local font for the first glyph; i6x 691 -> 282 (missing / extra rows with slots masked: 265 -> 47): text part in a block
with its own locals, whole CVec2 expressions, sc scaled through ScaleRef; a named CVec2 for each intermediate value (half,
adv, pos) gives the game's slots (374 -> 282). Left: mostly slots, g_graphicsManager.m_font hoisted out of the glyph loop. Older: w48k: the harness CTexDict::Find stand-in had this=EDI (conv DIFF(regs); the game's is ESI, ret 4): now the real texdict.cpp body + crashtallysprites.stricmp.nogl.cpp (conv SAME), which scores 819 against the old source (the source had been tuned against EDI; w45b/t10 saw the same 761 -> 819); then cp / up declared BEFORE the text buffer (the game loads `mov esi, 0x49fad0; mov edi, 0x4a0ab0` right after the `cmp number, -1`) and the buffer written only in the `number == -1` arm (`"1/2"` stores) with the digits in the else arm (the game's two arms, no buffer init before the branch): 819 -> 766. Tried: `float ux = g->uv.x; if (!(ux < 0))` (the game compares a register copy of uv.x with the zero in XMM3: 768, reverted). With the faithful Find the remaining gap is spr = EBX in the game (ours EDI), the ring flag in a stack byte, ts.x * size.x operand order; the old 761 note follows. w45b re-measured 761 (insns 577, game 593), no change: the text part's gap is the allocation, the game keeps cp / up in ESI / EDI (`mov esi,0x49fad0; mov edi,0x4a0ab0` before the first glyph), n in [esp+0x2c], the text pointer in [esp+0x4c], reads ctx again from [ebp+0xc] for `number` and re-reads g_graphicsManager.m_font ([0x4d6180]) at every Find in the glyph loop; ours hoists font into EDI (cp in ECX, up in ESI) and fx into EDI before it; tried: `font` as a macro over g_graphicsManager.m_font at every use, `number` read through `(STallyFx *)ctx` (both 761: VC CSEs the global / the param load); left: those homes (the 16 insns ours lacks are the game's per-glyph reloads), the head 0.5 constant in XMM5; earlier w44b 946 -> 761 (insns 562 -> 577, game 593): every rectangle is built as `rc.lo = ctr - ring/glow/CVec2(sx, sy); rc.hi = ctr + ..` (CVec2 operators: the game's movss to a temp slot + dword copies; the scalar x/y form had none of them: 946 -> 850 -> 813 with the main rect, 892 when the uv rect stayed CVec2(0,0)/(1,1) temporaries: the game stores uv.lo/hi as four scalar movss, so uv is written field by field); `float sy; if (bits & 4 ..) { sy = sc.y * w } else sy = sc.y;` (the game loads sy after computing w: 813 -> 810); the strip loop writes `*cp++ = pos; *up++ = g->uv; *cp++ = b + pos; *up++ = uv1` (two pointer increments as BuildFeTextRects: 810 -> 770); `CVec2 ts = font->texSize; gl = ts * spr->size` (ts.x * size.x operand order: 770 -> 761); tried and reverted: a named `CVec2 anchor(ox, oy); off = anchor - CVec2(mid, h35)` (the game keeps the sum in memory slots [0x60]/[0x64], ours stays in registers: +8), g_graphicsManager.m_font re-read at every use instead of a `font` local (+4, the load stays hoisted); left: bit 1 / bit 2 / bit 4 arm register homes (game 0.5 in XMM5, spr=EBX ctx=ESI; ours 0.5 in XMM7, ctx=EDI), frame 0xc4 vs 0xb4)
i3x 766 -> 691 (~200 climb builds, build/agent_i3x/b6h.py): sc scaled in place instead of sx / sy locals (the
largest step), glowSz exposed, the text pass with locals of its own. Left: spr in EDI because the ring flag takes BL
(game: spr = EBX, the flag in a stack byte; CONV_EXPOSE(ringOn) moves the flag but not spr: 714-736), frame 0xA4 vs 0xC4.
Faithful transcription of the 593 instructions (harness window now spans the whole function). Differs in
register allocation (game: ebx=spr, esi=ctx, constants 0.5/1.0 in xmm5/xmm2; ours xmm7/xmm2, spr in edi) and the
frame (game 0xc4, ours 0xd4: the game shares the rect/uv/text-colour slots more). g_fe_56FB90 and g_fe_56FC3C are
set by initialisers (0.0 in the image): their real values are not read yet.
Tried: dword-copied half-size locals vs scalars, movaps colour copies, reusing col1/col3 for the text colours.

`float one = 1.0f;`
`* one` picks the factor a product is formed in; no instruction (m19w)

`glowOn = true;`
m10w: before the two sizes (196 -> 190)

`sc.x = (sc.x * one) * Cos(q4);`
i3x: the half extents are scaled in place

i6x: the number is drawn inside a block with locals of its own; the ring flag then leaves EBX to `spr`

`const UTF16 *p = buf;`
k3x: after the glyph scale, as the game (0xB75F5)

## 0x000B79A0 CFeTallyObj::Init

FUNCTION: 0x000b79a0
esc307 MATCH: the m_v zeroes as a `for (j < 2)` loop over the two columns (the layer stores no longer sink past
them: 25 -> 9) and the driver's untrusted call moved out of the aligned HarnessEntry (R7c: the address-take
there made Init AE, so it got an EBP frame instead of `and esp,-8`).
f38x (whole-program MATCH): the zero is a CVec2 TEMPORARY passed to an inline setter, not a named local. Both
give the `and esp,-8` frame with no local here, but a named CVec2 also makes Init a callee its callers align
for, and in the link Open 0xB5770 (aligned through C_vt_003AC0A4::Slot0 0x72CC0) then gave it an aligned entry:
no `and esp` (score 9). With temporaries in both, Open and Init realign for themselves as in the game.
History: (the game's Init has an `and esp,-8` frame with no local: esc5 (R7b) its only caller 0xB5770 realigns for itself and gives it no aligned entry; the harness reproduces the frame with an address-taken caller (no aligned helpers) plus field-wise zero stores and a deleted CVec2 (score 16), but then m_layerA/m_layerB are stored after the float zeroes; tried: named CVec2 local (spills, sub esp,0xc), field-wise copies from a named local, dead CVec2 local, aligned caller helpers in the driver (one and two); esc254 from ddc 101 -> 25: driver reaches Init through ALIGN_UNTRUSTED_CALL with layers from m_layerW (registers) + `CVec2 zero` with component copies; left: no `and esp` and the m_layerA/m_layerB stores sink after the zeroes (= ddc 25))

`CVec2 pivot(g_k3B1684, 0.0f);`
the game loads its 0.5 from 0x3B1684 (esc255 from ddc)

## 0x000B7A30 FeTallySetMode

FUNCTION: 0x000b7a30 ?FeTallySetMode@@
h11w MATCH (394 -> 0): the cases stand in the order of the game's jump-table arms (9, 12, 13, 10, 11) and every one
ends in `return` (cases 2-4, 11 and 12 decide it: they pick which arm keeps the merged prompt tail).
Sets the tally's prompt state: `mode` selects the prompt style / the row-slide set-up (0-13).

## 0x000B7E60 CFeTally::Update

FUNCTION: 0x000b7e60 ?Update@CFeTally@@QAEXM@Z
h11w MATCH (210 -> 0): each new centre is a named CVec2 the half size is taken from, the free of the other sprite goes
through a helper with the slot by reference (the game reads the slot again after the test), the growth is scaled by -0.5
in place, and the first slide's half vector is a function-level local (with a temporary at all six places: 9).
Per-frame update of the tally's prompt rows: pops the row sprites in over time, then slides the
two extra sprites (m_extra) off screen.

## 0x000B8730 CFeTallyObj::RebuildPair

`CONV_STACK_ASM(parent);`
esc693: the game reads it from [ebp+8]; the whole-program link passed it in EBX

==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
address order; .bss in predicted name-hash order (docs/research/bss-order.md).
