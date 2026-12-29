# Matching notes: src/world/trafficdraw.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

world/trafficdraw. Part of trafficsystem.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

f38m, Streak 0x1A55D0 (25 holds): CONV_STACK on origin / vel / racer in all 7 combinations, each with both add
orders: 25-35 (only vel alone keeps 25). The origin load is hoisted in front of the t store with or without the
pin. FxGlowStreak's parameter order (include/fx/effectsmanager.h) is the untested lead for the call set-up, after
the StepLaneSpan / NextTable result (docs/research/batches/f38m.md).
f38o: that lead is closed. The call set-up already has the game's instruction order (size, vel, &pos, owner
pushed, then b in ECX and a in EAX = the declaration right to left); only the scratch registers differ (game vel
ECX / size EAX / &pos EDX), which follows from the first half: the game loads `racer` into EDX before the multiply
while pt is still live in EAX. Also 25-55: pos-first add 29, origin / racer->pos pointer locals 29, the vector
locals declared first 29, the size expression in the argument list 32, pos computed before up 55.

esc452: each draw list keeps its count right after its array (game frame: list +0x180 / count +0x480, VIPs
+0x484 / +0x544, flow +0x548 / +0x948), so the count is re-read after every store through the array.

The game's frame object: the draw lists sit in the 0x7D0 bytes in front of the batch, and the whole object is
the CDriverBatch the stream's blocks fill (w8c: the lists + batch at one address, 0x9B4 bytes; the batch
pointer is the frame's address, `lea edx,[esp+0x180]`, not a runtime `&sb - 0x7D0`).

w52c: LengthSq's result slot is one function-level scratch `t` for both call sites (the game's two squared-length
temporaries share a frame slot; per-expansion locals get one each).

0x314F0 (EDI = the draw view at car+0x1360, the pushed flag block at car+0x13E0): the frustum test of the
view's sphere (+0x30, radius = model+0x14) into view+0x5B, and whether any wheel of the flag block shows 3.
esc568: RenderTraffic aligns; its direct FxSub187C70 calls took that function's EBX param away in ltcgfull
(esc57/esc65). Called through a forceinline helper, which carries no aligned context (esc500).

## 0x001A4540 AxisAlignedRotation

FUNCTION: 0x001a4540 (matches with the ddc stand-ins (esc239); earlier notes: orig loads the 1.0 constant first (XMM1) and computes t=1-cos before the negation, then the scheduling/XMM homes of the later 1-diag terms follow; mine loads 1.0 into XMM0 after the negation; tried: -axis+1 in one expression, split neg/add/mul, t before/after the vector copy, += with set1, (-axis+1)*(1-v.y) one expression (92), `float one` local, t from sc, s local, 0.0f-ns, diag rows first; suspect: t/1.0 scheduled across the operator- asm block - orig keeps t live across it; best score 60)
Rotation by `radians` about an axis-aligned unit axis (the cross terms of a general axis rotation are
dropped, so `axis` must have a single non-zero component). Returned by value (hidden slot in EAX).
Rotation matrix about a unit axis (axis components act as 0/1 selectors) by `radians`.

## 0x001A4710 RenderTraffic

i9v 396 -> 152 (14 rows without stack slots, was 86): the visibility block as one inline on the view part at d+0x70 (lod keeps EBX:
338), the +0x373E4 store in each arm (282), vis read back from the view (248), `d = lod; d *= scale` (234), the second light
loop's cross product scaled with *= (200), the stream array indexed again at ForEachB (159), the mask word by index (149), the
flow copy in the game's order (152). Left: scalar slots, vel / origin of the two light loops share slots in the game.
h16c: 428 holds over 33 single changes and two climbs (LOD test shape, list entries through an inline, the glow pointer,
matrix rows, light loop, sort keys).
h18c (396 holds, 23 forms): lod / dsq per loop 400-405, the +0x373E4 store in two arms 400, the flow copy storing the car
first (the game's order, 0x1A4F20) 399, one vel / origin pair for both glow loops 567, `word` read through maskp 452.
k1v 149 -> 5: one vel / origin pair for both light loops, together with the model box as one object `bb` (430 without it; as CVec4[2] the link calls the array constructor)
and the two squared LOD distances as one array, far first (325 -> 56); one counter `i` shared by the flow scan, the near-list model
loop and the two effect loops (30 -> 10); the flow copy loop as a pointer to the lod member (10 -> 5). Left: the two LOD
products load [view+0x90] first (the game the global: arrays, struct members, references, a member inline all the same), and
[k + ids] in the first light loop (11 index forms).
m3s: 5 -> 1 found, not used: both globals read through a volatile access (`LodDist2(*(MATCH_VOLATILE float *)&g_graphicsManager.m_trafficLodNear)`)
are loaded first as in the game. The last row, [k + ids] at 0x1A53B8, holds over 40 more forms (typed records, swapped sums,
equal arms, references, the counter outside, an inline, the counter shared).
m5s, m8s, m11s: 50 more changes of blocks, index forms and borders: 1.
m17s: 5 -> 0: m3s's volatile reads, and at the last row the list's own address plus k renamed by equal arms (13 forms).
FUNCTION: 0x001a4710 ?RenderTraffic@@YGXPAVCB3TrafficSystem@@H@Z (older notes: j1v 149: the flow copy loop writes the lod first, 152 -> 149; left are stack slots; h17c 428 -> 396: DrawModelAtLod takes the lod last (403 -> 396); the wheel matrix a named local copied once after the
switch, for the pointer to a by-value result; a store in each arm 604-671. h12c 648 -> 428: the LOD distances through one inline (the globals load first), the box
point `lp` declared with the box and assigned (frame 0xE74, the game's), the flow copy loop reads the lod first, the
near list's matrix as one CMatrix copy, the effect loops' car pointer moved to the frame (+0x70 / +0x1360). About 700
climbed forms. Left: lod / model homes in the near list, the two glow loops (one shared vel / origin pair in the game),
DrawModelAtLod's lod loaded before the pushes. w52c 591 -> 585:`dsq` (the LengthSq result slot of DistSq4, now a by-reference scratch) and `lod` are function-level locals shared by the near-list and flow loops (591 -> 589 -> 585); the game's d2 temp and lod share ONE frame slot ([esp+0x10], d2 reloaded into XMM6 before lod is stored), ours keeps them in two (0x14 / 0x1c); tried no gain: `float far2, near2` declared far-first (589); the low-scalar area still differs (game S0 = 24 refs: sb walker / k / loop pointers share [esp+0xc], ours spreads them over three slots); w47b 712 -> 591: (1) the three "find the entry, then test it" scans are loops that LEAVE on a hit (helpers BatchShows / StreamBlockShows: `for (..) if (ids[i] == s) return vis[i]; return 0;`), so the game's exits are a found-id test and a not-found `continue` with no second `i < count` compare (712 -> 664, instruction counts 913/913); (2) `nf = flow.n` is read after the first copy loop (-> 627), not together with `n`; (3) the model's box pair through one pointer `const CVec4 *box = (const CVec4 *)(model + 0xE80); box[0], box[1]` (the game's `add eax,0xE80` then `[eax+0x10]`: -> 591). Tried, no gain: `stream` formed first thing (717: the imul moves up, the game loads `view` into EDX at entry and forms the stream later), `CVec4 lp; lp = TransformPoint(..)` (704), sphere xyz read through a typed struct view (642: the `lea ebx,[edi+0xa0]` CSE stays), `fx = car + 0x70` before the flag test (no change), DistSq4 for the near list (same code as the open-coded sub + LengthSq, kept). Left: the CSE of &d->pos (`lea ebx,[edi+0xa0]` + pos vector held in XMM6 across the FindDriverInBatch call) takes EBX so lod spills to [esp+0xc] and d2 sits in XMM7 where the game has XMM6 (the game's lea is just the ecx argument and dies at the call); frame slot order (lods/flowLods at 0x54/0x98 where the game has 0x60/0x120); the second glow loop's head loads g_glowVecs[0] into a stack temp early; earlier: w38 712, no change (re-measured: 913 game / 916 ours insns, mnemonic skeleton diff 93; the only structural block is the draw-list frame copy after the flow loop; the rest is register homes: the game pushes ESI/EBX after the eye copy (ours before it), eye is copied through ESI where ours uses EDX, i = ESI / zero = EBX swapped, near2/far2 operand order); w29b 765 -> 712: the stream-block visibility byte is assigned per branch (no `v = 1` pre-initialisation: it cost `mov dl,1` up front where the game has `mov al,1` only on the not-found exit and a shared out-of-line `test byte [..+0x58],3; setne al`): `if (!stream[0x44]) v = 1; else if (id == -1) v = 0; else { j = first match (while loop); v = j < 0x11 ? (flags & 3) != 0 : 1; }`; left: i/zero registers swapped in the first loops (game i = ESI, zero = EBX, lod = EBX later; ours i = EBX, zero = ESI, lod on the stack), the flow loop's `i = 0` is `xor ebx,ebx; cmp [n],ebx; mov [esp+0xc],ebx` in the game (ours folds to `test eax,eax; mov [esp+0xc],0`); tried w29b: near2/far2 as `g * scale` or `scale * g` (VC loads [view+0x90] first either way, the game loads the global first: 772), `extern inline` on the SphereInFrustum stand-in (810, 45 worse); w11b 798 -> 765: cam scale read twice through g_graphicsManager.m_currentView (no camScale local: the game's mulss takes [view+0x90] as a memory operand), no `pos` reference, the stream pointer formed just before ForEachB (the game stores it after the count stores), the wheel result rows loaded into four locals before the destination address is formed (game: 4 loads, then 4 stores). Open: (1) the game reloads [d+0xB0] for the radius after the SphereInFrustum call and the byte store, ours keeps the model pointer in EBX; a stand-in that writes memory (`g_sR = 0;` in harness/world/trafficsystem.render.cpp SphereInFrustum) reloads it like the game and scores 10 lower, but the real body is call-free and read-only, so it was not kept; (2) lod is spilled to [esp+0xc] because the lea of &d->pos takes EBX; (3) spinA/steer matrix slot order, scalar slot order (racer / near2 / far2 / d2 at the game's 0x14 / 0x24 / 0x20 / 0x10), the glow loop's word/maskp slots. w8c 1424 -> 798: frame object SRenderFrame (lists + batch, the game's 0xE74 frame with every slot at the game's offset), PrepareTrafficView 0x314F0 called not inlined, wheel arms with own temporaries, DistSq4 = LengthSq, field-wise list appends, no model/fl locals. Left: lod and the model pointer compete for EBX (game: lod in EBX, model re-read after the sphere test), visibility byte in DL, scheduling. esc452 (1897 -> 1424): draw lists as {array; count} structs (the vip append loop was a rep movsd memcpy), wheel matrix memcpy -> CMatrix assignment. Older: whole function written from the disassembly, callees at their game conventions, frame 0xE84 vs 0xE74; aligned LCS of the two instruction streams only 0.22 (stack slots and register homes of the three 12/16-byte lists and the batch differ throughout); tried: AxisAlignedRotation results copied (m = f()) instead of initialised, the batch as a CDriverBatch cast with the 0x7D0 pad removed)

matching (m3s, m17s): volatile reads, the game loads the two tunables before the view's scale

`TF(CMatrix, tw, 0x36540 + j * 0x40) = TF(CMatrix, model, 0xD00 + j * 0x40);`
4 movaps (esc452)

matching (m17s): the point list by its own address and k under a new name (two equal arms), so that k is numbered
behind the pointer: `[k + ids]` as in the game. No instruction comes out. Same as light->ids[k].

## 0x001A55D0 CGlowModelRef::Streak

FUNCTION: 0x001a55d0
h3d 25 -> MATCH: (1) the harness FxGlowStreak is the real body: the old stand-in kept its a / b pointers, so diff and
up escaped; (2) `model->points[i]` written out at both uses, plain CVec4 operators (45 with the old stand-in).
History (all measured against the old stand-in): f39c (11 more forms, none kept): the one root is that ours loads `origin` ([ebp+8]) into EDX right after the model load, before t is stored, where the game loads it into ECX after pt is formed and racer right after the load1 of t; every other register follows. Insensitive to: pointer locals for origin / racer, pt->pos first (29), operator* for up (29), a size local (29), named pointers to pt->pos / racer->pos (29), the whole body or its pos / diff part in a local forceinline helper with the arguments in either order (24, the same rows with pt->pos first; not kept: a helper only for one row); same instructions;GPR homes differ: the game loads pt->pos into XMM0 and origin into XMM1, ours the reverse after the add-operand swap, and the game sets up the call with vel=ECX/t=EAX; tried: t reuse for size, Vec4Add/Sub helpers, operator*, pos-first order, separate size local, add(origin,pt->pos) = best; suspect: stack-arg load scheduling, possibly the harness caller; esc217 also tried CVec4::operator*(-1.0f) for up (29 with add(pos,origin), 25 with add(origin,pos)), no pt local (45), pt before t (29); best score 25; f7b: every pos-first form scores the same 29 (copy then `+=` / `-=`, `.v` copies, reference locals for *origin and racer->pos, __m128 locals, one helper for pos and diff): the game creates its scratch values in the order &t (EDX), origin (ECX), racer (EDX) and loads both parameters before the multiply, ours origin first)
f39f (25 holds, 8 more forms): `model->points[i].up` in the product with pt declared after up 45-46, the pos
sum before up 50-55, diff before up 52, __m128 copies or pointers of origin / racer taken where the game loads
the two parameters 29-41.
f42a (25 holds): the game's add is pos-first (`movaps xmm0,[pt]; movaps xmm1,[origin]; addps xmm0,xmm1`), but
every pos-first form still scores 29: _mm_add_ps(pt->pos.v, origin->v), a `.v` copy then add, `pos += *origin`,
an `__m128 o = origin->v` local, the add nested in the sub's argument (build/agent_f42a/gen_1a55d0.py).

(q38x) From trafficsystem.cpp: only this file reads them, and they stand behind its header's axes (row 515).
