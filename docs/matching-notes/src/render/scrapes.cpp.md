# Matching notes: src/render/scrapes.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000450E0 CScrape::AddPoint

FUNCTION: 0x000450e0
f37c 17 -> MATCH: the contact is copied into its own local that never escapes (`CVec4 lifted = pos;`), lifted in
place (`lifted.y += 0.0254f;`) and its x, y, z copied into the new point with CopyXYZ. The in-place add gives the
lifted y two uses (the store back and p.y), so it is computed as its own statement before the x copy: now lands in
XMM1, x is held in XMM2 and stored after p.y. VC then drops the store back (the local is never read again and its
address never leaves the function) and gives the dead local the scratch vector's slot. The same statements on the
address-taken scratch `src` keep the store (11); `p.y = src.y + 0.0254f` in any spelling is forwarded into the
p.y store and x is stored at once (17).
Superseded notes (esc666 49 -> 17, every stack slot now the game's: (1) the new point is ONE
CSkidPoint local (pos 0x30, side 0x40: a struct local sits above the CVec4 locals and the call's result
temporary; two CVec4 locals p/side sit below them); (2) `src` is one scratch CVec4 reused three times: the
int copy of pos, the movaps copy handed to TransformPoint (`src.v = p.v`), then dir and the cross product
(`src = Vec4Sub(..)`, `src = Vec4Cross(..)`). Named result local 55, reference-bound result 47, struct
declared first 17 (same). Left: the first block's XMM homes (game now=XMM1, src.x held in XMM2 and stored
AFTER p.y, y in XMM0; ours now=XMM0, x stored at once from XMM1): an inline (d, x, y, z) setter 17, x/y/z
float locals 17, x local stored after y 27. Older: the game copies pos into a second local before lifting it and passes TransformPoint a fresh copy; local layout and scheduling differ; esc371: 81 -> 49: pos int-copied into `src`, p built x/y+0.0254/z from it (w never written: the game stores only x, y, z of its copy), TransformPoint given `CVec4(p.v)` (a movaps temp in src's dead slot; a named `CVec4 t = p` is a 4-int union copy: 89), `side.w = now` before the transform (frame 0x38 -> the game's 0x48); left: slot order (game src/temp 0x10, result 0x20, p 0x30, side 0x40; ours p 0x10, side 0x20) and now in XMM0 not XMM1; p declared before src: no change)
f7a: the game holds x in XMM2 from its load (right after src.x's int store) to its store after p.y's, as a value
with two uses would be (f4); tried: stores y,x,z (27) / y,z,x (28), locals x,y,z stored y,x,z (27), `y += K`
local (27), now read after the y store (19), `src.x + 0.0f` / `* 1.0f` on x or x and z (folded: 17).
Appends a point 2.54 cm above the contact (moved into world space by mat), or moves the last
point instead while the trail keeps going straight. The side vector is dir x normal; its w is
the time.

## 0x00045310 EndScrapes

Start of the texture strip per trail variant (.rdata 0x00387E94) and the end of the last one (q37x: the game's table has the 1.0 too).

HAND-ASM: the same a + (b - a) * t as core/vec4.h's Lerp with the reference parameters named in the asm (as
math/intersection's and hud/stylisedtext2d's LerpDirect): DrawScrapes reads `a` (type->colour, offset 0) from type's own parameter
slot ([ebp+0xc]) and spills only b's address (esc380 census: a=PARAM b=SLOT at 0x4567C).

## 0x000453F0 DrawScrapes

Built in every link since 2026-11-21 (was `#if B3_MVP || B3_FINAL_DRAFTS`, esc65; mvp_loop57: without it the
skid/scrape trails are never drawn): at score 2 the real body gives CScrapeMgr::Render 0x44E70 its whole-program
MATCH (test link 3,446 -> 3,449, 0 lost).
f22a: 300 -> 2 with the body enabled in the harness (guard off, the driver's stand-in off: sparks 9/11, Render
0x44E70 MATCH with the real body, count=EDX as the game). Causes, in order: (1) the colour lerp is the inline-asm
Lerp in its direct form (LerpDirect above; esc380 census a=PARAM b=SLOT): its ESI/EDI use is what keeps the
constant 1 out of EDI (the esc44_parked "constant web" symptom), keeps `type` in its parameter slot (no
CONV_STACK needed) and gives the game's frame (0xb4): 300 -> 111; (2) CScrapeType's colours are CVec4 members
(a cast of float[4] spills a's address) and the width is LerpF: 99; no CONV_STACK(type): 53; (3) the offset is one
expression `p->side * halfWidth * vOffset`: 40; (4) `float u` computed first, then v stored before u: 28; (5) the
vertices are indexed, `&g_scrapeVerts[j * 2]` declared after p, not a walking pointer: 2.
Left (2 regalloc rows): the point's address is [offset + list] in the game (`subss xmm2,[eax+edx+0x2c]`,
`lea ebx,[eax+edx+0x10]`: base = the strength-reduced j * 0x20, index = drawList), ours [list + offset]; no
change with a list local, `points + j`, `&j[points]`, a reference, an age local; reading side.w without p: 15.
FUNCTION: 0x000453f0 (MATCH m4v 2 -> 0: the count tested in front of the loop. History: 2; m2b unchanged, 10 forms of ternary addresses and byte offsets; f22a score 2 when enabled, see above; older notes: p534 re-check with the real body enabled in the harness: 164 differing lines in DrawScrapes (count in ECX, the constant 1 in EDI so the loop mask is `and eax,edi`, type/list homes rotated, vertex pointer kept in EDX not ECX), and 0x44E70 Render and 0x450E0 AddPoint differ too; not pursued further) (enabling it costs the CScrapeMgr::Render 0x44E70 MATCH; p350 driver kept at research/parked/p350_sparks.drv.cpp) (NONMATCHING body is the same code instruction for instruction (render-state switch, strip build, colour packing with FloatToInt, draw call) but register allocation differs: the game has count in EDX with the constant 1 in ECX and 0 in EDI (guard test `mov al,[g]; mov ecx,1; test cl,al`), ours has count in ECX, 1 in EDI, 0 in EBX, so the Render call site (0x44E70) now reads `mov ecx,edi` where the game has `mov edx,edi`; type is reloaded from [ebp+0xc] each iteration in the game, kept in ESI here; tried: CONV_STACK on list/type, int total = count copy, FloatToInt pack helper, RwV3d copies, vector splat forms)
l1t (2, unchanged; 20 more forms): the index through `const int &` 2, a ternary with equal arms on s or vtx 2 (on the list,
t, type or n 19-111), the address as integer or byte-offset sums in either order 2, a byte offset stepped in the loop 95.
f37c (2, unchanged; 37 more forms): the two SIB rows keep ours' [list + offset] with the point as CVec4 pairs
(`&points[0].pos + j * 2`, a shared `k = j * 2`), `p = points; p += j`, a pointer to side with pos at [-1], an
inlined CScrapeList member accessor (pointer or reference result), the list / the points / j held in a one-element
array (the form that blocks forwarding in 0x3A840), `if (n >= 2) { .. }` instead of continue, the clamp as ?:, a
bool for n < 2, a list local for the count. Worse: side.w read before p is declared 34, vtx declared before p 21,
vOffset after the n test 18, a walking `it` copy of list 52, list[i] 109, a do-while j loop 232, unsigned j 173,
`v[j * 2 + 1]` indexing 150, a list local used for both the read and p 112.
Draws one type's trails as triangle strips of left/right vertex pairs, one strip per trail: the colour and
width fade with the point's age, the sideways offset is lifted 2.54 cm. count in EDX, list and type pushed.

`static SScrapeVertex g_scrapeVerts[32];`
0x00754820 (q34x: static of this function, as its block in .bss says)

`if (count > 0)`
m4v: gives the inner loop the game's base / index order; the for tests the same

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
The game has this table of the sparks' effects between the data of skids.cpp and timewidget.cpp, not in fx/effectsmanager.cpp (q31x), which reads it.
