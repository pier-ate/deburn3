# Matching notes: src/cg1/render2d/render2d_004.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001C0430 BuildUiStrip

FUNCTION: 0x001c0430 ?BuildUiStrip@@YAXPBUSUiSegment@@PAUCVec2@@H1M@Z
f39b 3 -> MATCH: the segment through a reference local (`const SUiSegment &s = segs[i];`; a pointer local is the
same code): the segs induction variable is then created first and the advances run segs, corners, uvs. f39a
13 -> 3: the thickness products inside the corner expressions instead of scaling n in place. History:
(f38z 25 -> 13: one vertex index `int j = i * 2` for corners and uvs, stepped
by `j++` between the two vertices: uvs is then strength-reduced as the game's (loaded after the jle, biased +4,
[edx-4] .. [edx+8]) with one advance of 0x10. Left: the first sum loads segs[i].x before `mulss xmm1,xmm3` and adds
the register (game `movaps xmm0,xmm1; addss xmm0,[x]`; sum spellings, named sums, an x local: same code) and the
advances run corners, uvs, segs (game segs, corners, uvs). The other 13: `CVec2 *uv = &uvs[i * 2]` + `uv++` with
corners[i * 2] / [i * 2 + 1] has the game's sum but corners arrives in EDX and uvs sits in ECX (convention differs:
not kept). f38z worse: `j` / `j + 1` without the step 74, shift 103, a vertex counter of its own stepped twice
56-57, corners indexed + uvs on j 28, corners on j + uvs indexed 22, both as stepped pointers 27, segs walked 30-81,
a segs reference 20-24, operator+ 34, corner fields stored one by one 87. Declaration places of j / i: same code.
f9c 44 -> 25: corners indexed (`corners[i * 2]`, `corners[i * 2 + 1]`) with uvs
still walked: one corners advance by 0x10, [ecx+8]/[ecx+0xc] stores and the game's `movaps; addss [x]` sum.
Left: the game's uvs pointer is biased +4 ([edx-4] .. [edx+8]) and loaded after the jle, and the advances run
segs, corners, uvs (ours uvs, corners, segs). Worse: uvs indexed too (74), a `CVec2 *uv = &uvs[i * 2]` local
(75), {a, b} pair views for uvs / both (83) or corners only (48), a float view of uvs (84), a j += 2 index (78),
corners walked with [0]/[1] and += 2 (64-68). esc398 135 -> 44: CVec2 n local scaled in place (n *= inv, n *= thickness: the CVec2 local ends the and-esp-8 frame, entry-aligned EBP frame as the game), segs indexed, corners walked with *corners++ and uvs += 2 at the body end (convention now eax/ecx/xmm3 + stack count/uvs = the game's); left: the game's corners advance once by 0x10 (c[0]/c[1] with one += 2 was worse, 68-81, regalloc), uvs biased +4 ([edx-4]), the increments in segs/corners/uvs order, uvs loaded after the jle; tried esc398: all-index (76-78), header pointer walks (69-87), uvs CVec2 ctor (105), g_k3B168C vs 1.0f (1.0f hoists into XMM5 as the game). esc224: five declaration orders with count/uvs first all 135, the and-esp-8 frame comes first; mine gets an `and esp,-8` frame with thickness in XMM4 and the loop uses unrolled index addressing; the original is an entry-aligned EBP frame, thickness in XMM3, pointer-walk with segs+4/uvs+4 bases and the count param slot reused; tried: sqrtf vs Sqrt asm, CVec2 uv temps vs raw floats, CONV_STACK count/uvs, aligned helper caller in the driver)

## 0x001C0520 SUiPanel::Init

FUNCTION: 0x001c0520 (esc601 MATCH: `*listSlot = list` through a named `SUiItemList **` after the count store
(the esc569/esc590 slot lever); history, formerly not matching: esc384: still 7; the game stores running, count, list before the divides; with
`m_list = list` anywhere after the char store g_uiClock.m_running ours sinks it below m_invExtent (to the *scale
load); tried: running/count/list, running/list/count, count/running/list (8-11), m_30 first, m_invExtent from a
ctor (26), inv declared first, list through a local (8). Older: same instructions modulo: inlined clock Init store order (original: startFrame, rate, newRate, tickTime, zeros; ours puts tickTime before rate/newRate), m_count/m_list stores hoisted above the 1/extent divides in the original, and the extent local sits at the lowest slot [esp+8] in the original (ours [esp+0x10]); tried: Init order variants (rate/newRate first made 1 live in EAX), named inv local, count/list before/after;
esc378 92 -> 8: the game's off/origin go through the CVec2 operators (`off = *scale * ext; m_origin = *origin - off`: off lives in memory at 0x18, which put ext at the lowest slot), m_count/m_list before the inv divides, tickTime after m_newRate. Left: the m_list store (`mov [esi+0x2c],edi`) sinks below the divides in ours; tried: list before count, m_list right after UiListExtent, before the clock code (17), m_30 = f with them (11); esc381 8 -> 7: m_list stored before `m_running = true` (the list store then stays in the store run, one slot early: game running, count, list); the store sinks below the divides whenever it follows the count store in source (run/list/count 8, count/run/list 11); also tried: inv as a direct temporary (26), inv by fields (8), inv stored before m_30 (8), a `one` local (8); esc388: 1.0f read through g_k3B168C[0] with running/count/list gets the game's store order but the aliasing read lands after the stores (18); a `one = g_k3B168C[0]` local read before the stores (8: the list store then sinks to just above the *scale load, i.e. to the first possibly-aliasing read; the register-valued store sinks, the loaded count does not); best score 7; esc566 (running, count, list order): an
always-true `if (this)` around the list store, `m_count = count, m_list = list`, `(void)&list`, a `self` copy of
this: all 8; permuter 600 s mix: 7)

esc601: the list store through a named slot pointer keeps it in the store run above the
1/extent divides (a plain `m_list = list` sinks below them).

matching (i4w): the address of `color` is taken, so a caller's colour local counts as escaping (0xDAED0)

## 0x001C0790 UpdateUiList

FUNCTION: 0x001c0790
f7c 12 -> MATCH with no source change: the driver is linked before this TU (`// HARNESS-ORDER: drv-first` in
harness/cg1/render2d/render2d_004.drv.cpp). The entry `push ecx` is the alignment pad for the recursive
DrawUiItem, and LTCG's alignment decisions follow object order (esc674, esc696: this function already matched
in the whole-program link in address order). The view->m_list re-read each iteration is the game's.

## 0x001C0890 UiItemIsLeaf

FUNCTION: 0x001c0890
(esc245, ddc's form: dir scaled in place y then x, 1.0f read through the incomplete array g_k3B168C[].)
True when both side edges of the quad lie within `tolerance` of the p0-p3 edge line (the item is
flat enough to draw as one piece).

## 0x001C0BD0 UiItemDrawLeaf

FUNCTION: 0x001c0bd0 (h6d 47 -> MATCH: the corners in one expression each, `origin + corner * sc` with the origin
through a CVec2 reference and corners 1..3 through a stepped pointer (this gives the y sums `movss [t.y]; addss
[esi+4]`); all four through the pointer 29, all four indexed 47, any loop 133+. History: f12c 118 -> 47: (1) the four corners are four separate statements, not a
loop: a compiler-unrolled loop gives the products and the sums three temp slots, four statements give the
game's two (56 stack-slot rows gone); (2) the product is `corner * sc` (sc * corner loads the corner first,
the game copies sc: `movaps xmm1,xmm0; mulss xmm1,[corner]`); (3) sc is the CVec2 operator* of the view scale
and the panel extent, and the origin is read through state->m_originX/Y, not through a `const CVec2 &origin`
local: with the reference local VC swaps the sc.x product's operands. Left (8 operand rows): the y sums, game
`movss xmm2,[t.y]; addss xmm2,[esi+4]`, ours loads [esi+4] first; source operand order does not change it
(t.y + originY, originY + t.y, operator+ either way, a float* view of the origin: all 47 or 58). esc426 242 -> 146: the segment directions as CVec2 differences (`*(CVec2 *)&segs[0].dx = pt[1] - pt[0]`: the game builds them in a temp slot and copies them as ints), after the two origin copies; operand order of the sc products makes no difference; and-esp,-16 frame, convention (item=EAX, view=ECX, a=EDI, three stack args), branches, strip/draw calls and loop shape agree; differs in scheduling: the game loads view*extent products first (V[0]*S[8], then S[0xc]*V[4]) and keeps sc in memory with the corner math reading it back, ours computes it later in registers; the game builds both segments' x/y by integer copies interleaved with the dx/dy subtractions; BuildUiStrip's thickness is XMM4 here vs XMM3 in the game (callee NONMATCHING); tried: sc as ctor vs assigned CVec2, operand order of the two products, origin copy vs reference, origin + sc*corner vs corner*sc + origin, CVec2 copies for the segment origins)
Draws one flat curve item as a two-segment strip (the item's end points and tangents), thickness
`d`, scaled by the view and the panel extent and placed at the panel origin. The texture
coordinate scrolls with the UI clock. item=EAX, view=ECX, a (texture)=EDI.

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
