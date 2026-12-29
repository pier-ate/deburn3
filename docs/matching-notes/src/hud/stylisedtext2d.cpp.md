# Matching notes: src/hud/stylisedtext2d.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`extern const float g_k389DD0       = 0.51f;`
0x00389DD0 (q37x: the copy all code reads)

0x5DFD0 (scale=EAX, view on the stack): lays the text out in g_2dCorners and returns the number of corners
(0 for none). (q35x) The width is read from the last of them, `g_2dCorners[n - 1]`; until now from a table g_uiFadeTable of our own at 0x49FAC8, one
entry in front of the corners, whose memory nobody wrote: every prompt text counted as one character wide.
The three draw callbacks: placeholders.

## 0x0005AA60 CHudSprite::SetPromptText

0x1C7710 (corners=EAX, colour=ECX, the rest on the stack): queue a textured polygon (hud/hudwidget.h's
HudDrawPoly; cg1/twod.h declares the same function). Declared in the game's order (esc99/esc100, R9:
the callers set up the corners' EAX before a stack colour's ECX).

The prompt callbacks' constants by name (n14x), as in the game's list of this file at 0x389D90: 0.4, 0.5, -0.2, 0.036, 0.1, 0.5, .., 1.6, 1.5, ..
0x5AC20, 0x5B670 and 0x5C380 all read 0.036f from there (0x389D9C), the others from the literal pool.
The list also has the far shadow's 0.1 and 0.5 (0x389DA0) and the swell's radius 1.6 (0x389DD4); they stay literals or kPromptHalf here: every name with file scope that is
used in this file moves the index of g_2dScratch by one, and 0x5C380's two loads at the loop end stand in the game's order only while (index & 3Fh) is 2Ah..3Fh.
(q37x) krPromptShadowDistance (0x389D9C) and krPromptSwellScale (0x389DD8) of the list itself, no second pair of names.

## 0x0005C380 StrikeSpriteDraw

FUNCTION: 0x0005c380 StrikeSpriteDraw (m10h 122 -> MATCH: the two colours are two vectors, not one struct. Slots of locals with equal
use counts per byte are ordered by an unstable sort, so one more or one fewer local in memory permutes all of them. History:
m7c 122 unchanged, 43 forms: ours has two alignment holes of 8 bytes, the game puts
{o0, s1} and {o1..o4} together; a third vector for the sheared point gives the game's frame (149, slots only). m5c 124 -> 122: the quad pointer set before the random seeds, b before a. Only
stack slots are then left: with s2.x for s1.x in `sx` no other row differs and the frame is the game's 0x154, but the
score is 143 (the slots of the temporaries; 26 forms, names do not matter). i2d 137 -> 124: the edge factors in a vector, as in PromptDrawA; the instructions agree now, left: 82 stack-slot rows (frame 0x164, game 0x154); 15 forms of the shadow colours, blocks and random generator: no change. h18d 180 -> 137: the edge offset as one vector that is scaled, copied and then sheared in place (~90 forms). h15d 180, whole-program link 240 -> 185: the two colours in a struct. h13d 188 -> 180: the edge size from a helper that takes the size by reference,
the black before the offsets, uvs written at each call (~560 forms climbed). h7d 232 -> 193, harness only: SetPalette's stand-in is opaque (it was a leaf,
so XMM values stayed live across the flush path), as in the whole-program link. No gain from ~1,500 forms of the offsets, shadow
colours, loop and strip helper. Left: ours' frame is 4 slots smaller, ex keeps two loads folded into mulss. h2k 338 -> 232 (351 -> 338 came with Draw2DTexturedStrip's unpinned convention): ex/ey are scalars (no `w` vector: its copy-out was four extra movs), shear one statement per product, s2 built before s1, `ff = fade * fade` with the slide sum in two statements and shadowB.w stored before pos.y (VC factored the one-expression form), and `count` itself counts down (the game has one slot, [esp+0x3c]; ours copied it to `remaining`); left: cols and everything above them 0x10 lower than the game's, s2.x low at [esp+0x30] in the game, 1.0/0.0/halfBlack in XMM3/XMM4/XMM5 (ours XMM4/XMM5/XMM3) with halfBlack reloaded at the loop head, one 0.036 constant register for both products; no gain: declaration orders of col/shadowA/shadowB, uvs first, s1/s2 field by field or built from each other, black before shear (265), inv after the set-up (263); w60f 381 -> 351: (1) the five strip origins are by-reference arguments of the forceinline StripAt, which copies each into its own local before taking its address (the game ranks them as an inlined helper's locals: o1..o4 end up contiguous at 0xE8..0x100, o0 at 0xC8, next to the game's 0xF0..0x108 / 0xD0; a function-scope `CVec2 o[5]` ranked them low, 0x58..0x78); (2) `CVec2 w = CVec2(view->scale, spr->size.y) * 0.036f; ey = w.y; ex = spr->size.x * w.x` instead of two scalar products: the game loads 0.036 once into XMM3 for both products and the frame grows by 0x10 to 0x154 as the game's (the scalar form is 0x144: 363, 109 stack-slot rows; this form 60 stack-slot rows but 363 insns vs the game's 352: the CVec2 copy-out adds four movs); a leftover dead `CVec2 o[5]` after (1) scored 347 (dead: removed); left: the game's col/shadowA at 0xC0 / 0xD0 and shadowB at 0xE0 are 0x10 above ours, the fade>0 block and the copy-outs of w; w49i 384 -> 381 (the five strip origins in one function-scope CVec2 o[5], same as five scalars-in-one-statement locals); slotrefs: the game keeps o1..o4 contiguous at the TOP of the frame (0x100..0x11C, after the CVec4 cols/Lerp temps) and o0 at 0xE0, ours puts them low (0x28..0x3C) below cols (0x60 vs the game's 0x40) = 0x20 more bytes in front of cols, the Lerp hidden temps (0x7C vs 0x5C) and inv (0xDC vs 0xA0) follow; no declaration/scope form moved them; esc451: 615 -> 430, frame now 0x154 as the game: the LerpCall
tints passed as unnamed expressions (a named `tint` local made ours convert with fild/fmul/fstp; the game
pushes a slot and writes cvtsi2ss/mulss into it), e2 = CVec2(ex, ey) * 2.7777779f and the five shadow origins
as CVec2 operators (o0 = e2 + pos, pos +- s1/s2 with s1 = (sa, ey), s2 = (sb, ey): every one goes through the
game's int copy-out), shadowA/B assigned with .v (movaps, not the memberwise CVec4 copy); left: slot layout
(cols at [esp+0x40] in the game) and the fade>0 block's register use. Older note: first build only, frame 0x114 vs 0x154: the out-of-line Lerp (0x340E0) is called with a/b/t on the stack in the game but the header inline's COMDAT copy gets b in ECX here; the game also builds the shadow colours/origins through CVec4/CVec2 temporaries (stack copies) that ours folds; tried: one build only, no stand-in Lerp possible (LNK2005 against the COMDAT copy))
Draw callback of the faded text sprite (prompt type 3): the glyph quads from MeasurePromptText are
drawn six times (a drop-shadow ring in black, then the text in its fading colour pair), each
quad skipped or faded by a random dissolve value.

`CVec2 edge(view->scale * krPromptShadowDistance, krPromptShadowDistance);`
i2d: a vector, 137 -> 124

`CVec2 e2 = s2 * 2.77777791f;`
0x4031C71D at 0x3B1FD0 (esc208: 2.7777777f is 0x4031C71C)

HAND-ASM: the asm Lerp with only `a` through a pointer local and `b` named directly in the asm
(C_vt_003AB500's LerpSpillA, esc380): DrawGradientQuads' palette fade spills `a`
(`mov [esp+0x1c],eax; mov esi,[esp+0x1c]`) and loads the constant white as `mov edi,imm`.

HAND-ASM: core/vec4.h's Lerp (both addresses through pointer locals) with `pb` set before `pa`, as
DrawGradientQuads does (h13d: `lea edx,b` comes first in the game).

Vector helpers of DrawGradientQuads (o1x). Its own text must not name axis.x or axis.y: then their symbol numbers are late ones, as in the game.
The reciprocal is a local of the operator: between the two components' numbers, so the game's `inv * x` and `y * inv` (0x5CA59, 0x5CA60).

## 0x0005CA10 DrawGradientQuads

Draw a run of quads (corner pairs, six corners apiece) whose colour follows a four-stop gradient along an axis; a quad that crosses the stops at 0.48 or 0.51 is cut into
up to four strips, each pair of points with its own colour. PS2 map: CB3StylisedText2dObject::_DispatchMetallic (dir=EAX, span=ECX, uvs=EDX, the rest on the stack).
o1x (60 -> MATCH, plain C++): 28 operand orders hang on symbol numbers. What gives all of them: the axis only touched by inlined functions (constructor, operator /=,
Dot), and the cut points written out here. Do not write axis.x or axis.y in this function, and do not add an inlined call: docs/research/ltcg-matching.md "o1x".
Earlier work, 2155 -> 60: 0.51f is the const object at 0x389DD0 (m3b), all seven reads; the third band's cut factor before the two stops are copied (m5c); LerpAB's operand
order (h13d); the counted loop, uvs right before count (h10d); docs/research/ltcg-matching.md "m57x", "n7x" and the file's git history.
FUNCTION: 0x0005ca10 DrawGradientQuads

m57x: each colour's place between two stops, (t - lo) / (hi - lo). The game multiplies by 2.0833335, 33.333332 and 2.0408163: exactly the
reciprocals of the f32 widths 0.48f, 0.51f - 0.48f and 1.0f - 0.51f (the compiler folds the divisions, same code).

GAME BUG (h18d, 0x5D1BB..0x5D1DB): the second stop is compared with 0.48 again, not 0.51,
so this arm is never taken and a quad ending between the stops gets all four strips.

`} else if (t0 < krGradientBand2) {`
0.51f; the const object, not the literal (m3b: 133 -> 73 at all seven)

## 0x0005DD40 DrawFadeQuads

FUNCTION: 0x0005dd40 ?DrawFadeQuads@@YAXPBUCVec4@@00PBUCVec2@@11H11M@Z (m18r 31 -> MATCH, 52 forms, plain C++: `inv` holds the cross term, then the determinant, then the reciprocal, first set BEFORE axis.y = d.x, and the determinant reads d.x, not axis.y. History: m15r 31 unchanged, 14 forms: the determinant, inv or axis.y in accumulators, fade read through volatile 37-131. m10h 31 unchanged, 33 forms: `* one` in the determinant, the scaling or the dot product 31-60, equal arms on inv, dot or the products 32-102; left: the game scales axis.y in place, ours a copy of inv. m9h 31 unchanged, 10 forms: axis.y scaled first 42; equal arms on the y product put dx / det in the game's registers but leave their compare and jump behind (108). m8h 31 unchanged, 37 forms: axis or inv through `* one` / `+ zero`, equal arms 31-134. k3c 40 -> 31: the axis is the turned direction (-d.y, d.x), scaled in place by 1 / det. Left: the game's second scale is `mulss d.x, inv` in place, ours goes through inv. h18d 40 unchanged, ~220 forms incl. DrawGradientQuads' axis scaled in place. h15d 40 unchanged, 137 hand forms of det / inv / axis + 239 climbed: dx stays in XMM1 (game XMM2) and the game stores axis.y first. h13d 52 -> 40: the two products and
axis.y as locals, both colours declared before they are assigned (~300 forms climbed). h10d 99 -> 52: counted loop as in
0x5CA10 (-> 66) and span / dir declared between count and fade (count stays on the stack). Left: XMM order of the axis. h5h: 99 holds for all 89 positions of span / dir in
this function's own parameter list and every callee's orders. Older: h2k 120 -> 99: `axis.x * mid.x + axis.y * mid.y` (107 -> 102 with this order) and `colour` declared, then assigned (-3): the loop now equals the game's apart from axis.x's register and the quad-colour slots agree; left, all before the loop: dx in XMM2 (ours XMM1), span->x loaded before dir->y, count loaded before base (count EDX, base EBX; ours the reverse), fade loaded after axis.y; no gain: about 130 forms of det/inv/axis (a Cross2 helper, named det, axis.y first 124-131, inlined InvAxis), tint/count/base copies or pins, for loops; w49ag 199 -> 120: the uvs walker is a LOCAL copy (`const CVec2 *uv = uvs; ... uv += 6`), not the parameter modified in place: the game keeps it in a stack slot [esp+0x1c] (`mov eax,[ebp+0x1c]; mov [esp+0x1c],eax` before the loop), ours incremented the parameter home [ebp+0x1c]; that moves the frame from 0x94 to the game's 0xA4 and the loop's slots/stores back. Left: the game loads `count` (EDX) before `base` (EBX) and ours the reverse; `span->x * dir->y` operand order (ours loads dir->y first); the game's axis.y = dx * inv is computed and stored before axis.x from xmm2 while ours schedules both from xmm3/xmm0 (separate `axis.y = ..; axis.x = ..` statements: 124, insns 149 = game); fade is loaded late (xmm2 at +55) in the game; the quad-colour slots [esp+0x20]/[esp+0x30] are swapped. esc420 196 -> 194: dir->x in a local `dx` (the game loads it first and keeps it in XMM2 for axis.y; ours re-read [eax]); still left: the game loads span->x before dir->y (`span->x * dir->y` vs `dir->y * span->x`: same), stores axis.y before axis.x, frame 0xA4 vs 0x94.right shape, register params (dir=EAX, span=ECX) and frame size 0x94 vs 0xA4: the game keeps the loop Lerp result in its own slot [esp+0xA0] and the prologue/loop colours in different slots, and schedules the det loads differently; tried: LerpDirect hand-asm, driver caller with a CVec4, declaration order, unsigned do/while, named tint locals; esc101: span declared before dir, as the game's 3 call sites set up dir=EAX before span=ECX (tools/argorder.py), 217->196)
Draw a run of quads whose colour fades along an axis: each group of corners takes the colour
between `to` and `from` (both tinted by `base`, then faded towards white by `fade`) given by
where the quad's mid-point falls along the axis (dir, span; axisA=EAX, axisB=ECX, the rest on
the stack).

m18r: one variable for the cross term, the determinant and its reciprocal, first set before d.x is read again:
the compiler numbers it below axis.y and scales axis.y in place, as the game does.

The tables of MeasurePromptText are filled at run time in the game (guard bits 1 and 2 of 0x75481C):
a const float is no constant expression, so these keep the initialisers dynamic.
(q37x) They are the file's krPromptGlyphScaleA..D and krPromptGlyphRaiseA..D (0x389DB0 on), as krPromptShearShare, krPromptHalfA and krPromptSpaceShare are the
function's 0.4, 0.5 and -0.2: they stand in the list at the top in the order of this function's statements.

m20r: named constants, not literals: they move the symbols of the pool constants and with them the order of the reloads of
glyphScale.x and pen.x behind Find (6 to 11 names 0, 5 names or literals 6). kPromptUnit and kPromptFullLine are two
names on purpose (one name for both leaves 5).
(q37x) Those that are not in the file's list are names of the function.

## 0x0005DFD0 MeasurePromptText

FUNCTION: 0x0005dfd0 MeasurePromptText (m20r 34 -> 0: `adv` one variable, `* one`, constants named. m12r 34 unchanged, 59 forms: 6 with `adv` as one variable, `pen.x += (glyphScale.x * one) * adv` and equal arms on `glyphScale.x > pen.x` around the next `text++`; left the order of two reloads at +0x557 (game glyphScale.x, pen.x);m9r unchanged, 9 forms: pen.x read into a local (volatile) behind the quad block, with equal arms or steps on the product, 293-296 (any added local moves the frame); m10h 34 unchanged, 10 forms: `* one` or split steps on pen.x 102-201. m8h 34 unchanged, 27 forms: the step through `* one`, equal arms, volatile, named copies 67-294; no form makes the
copy of glyphScale.x. h17d 34 unchanged, 17 forms of the pen.x step (34 at best). h9d, 1166 -> 34 with g_2dCorners / g_2dUVs declared as one object
(cg1/twod.h; see build/reports/h9d.txt), 0x5AA60 still MATCH: every point in CVec2 operator form with walking pointers set
before the static tables, `scale->y` read again for spread and half (that keeps scale in EAX), `pen` one CVec2 with y stored
first, tr before bl. Left: the game keeps pen.x in xmm3 over the loop end and forms the sum in a copy of glyphScale.x
(`movaps xmm7,xmm1; mulss xmm7,xmm4; addss xmm7,xmm3; movaps xmm3,xmm7`), ours re-reads it from its slot; with
`adv *= 0.5f` 67 (xmm3 / xmm4 exchanged through the loop). About 1,100 forms. Any added or removed local flips the slots of three
CVec2s (34 <-> 102, 67 <-> 110). Earlier: w51g, 1166 unchanged (nothing kept): the statics initialised from pool objects (`kScale[4] = { g_k3B1684, g_k3B18BC, g_k3A5600, g_k3B168C[0] }`, `kOffset = { g_k389DB8, g_k389DB8, 0, 0 }`, as the game's movss from 0x3B1684 / 0x3B18BC / 0x3A5600 / 0x389DB8) after `spread`: 1166 -> 1106 but SetPromptText 0x5AA60 LOST (0 -> 18) as with the const-local form; the dump shows why: ours reads view from [ebp+0xC] and scale from [ebp+8] (scale on the stack: `mov eax,edx; and eax,0x7f` in the first Find loop takes EAX before scale's first read, the game's loop uses ECX and keeps scale in EAX to its last use at 0x5E141), so the cause is the register the Find inline picks once the guard code is live, not the static form; w48d, 1166 unchanged (nothing kept):(1) `static float kScale[4] = { kS0, kS1, kS2, kS3 }` with block-scope `const float kS0 = 0.5f..` locals (a const float is not a constant expression, so the aggregate is dynamic-initialised) reproduces the guard bits 1/2 of 0x75481C with the game's four movss stores each (insns 356 -> 378, score 1166 -> 1109 with the statics after `spread`, 1116 with `sy` read first), same as the ctor-struct form (1149), but the function then loses `scale` in EAX (conv DIFF: ours regs[-] stack[+4,+8], `and esp,-8`; the guard dword and the first Find loop take EAX before scale's first use) and SetPromptText 0x5AA60 drops from MATCH to 18: reverted again; (2) the quad stores through `g_2dCorners[n + k]` directly instead of local `corners`/`uvs` pointers: no change (356 insns, 1166), so the game's ten induction pointers are not a source-level pointer copy; next: find what keeps EAX free in the game while the statics' guard test uses ECX (game: ECX=guard word, EDI=font, ESI=char; w48d only tried statement order); w43d, 1166 unchanged: re-measured, orig 437 insns / ours 356: the game's 81 extra instructions are the two guarded static initialisers (guard bits 1/2 of 0x75481C, stores through xmm), ten separate quad-coordinate induction pointers (corners[n-1..n+3], uvs[n-1..n+3]: Ghidra's pfVar15/pfVar10/local_24/local_2c/local_3c, local_18/pfVar16/pfVar11/local_c/local_40, spilled to [ebp-N]) where ours has one index, and an EBP frame without `and esp` (scale stays in EAX, view at [edx]); `unsigned n` with `(int)n > 0` (the game compares the 0x1F6 limit unsigned) changed nothing; next: the dynamic-initialised static pair (reverted esc467: cost SetPromptText its MATCH) and the pointer form of the quad loop; esc467: the game builds kScale (0x7547B4) and kOffset
(0x7547A4) at run time under guard bits 1/2 of 0x75481C (a dynamic-initialised function static); a 4-float
struct with a constructor reproduces the guards but cost SetPromptText 0x5AA60 its MATCH (score 18, convention
of this function changed) for 1166 -> 1149, so reverted; first build only: the game keeps an EBP frame without `and esp` and builds every quad coordinate through CVec2 operator temporaries (store to stack, reload as ints), scale in EAX, loop pointers spilled to [ebp-N]; ours is plain float code with `and esp,-8`, pointers in registers, a hoisted constant per use; tried: one build only)
Lays the text out as a triangle strip of glyph quads into g_2dCorners / g_2dUVs (scale=EAX, view on
the stack) and returns the number of vertices. A backslash plus a digit selects a smaller size,
glyphs with uv.x < 0 only advance the pen, and the quads are sheared by `scale`.

`float one = kPromptUnit;`
the step below is a product of three factors in the game (m12r)

esc497: PromptDrawA's CVec2/CVec4 locals make it an R11 holder; calling DrawGradientQuads through a
forceinline wrapper with no aligned object of its own (esc44) keeps its three scratch-register params
(dir=EAX, span=ECX, uvs=EDX) as in the game: the pre-inlining direct caller decides.

The vector operators with the components of the first operand read by value (core/byval.h): VC 7.1 keeps the
written order of the operands, which the game shows at some call sites and not at others (i5p).

## 0x0005AC20 PromptDrawA

FUNCTION: 0x0005ac20 PromptDrawA (m10h 79 -> MATCH, 48 forms: `h.x * one` inside the product (79 -> 57; as a named local 71), and both
offsets through RotatePair with one shared `y = a.y * one` (57 -> 0; each with its own product 92, the shared y at function level 79).
History: m5c unchanged, 58 forms 79-645: left are the operand orders of `xAxis * h.x` (the game copies the axis, ours h.x) and `yAxis * offA.y` (the game copies y). i5p 113 -> 79 (stack offsets masked 38 -> 20), ~3,700 climbed forms: the half size as a const reference
swaps XMM3 / XMM4 of the rotated centre to the game's. i2d 132 -> 113: the edge factors (scale * 0.036, 0.036) in a vector put 0.036 in XMM3; no gain from 13 forms of the rotated centre. h18d 265 -> 132: offB scaled, copied and then sheared in place, `pos` holds the rotated half first (~300 forms). Left: XMM3 / XMM4 of the rotation. h15d 497 -> 265: a walking corner pointer next to the counter (the game's two
induction pointers, -51), the axes stored member by member by a helper that takes the sin / cos vector by reference (the
products then copy the axis, not the vertex: -147), the rotated centre and the sum as named vectors, dir before span. Frame
and size agree now. Left: the slots (game: the counter [esp+0x14], pos [18], span / dir [20] / [28] shared with the loop's
products, ours pos [40]), ex built in XMM0 with 0.036 in XMM3 (a helper taking the size by reference: no gain here), the
centre's XMM3 / XMM4. ~270 forms climbed. h8d 645 -> 505: the two rotation axes as named vectors before the corner loop
(-> 533 alone), the loop's sum in one expression, span before dir; about 670 more forms: none lower. w39b 724 -> 709: the rotation scale as separate statements (`k = size.x / size.y; k *= scale; b = -1.0f / k; b *= sc.x`): the one-expression chains were reassociated by VC to `scale / size.y * size.x` and `sc.x / k * -1` (a different rounding than the game's size.x / size.y * scale and (-1 / k) * sc.x; same rule as ex/shear of esc497); left: the rotation loop: the game has TWO induction pointers (ecx = &g[i] for vertex 0's x load and stores, eax = &g[i + 1] for vertices 1-3 and vertex 0's y at [eax-4]) with the iteration count in [esp+0x14] (dec through edx), ours one pointer with the count in ECX; the game's products are `copy(a) * y`, `copy(c) * y` (y loaded once into xmm3, never the destination), ours `y * a` (y copied) then `y * c`; tried w39b, no gain: y/x in float locals before the products (identical code), a walking `CVec2 *v` loop (751), an unsigned counter (726), `CVec2 &v = g[i]` or a PromptRotate(const CVec2 &, a, b, c) helper (720 but skeleton 193 -> 251: loop operand roles further from the game's); earlier: esc497 937 -> 837: the spr/ctx home swap was the driver's SinCosVec stand-in, which never read its angle (LTCG dropped the push; the stand-in now names it in asm as the game's `fld [ebp+8]`): homes now spr=EBX ctx=EDI as the game; DrawGradientQuads through the PromptGradientQuads wrapper (R11, esc44); ex/shear one statement per product (the one-expression chains were reassociated); o1..o5 each in its own block (frame 0xC4 -> 0x94, game 0x84); corner rotation as named p1 = (a,c)*y, p2 = (c,b)*x, p1 + p2; left: frame 0x94 vs 0x84, the rotation loop's slots/registers (game product temps 0x20..0x2C copied to 0x30..0x3C, sum at 0x40), 0.5 for halfBlack scheduled early (xmm5); tried: view declared before the measure call (same), named p1/p2 for offA/offB (855) and the centre (836); esc470 1461 -> 937: rewritten in CVec2 operator form (esc451/467: far2 = CVec2(ex, ey) * k, the rotation as `(c, b) * v.x + (a, c) * v.y` for the corners, the centre, dir/span and both shadow offsets; the corner loop now 4x unrolled as the game's), black/halfBlack as `_mm_setzero_ps` + `black * 0.5f`, `!(Abs(m) <= K)` for the game's `comiss K,x; jae`, fade written in each argument list, .v colour copies; left: spr/ctx homes still swapped (game spr=EBX, ctx=EDI), frame 0xC4 vs 0x84, the rotation loop's product order (game: a*y, c*y, c*x, b*x strictly in order; `(a,c)*y + (c,b)*x` scored 956), DrawGradientQuads' convention (game dir=EAX span=ECX uvs=EDX; ours dir on the stack: its draft body decides); earlier: SinCosVec through .v (1479 -> 1461))
Draw callback of prompt types 0/1 (SetPromptText): the glyph strip of MeasurePromptText drawn as a
drop shadow (one half-alpha black copy offset by (2.78ex, 2.78ey), four black copies at the sheared
+-(ex, ey) corners), then the text itself: flat in the sprite colour (style 0, view +0x10), a
four-stop gradient (styles 1-3, DrawGradientQuads) or a two-colour fade (4: HUD mid/lo colours,
5: g_strikeColours; DrawFadeQuads). Type 1 with an angle (view +0x0C) rotates the strip about the
sprite centre first.

(esc497: ex and shear as one statement per product: one-expression chains got reassociated,
`scale * size.x` CSE'd between them; the game multiplies strictly left to right)

`CVec2 edge(view->scale * krPromptShadowDistance, krPromptShadowDistance);`
i2d: a vector, 132 -> 113

(esc497: each origin in its own block so the slots can be shared, as the game's frame does: esc474)

The glyph strip is quads of 4 vertices joined by 2 degenerate ones (count = 6 * quads - 2): after the
quads moved, copy each junction's ends again (vertex 4 = 3, vertex 5 = 6, ...), last junction first.
cos of each lane: carmeshdraw.h's CosV (0x45910) expanded, maths.h's asm Cos per lane (the game's
`movss [arg],xmm; fld [arg]; fcos; fstp [r]` per lane; the result is copied back over the argument)
2t - t^2 in steps and by reference (n14x): the copy `r = t` costs the register allocator nothing, so the loop's 0.5f comes before this t (XMM3 and XMM4, 0x5BBC0).

The sizes are multiplied and divided in place, lane by lane (n7x).

Accessors for the components of a vector (n14x). A component that PromptDrawB names itself gets an early symbol number, one that only inlined functions touch a late one,
and the numbers decide which operand of a sum or product is loaded first ("n5x"): offB, inv and uv go through these.

## 0x0005B670 PromptDrawB

FUNCTION: 0x0005b670 PromptDrawB (n14x 222 -> MATCH, plain C++. Do not add or remove a local, a named constant or an inlined call: the symbol numbers of the whole
function hang on them. What it took: the two colours as two vectors (every stack slot, 222 -> 112), 2.5f from the pool (90), PromptEase in steps and by reference,
c and inv filled one lane after the other (35), offB / inv / uv through accessors and the sums o1..o3 through AddXY (4), and the constants by name: a named constant
takes a symbol number of its own; with the names used here the pool symbol of 1.5f no longer fits below 40h and becomes a late one, and then its reload stands in
front of 1.0f's where the loop starts (0x5B995). False forms: `MinF(t15, 1.0f)` for grow, and ey before size.x in shear (other rounding than the game's).
Earlier work, 1779 -> 222: docs/research/batches/m25p.md, n7x.md and the file's git history.)
Draw callback of prompt type 2 (the CRASHED! title): while the sprite's animation value t (view +0x0C)
is below 1, the glyphs appear left to right (1.5 t of them), a lens bulge sweeps along the text and
every vertex wobbles by cosines of t and its position (amplitude 0.8 - t); the text is drawn with
PromptDrawA's drop shadow, then a growing (1 + t) ghost copy fading out (alpha 1 - t) in 2D mode 1.
The colours fade in from white (Lerp(white, c, t)). At t >= 1 it is PromptDrawA.

`CVec4 mid, lo;`
n14x: two vectors, as in StrikeSpriteDraw: every stack slot is the game's (222 -> 90)

`CVec2 c(spr->size.x, 0.5f);`
n14x: c and inv in place, one lane after the other (0x5B894..0x5B914)

`d.x *= inv.x;`
n7x: by component; through the operator the products are stored and read again

(esc497: each origin in its own block, so the slots can be shared: esc474)

the ghost: scaled by 1 + t about the (grown) text centre
m25p: the offset in one expression, with the scale written out in it (281 -> 239 together with the sum's order below)

## 0x0005E6C0 CEventRequest::Reset

FUNCTION: 0x0005e6c0 ?Reset@CEventRequest@@QAE_NXZ
Clears the event request to its defaults (this=ECX). Returns true: esc374 found the game's
constant 1 in EAX and 0 in EDX because 1 is the return value (void: 89, bool + true: MATCH
once the second loop stores its two count fields first, as the game does).

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
