# Matching notes: src/render/lensflare.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Round 45 drafts (sun flare occlusion, effects pass, blob shadows). Gated behind B3_MVP_FLARE until
mvp_loop48 fixed the shadow (DrawShadow 0x19A7C0 scale/alpha/segment), the test quad's UV set and
FlushFlareC's colour conversion, and ran them 150+ s of race without a fault.
(esc230) The B3_MVP SpawnFlare forwarder that was here is gone: environment.cpp calls SetupFlareA 0x32DC0
itself (SpawnFlare was a trap in the final link). The includes, the history type and 0x38200 below are
harness-visible (p565).

`#include "render/trailcamhist.h"`
g_trailCamHist (k1t: shared with effectsmanager.cpp's 0x17EE00)

## 0x00032930 MatrixInverse

FUNCTION: 0x00032930
i6b 196 -> MATCH: the elements are read through the by-value accessors GetX() .. GetZ() and written in their natural order (196 -> 30: VC
then multiplies in the written order), plain literals instead of the opaque g_k3B168C / g_k3B16C0 (30 -> 4), the translation in a local (4 -> 0).
Superseded notes (i1b 203 -> 196, a climb over statement order and parentheses. h16b: 203 holds, ~150 more climber builds with the products written as the game multiplies them (row references, all sum forms): best 232. h9b: 203 holds, 146 climber builds of a rewrite in the natural order, best 235. h2f 236 -> 203: the rows copy-constructed (`CVec4 a(m->row[0])`), inv declared after the first scale, det summed with `+=` in the game's y, z, x order; 196 with x before z, not landed because it is not the game's sum. ~390 climber builds of element order, operand order, sign-vector order. w51k re-measured 236, no change: det's three products in any source order (`a.x*row0.x + y*b.x + z*c.x`, operands swapped, all identical asm: VC canonicalises the commutative order, the game's y,z,x vs ours z,x,y follows from ours hoisting c.x into XMM1 early) and swapping the one/neg declaration order (only the .rdata layout moves) change nothing; the game's inv lives in the slot [esp+0xc] that the later `operator*=(float)` temporaries reuse (stores xmm3 back to it), i.e. its range is split by pressure at the det (a.y/a.z in XMM4/5 there, b.y/c.y/b.z/c.z in XMM0-3); ours loads b.y,b.z right after the b copy (game: b.z, c.y, c.z, b.y in use order) and so frees no register for it; slot order a/b/c = 0x10/0x20/0x30 in the game, b/c/a in ours (all nine elements are read once after value numbering: a tie by last use, not a source form found); w49o 242 -> 236: the sign vectors and inv take their 1.0f / -1.0f from the opaque pool objects `g_k3B168C[0]` / `g_k3B16C0` (harness/render/lensflare.consts.nogl.cpp): the game loads both into XMM0/XMM1 at entry, a literal -1.0f was loaded late into XMM4. Left: the row copies sit at 0x30/0x10/0x20 in ours, 0x10/0x20/0x30 in the game (declaration order of a/b/c does not move them; a separate `CVec4 a; a = row0;` is 367), inv in a stack slot, the divide's 1.0 reloaded from memory (`g_k3B168C[0] / det` scored the same). older: esc426 246 -> 242: `float inv = 1.0f; if (!IsNearZero(det)) inv = 1.0f / det;` (the game stores 1.0 into inv's slot at entry with the sign vectors and divides over it); still left: the game keeps inv in a STACK slot (ours XMM4; CONV_EXPOSE(inv) 244, worse), row copies a/b/c at 0x10/0x20/0x30 (ours 0x30/0x10/0x20); structure right (cofactors, sign vectors, det/IsNearZero, operator*=(float), operator-) but schedule/regs differ: game loads b.z,c.y,c.z,b.y into regs right after the row copies, ours reloads from memory and puts a/b/c at other slots; tried: row copy order, sp/sn first, float locals, inv first)
In-place inverse of an affine matrix (rows 0-2 by adjugate / determinant, row 3 = -(t * R^-1)); `this` in EAX.

`extern inline void MatrixInverse(CMatrix *m)`
h1f: a COMDAT in the game: 0x33130 reloads EAX = &m after it

## 0x00032CA0 InitFlareQuad

FUNCTION: 0x00032ca0
i9t: the pairs are plain CFlareUVs, not CVec2s. With CVec2 (8-aligned) this counted as one more aligned callee of
CB3World::Construct 0x1A9C50, which then stopped merging the `add esp` of its two BuildEffectDome calls (link only).
The zero stores come first: a zero use in the entry stretch pulls the zero register (EAX) over the whole body, so the CVec2 round trips use ECX/EDX.

## 0x00032DC0 SetupFlareA

FUNCTION: 0x00032dc0 ?SetupFlareA@@YAXPBUCVec4@@0MM@Z (MATCH, i5b 8 -> 0: the screen and projection globals are stored through SetFlareValue; the inlined references move the `*a` load in front of the size*2 and 128.0 loads (four of the stores are enough: ScreenW, InvFov, Height, ProjY; with SizeX as well it is 8 again). Older: prologue/convention (a=EAX->ESI, p=EDI, two stack floats) and TransformDirection out-of-line call match, r.z lands in XMM4 (game XMM3), the game holds a*128 in XMM4 and stores the globals later (frame 0x4c vs ours 0x5c: one slot too many); tried: CVec4 r; r = ..., right *= 6000, helper for the up/cross, w/h loads first; esc298 (score 20 left: the game loads *a before size*2 and computes ProjY as movss xmm2,[r.y]; mulss xmm2,xmm0): an `inv = 1/r.z` local in any operand order fixes ProjY but hoists the r.x load for ProjX (still 20), py precomputed (20), (1/r.z)*r.y (20); f4c 20 -> 8: ProjX keeps the expression, then `r.z = 1.0f / r.z` and ProjY = r.y * r.z (the reciprocal as a stored member, not a temp, is what keeps it in XMM0 and loads r.y into its own register; VC folds every pure-expression or named-local form to `mulss xmm0,[r.y]`). Left (2 rows, 8): `movaps xmm4,[a]` is the block's first instruction in the game, ours puts it after the size*2 and 128.0 loads; 40 forms: SunA before SizeX gives a, 128, size (27), a CVec4 copy/assign of *a before SizeX, `=` then `*=`, a `sun` temp, size *= 2, 2.0f * size, a 128 local, a reference: all 8 or worse; none of the flare globals has its address taken in the XBE, so it is not an alias barrier)
f37c (8, unchanged): the two rows are the esc579 class (one independent load placed by the post-RA scheduler).
Same code (8) with `col.v = a->v` read before SizeX and used for SunA, the same through a one-element __m128 array,
`col *= 128.0f` on that copy, `g_flareSunA.v = a->v` before SizeX then `g_flareSunA *= 128.0f`. Worse: a CVec4[1]
copy 38, a `sunA` local stored after SizeX 52, a `sizeX` local stored after SunA 27. With SunA's statement first
the order is 128, a, .., size (27): inside one statement the constant is loaded before *a, so the game's
a, size, 128 is not a statement order.
Sets up the sun flare for FlushFlareA: projects the sun direction `p` into the view, fills the
screen-size globals and builds the four corner positions (right/up from p, far-plane offsets).
a = EAX, p = EDI, the two floats are on the stack (ret 0 / caller-pop).
esc656: the parameter order is the header's (p, a). Until then this definition named them (a, p) while
render/flare.h and the callers used (p, a): same mangled name, so every build linked, and the MVP scaled the
sun's direction by 128 as its colour (a blood red sun) and projected the colour as the direction.

## 0x00033130 FlushFlareA

FUNCTION: 0x00033130
t5x 19 -> MATCH: natural statement order, only blue's load in equal arms: that gives green one use more than blue, so green is
coloured first (ECX) and blue second (EDX), and both masks stay in the last block, behind the first vertex's x.
Superseded notes: (19; m18r 60 forms, unchanged, 6 in scratch (build/agent_m18r/l33.py z1), all registers right, only `and edx,0xff` stands in front of `addss xmm0,xmm4`: `tex` = g_flareTex volatile, `tex2` = g_flareTex2 plain, blue plain, store tex, red plain, store tex2, green volatile, `int hi; if (green > red) hi = (red << 8) | green; else hi = (red << 8) | green;`, vertex 0's x, `colour = hi << 8 | blue`. The equal arms give green ECX and blue EDX; blue's mask in the last expression 108, the vertex's x further up 71-145; m16r unchanged, 54 forms: both textures volatile into locals, blue plain, red and green volatile between the two binds gives every register at 23, only blue's conversion sinks behind green; m15r unchanged, 23 forms: the second bind right after g_2dBoundTexture and the vertex's x after the colour gives every register and the bind's place, left there only blue joined to the colour before green (33; equal arms on blue / green 34); m8r unchanged, ~59 forms: volatile second bind + red + green with a plain blue 29 (only blue's conversion sinks), blue volatile too 46 (only ECX / EDX exchanged between blue and the bind); m4b unchanged, 58 forms: the second bind loaded first 42 in every order of the colour parts, volatile red + green + bind 29, volatile blue 27;m2b: 10 forms, 42 at best; h2f: 101 climber builds over statement order and operand forms, none under 19. h1f 99 -> 19: skyU as a reference (-37), MatrixInverse and BlurSlotSet as
COMDATs (-7, -17: the game reloads EAX = &m and ECX = 0 after them), the first vertex x before the colour and the
second texture bind after it (-14). Left (5 moved rows): the game loads and stores the second bind through ECX
before the green conversion takes ECX, ours the reverse. Tried: 9 colour forms (nested ARGB, by-reference / by-value
helpers, steps: identical code), 24 positions of the binds and vertex statements (19-118). The notes below on the
colour, the reloads and the u2 sums are solved. esc521 217 -> 134: the game's second `vector constructor iterator` call
(0x33305, CVec2-sized elements x4) is an unused CVec2[4] local: declared, frame 0xb8 -> the game's 0xd8;
tried: SKY_U + angle[i] operand order (same). Older: score 208, structure and calls as the game; left: the colour-pack schedule, TransformVec3Array reuses EAX=&m after MatrixInverse and the last BlurSlotSet pair reuses ECX=0 (the game reloads both: its callees act as COMDAT/clobber-all, R6b), the u2 sums load angle[i] first (game: skyU register copy + memory), and the hr==0 branch hoists the g_flareQueryIdx/g_flareNoZ stores above the unsigned-convert branch (game: after the fidiv); tried: iw/ih/skyU locals vs CSE'd expressions (the dir part now matches), operand order, fade local)
The sun's occlusion test: draws the sun's screen rectangle (set up by SetupFlareA 0x32DC0) at the far
depth inside a visibility test, textured with the sky texture at the sun's direction, and turns the
visible-pixel count of an earlier frame's test into g_flareFade (0x45D180), which FlushFlareC 0x33740
then uses for the flare's strength. Query indices cycle mod 10.

`float cx = g_flareProj.x * g_flareScreen.x;`
b4x: the operands in the order the game loads them (the harness masks it)

`if (green > red)`
t5x: equal arms, needed for the MATCH (register choice)

esc521: an unused CVec2[4] local; the game still builds it with the vector constructor iterator
(0x33305: ctor 0x1A9C40, count 4, size 8), which is all that is left of it.

0x0034C750 `?DestroyResource@D3D@@YGXPAUD3DResource@@@Z` in d3d8ltcg.lib (resource in EDI under LTCG), declared by
its library name so that the whole-program link binds it (f41b / f41c).

The rectangle's corners except v[0].x, which each caller stores first (matching: m9r).

## 0x00033740 FlushFlareC

FUNCTION: 0x00033740
m9r 128 -> MATCH, all in the ghost loop: `(r ? r : r) * scale` gives the copy of r (the plain product copies scale) and
volatile reads of g and b the other two; v[0].x stored before `top` is formed; 0.9f and 1.0f of the loop as volatile reads of
their pool objects behind uvSet (then every other use of the two values must read the same objects); `gh->pos * one` in px
turns the last XMM pair. No BLOCK_BORDER: one behind the v[0].x store helped (84) until the constants were right.
Older notes (m3b 128: 0.9f from g_k3A69C0 no change; other copies of r 148-228. The game keeps r in EBX and reloads it from its slot on the back edge, and stores a corner's x before the uv copy. m2b lead, not kept because it stays above 0 (91, ~58 forms): `int scale = flicker << 6;` after flicker; `(int)(r * scale)`, and for g and b `(int)(*(MATCH_VOLATILE unsigned int *)&g * scale)` (that gives the game's channel copies); uvSet read after cb; sx / sy as `CVec2 s(gh->size * halfW * 0.5f, gh->size * halfH * 0.5f)`; left and top named before the corners call. Volatile on r too: every instruction of the products is the game's but the reload of r (111). Left: the game copies r out of EBX, reads halfH before halfW and stores the first corner's x in front of the uv copy (a volatile store there 170-242). i2b 131 -> 128: the ghost's half width before its y (64 climber builds over order and operands). h14b 141 -> 131: the ghost quad's top edge named before the corners call. Older: h13b 189 -> 141: the ghost loop's flicker is kept unshifted and shifted at each
product (`r * (flicker << 6)`), the screen centre and the corners written in place, uvSet read before the blue channel.
Left: the game multiplies a copy of each channel by the flicker, ours a copy of the flicker by the channel (26 forms of
the product, helpers and channel types: all 141 or worse). h1f 389 -> 356: BlurSlotSet as a COMDAT gives the `xor ecx,ecx` reloads; w19b 630 -> 447 (433 of the game's 441 instructions): the ghost colours are `signed char` (a float -> int cast whose only use is `& 0xff` narrows to the x87 + _ftol2 unsigned-char conversion; the game has cvttss2si + `and ecx,0xff`; `short` also gives cvttss2si and a plain `and` but scores 565 vs 546 here), the ghost uv table is an 8-int-word set copied word by word (the game's load/store pairs through one register, not a CVec2 pair copy), `CVec4 col(g_flareSunB.v)` is one movaps (the CVec4 copy-ctor is four integer moves: -76), the z-enable is `zEnable = TRUE; if (g_flareNoZ) zEnable = FALSE;` (the ternary / if-else form becomes setcc, the game branches: -23); left: r/g/b live in ESI/EDI/EBX where the game has EBX/ESI/EDI (the whole ghost loop is rotated: gh in ESI, scale EDI), the head's rect-corner schedule (right = cx + halfW in place), `xor ecx,ecx` before each BlurSlotSet (the game treats the callee as clobber-all), deferred `add esp` after the shader calls; older: structure follows the game: clamps (cmovg, MinF), colour pack, ghost loop, inlined d3d palette release; schedule differs from the first load: the game loads the four screen/projection globals in a different interleaving and keeps rect corners in [esp+0x14..0x20] with frame 0x54 vs ours 0x64; the ghost/UV tables 0x386A70/0x3FB9E0 are assumed layouts; tried: ternary clamps, MinF for the visible fraction, hoisting the four rect floats before the range test)

h9b (356 -> 189): everything outside the ghost loop has the game's instructions now. The screen centre is a CVec2, the
uv helper assigns the CVec2 temporary directly (a named CVec2 copied through a struct cast inside the helper stopped VC
from merging the `add esp` of the three draw calls; the same text as a macro did not), SetRenderState once per arm, the ghost colours are plain ints packed after the uv
copy, the ghost's corners are locals. Left: the game multiplies copies of r / g / b by `scale` (kept in EDI), ours
copies of `scale` (in ECX), and the registers that follow; operand order, int channels and a scale helper: 189-202.
w49c: 447 -> 395: the ghost uv words are indexed `g_flareGhostUV[uvSet].w[..]` from an int `uvSet` read just before
the k loop. A `const SFlareUVSet &uv` reference made ours hold the set pointer in ESI (+ `add esi, base`), pushing the
gh pointer to EDI at +0x14; the game keeps gh in ESI at +4 and indexes the table by `eax + 0x3fb9e0`. Reading
gh->uvSet first in the body moved the base to +0x14 again (404). Left: the game's cvttss2si + `and` for the ghost
colours (ours `xor ebx,ebx; mov bl,cl` from `signed char`; `int` gives x87 544), the loop's colour/uv schedule,
the head's rect-corner order (cx, halfW, cy, halfH source order: 463), zEnable branch arm order.

`static bool g_flareGhosts = true;`
0x0041A4A4 (q34x: in the game's block of function statics; nothing writes it)

`char *dev = (char *)D3D__pDevice;`
0x0035FB48 (b4x: the library's own name, one object)

## 0x00033F20 FlushFlareB

Packed SSE in the game (0x36D5B..0x36DB6): g*age*age first, then pos + vel*age + that; y = MaxF(y, w).
q is the caller's scratch vector: one for every call in both pools (f26a: the game's frame has one slot for
it, a local here gets one per pool expansion: frame 0x224 -> the game's 0x204).

`__m128 inv = _mm_div_ss(NormaliseOne(), t.v);`
q27x

width re-read from the def per point (0x370BB..0x370C1); constructed in place (esc615)

The big pool divides the colour local by 128 again per point (0x37C8D, [esp+0x20], never read
for output: a dead computation the game keeps because `c` is address-taken). A template flag
(esc492): as a plain bool parameter the history search above stops being unrolled x8 (1320).

esc493: register 0 (D3DVSDE_POSITION), not D3DVSDE_VERTEX: the game's push header is 0x101A00
(NV097_SET_VERTEX_DATA4F_M slot 0, 0x372B6); d3d8ltcg writes 0x101518 (SET_VERTEX4F) for VERTEX.

The colour clamp to 255 per lane (0x36C16..0x36C4D). The 255 vector is a local of this inlined helper, not of
DrawLightTrails: as a caller local it sat mid-frame (every float temp 0x10 low, 401); as an inline expansion's
local it ranks at the top of the frame below g like the game's (262, w59c).

## 0x000367C0 DrawLightTrails

FUNCTION: 0x000367c0 DrawLightTrails (MATCH, m4b 12 -> 0: one interval counter k for both pools. Older: 12; m2b unchanged, 32 forms of aggregate counts (rule 45), helper temporaries and loop indices; i5b 18 -> 12: pool 2's colour through a pointer stepped at the end of the loop body (`src++` in the for header 18, both pointers 35-43). Left: gi and the packed colour swap slots (0x70 / 0x7C); names, declaration order, reference or value parameter, loop forms do not move them. h18b 262 -> 18: gi, j, grp, life and the packed colour declared once in the caller and passed by reference, as esc617 did for the vectors: the two inline copies then share their slots as in the game (each alone gives 239-270). Left: gi and the shifted colour temp swap slots (0x64 / 0x70), and pool 2's two strides (colour +0x10, ring +0x14) step in the other order at +0x1881; 28 forms of declarations, loops and copies hold 18. Older: h9b: 262 holds, 118 climber builds over how the ring reaches the loops (reference, pointer, indexed at each use, its two fields) and how c is written. score 262 (w59c, was 401: the 255 vector is the local of an inlined helper TrailClamp255, which puts it at the top of the frame below g as the game's; left 262: the game's ring pointer (12 refs, a real local) sits below c (9), ours above c (a compiler spill); tried, no better: a walking `rp++` ring pointer in both pools / pool 1 / pool 2 (296 / 283 / 275), c block-scoped per pool (581), a separate c2 for pool 2 (442), DrawTrailRing taking the ring by pointer (262, same); w52c, was 442: the interval's ta/tb/ua/ub are function-level floats assigned in both pools' k loops, so the two pools share one set of four slots like the game (the game's slots 0xbc/0xb8/0x104/0xcc are stored in pool 1 and re-read in pool 2); left: the frame still differs by the slot ORDER: the game's k255 (CVec4, 5 refs) sits at the very top of the frame directly below g, ours in the middle (0x74..0x80), which pushes every float temp 0x10 down; k255 at function level (before or after g, before `def`) or in the k loop: 577 / 401, no change of the slot; a `const CTrailRing *` local assigned per ring is optimised away (401); declaring c / ta.. in another order: no change; slot map game->ours: c is at the game's raw +0x20 (ours +0x10), the ring pointer at +0x1c (ours +0x2c, above c); f26a, was 459: TrailPointAt's sum vector `q` is one function-level scratch passed by reference like esc617's quad locals: the frame is now the game's 0x204 (was 0x224); the same for TrailNormalised's sqrt local is neutral (it already shared); left: 334 stack-slot rows, the slot ORDER (game slot 0x1c = the ring pointer is ours 0x2c/0x60, the game's 0x50/0x60/0x98..0xdc each hold values ours keeps in 2-4 different slots), 47 jump/operand rows that follow them); w29a 459, no change; 1369 insns vs 1370, frame 0x224 vs 0x204: the game keeps the ring pointer in a real local slot [esp+0x1c] just below `g` (12 refs), ours spills it above all locals ([esp+0x2c]); a `const CTrailRing *` local, a function-level pointer assigned per ring, a CVec4-returning TrailSplat255() temporary for the 255 clamp (528, frame 0x234): no better; the game's k255 sits at the very top of its frame, ours mid-frame; stmtsweep: none better; esc617 551 -> 459: DrawTrailRing's quad locals p0..v3/uv0..uv3 declared once here and passed by reference (frame 0x234 -> 0x224, game 0x204); a struct of them 1101; left: the rest of each expansion's temporaries (TransformPoint results, TrailNormalised/TrailPointAt locals) still get a slot per pool, the game's one; esc493: SetVertexData4f(D3DVSDE_POSITION), the game's 0x101A00 header; esc492 559; esc488 776, from 2900): only stack slots and loop-head padding are left, frame 0x234 vs the game's 0x204: the game gives both pools' DrawTrailRing copies the same slots, ours lays them out separately; esc492: ring.life copied to a local before the colour (776 -> 640), k255 stored x first, MaxF before the x store (603), the big pool's dead per-point colour /128 as a template flag (559; a bool param 1320, a pointer param 1496: the history search stops unrolling))
trail on the stack (ret 4). Normal pool: one quad list over every history interval younger than the
def's max age (+0x5C), rings still live, colour = colour*colour.w/128 (max 255, alpha 255). Big pool
(only while sparksOn, the crash state): one quad list per interval, colour bytes as stored, no live test.

esc617: the per-point quad locals of both pools' DrawTrailRing expansions, declared once here: the game
gives both ring loops the same frame slots, and VC7.1 never shares slots between two inline expansions'
aggregate locals (a struct of them instead: 1101; per-expansion locals: 551).

h18b: the same for the scalars: group / point indices, group pointer, ring life and packed colour (262 -> 18)
matching (m4b): one interval counter for both pools; a `k` in each for header swaps the slots of gi and col

`const CVec4 *colour = trail->colour;`
i5b: steps before the ring at the loop's end, as in the game (+0x1881)

## 0x0017F7E0 CoronaFxDraw

FUNCTION: 0x0017f7e0 CoronaFxDraw (MATCH, h18b 10 -> 0, source unchanged: the harness now links the real streaks.cpp (lensflare.streak.cpp); its Update stand-in kept the `dir` pointer. Older: h13b 16 -> 10: the flash time is read twice, no local. Left: 10 slot rows,
the negation's temp and `dir` swapped (~80 forms of names, scopes and setters: none under 10). h2f:102 climber builds over statement order and operand forms, none under 16. esc582: 16: the negated environment colour's temp and `dir` swap
homes (game temp 0x40, dir 0x50 shared with the quads' col) plus 5 scratch picks; `CVec4 dir = -..` / temp argument
/ `const CVec4 &env` 85, env copy + dir init 16, one function-level vector for dir and both cols 29, function-level
col 25, permuter 600 s; f4c: 20 more forms, all 16 or 85 with the same two facts: (a) operator-'s result r and
the copy passed to Update swap slots (game r 0x40, copy 0x50) whether the copy is a named dir, an initialised
dir, a const dir, a bound reference, the argument temporary, or sits in its own block / at function level (the
env copy is needed: without it 85); (b) the player's car pointer reuses EAX in the game (`mov eax,[eax+car]`),
ours takes ECX and the two `lea` for &col rotate with it: a car local, pointer-to-pointer, array index and a
shared racer-offset local all give the same code; draft; the streak draws 0x34130 are not drafted; esc75: promoted out of B3_MVP: compiled and called from the driver it costs no match in this TU)
fx on the stack, view on the stack, ret 8. Not drafted yet (left out, not trapped):
  0x34130 (draws one CStreakList: the car light streaks, edi = streak, list on the stack).
0x38200 and 0x367C0 x6 (fx+0x39DD0, stride 0xF0) are the drafts above (mvp_loop57).

h13b: read twice, as the game's schedule needs (a local `t0` costs 6 rows)

==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
address order; .bss in predicted name-hash order (docs/research/bss-order.md).

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
(q33x: from core/gamedata.cpp; vectors with their constructor, not const: they lie among the constant vectors of .data)
(dp1) Four sets, 0x80 bytes: the next file's axis vectors begin behind them (0x3FBA60). Until then the table had four more, read off those axes.
