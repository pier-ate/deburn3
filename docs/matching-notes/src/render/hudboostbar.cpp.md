# Matching notes: src/render/hudboostbar.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
(q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.

b3x: one object, 0x54F46C: H1's krRandomIntToUnit of this file is what every inlined CRandom::Float reads (0x4878E).

## 0x00048680 __declspec

FUNCTION: 0x00048680
sin and cos of an angle in x and y (z and w are left unset). Called from 0x4CCCC and the HUD
(0x5AD53). esc519: `extern inline` like SinCosVec2 (0x4C390 spills an XMM value across it).

## 0x000486E0 __declspec

FUNCTION: 0x000486e0
sin/cos of two angles: (sin a, cos a, sin b, cos b). Callers 0x5644E, 0x10302F, 0x189D06.
esc516: `extern inline` (esc514's COMDAT form): its callers reload XMM values after the call although the body
writes only XMM0 (0x189CDE store / 0x189D38 reload, 0x563C1 / 0x56497), the clobber-all signature.

## 0x00048760 __declspec

FUNCTION: 0x00048760
CRandom (include/core/random.h): next value in [0,1). this in EAX, result on x87; 37 call sites
across the game.
esc516: `extern inline` (esc514's COMDAT form): callers spill XMM values across it although it writes no XMM
register (0x10CFA8 store / 0x10CFC3 reload; 7 of 36 sites, none kept). noinline: the small body would expand.

## 0x000487A0 CHudView::MoveSprite

esc447: CRandom::Float's body for the sites the game expands (CB3HUDBoostBar::Animate 0x4C390 makes no call).

## 0x00048800 CBoostSprite::InitFlame

FUNCTION: 0x00048800
(esc569: MATCH, 8 -> 0: the flames store through a named `CBoostFlames **slot = (CBoostFlames **)&u` local
(found by permuter --gen mix in 36 s; the local works anywhere in the body). Was NONMATCHING: the store of pos.x is scheduled one instruction later, all else same; tried: named off/p locals, size first, scalar CVec2 ctor, size via pointer, u first, CHudSprite::Place header inline, dropping the driver's direct call; esc274 (all 8): one expression, CVec2 &pos / CBoostSprite & reference locals, size reference/pointer locals, &g_boostFlameSize escaped; suspect: store scheduling, matched look-alike SetupRect 0x1C18A0 has the same body shape; esc324: CONV_STACK_THIS() (the matched 0x4E3B0 SetPopupBar has it) = same 8; note the matched InitGlow 0x4B1C0 (mul by a global like this one) has the late pos.x store in the game too, SetupRect/0xC7C60/0x4E3B0 (mul by params) the early one; class: scheduler tie; best score 8)
The flame strip: `pivot` (0..1) of the strip's size is placed at `pos`.

matching: the store goes through a named pointer local; `*(CBoostFlames **)&u = flames` directly keeps the
pos.x store one instruction late (esc569).

m40x: point - centre; the compare with equal arms is for the match only (see BoostFlameFrame).

## 0x000488A0 MixF

FUNCTION: 0x000488a0 BoostFlameFrame (m40x 62 -> MATCH in 19 builds, computed with regorder.py; before: m12r unchanged, 17 forms: equal-arm statements 62, a block border 68-145;m9r unchanged, 39 forms: everything follows from ONE row, corners[2].x loaded before k is formed. Equal arms on addresses, on components, on k, `* one`: 62; volatile reads of one to four corner components with scalar operators 63-87; k behind the difference 90-119; m4b unchanged, 26 forms: 62-184, ctr through a reference 85-124;m2b unchanged, 12 forms: ternaries on ctr / k 62, volatile corner reads 201-212, ctr by component 224; m1b unchanged, 11 forms: the corner components read into locals before k 233-264, k after ctr 119, k written out in both lines 88. l1b:y subtracted first through a helper 56 with registers masked no better, not kept; add / subtract order and by-value reads 62, `+=` 206. h9b: 62 holds, 170 climber builds with lerp / scale-about-a-point helpers, the corners through references, copies or pointers, k in four places. h2f: 62 holds, two climbs over statement order and operand forms (125 builds in the second) found nothing lower. Older: score 76 (esc348; the old note's convention/frame differences are gone): 47 regalloc in the glow block only: the game loads corners[3].x, corners[2].x, corners[3].y before computing k = 5 - glow*4, ours loads corners[2].x after k, so XMM2/3/4/5 roles shift; tried (esc348): ctr before k (133); esc534, no gain: `CVec2 d = corners[3] - corners[2]` after k (76, same code), d before k,
c2/c3 copies before k, c2 copy only, k inlined into both corner lines (all worse); untried: explicit component statements)
The bar's segment track: one textured rectangle `x` bar-widths long (uv row 0.1309..0.2441, 6 tiles per
width); for frame > 1 the last notch is cut off and drawn from the frame's uv row, and with glow > 0 the
notch is drawn again from the next row, plus a copy scaled by 5 - 4 * glow about its 60% point.

m40x: the compares with equal arms (here and in SubFromCentre) are there for the match only, 62 -> 0: they give corners[3].y,
corners[2].y and ctr.x one use more, so the register allocator takes them in the game's order (y before x, ctr.x before
corners[3]; tools/regorder.py). One level here scores 8, none 30.

SinCosVec (0x48680) expanded in DrawBoostGlow's star (w37b): the game copies the whole CVec4 result (z, w unset).

The generator's next value in [0, 1) (m57x: CGtRandom::RandomReal in the PS2 map).

m57x: one row of 0x48C00's edge, two triangles, each turned and shifted at random. A function of its own: its locals are then
numbered behind the first inlined call of BoostFlameEdge, which orders the reloads at the end of the outer loop (0x4967B).

## 0x00048C00 BoostFlameEdge

FUNCTION: 0x00048c00 (MATCH; m57x 85 -> 0, 55 builds: the row of two triangles is an inlined function (BoostFlameEdgeRow), one variable for all draws, the two unread draws in locals of their own, plain t[5] = t[0]; PS2 map: C2dObjectBoostBar::_RenderShatter. m52x 256 -> 85: org and uv set up before the size, org.y's step in the for header, the seed's words together. Older notes: m29r 257 -> 256, 20 forms: sizeL assigned after its declaration; slide in an accumulator 496, level * level first 479, range / a / c / b in other orders 258-283, org by components 256-263 (org.y first costs 0x4AE40 its MATCH); m15r unchanged, 23 forms: m14r's LEAD holds at 268 on top of the 257 form; level or v read through volatile, vPrev in two steps, the loop's end in another order 268-601, some cost 0x4AE40 its MATCH; m14r 326 -> 257, 60 forms: v before origin.x with `(x * one) * size.x` (302), the alpha factor formed before the fade test (272), level / run / v at the loop's end (268), sc.x * h3 before `at` (257). LEAD (268, but the game's XMM3 zero, XMM5 w40, XMM6 x * 6 / 2.0 and all 509 instructions): the row set up as sizeL, slide = slideY * level * level, a, c, b, range, org(run - w40 * 0.5f, slide), org.y += h3 * 0.5f, uv; left there: v in XMM0 and level in XMM1 (game the other way), slots of v / range / the jitter widths. Equal arms on the zero 382-465; m4b 456 -> 326, 49 forms: sizeL through a const reference in both jitters, x * size.x in its own statement, v in one expression (the three together: the reference alone is 354 and costs 0x4AE40 its MATCH). More references, whichever, only move it between 327 and 568. Left: the zero register (game XMM3); m2b: 463 holds, 9 forms: pts and uvs in one struct / array 732-738, one du / dv or one jit for both triangles 632-790, v before origin 471. l1b: 463 holds; v in one expression or org in one constructor 444 but the rows with registers masked go 227 -> 322; b / c / range in five other orders 450-477 cost 0x4AE40 its MATCH. i7b 437 -> 463, but the rows with registers masked go 328 -> 227 and x now arrives in XMM2 as in the game, which gives its caller 0x4AE40 a MATCH: the row's set-up in the game's order (org, its half row added in its own statement, a, b, range, uv, c), slideY after v; ~600 climber builds. i7t 566 -> 437: Draw2DTriangles without the pin on origin. Left: the zero register (game XMM3) and the XMM roles after it, x * size.x (game: multiplies x's own register). h18b: 566 holds, 40 forms: the game stores every point through one byte index ([esp+edi+0x1d0]) and reads only the .y parts through pointers; one index for both arrays (n += 6, i * 6) with SetPoint, CVec2 or member stores 690-764, add / sub helpers taking references, pointers or a separate y pointer 690-764. h10b 893 -> 566: named du / dv / jit / org vectors with CVec2 operators instead of scalar temporaries, the uvs through SetPoint, CVec2 pts[18] / uvs[18], the random floats through inlined helpers (RandUnitA / RandUnitInt), a counted loop. Left: the game walks several pointers (&pts[0].y, &pts[1].y, &pts[4].y, &uvs[0].y, &uvs[2].x) plus a byte index, ours one index: i * 6 + k, 2-D arrays, n += 6, n += 3, float arrays and a walked q++ do not give them; x arrives in XMM5, game XMM2 (the first of the two rows left in 0x4AE40). Older: w48c 901 -> 893 (`float run = 0.0f;` declared first, before tint: the push ebx/esi/edi now sit mid-prologue as the game's); conv line: DIFF(xmm) x is XMM2 in the game, XMM5 here (the harness verdict is `conventions differ`): the game's x web is XMM2 because nothing else uses XMM2 between entry and its first read at +0x7f (`movaps xmm6,xmm2` after the small-bar block; w4 lives in XMM0 AFTER the clear vector is stored, h3 in XMM4 first, run = xorps XMM3 stored to [esp+0x20], w40 [esp+0x24], h3 [esp+0x30], cell [esp+0x34]); ours puts w4 = size.x*0.25 in XMM2 at +0x23 so x lands in XMM5; tried w48c (reverted): x6 after the small block (x then goes to the stack, 890, DIFF(xmm+stack): a register parameter needs a use before the first branch), h3 before tint/clear (909); next: get w4 out of XMM2 (declare it after `clear`'s store: the game's order is row copy, tint mulps, h3, clear store, w4), the zero `run` as xorps not a [.rdata] load; older: w38 914 -> 901 (509 game insns vs 461 ours, mnemonic skeleton diff 269 -> 264): the uv rectangle follows the game's store pattern: `t` is a CVec2 walk (t += 6), t[0].x/.y, t[1].y, then uv += step, t[1].x, t[2].x/.y, `t[3] = t[2]` and `t[5] = t[0]` as CVec2 struct copies (the game's two int-copy pairs; scalar float stores everywhere else: a CVec2(x, y) constructor for every vertex gave 898 but 473 insns and skeleton 316: the game's t[0..2] are movss stores); tried w38 (all worse, reverted): `CVec2 *q = pts + i * 6` / `uvs + i * 12` inside the body (953), extra read pointers r1/r3/r9 for the game's *local_2d4 / *local_2d8 / *local_27c re-reads (973), h3 before tint (909); left: the game keeps five spilled pointer IVs (pts+1, pts+3, pts+9, uvs+1, uvs+4 stepping by 12 floats) plus the byte index edi, frame 0x2e4 vs 0x2a4 (48 insns), nothing in plain source produced them; earlier: w18c 957 -> 914: the quad loop walks `q`/`t` pointers (`q += 6, t += 12` in the for-increment; the game's loop is pointer-stepped with a down-counted trip count: 953 -> 914; indexed `pts + i * 12`: 953) and the second corner is `(half2 + jit2) + CVec2(ox, oy)` (the game adds the jitter to the half-extent first, then the origin: 957 -> 953); tried: separate read pointers for the q[k].y re-reads (the game's `*local_2d4 = &pts[1]` pointers: 985, worse), x * 6.0f at its use (897 but x then arrives on the stack, which costs 0x4AE40 its call shape: kept x6 first; x6 as first/after clear/after w40 all give XMM4-5, the game's XMM2); left: the game spills five pointer IVs and keeps the frame at 0x2e4 (ours 0x2a4), the SSE schedule of the jitter maths; esc386: x is used in the first statement (x6) so LTCG passes it in XMM2 as the game's convention says (0x4AE40's call site 106 -> 71; this body 956 -> 971). Older note: structure, loop nest, random steps (6 per quad pair, steps 3 and 5 discarded), x87 sin/cos, CVec2 temporaries and the Draw2DTriangles call follow the game, but the frame is 0x294 vs 0x2e4 and the body 0x9b3 vs 0xad3 bytes: the game spills more CVec2 temporaries and hoists the 0.5/0 constants into XMM7/XMM3 at entry; tried: scalar stores, CVec2 temporaries for every point, SinCosVec2 call vs forceinline copy)
The flame strip's ragged trailing edge: `count` (10, small bar 5) fading rows of three jittered
quads (6 triangles) each, drawn by Draw2DTriangles. The jitter comes from a local CRandom with a
fixed seed, so the pattern is the same every frame; only `level` (0..2) scales it. level, small and
spr are on the stack, x (the strip's scroll) arrives in XMM2.

`float one = 1.0f;`
matching (m14r): `x * one` below; declared later it costs 0x4AE40 its MATCH

`rng.a = -0x2B9D6F9;`
m52x: the seed's two words together, the count behind h3 (the game's constant order)

m52x (256 -> 165): the centre of the row's first quad and uv come in front of the size: uv then holds XMM1 while
size * level and c are formed, so they take XMM3, w40 XMM5 and the zero XMM3, as in the game

`float uv = krTrackTopV;`
the .rdata object, as in 0x4AE40 (m3b 463 -> 462)

`CVec2 sizeL;`
m29r: assigned after its declaration

`const CVec2 &sl = sizeL;`
matching (m4b): both jitters read the size through the reference

`for (int i = 0; i < 3; i++, q += 6, t += 6, org.y += h3) {`
m52x: the step in y belongs to the header

## 0x000496E0 BoostFlameSide0

FUNCTION: 0x000496e0 BoostFlameSide0 (h2f 80 -> MATCH: `overhang` read once, `span` named before the product with size.x, tStep first, base before ly, `t` declared outside the loop and tested as `0.999f > t`; found by a hill climb over statement order and expression forms, no single change showed it. esc536: `const float *row = g_boostSideRows[k]` gives the game's loop pointer &rows[k][2])
The flame's body behind the bar: two coloured strips (rows top-mid and mid-bottom of kRows) along x
from -g424 widths in steps of (2 g424 + 1) / 9 widths, one row per step until k / (9 y) reaches 1, the colour
mixed from ColA to ColB by the row's mix plus a 0.4 triangle wave moving with v * 1.8. cdecl.

0x003AB038 rows: y top/mid/bottom, colour mix top/mid/bottom. (q37x) The function's own table: the game has it among the strings.

## 0x00049AD0 BoostFlameSide1

FUNCTION: 0x00049ad0 BoostFlameSide1 (MATCH i1b, 39 -> 0: the parentheses in xmin, tile, stride and yTop, the operand
order of origin's product and the order of the set-up statements all count)
spr=EDI. Animated flame tiles from the fill's end (y) back to the left limit: one textured rectangle per tile
(texture g_boostTileTex[(int)(30 v 0.95^i) % 30], flipped vertically every other tile); the tile cut by the
left limit also gets a strip fading to black over the part beyond it.

## 0x00049E40 DrawBoostSprite

FUNCTION: 0x00049e40 (h2f 51 -> MATCH: `corners` declared just before its first store instead of at the top (99
there with the same statements), the corners in their natural order, and c.w restored right after the scale.
esc384: `alpha * 0.5f + 0.5f` in one expression compiles to (alpha + 1.0) * 0.5; two statements keep the
game's mul / add on one 0.5 register.)
Draws one textured rectangle for a HUD sprite: the sprite's colour is scaled by a brightness derived from
`shade` (nibbles swapped) and `alpha` (alpha itself is kept), the rectangle spans two scaled corners of
the sprite's size, at the sprite's position. spr in ESI, shade in AL, alpha on the stack.

`D3DDevice_SetVertexShaderConstant(94, g_2dVSConst, 2);`
(b4x) d3d8ltcg's body expands here: shadow copy, then 0x34F9A0

Set2DTexture with the batch flush expanded (w37b: DrawBoostGlow's pip texture; the first call of the function and
BoostFlameSide0/1/3 keep the call to Flush2D).

## 0x00049FD0 BoostFlameSide2

FUNCTION: 0x00049fd0 (MATCH; q14x: i9b's struct around one of the tunables is not needed since they are constants; history: h16b 199 -> 6: x computed directly instead of through p1, p6 scaled in two statements, exact 0.15f / 0.05f slopes (they were folded differences: a real constant fix), one v for both strips, the power chain in yq itself, and the batch count passed to FlushBatchInline. Left: three pairs of reloads, the game takes p6 before x (0x4A125, 0x4A1C5, 0x4A1F0); 40 forms of declaration order, names and loops all 6. h14b 219 -> 199: the head's locals in the game's order (p1, inv1, p6, p7, .., the curve, then l3c / l2c), v0 pinned to the stack. Older: h10b 305 -> 219: v4 pinned to the stack (CONV_STACK), so y takes the game's XMM5; MixF for the v4 blends; the points and uvs through SetPoint; inv1 and p6 computed late. f42k 305 unchanged: for the reference-count lead below, the p1 expression written out again for x and / or inv1 (310-318), a y local (329), a named y sum or `curve * y * size.y` in one statement (305, same code): y's count does not rise (CSE first). w51j 305 unchanged; CORRECTION to the older text below: the conv line shows the XMM param is v4, not y: ours takes v4 in XMM7 with v0 at [ebp+0xc] and y at [ebp+0x10] on the stack (first use `addss xmm0,[ebp+0x10]`); the game takes y in XMM5 with v4 [ebp+0xc] / v0 [ebp+0x10] on the stack and reuses v4's slot as the spill of `curve`. Probe: with v4 used twice instead of three times (l2c without v4, diagnostic only) y takes XMM7 and v4 goes to the stack, i.e. the one XMM param goes to the float param with the most references (3 v4 vs 2 y; a tie goes to y), so the game's IL has v4 referenced at most twice. No change with: `float stretch = v4` copy (folded), `curve = y * curve`, declaring y first (the stack offsets move: 304), a `const float &` helper for the v4 products (reference eliminated: 305). Fix the convention first: find the construct that makes v4 count <= 2 (the game loads it once into XMM0 and copies it to XMM2 for the 0.15 product), then re-tune the register homes. Older text:) (the older text, wrongly attributing the register to y: y arrives in XMM7 (game XMM5: our body hoists g4CC/g4C0/g3DC/sx into xmm2-6 before the first use of y, the game loads g488/1.0/g4C0/g3DC/sx), spr in ESI (game EDI) and the batch count/texture in EBX/EBX; constants 0.125/8.0 hoisted differently; tried: one build of the straightforward statement order)
The flame's side strip, drawn as two triangle strips of five segment pairs from the flame's edge `y`
outwards, repeated with the textures of g_boostFlameTexTable until the strip's length is used up.
spr on the stack, v4/v0 on the stack, y in XMM5.

`float l2c = v4 * 0.15f + 1.15f;`
h16b: exact 0.15f / 0.05f (0x384A80, 0x3A69BC), not folded differences

`s *= 1.14285719f;`
8/7: game 0x3B1A88 = 0x3F924925 (esc308)

## 0x0004A470 BoostFlameSide3

FUNCTION: 0x0004a470 BoostFlameSide3 (n11x 106 -> 0, plain C++: u written in both arms, seen from the game's slot order: uScale in front of fade)
One coloured strip over the bar from -g458 widths to the fill's end + g470, fading in and out over g4AC widths
at both ends (transparent ends; 6 points when the strip is shorter than two fades, else 8), texture
g_boostGlowTex[(int)(v * 25) % 20]. cdecl.

n11x: the statement order is the game's, read off its registers; u stands in both arms (the compiler joins the two)

The asm Lerp with its operands named directly (math/intersection's / hud/stylisedtext2d's LerpDirect, esc379/esc380):
BoostFlameDrawA's first colour Lerp reads `a` (params, offset 0) straight from the parameter slot
(`mov esi,[ebp+8]`) and spills only b's address.

n8x (ScaleBy moved up from DrawBoostGlow's helpers): a vector scaled in place, component by component.

n8x: the sine / cosine pair SinCosVecInl returns (x sine, y cosine), read through functions: then VC numbers the cosine
late, behind the half size, and takes it as the first factor (0x4AC44).

## 0x0004A740 BoostFlameDrawA

mvploop47 drafts: the flame particles and the pop-up messages (p564: BoostFlameDrawA is harness-visible)
FUNCTION: 0x0004a740 BoostFlameDrawA (MATCH; n8x 329 -> 0, 33 builds, the structure read back from the game's stack slots and operand orders instead of a search: the four sizes formed first, then scaled in place by ScaleBy(v, spr->size), the copy of the size behind them; the quad's half axes a and b as named vectors scaled by the same function; each corner's texture point right behind the corner, so the four uv constants live beside a, b and centre and b gets no register, as in the game; the sine and cosine only read through SinOf / CosOf; SinCosVecInl(ang) * scale in one statement and the particle written p[i], which puts the reference parameter of deltaA's ScaleBy on number 7 (mod 8): that decides the operand order of baseC.x and deltaC.x (0x4A812, 0x4A839). Older notes: n2x unchanged, 22 forms on m14r's lead: 382 stays the best there (time read from p[i], r in one statement, the points or uvs in another order: 382-389), a as a temporary too 474, centre as a vector product 525, the test on the age 423-540; m14r unchanged, 22 forms: LEAD m1b's set-up (394, 134 masked rows for 157) with b built as a temporary, `CVec2 b; b = CVec2(half.x * (0.0f - r.x), half.y * r.y);`, has the game's frame 0x1A4, 382: the game keeps b in memory ([esp+0xb8]); block scopes no change. m9r unchanged, 8 forms: m1b's set-up (394, frame 16 bytes too small) with both deltas scaled as vectors has the game's frame 0x1A4, 432; the four pairs in one struct 505; m4b unchanged, 9 forms: volatile q.time 329-339, now / oldest through references 329-432;m1b unchanged, 34 forms: grav, A, oldest, delta A, C, delta C raw, then `size`, then all four pairs scaled gives the game's set-up block and `oldest` in memory but a frame 16 bytes too small, 394; `size` first 397, one component per line 421-458, sin / cos forms on top 394-406. l1b:329 holds; the set-up in the game's evaluation order 458, vector scaling 505-690, a walked pointer 455, `oldest` exposed 385, a by-reference test 329. i2b 354 -> 329: ~1,350 climber builds over set-up order, pair forms (sizes A and C assigned per component, delta A as one vector product) and operand order. Left: the game reads the particle's time from memory at each use and keeps `now` and `oldest` in memory over the loop, ours holds all three in registers (reference, p[i], accessor, predicate helper, nested ifs: no move). h16b 396 -> 354: the size pairs scaled in place by the sprite's size (the game stores each raw pair and overwrites it), the age scaled in place, SinCosVecInl, uvs back in the loop's block (~600 climber builds; a helper that owns the whole quad: no better). h14b 413 -> 396: the set-up in another order (both inverses, then sizes A, C), sin / cos scaled in place. Older: h10b 447 -> 413: set-up order found by a climb, pts in the particle's block, the gravity term added to pos.y before the scaling. Left: the game sets up size, life, peak, inv1, inv2 first, and its frame is 0x1a4: an inlined quad helper that owns pts, uvs, sin / cos and the rotated vector gives that frame and the top slots but scored no better. Older: w59c 492 -> 447: the uvs are the local of the inlined helper DrawFlameStrip (a helper-local aggregate ranks above the caller's: the game's uvs sit above pts); a helper for pts or for both: 491 / 555, w49d 557 -> 492: `CVec2 uvs[4]` (and pts) declared at function scope, not in the loop block (-> 492: the game then keeps peak/life/baseC.y/deltaC.y/size.x in XMM5/6/7/4/3 across the loop and reloads five registers after Draw2DTexturedStrip, as ours now does; insns 312 -> 323 of 319); `oldest` after sA (-2); left: the game's frame is 0x1a4 (uvs above pts at +0x170, ours uvs low at +0x58: block/function scope and the declaration order of uvs/pts/col/sc do not move it), the prologue loads only K2 (1/28) and 1.0 early with K1 (1/360) loaded later into the freed XMM0 (ours hoists both K1 and K2: life/peak/p14 end in XMM5/4/3 instead of 6/5/7, two loads of params[14]); tried: the eight scalars in the game's computation order (sA.y first; 518, the register keeping is lost), uvs as `uvs[i] = CVec2(a, b)` (529), col at function scope (same); w18c 557: no change (checked the draft against Ghidra and the listing: structure, constants and the call agree; 312 vs 319 insns; the game keeps peak/oldest in XMM5/XMM6/XMM7 across the loop and reloads them after the Draw2DTexturedStrip call, ours spills peak to a slot and compares from memory; remaining rows are slot/regalloc/scheduling: 81 stack-slot, 78 operand, 45 moved); MVP draft (p564: harness-visible) from the disassembly (mvploop47); esc380: LerpDirect for both colour Lerps (the game's first reads `a` = params from [ebp+8]) 588 -> 583)
The flame particles: each live particle (now - life < time < now) is a rotated textured quad at its
ballistic position (pos + vel * age, plus params[17]/2 * age^2 in y), in bar widths of the sprite (x halved for
the small bar). Its size (pixels, normalised by the 360x28 flame sprite) and colour go a -> b over the first
params[13] of the life and b -> c over the rest. params: colours a/b/c at +0/+0x10/+0x20, life +0x30,
the peak fraction +0x34, sizes a/b/c +0x38/+0x3C/+0x40, gravity +0x44. Particle: spin +0x14, scale +0x18,
alpha +0x1C. cdecl.

n8x: all four sizes first (pixels / 360 and / 28), then each scaled in place by the sprite's size

n8x: the particle as p[i] at each use: a reference to it is one symbol number more (see the note)

n8x: the two half axes of the turned quad, each corner with its texture point right behind it

## 0x0004AE40 DrawBoostFlames

FUNCTION: 0x0004ae40 (i7b 1 -> MATCH: BoostFlameEdge 0x48C00 takes x in XMM2 since its row set-up is in the game's order. History: h2f:122 climber builds over statement order and operand forms, none under 29. f42k 71 -> 29: `frame--` right after `x -= unit` in the t < 0.3 arm (tools/stmtsweep.py; it sat in front of the Draw2DRects call): the corner block's size.x load and the uv constant schedule are the game's now. Left: unit / y slots ([ebp-0xc] / [ebp-8]) and their XMM0 / XMM1 reload roles exchanged, the BoostFlameSide2 call (0x49FD0's own convention: y in XMM5). Tried f42k: y read ahead of the replay test and tested as `y == 0.0f` (77-96), `unit *= 0.5f`, `unit > y`, the blend operands swapped (29, same code), unit / y statement or declaration positions (33-68), a second sweep pass (nothing). esc386 106 -> 71: the call to BoostFlameEdge 0x48C00 now passes x in XMM2 with three pushes as the game, after BoostFlameEdge's body uses x in its first statement (`float x6 = x * 6.0f`; before, LTCG pushed x as a 4th stack arg; costs 0x48C00 956 -> 971); the two iterator calls now agree (push 0x1A9C40); uv v0/v1 read the .rdata objects g_k388380/4 as the game (neutral). Left: unit/y slots swapped ([ebp-0xc]/[ebp-8]: game unit at -0xc), the case-2 corner block loads spr->size.x into XMM3 before the corners[0].x store (ours unit*size.x after it) and the uv constant schedule; tried (esc386): unit declared after y (130) / before glow (113), `unit * spr->size.x` (106), a c0 local (106); older: switch for mode, `t < 0.3f` branch form, x/y/frame decl order, stand-in XMM2/XMM5/ECX homes)

`uvs[0].y = krTrackTopV;`
.rdata objects, not the LTCG pool (esc386)

## 0x0004B280 BoostGlowLayout

n5x: small changes of a vector through functions, not written out. VC numbers the components a function names itself early
and those only its inlined functions touch late (0x200 and up); the numbers order the operands of every sum and product.

(ScaleBy by a vector stands above BoostFlameDrawA, n8x)

## 0x0004B4D0 DrawBoostGlow

FUNCTION: 0x0004b4d0 DrawBoostGlow (n5x 153 -> MATCH: pip and h form their halves separately and are scaled in place, step is begun before both, pip / sprd / p change only through FlipX, AddX and ScaleBy, the last corner is looked up again behind the glyph loop, col.w before `at`. Superseded: m9r 161 -> 159 (`at` before col.w), 30 forms: a volatile store of pip.x, then the edge, pip.y, step gives 137 (not kept); left there: the game forms halfH * scale.y twice (pip.y, h.y), VC folds them through `+ zero`, equal-arm addresses; `(halfH * one)` or a volatile scale.y keeps two but reads scale.y into a register (180-293); m4b unchanged, 12 forms: scale / pip / h through references 161-266; l3b: 161 holds, 26 forms. Lead, not kept because it stays above 0: pip.x stored first through a volatile, the right edge added next, then pip.y, then step 150; the same with `scale = spr->size * CVec2(..)` 139. Left there: the second halfH * scale.y, which VC still folds (a volatile scale.y keeps it but moves the frame, 278). l1b: 161 holds, 44 forms of the pip block, the pip loop's sums and the star: `pip` initialised from the two products gives the game's 549 instructions but a frame 16 bytes smaller (299); the right edge added before `step` 180; `at` before col.w 159. k1b 239 -> 161: the star's corners as two raw sin / cos pairs first, then both scaled component by component, its last two uvs from g_k38845C; 25 more pip forms: no gain. i7b 331 -> 239: o3 declared and then assigned (the game copies the temporary into its slot before the call), o1 = off + sprd, the star's c1 built from sin / cos and then scaled by h component by component, corners 2 and 3 through Negate, col.w before `at`. Left: the pip block (the game computes halfH * scale.y twice, stores pip.x and adds to it from memory). i2b 339 -> 331:the pip's half height before its half width, the uv pointer after the size copy (98 climber builds). h16b 374 -> 339: the pip as `CVec2(halfW + 12, halfH) * scale` with the text's right edge added afterwards (~450 climber builds), the flush takes the batch count. h14b 445 -> 374: the pip's position built in one constructor from scalar halves, the glyph's points and uvs interleaved, the blend factors named (~1,000 climber builds). Older: h10b 680 -> 445: the shadow / black pair and the cHi / cLo pair in two disjoint blocks (they share the slots +0x40 / +0x50), zero / off / sprd in the block around both, the glyph's points and the pip uvs through SetPoint, the pip position as a CVec2; the shadow, black and glyph parts agree but for a few slots. Left: the pip block's set-up (the game builds the position straight in its slot +0x20 and computes half height * scale.y twice; ours goes through a temporary) and the registers after it. Older: w49d 601 -> 586: `CVec2 zero` declared first, before scale (the game's `xorps xmm0` sits ahead of the scale products and its off/sprd constants load into XMM2/XMM3 first); black declared with it (639, worse), `CVec2(0,0) - sprd` for o3 (neutral); left: the frame (0x134 agrees) but the slots: slotrefs shows the game's per-glyph Lerp result temps at +0x70/+0x80 while ours share the shadow/black slots at +0x40/+0x50 (zero at +0x68 game, +0xb0 ours, msg +0x34 vs +0x64), i.e. in the game shadow/black stay live across the glyph loop; the first pip-block constants (g_bf454/g_bf3BC) load order and the star's int copies; w37b 767 -> 601 (landed by the coordinator; re-measured w38: 601, not touched); w18c 847 -> 767: the pip/star tail follows the game: `char lv = msg->level; if (lv > 0) do { lv--; if (lv == 0) scale half *= m_1C; ... } while (lv)` with walked corner/uv pointers (cp++/up++, not indexed by k), the pip's right uv read from the .rdata pool g_k388458/5C (0.4921875, 0.984375: the game hoists them, the left uv is a literal), ONE colour local `col` whose w is set to alpha*m_24 for the star and back to alpha for the pips (was a copy `sc`), the star's corners as CVec2 temps c0/c1 with `zero - c1` / `zero - c0` (int copies in the game) and `(0 - s) * hy`; tried: pip corners as CVec2 temps (pos - h / h + pos: 811, CVec2 pos/h locals 779, scalar x/px/py with CVec2 temps 820: the scalar stores win by frame layout, the game's 8 int-copy instructions stay missing), indexed pip stores (847); left: stack slot order (zero/black/colour block at the top of the game's frame, ours at the bottom: 90-100 slot rows), the pip loop's int-copy temps; older: esc567 973 -> 971: the driver no longer escapes &g_boostPipTex (tools/escprune.py); esc470 1333 -> 973: CVec2 operator form (scale = size * CVec2(g3F8, g3FC), off/sprd = style CVec2 * scale, o = sprd + off / off - sprd / zero - sprd), the shadow passes as two `do { } while (--k)` loops that flip sprd.x in place (`0.0f - sprd.x`; the black pass draws at &sprd itself), shadow = a CVec4 copy of the style, cHi/cLo = colour * hud colour (mulps), the glyph loop walking c/u pointers with pts[0]/pts[3] and uvs[0]/uvs[3] as CVec2 copies and vec4.h's asm Lerp (the game's `mov esi,[pa]; mov edi,[pb]` spills) copied to cols[0]/cols[2] (int copy + movaps); left: the pip/star tail is still the MVP draft (game: CVec2 pos/half temps, `corner = pos - h`, `h + pos`, the level == 1 test peeled before the pip loop), stack slots)
Draw callback of a boost pop-up message (ctx = the SBoostMsg). The text in the font texture: four copies in
the sign shadow colour at the shadow offset +- its spread, four black copies at +- the spread, then each glyph
as a 4-point strip shaded left to right from the HUD text colour to the low colour. Then, with a level > 0,
one pip per level after the text (the last one scaled by m_1C) and, while m_24 > 0, a star spinning at angle
m_20 after the pips (alpha * m_24).

b4x: entry 0 of hud/signstyle.h's table (was g_bfSignStyle, a second object of the link), read as eight floats:
through the members 159 -> 210

n5x: the halves formed twice and each pair scaled in place (the game's two halfH * scale.y); step begun first

`CVec2 p = h;`
n5x: behind both pointers

k1b: both raw pairs first, then the scaling

`col.w *= msg->m_24;`
n5x: two statements (the sprite's alpha is loaded first), before `at`

## 0x0004BFC0 CB3HUDBoostBar::Init

FUNCTION: 0x0004bfc0 ?Init@CB3HUDBoostBar@@QAE_NHHH_N0PAVCB3HUDComponent@@@Z (f5c 25 -> MATCH: the layer pointer is read into a `CGt2dFrame *layer` local in its own statement before the AddChildAt call; as a sub-expression of the call its player-index movsx/imul came after the &m_slidePos lea, so both halves of the m_slidePos copy went through EDI; history: esc336: back to 25 by calling CGt2dFrame::AddChildAt directly: esc230 (2f3b56ba) made CSpriteLayer::CreateNode a __forceinline reference-to-pointer view of it, and the extra inline level moved the level byte store of messages 2-6 after spr/next (42; bisected); esc334 tried InitBoostMsg orders level-before-text (68) and spr/next/level (42), un-escaping g_textBank 111 (keep it escaped); earlier: only the m_slidePos copy: the game stores x through [ebx+0x6A0] then y through an EDI = &m_slidePos set up after the movsx/imul of the pool index, ours loads EDI first and stores both through it; tried: CVec2 assignment, x/y scalar copies; msgs 2-6, call set-up, all other stores match; esc136: the rng seed stores through a CRandom* local keep the m_flame load below them as in the game (48 -> 25); slidePos tried: y (or both) through a CVec2* local, y first, CVec2 ctor, m_root local, the copy before/after m_msgList/m_partner or the white2 stores: 25 or worse; best score 25)
Sets up the widget's pools, the flame strip sprite, the seven pop-up message slots and the slide root.
this=EBX, flags=EAX, anchor=ECX, player/glow/b2/partner on the stack (ret 0x10); returns true.

## 0x0004C390 CB3HUDBoostBar::Animate

FUNCTION: 0x0004c390 ?Animate@CB3HUDBoostBar@@QAEXM@Z (h10b 652 -> MATCH: the particle position and velocity pairs through an inlined setter (SetPair), the random float in two locals with the spin store after the two pads, LerpF per particle instead of hoisted ranges, m_ref typed as CRaceProgress, the bar state through its own fields, `full` read before the +0x56B store, and `time = -0.5f` written in both cue branches (one store in front of the branch left the cue sum's operands exchanged, 2 rows). Older notes: w53c 652 unchanged, no edit kept: the burst loop is 4 particles per iteration in both (ecx = k + 2, `lea edx,[ecx-2]` .. `[ecx+1]`); the game's pointer is esi+0x2CC = &back[1].pos[3] (stores at -0x2C..+0x54), ours esi+0x2A4 = &back[0].pos[1], the first pos store after `time`; 597 of the 717 rows are `moved` with the same multiset, so the whole diff is this loop's schedule; w49d 652 unchanged: the game's burst-loop IV is back[0] + 0x2C (`lea eax,[esi+0x2cc]`, stores at eax-0x2c..+0x44, 4 particles per iteration, ecx = k + 2), ours back[0] + 4 (esi+0x2a4): a second difference besides the x87 `fmul -15.7` / `fstp` placement (game: after the next particle's pos0/pos1 stores and the t spill; ours right after pad1); a walked `p++` pointer instead of `&back[k]` is far worse (1672); w40a 672 -> 652 (stmtsweep.py --run 2 / --run 6, plain statement order): the burst loop stores pos[1] before pos[0] (672 -> 657) and the front-spawn loop pos[2] before pos[3] (657 -> 652); skeleton 634 -> 626. Re-tested with the other fixes in: pad0 LAST as one statement (`pad1; pad2; pad0 = Rand() * -15.7`): skeleton 634 -> 262 but score 939 (ours hoists the independent lea/cvtsi2ss of pad1 above the rng integer update, the game does rng + fild first); pad1 then pad0 then pad2 (same); `float spin = RandFloatInl(m_rng)` first, then pad1, pad2, `pad0 = spin * -15.7`: skeleton 275, score 995, 734 insns (the fild then reads a stack copy [esp+0x2c] instead of [esi+0x550]); no later sweep of the burst run or the front-spawn run gains; the game's order is rng/fild, pad1, pad2, the NEXT particle's pos0/pos1 stores, `fmul -15.7`, t update, `fstp pad0`: a scheduler decision the x87 temp's statement order does not reproduce; w32d 866 -> 672: the shade tail is the game's shape: no `shadeUp` variable, ONE test after the if/else on the filling flag (`if (rising || ref108 > m_51c) {up} else {down}`; the game's else arm jumps straight into the m_51c compare because `rising` is known false there, the then-arm tests the stored byte first), 866 -> 675; `ref108 > m_51c` instead of `!(ref108 <= m_51c)` (the game's comiss operand order, -3); skeleton diff 686 -> 634 of 1440. Burst loop experiment: pad0 as the LAST statement (`p->pad[1]=..; p->pad[2]=..; p->pad[0] = Rand() * -15.7`) drops the mnemonic skeleton diff to 264 (the game's order of the x87 chain: pad1/pad2 and the next particle's pos stores before the fmul -15.7 / fstp) but the score goes UP to 948 (the cvtsi2ss of pad1 is hoisted above the rng state update in ours, the game does the rng/fild first; operands/slots then differ in all 20 particles): `float spin = Rand(); pad1; pad2; pad0 = spin * -15.7` 995 (734 insns); reverted to the draft order. The front-spawn y/x chain: the game converts y to SSE (`fst [esp+0x10]; movss xmm0,[esp+0x10]`) and does `vyRange * y + vy0` in SSE with vyRange/vy0 in XMM3/XMM4 and vxRange on the stack; ours keeps the whole chain in x87 because vyRange/vy0 are spilled (the post-burst XMM numbering, dt=XMM2/zero=XMM5 all through in the game); w11c 973 -> 866: flags[0] = `replay ? 0 : level` (the int, not the byte lb: the game's neg al/sbb/not/and eax,ebx), the fill target compared as `target > s[2]` with the then-arm first (game comiss target,[s2]; jbe else), `if (cond) rising = true` (bool store inside the branch, not `rising = cond`), the front-spawn x as maths.h MaxF(s[2] - 0.05f, 0.0f) (game maxss through stack slots), the front-spawn y taken as `unsigned yBits = m_rng.Int()` BEFORE the x asm block and converted after it (game: rng state update, MaxF asm, then `mov [esp+0x10],ecx; fild`), the end store as `m_flame->pos = CVec2(m_flamePos.x + shake, m_flamePos.y)` (game's two stack temps + int copies); w11c left: the burst loop (651 of the rows are `moved`: the game's x87 `fmul -15.7` / `fstp pad0` sit after the next particle's pos0/pos1 stores and the t spill, ours right after the fade `mulss`; tried: pad0 last (1163), rng into a `spin` local with pad0 last (1290), `p->pad[0] = Rand(); p->pad[0] *= K` (851 but +3 insns, reverted), pad1/pad2 first (1163)), the post-loop XMM numbering (game dt=XMM2 zero=XMM5 all through, ours dt=XMM1 zero=XMM3 after the burst loop, which pushes vyRange/vy0 of the front-spawn loop to stack slots), shake at [esp+0x38] (ours 0x1c, frame 0x28 vs 0x38); esc485 1050 -> 987: PlayBoostGain/Loss stand-ins with this=EAX (harness/render/hudboostbar.callees.cpp, were unresolved), the cue arms as a switch with case 2 first (0x4CC43 movzx; dec; je; dec; jne); esc477 1107 -> 1050: the burst loop IS 2x unrolled in ours too (mov ecx,2); its per-particle stores were in the wrong order: the game stores time first, then pos[0..3] (0x4C536..0x4C54A), and spills t to [esp+0x10] before vx to [esp+0x14] (t declared first); left there: the walked pointer's bias (game esi+0x2CC with -0x2C..+0x24 offsets, ours esi+0x2A4), the -15.7 fmul scheduled after the fade (game: before the next particle's stores), loop-head padding from the size difference; esc475 1223 -> 1107:`1/maxBoost` computed at the top (game divss at entry) and `rising` initialised there (mov byte [esp+0xf],0 before the first branch), m_ref re-read at each use (game reloads +0x68C 5 times), the slide position as a CVec2 copy (integer moves), the seen level loaded once into `prev` (one cmp feeds both the != and the signed < branch); left: the 20-particle burst loop is 2x unrolled and software-pipelined in the game (ecx counter from 2, t/vx spilled to [esp+0x10]/[esp+0x14]), ours keeps one iteration; MVP draft from the disassembly (mvploop35, completed
mvploop47; hk5_11: SinCosVec result read as a CVec4 copy `.v` right after the call, retslot agrees, 2190 -> 2187;
tried: hoisted `50 - u*125` before the call (2190, no change), CRandom pointer for the first Int (neutral);
suspect: ours is 340 insns vs the game's 719: the 20-particle burst loop and the front-particle loop are unrolled
differently, the game keeps EBX = &m_rng (lea ebx,[esi+0x550]) and pushes ebx/edi at entry; best score 2187): the bar length (segments = boost count + 1, in quarters), the level-change mode +0x53A (1: a segment
lost, a burst of 20 back particles; 2: a segment gained) with its cues and the gain shake, the fill, the shade and
glow levels, the front particle spawns while the bar fills (16 per second), and the flame sprite's slide)

`switch (mode) {`
esc485: a switch (movzx; dec; je case 1; dec; jne, 0x4CC43), case 2 laid out first

esc44 wrapper: UpdateBoostMessage's CVec2 locals would otherwise limit InitGlow to two register params (R11).

## 0x0004D130 CB3HUDBoostBar::UpdateBoostMessage

esc683: the message cue through an inline candidate. MessagesUpdate is an aligned frame; its direct Play call
took FindSound 0x1C9E50's id out of EBX for the whole program (hubscan depth 2). esc568's rule.

## 0x0004D310 CB3HUDBoostBar::MessagesUpdate

FUNCTION: 0x0004d310 ?MessagesUpdate@CB3HUDBoostBar@@QAEXM@Z (m20r 16 -> 0: the constants are named `static const float`s, see below. Before that: m18r unchanged, 44 forms: the game reloads 1.0, dt, base, low, ours exactly the reverse; a volatile read of low in the loop step gives the two slots (62) but not the order; m8r unchanged, 35 forms: equal arms on the message's stores 16, on low / base / rate or the volume 80-155, base before low 18, dead CVec2 / zero variable 16-59; m4b unchanged, 39 forms: 16-146;m2b unchanged, 12 aggregate-count forms (16-264); esc582: 16, the four reloads after Play come
out in exactly the reverse order (game: 1.0, dt, base, low); prev declared before the Play block 25, Play args
inline 16, colour declared late 16, int created 64, alpha before the m_08 update 22, base -= 26 before low 18
(fixes the loop-end homes, breaks the entry ones), permuter 600 s; esc667: the Play block's shape does not move
the reloads (a dead `created = false` after the call, a __forceinline cue helper, `if (!created) goto walk`, a
do-while(0) around it, base/low declared apart from their assignments: all 16, same code); rate computed
after the block 129, the colour stores after it 106; f4c: colour.w written directly instead of an alpha local
119, a while loop with a `next` local and alpha declared at the top 124, the removal arm as if/else instead of
`continue` 16 (same code); older: score 165: every instruction is the game's; only the stack homes of base/low are swapped (game base=[esp+0x14], low=[esp+0x10]) and so is the order of the four reloads after Play; tried: declaration orders of rate/base/low/colour, while vs for loop, low via a copy local, 26.0f extern for 26, update order, y declared outside the loop)
Updates the six pop-up messages from the source records (the sound cue plays when one has just got a sprite),
then walks the live list: a message whose glow has run out frees its sprite and resets, the others scale
and slide their glow sprite towards its slot (each slot is 26 pixels above the one before).
m20r: named constants, not literals: each one takes a symbol in VC's constants chunk, which moves the pool constants'
symbols and with them the order of the four reloads behind the cue (11 to 18 names 0, 10 names 11, literals 16). q14x: they are the
file's own constants now, 12 different ones; for the match only: krPipPopScale for the 2 of the size, krUnitScale and krStarStartAngle.

## 0x0004D800 CB3HUDBoostBar::Update

FUNCTION: 0x0004d800
The `and esp,-8` frame with no local: a deleted 8-aligned temporary (CONV_ALIGN_NEED) in a virtual whose callees
realign (esc34; a dead CVec2 instead also realigns but limits 0x4D310's callee 0x4B1C0, R11).

## 0x0004D940 CB3HUDBoostBar::AttachToSelf

(q35x) A second copy of this file's krRandomIntToUnit. As an alias to it (which has to be `extern` then) 0x48C00 and 0x4C390 are lost in the
whole-program link: LTCG holds only a constant no other file can see over a store.

`float g_breakerRandScale = 2.32830644e-10f;`
0x0054f46c (XCU sets 2^-32 = 0x2F800000; mvploop62)   // q6x: until vehiclesoundset.cpp, rigidbody.cpp, propphysics.cpp, crashcount.cpp, trafficaudio.cpp, trackaudio.cpp, musicplayer.cpp, effectsmanager.cpp, crashdirector.cpp, fxtypes.h, stylisedtext2d.cpp, partdamage.cpp, entitytable.cpp, trafficwreck.cpp, trafficsystem.cpp, aicarphysics.cpp, debugdisplay.cpp, vehiclefire.cpp, roadnode.cpp read their inlined copy of the code that reads this file's krRandomIntToUnit
