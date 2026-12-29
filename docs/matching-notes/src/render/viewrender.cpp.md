# Matching notes: src/render/viewrender.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

(esc230) SetVSConstant4 was a src name with no body outside B3_MVP for d3d8ltcg's
D3DDevice_SetVertexShaderConstant4 0x34F8F0 (reg in ECX, data in EDX): call that by its own name.

Copies the render target's +0x78/+0x7C pair to the manager and refreshes its view block. esc82: an
inlined helper (every game caller, 0x135C7 / 0x3DA87 / 0x1AE7AB, stores +0x99C between `push gm` and
the call, the +0x7C value in the target's register).

## 0x0003D9E0 CGraphicsManager::RenderWater

FUNCTION: 0x0003d9e0
esc82: the RefreshViewBlock helper gives the +0x998/+0x99C stores; esc86: EDX = gm+0x500 before
`push gm` is R9 (UpdateViewBlock declared (gm, block), not __fastcall(unused, block, gm)).
Starts view `pass` (0 = full screen); for the full-screen pass the viewport is the screen minus
the letterbox bars. Then records the active render target's size, resets the view origin and
refreshes the shader constants.

`bool g_blurEffectsOn = false;`
0x004A1D28 (q34x: its place in the block of explicit zeros is behind trackmesh.cpp's and in front of shadow.cpp's)

The game calls D3DDevice_End 0x350320 out of line from CompositeView and RenderBloom only (its other users expand
it). i8t: inline_depth(0) in a forceinline helper keeps the library's inline body a call here in the whole-program link.

## 0x0003DA90 CGraphicsManager::CompositeView

FUNCTION: 0x0003da90 ?CompositeView@CGraphicsManager@@QAEXPBM@Z
Notes: written from the disassembly incl. the 2P crash split (top half on even g_compositeParity, bottom half on odd).
w12d 990 -> 0 (harness MATCH), in the order found: (1) the game's `if (split)` arm comes FIRST (the `!split` form put
the full quad first and moved 429 rows: 990 -> 141); (2) the pixel constant is `cw` computed first, then c.x/y/z = 0 and
c.w = cw (the zero stores sink to the call: 141 -> 109); (3) the first group of stage states uses CvStageState (list
slot, then re-read count) but the second group, after End, the header's RwXbSetStageState (dirty flag, `list[n++]`)
(109 -> 69), and the very first call (0, 0, 3) the header form too (69 -> 6); (4) `ih` before `texQ` in each arm moves the
texQ store after the merge (6 -> 0). esc488: End 0x350320 is called out of line (harness D3D_END_OUTOFLINE); esc492: the
SetVertexData2f mix (20 expanded: the whole non-split quad and every all-constant call of the split halves; 15 calls) is
the LTCG inliner's per-site decision (plain `inline` stand-in plus -inlT55 in the water harness).
Composites the view's off-screen scene (+0x890, stage 0) and its quarter-size copy (+0x8D8, stage 1)
into the back buffer through the manager's shaders (+0x494 / +0x4A4), pixel constant 0 =
(0, 0, 0, min(view[1] / 2, 1)). The two-player crash split draws one half of the screen per call
(top half on even g_compositeParity, bottom half on odd); every other case draws one full quad.
The stage/render states go through RenderWare's caches (RwXbSet*State) like the original.

The view rectangle scaled by `s` as the scissor of the pass.
esc466: the game's `fstp [slot]; cvttss2si eax,[slot]` is an inline-asm truncation on a memory float
(core/ftoi.h FloatToInt, esc83), not a cast (a cast calls _ftol2 on the x87 value).

## 0x0003E520 RenderBloom

FUNCTION: 0x0003e520 RenderBloom
w4a: 623 -> 0. What decided it: (1) the harness stand-in for D3DDevice_SetRenderTargetFast 0x34CEF0 had the wrong
convention (3 stack args; the game passes the surface on the stack and the depth surface, NULL, in EBX, ret 4);
(2) RenderBloom's own locals are plain floats, not CVec4 (a 16-class local in the body moves that EBX parameter
to the stack, R11), the aligned frame (`and esp,-16`) comes from BloomAlignFrame (a deleted 16-byte object in a
call-free helper); (3) the three locals sit in ONE struct so the frame order is threshold 0x20, rect 0x30,
constants 0x40 (declaration order of separate locals did not move them); (4) the constants are written as
x, y, z only (w stays unwritten, as in the game) in ascending order; (5) BloomRect keeps x1/y1 in int locals
(the game's fiadd reads the temp slot, not the rect); (6) the harness D3DDevice_Begin stores the push pointer
before the state flags. Earlier (esc466/esc488): D3DDevice_End 0x350320 is called out of line (D3D_END_OUTOFLINE),
and the four scissor float->int conversions are `fstp [slot]; cvttss2si eax,[slot]` (FloatToInt, inline asm).
h8b: in the whole-program link (879) the first cause was D3DDevice_End, expanded at all three sites there and
called in the game (i8t: EndOutOfLine fixes that). Relinks that left it expanded: the vertex and fill helpers
as plain inlines (3319: the helpers become calls), the vertices as macros in this body (879), End behind an
`if (gm)`, in a do-while(0) (879) or in a forceinline helper with a bool (1320).
The view's bloom texture, in three screen passes of one big triangle each:
  1. scene m_blurSurfaces[0] (+0x890) -> +0x8A8 (320x240): pixel shader +0x498 sums four taps each minus the
     threshold c1 = 0.75 (a bright pass), vertex shader +0x48C, half-size scissor;
  2. +0x8A8 -> +0x8C0: pixel shader +0x49C, vertical taps -2.83/-0.93/+0.93/+2.83 weighted c2..c5 =
     0.18/0.42/0.42/0.18, quarter-size scissor;
  3. +0x8C0 -> +0x8D8: vertex shader +0x490, pixel shader +0x4A0, horizontal taps -1.33/0/+1.33 weighted 0.4.
     Unless `noTrail` it blends over the previous frame's bloom: ONE + CONSTANTALPHA, alpha = view[2] * 244.
Composite 0x3DA90 adds +0x8D8 to the scene. Restores the scene render target.

matching (h1f): a named NULL: with the literal the library's SetTexture is expanded at this site

esc65: the cube renderers below are aligned (and esp); called directly from them DrawEffectStrip lost its
mode=EBX in the final link (esc57). A wrapper that holds no aligned object.

p5x: an inline step: called directly from RenderEnvCube's aligned frame, RenderStreamCube pads its own frame in the whole-program link (0x18, the
game 0x14) and 0x1ADD60 and CLightVolume::Setup 0x3A740 change with it (ltcg-matching.md "esc575").

## 0x0003FA20 RenderEnvCube

FUNCTION: 0x0003fa20 ?RenderEnvCube@@YGXPAVCGraphicsManager@@PBUCVec4@@H@Z
matching (h1f, was 103): typed members, as RenderLobbyCube.
The race version of RenderLobbyCube (0x3FEE0), called per view by EntityMgr_Prepare 0x1AE340 with
pos = racer + 0x12B810. When g_raceState+0x0C/+0x10 (0x73A190/94) are both zero only the back-buffer
target is restored. Otherwise it renders the six faces of the probe at gm+0x9D0 from `pos` raised by
0.5 (see RenderLobbyCube for the block layout); each face draws the view's world stream with the
stream cube pass 0x1ADA40 (g_worldStreams[view], stride 0x1CC) instead of the three mesh lists.
Here the screen-space offset is zeroed by an out-of-line call to 0x34E4E0 (the lobby inlines it).

## 0x0003FEE0 RenderLobbyCube

FUNCTION: 0x0003fee0 ?RenderLobbyCube@@YGXPAVCGraphicsManager@@PBUCVec4@@@Z
matching (h1f, was 91): the addresses are member expressions of a typed view, not one char* local each: the
compiler's own hoisted temporaries give the game's stack slots, gm+0x580 twice included; only the restore at the
end goes through a matrix pointer `m` (`add edx,0x40` for the projection). `dirty` is set right after the target
rectangle. The harness links the real d3d8ltcg.lib (viewrender.d3d.cpp) for the inlined Get/SetTransform.
The lobby scene's environment cube map (called by 0x1AE6F0, the car-select/lobby 3D pass): renders
the six faces of the cube probe at gm+0x9D0 from `pos` (a 16-byte aligned CVec4: the lobby car's
position, or zero) raised by 0.5. The screen-space offset is zeroed for the faces; the view block
gm+0x500..0x674 is saved to gm+0x6E0, each face gets SetCubeFaceView, the device view (gm+0x500 =
probe+0x40), the probe projection (gm+0x540 read back from the device), the frustum planes
(gm+0x680), view*proj (gm+0x580, transposed to gm+0x5C0) and the texture-projection matrix
(gm+0x620); Clear(0x83, black), the three mesh lists of g_meshRenderer, the sky strips 4/5 when
g_environment.m_14C, and the flare. Then the view block, the device view/projection, the
screen-space offset and the back-buffer target (gm+0x890/+0x868) are restored.

BuildFrustumPlanes takes the stack vector (one here) as `window` and the register one (EDX, zero
here) as `offset`: the 90 degree cube-face frustum is the unit square at unit distance (esc677:
the names follow geometry.cpp's roles now; the values each register carries are unchanged).

## 0x00040310 BuildTexProjMatrix

FUNCTION: 0x00040310 ?BuildTexProjMatrix@@YGXPBUCMatrix@@PAVCGraphicsManager@@PAU1@@Z
esc666: the second column's half look axis is computed INTO c and then moved out of it as an __m128 (`h.v =
c.v`): the game's `movaps xmm3,xmm5; mulps xmm3,xmm1; .. movaps xmm4,xmm3; movaps xmm3,[row1]` register copy,
where c's register is reused for row1 * sy and h is added to it. A fresh `h = row2 * 0.5f` (any order, any
Vec4Add operand order, +=) puts h straight into its own register with no copy (23-35). esc255: both divides
first, `c = row0 * sx; c = Vec4Add(c, row2 * 0.5f)`, the translation stored straight into m.row[3].
Builds the 3x4 texture-projection matrix of the water view from a camera matrix: the x and y
columns are the camera's right/up axes scaled by -0.5/size plus half the look axis, the z
column the look axis, and the translation row is dotted against them (centred on 0.5). The
source is a matrix laid out as four rows; the output is assembled in a local and block-copied.

## 0x00040660 UpdateViewBlock

FUNCTION: 0x00040660 ?UpdateViewBlock@@YGXPAVCGraphicsManager@@PAX@Z
(formerly not matching: esc272 matched it by storing field170 through an `int &` reference local. Older notes: only push esi is scheduled before the field170 store, game after; tried: cached vs reloaded desc pointer, pointer to cam rows, param order of 0x40310, p0..p2 temporaries, field170 first/after GetTransform, dev local, pos copy as loop (14 -> 6) int/unsigned/float/do-while, struct copy, desc local for cam loop, field170 as float copy / int local / between or after the GetTransforms / after Multiply, pos copy after the device reads, view/proj pointer locals (all same or worse); suspect: scheduler tie; esc156: a second driver site with the constant manager (the game's 0x135C7/0x1AE7AB `push 0x4D6170; mov edx, 0x4D6670`): unchanged; best score 6)
Refreshes the view block of the manager from the active render target: its clip values, the
device's view/projection matrices and viewport, their product (and its transpose, the shader
constants), the texture-projection matrix of the camera, and the shader lighting of the rig.

stored through a reference: the direct `b->field170 = ...` store schedules the `push esi` above
it, the game pushes after it (esc272)

The per-level swizzle: always on, but for tools/ltcgfull.py with B3_LTCGFULL_LIBCMT=0 (the link recipe up to
ltcgfull_i16). That link lacks libcmt's __SEH_prolog / __SEH_epilog, and the XG calls crash it (m9l).

## 0x00040820 LoadWaterTextures

FUNCTION: 0x00040820 ?LoadWaterTextures@@ (MATCH, l3b 6 -> 0: a volatile read of the width in
the loop's product, then a ternary with equal arms on the texture pointer. i2b: 556 with the old one-loop draft -> 6.
Left then: the loop's byte count starts from bytes-per-pixel (`mov esi,eax; imul [w]; imul [h]`), the game's is
width * bpp * height; no order, grouping, step or named operand moves it there (~40 forms), while the same product in
the first copy follows the source's grouping. One bpp variable shared by both copies gives the game's kind of
product but moves the frame slots (38). Tried and worse: one loop with `if (level)` 447, an inlined level helper 13 at
best, a walking texture pointer 225, a reference to the slot 220.)
Loads the water's textures: the "WaterFresnel" texture from the HUD dictionary, then the 17 bump
maps Graphics/<n>.bum (128x128 V8U8, three mip levels). Each level is read from the file into the
locked texture memory, then swizzled through a temporary linear copy. `out` receives the 18 textures.

`CONV_STACK(out);`
k1t: one call site, so the link passed it in EAX (the pin was only in a stand-in)

`void *linear = operator new(bytes);`
b3x: 0x40979 calls 0x243872 = operator new (malloc is 0x24419D)

## 0x00040AE0 NormaliseLook

FUNCTION: 0x00040ae0
Inverts a rigid camera matrix in place: the rotation is transposed (inline asm: integer moves of
the six off-diagonal elements) and the translation becomes the negated, transposed-rotated one.
HAND-ASM: 0x40AFE reloads `lea edi,[esp+0x20]` right after the rep movsd that left EDI past the
copy, and moves floats through EAX/ECX pairs; the compiler would reuse the copy's registers.
esc519: `extern inline` (esc514): its callers spill XMM values across it (spillscan 3 of 40, 0 kept): a COMDAT.

## 0x00040B90 InitCubeProbe

FUNCTION: 0x00040b90
h9b (20 -> 0): the 0xF0000000 of the locked pointer is the library's own work for D3DLOCK_TILED.
Creates the 128x128 cube-map probe: its projection, the cube texture, a depth surface and the
six face surfaces, each locked once and cleared (d3d8ltcg.lib's inlined CreateTexture2,
GetCubeMapSurface2 and LockRect).

## 0x00040CF0 SetCubeFaceView

Points the cube-map probe at one of its six faces: renders into that face's surface, then builds
the face's camera matrix (right/up/look rows for +X,-X,+Y,-Y,+Z,-Z, translation = `pos`),
stores it at +0x80 and its inverse (NormaliseLook) at +0x40.
FUNCTION: 0x00040cf0 (NONMATCHING f4c: `.v =` (__m128) stores instead of CVec4::operator= for p / m.row[3] / the world rows, on the literal order and on this one: 14 (all `.v`, literal order), 19 or 9, none lower; esc658: the join block after the switch (the `ja` default lands on `mov edx,[pos]` in the game, on our hoisted `movaps xmm1,[m.row0]` in ours) holds the same instructions in another order, game `pos, p, m0, w0, m1, w1, m2, lea, w2, push, m3, w3`; the literal source order w0 w1 w2 m3 w3 gives `m0, pos, p, w0 .. lea, w2, m3, push, w3` (19): the m.row[0] load always goes to the top of the block and the m3 store never passes the push. Tried on the literal order and on the best one: w0-w2 (and w3) as `_mm_store_ps` (19; not a barrier here, esc445 does not apply; m3 first + four intrinsic stores 9), `p = *pos` after the three row copies (19+), `m.row[3] = *pos; world->row[3] = m.row[3]` (21), `world->row[3] = *pos; m.row[3] = world->row[3]` (26), two *pos reads (43), chained `w3 = m3 = *pos` (21) / `m3 = w3 = *pos` (53), `CVec4 p = *pos` copy-init (67), an `__m128 pv` (19), w3 before m3 (17), a `CMatrix *look = &m` used for the copies and the call (19), a `default: break;` / no break on case 5 (no change: 19 / 9). esc589 25 -> 9: 17 -> 9 from the permuter (--gen mix): the w stores through a `char *base = (char *)probe` copy taken after the memcpy (pop edi right after rep movsd, as in the game); 25 -> 17: m.row[3] = p stored BEFORE the world copy reads m.row[0..2]: a store into the local matrix orders the later loads of m below it, so *pos is loaded first as in the game (one aggregate = one memory object for the scheduler); left: our m.row[3] store stays right after the pos load (game: after push eax, just before world->row[3]) and pop edi after the w stores; orders m3 w3 w0 w1 w2 (26), w0 m3 .. (23), m3 w2 w1 w0 w3 (20), a whole `*world = m` copy (24); esc552 159 -> 25: rows stored straight into m in each case (the game's per-case movaps [m.row2]/[m.row1] + tail-merged case suffixes; with today's context r0/r1/r2 locals score 159, the direct form 54), the four w stores and the memcpy written through probe instead of a `view` pointer local (54 -> 27: gives probe=EBX, face=ESI, edi pushed late for rep movsd as in the game), world->row[3] stored before m.row[3] (27 -> 25); left: ours loads m.row[0] for the world copy before the pos load (the game loads *pos first) and pops edi after the w stores; older note: structure/ret 8 right, probe stays in ESI and face in EDI where the game has probe=EBX, face=ESI (+EDI for rep movsd), and our constants 0/1 are hoisted into xmm3/xmm4 where the game reloads xorps/movss per case path; tried: face/probe/pos param order, CONV_STACK on probe+pos, memcpy for the +0x40 copy, pos copied first via a CVec4 local, Axis3 by-value helper (worse: integer moves); esc425 218 -> 216: rows built into r0/r1/r2 and stored to m after the switch (the game keeps the first two rows in XMM2/XMM1 while v is rebuilt, as here); dropping the p local: no better (75 vs 71 diff lines); left: ours hoists 0/1 into XMM3/XMM4 for the whole function (game: xorps/movss per case and again after NormaliseLook, xmmclobber shows no clobber-set difference) and the game stores rows 2/1 inside each case before the jump to the shared tail)

`m.row[3] = p;`
matching: before the world copy (esc589, 25 -> 17)

the w stores go through probe, not a `view` pointer local (that one costs a register: eax + edi);
matching: a byte-pointer copy of probe taken after the memcpy pops edi right after rep movsd (esc589)

## 0x00041270 SetPlainTexturedPassStates

---- 0x41480: the per-frame speed blur, pass A (promoted from the MVP draft in zoomblur.cpp, mvp_loop41) ----
FeViewDrawPasses 0x42AD0 runs it on frames where BlurSetup gives no zoom blur (the race, every frame). The
record is g_graphicsManager.m_currentView2 (0x4D6340 in the race): +0x00/+0x04 mask centre (0.5), +0x08/+0x0C mask size (~0.45),
+0x10/+0x14 tap scale (0.985), +0x1C strength (1.0 in the race), +0x30 a byte that selects a one-quad variant
(set in the race under cover, e.g. tunnels: mvp95 bug 18, where the missing variant left the target's lower half
stale and FeViewPassB's one full quad shaded the lower half of the screen), +0x40 the mask texture.
Two quads (top and bottom halves of the screen, split at the middle line), four taps shifted inward
horizontally (and vertically at the outer edge): the picture is smeared towards the centre more the nearer a
pixel is to the screen edge. The current target is sampled and drawn into gm+0x8A8 (320x240) with
SetWaterBlurPassStates, PS gm+0x474 (average of the taps; c0..c2 as 0x461C0), diffuse = strength<<24 | 0xFFFFFF.
Built everywhere since esc485 (was B3_MVP only: the draft took the record in ECX/ESI/EDI, not the game's EBX, and
cost FeViewDrawPasses 0x42AD0 its MATCH).

The vertex positions of FeViewPassA's quads over the w x h target (esc485: the game converts the int half sizes
again in each arm, 0x416F7 / 0x41800 / 0x419AF / 0x41AAA).

esc76: promotion tried and reverted (FeViewDrawPasses 0x42AD0 MATCH -> differs): compiled, this body takes the
record in EDI (it was ECX in p-era tests), the game in EBX; entry registers follow the body's allocation (R3c),
and this loop-form body is far from the game's (frame 0x21C vs 0x2D8, unrolled stores, w2/h2 in ESI/EDI, the
record in EBX until the variant test after the draws). Needs the body written first. build/agent_esc76/showwater.txt.
esc481 (body enabled alone, plain build: 940, FeViewDrawPasses 22): rec arrives in ESI (game EBX). The game keeps
w2/h2 (ints) in ESI/EDI across _ftol2 (0x415CA, called AFTER the float set-up, not first) and converts them again
in each branch (cvtsi2ss from EDI/ESI at 0x416F7, 0x41800, 0x419AF, 0x41AAA): the one-quad and two-quad builds are
if/else arms (je 0x41856 at 0x415DD, the one-quad arm jumps to the shared tail 0x41D2D), not an `if` followed by
an unconditional two-quad build as here. Tried: alpha after the float set-up + hw/hh converted per use + if/else
(917/920, rec still ESI: our build CSEs the first (float)w2 into a stack slot).
esc485 (fixed, body built everywhere): written unrolled from the disassembly as two if/else arms. The half sizes
are re-read as `BlurGmInt(0x4F8) / 2` in each arm (int-taking forceinline position helpers, each conversion
written at its use): VC's float CSE then sees different int expressions and converts again per arm, and the
later int CSE keeps the loads in ESI/EDI across _ftol2, as the game does; rec arrives in EBX. With named int
locals w2/h2 the first (float)w2 is CSE'd into a stack slot (rec in ESI/EDI). CONV_ALIGN_NEED keeps
FeViewDrawPasses 0x42AD0's alignment pad (push ecx) that the old stand-in's ALIGN_NEED gave.

## 0x00041480 FeViewPassA

FUNCTION: 0x00041480 FeViewPassA (MATCH, m2b 9 -> 0: the three quad blocks are one struct, one frame object fewer; that number decides the slot order of scalars with equal reference counts. Older: m1b: one variable for both arms (lx0, rx0, w, h, a tap value) 9, p[] as three scalars 31. l1t 9,10 more forms: rx0 written as dx + x1 53, x1 or o1 behind a volatile store 176 / 50, copies 9. l1b 31 -> 9: the three y tap offsets are one array, `float p[3]`, indexed directly (their slots 0x34 / 0x38 / 0x3C are neighbours; reference names for the elements give 358). Left: only the slots of x1 (game 0x2C) and o1 (0x30) are exchanged; about 45 forms (tap values as locals, o / x arrays, a struct {o1, p1..p3} 20, declaration order, zero variables) do not move them. Every value stored in the vertices is the game's. h14b 455 -> 375: the half sizes as int locals of each arm, every quad's taps before its positions, the screen width converted at each use (~2,000 climber builds). Older: h10b 555 -> 455: `x *= k` on named locals (o1, p1, shift) instead of one product, the screen width read once, and the pair stores in an order found by a climb (~840 builds). That order is not the game's store order, which the 555 form had. Older: w52h 577 -> 574: p2 computed right after p1 (the game stores p1, o1, p2, o3 / p3, o2 in that order); the rest is the game's constant pre-loads (3.0 in XMM2 and 2.0 in XMM4 at entry, ours loads them at first use) and the SSE schedule; w49a 689 -> 577 (insns 437 of 444): (1) the source surface is the BACK BUFFER, `D3DDevice_GetBackBuffer2(0)` (device +0x1A14, no null test, AddRef count kept in EDI), not GetRenderTarget2 (+0x1A04 with a test; 689 -> 600 was the next item, this one 600 -> 577); (2) the tail `D3DResource_Release(src)` is EXPANDED in the game (0x41E6D-0x41EB1: head of the 0x34C8A0 body, its recursive call 0x41E90 and the destroy call 0x34C750 stay calls) while RestoreBackBuffer 0x402C0 calls 0x34C8A0: the harness stand-in (harness/render/viewrender.d3d.cpp) is now a plain `inline` body with PIN_FUNC (an `inline`/`__forceinline` body nobody calls in its own TU is never emitted -> the caller's call stayed unresolved) whose recursion and destroy go through separately pinned opaque callees (a recursive body is not inlined); the 23 missing instructions came back, 0 lost in the TU. Earlier: g12: the whole-program link had rec on the stack (harness: EBX) because of an address-take edge, not this body: CB3SatNavComponent::Func_DDCF0 0xDDCF0 took FeEndView 0xFAC70's address in its own aligned body; with the take in a forceinline helper (satnav.cpp FeSetEndViewDraw) rec is EBX and FeViewDrawPasses 0x42AD0 matches there; w18c 785 -> 689: the game stores each distinct tap value to the two vertices that share it back to back (rx0 to v1+v2, lx0+o1 to v0+v3, y0+p1 to v0+v1, ...), in a fixed value order and with the vertex positions between the groups (one-quad arm: positions after the x-groups; two-quad arm: top-quad positions after its taps, bottom quad's after its taps), so the taps are BlurTapPair calls in the game's order (decoded from the store addresses: build/agent_w18c/decode.py); esc485 785: conv SAME (rec=EBX); left: SSE schedule/slots of the tap set-up, the prologue loads (the game loads 0.5 and the tap scale first))
The per-frame speed blur, pass A: one quad (the +0x30 byte) or two (top/bottom halves), taps shifted inward. The
game inlines GetBackBuffer2 / the render-target switch (AddRef 0x34C860, SetRenderTarget 0x34CBF0) and the head
of Release 0x34C8A0.

## 0x00041EC0 FeViewPassB

FUNCTION: 0x00041ec0 FeViewPassB (MATCH, m2b 62 -> 0: q[2][4] split into qa[4] and qb[4], one frame object more; that number decides the slot order of scalars with equal reference counts. Older: m1b 79 -> 62: iu, u0 and x1 one variable each for both arms; every instruction and every
slot's set of values now agree, only the order of the slots is left (game: iu, x1, tap, q2, tap, u0, h3, h2, mv, q1, bottom; ours u0, q2, tap, x1,
tap, iu, q1, h3, bottom, h2, mv). Declaration order, names and zero terms don't move it, a further variable does
(u1 per arm 114, tap locals 175-259). l1b: 79 holds; arrays or structs for ymid / vpH / hm, bottom / hw, q, h: 287-299 (they share slots with temporaries in the game), u1 as a local 149, ymid / hm later 347 / 552. Left: slot order, iu stored one row late; every value stored in the vertices is the game's. h11b 815 -> 636: the game fills the quads vertex by vertex, each value written as an expression at its vertex (the safe-area conversions are done again for the fourth vertex, `hh - q` at the third), only y0, iu / iv and the mask corners are locals; the shift is multiplied by 0.05 in its own statement. BEHAVIOUR: the one-quad variant's top mask coordinate is 0.5 - centreY / mv (0x4209D, stored at 0x421F4 / 0x42216), not 0.5 as in the two-quad variant; this source wrote 0.5, so the upper half of the mask was missing there. Left: the game copies q1 (and q2 in the second arm) to a slot of its own and keeps w2 in EDI from the start; ~400 climber builds, a quad helper taking the corners is worse (836). w48c 815 re-measured, no source change: conv lines agree (record ESI; RwXbDrawWithState stand-in is `no ret (noreturn?)` against the game's 0x1f-byte caller-pop body: SAME verdict); register-blind skeleton diff 309 (game 503 insns, ours 494: the game's one-quad path and two-quad path each recompute the safe-area cvtsi2ss loads and 1/mu, 1/mv; the diff is the SSE schedule of the tap set-up, ~190 moved rows); not tried before: none of the helper forms (BlurShiftX / BlurAspectTap are forceinline statics, nothing x87 left to swap for Abs-like helpers); w12d 858 -> 825 (494 of the game's 503 instructions): dx and q1 convert the half sizes per use from re-reads of the graphics manager ints, not from named ints / named floats (845, then 825 with the re-read; the int value is CSE'd across _ftol2 but the float conversion is not in the game, ours still reloads hw from its spill slot where the game does `cvtsi2ss xmm4,edi` from EDI = w2 kept across the call); tried without gain: named w2/h2 ints, hh per use (879/883), hw+hh+hm per use (914), hw/hh/hm in a local struct (837), x1/y1 moved after the lx/rx set (829-837), vertex positions after the taps (827-838); w4a: 877 -> 858 and 440 -> 500 of the game's 503 instructions: the game computes the vertex geometry (x0/y0/x1/y1, u0/u1/vB, lx*/rx*) separately inside each of the one-quad and two-quad branches (the two-quad path redoes the safe-area loads, 1/mu, 1/mv, K), only dx, q*, h* and hw/hh/hm are common before the test; the rest is the SSE schedule/spill order; esc466: g_graphicsManager.m_displayWidth/g_safeArea* were undefined in the harness (unresaudit), now defined in harness/render/viewrender.safearea.cpp: no score change, 877; the game computes dx (`0 - (w*0.5 - w*cx) * tapX * 0.05`) and q1..q3/h1..h3 before the oneQuad test and stores (float)w2 at [esp+0x5c] it never seems to read back in the one-quad path)
Structure agrees (frame 0x2d8 vs the game's 0x2ec, three separate vertex blocks, locals c0/c1 for the pixel-shader
constants, hw converted from the int at each use), but the SSE schedule of the tap set-up differs throughout
(score 914, ~490 diff lines): the game computes the tap coordinates in a different order and spills 0x14 more.
tried: hw as a local vs (float)w2 per use, bool oneQuad vs reading the byte per test, static const c[2][4] vs
local c0/c1, one vs separate vertex blocks. FeViewDrawPasses 0x42AD0 keeps matching with this body.
Second pass of the speed blur (record in ESI): the 320x240 target gm+0x8A8 drawn back over the screen with
SRCALPHA / INVSRCALPHA, PS gm+0x478 (rgb = taps, alpha = t3.a * v0.a): stages 0-2 = gm+0x8A8 with taps
6/12/18 x tapX texels plus the D3D half-texel constant 0.53125, stage 3 = the mask in normalised coordinates.
One quad when the +0x30 byte is set, otherwise two (top and bottom halves split at the middle line).

One variable each for both arms: every value then shares its stack slot with the same other values as in the game (m1b).
