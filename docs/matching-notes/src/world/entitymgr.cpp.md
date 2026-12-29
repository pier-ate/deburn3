# Matching notes: src/world/entitymgr.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001AB650 EntityMgr_AddDebugQuad

`{`
o2x: no CONV_STACK(p3) any more: GatherWalls' calls leave p3 on the stack, and the pin made their fourth and fifth argument's locals escape

(q38x) 18 functions that nothing calls: 16 empty ones and two that return 0. The linker folded each kind into one function (0x20CD0, 0x24B90), so
neither their names nor their parameters are known. BuildWalls names 0x3F76B8 only as the end of its loop.

One quad of the walls ahead of the player (node `nd` of segment `rs`): the node's two road points dropped 5 and
raised 20; if the player is near, two wall triangles; then one coloured debug quad, faded outwards (along the
edge, at most 15 long) on whichever sides continue the road. a, b: the node's two road points (the caller has
tested that they differ); d, e1, e2: the caller's work vectors (one set for both quads: 0x20, 0x90, 0xa0 in its frame).
o2x: the node index is an int (with an unsigned short nd * 5 is formed before the track pointer is loaded).

`if ((rs->m_track->m_nodes[nd].m_flags & 7) == 5) {`
o2x: read in front of the node pointer (104 with gn->m_flags)

## 0x001AB820 SDebugWallBuffer::GatherWalls

FUNCTION: 0x001ab820 ?GatherWalls@SDebugWallBuffer@@QAEXH@Z (o2x 183 -> 0: the node index an int, with a variable of its own for the second walk
(154, 150); the test for equal point indices written out here twice, the loop's arm with its own look-up (62); d, e1, e2 one set of vectors for both
quads and no CONV_STACK in AddDebugQuad (16); b - a before c - a in the near triangle (0). i2v / i6v / l1w 1266 -> 183: normal inline depth, only Clamp, Normalise and
the first quad's Vec4Cross in depth(0) helpers; the clamp arm's count in a 16-bit local; SplitsAhead without a difference local, `dist` through gotos)
Per frame for local player `player` (car+0x1590, from PlayerCar update 0x117870): anchors the wall window at
the player's road position (re-anchoring when the split changed by a sensible step), sets the fade of the
wall colour from the distance (in track length) to the anchor, then walks the road graph from 15 nodes before
the end of the first link chain and emits the near wall triangles and the debug quads along the second link
chain, and finally builds the wall triangles (BuildWalls).

`CONV_DECLARED(SDebugWallBuffer::GatherWalls);`
i9t: this in ECX in the link too (its caller 0x117870 matches there)

o2x: the second walk has an int index of its own, and the test for a node without width stands here, written out
for the first quad and for the loop; both of the loop's arms look the next node up (0x1AC006, 0x1AC3F7).

## 0x001AC430 SDebugWallBuffer::BuildWalls

FUNCTION: 0x001ac430 ?BuildWalls@SDebugWallBuffer@@QAEXH@Z (i2v 940 -> 0: normal inline depth, only the out-of-line calls in depth(0) helpers (536); the first quad's Normalise called, the loop's expanded (350); the first corner and the last count++ written in both arms (75); a / b as named vectors in the flipped arm's second triangle (35); rs->m_track read at each use, no track local (8); g_localCountA escaped in the driver (0))
Builds the wall triangles beside the road for local player `player`: finds the track section the player's
stream is in, looks it up in g_wallSections, walks the road graph to the end of its first link chain and
emits one quad per node along the second link chain from there (shifted by the section's node offset).

`if (g_wallSections[i].key == *(const CgsID *)&g_raceState.f0c) {`
one 64-bit id (f0c, f10)

## 0x001ACE00 SCrashPropTable::Draw

SCrashPropTable::Draw 0x1ACE00, how it was matched (h16v 3 -> 0: the session test through a named bool in front of the loops turns the three SIB forms. History: h13v 192 -> 3: the light-volume set-up through an inline helper with full member paths as arguments, one `short sec` reused, lists[sec][t][e] written out, the session read before g_streamIndex. Left: three SIB forms, game `[eax+esi]` (list + sec*4), ours `[esi+eax]`; 25 forms of the two reads all 3. Before: register allocation: the game keeps g_streamIndex in EBX (spilled to [esp+0x1c]) and rec offset in [esp+0x14] with the object loads reordered (session first, index second); ours holds index in a different register and re-reads it from the stack; frame (ebp, and esp,-16) and the SetStreamSource/Lit/plain branches now match; tried: stride ternary vs two calls, index local, CB3GameMode::Slot44 thiscall, CONV_ALIGN16_OBJ; esc554 223 -> 192: the game loads rec+0x68, rec+0x64 and computes the SetType pointer BEFORE the g_lightVolume stores (esc540: loads above stores stay in source order), so they are locals read first (farR, nearR, type); left: the squares (game `mulss x,x` in place, ours `movaps` copy then mulss; `x *= x` identical), index in EBX vs ours reloaded from [esp+0x10] each pass)

## 0x001AD050 CMeshRenderer::RenderGroup

RenderGroup keeps its EBX parameter only when called from a frame without forced-alignment objects (esc44).

## 0x001AD120 CMeshRenderer::RenderWater

i8v (12 -> MATCH): the material type's flags at +0x24 are a 16-bit word tested with 0x200, not a byte at +0x25 tested with 2.
VC narrows the test to `test byte [ty+0x25],2` late, and then folds the address and puts the test before the `lea`.
FUNCTION: 0x001ad120
Older notes: (score 12 (h13v: 52 forms of the water-group block, idx / part order, type pointer or full path, scroll forms: 12 at best; esc253, was 83): ddc's form - one function-scope `int i` for all four loops, part read before ty, a SetVertexShaderConstant1 call per arm - plus the driver pinning the D3D stand-in's ECX/EDX fastcall. Left: the game tests [ecx+eax*8+0x25] before the lea ebx,ty (ours lea first; 1 moved + branch offsets, ddc 12 too); tried: ty only inside the scroll arm (49); w54d: the flag test through its own base + idx * 0x28 + 0x25 expression while ty stays (25), ty declared before part (31))
The stream's water: frustum-tests the water groups (one bit each), draws the visible ones with the
blur-pass states, the reflected groups through ReflectView(fov)/SetViewTransforms, then the visible
water again with the trail-pass states and the type's UV scroll in VS constant 0x63.

## 0x001ADA40 RenderStreamCube

FUNCTION: 0x001ada40 ?RenderStreamCube@@YGXPAVCWorldStream@@@Z (h13v 101 -> MATCH: the block and its count written as full member paths at each use (INST_BLOCK), 101 -> 20; `rotate` set before `spin`, the block pointer loaded and tested after the visibility test, 20 -> 0. History: 101 (esc379): stream in EBP and both outer loops now match; what is left is DrawCubeBlocks' inner loop: after the `counts[type] != 0` test the game reloads the block pointer and counts (`mov eax,[esi]` again; all four inner loops of 0x1ADD60 do the same), ours CSEs counts into EBX and spills the block-pointer induction variable (frame 0x18 vs 0x14, every slot 4 off); tried esc379: unsigned char test (101), `bool all` local first (101), `m` local (115), a forceinline helper taking blk/type/all with blk as a local or passed directly (101); earlier: open-coded 17-block loop vs forceinline DrawCubeBlocks)

(h18v: takes the material number, not its byte offset: the game multiplies the 16-bit field itself, 0x1ADE96)

## 0x001ADD60 RenderStreamDecals

h13v / h18v: full member paths in the block loops, the material index read first, one 16-bit material local.
m9l (110 -> 0): two things. The mode's two equal arms on `index` (no instruction, no other behaviour: index has been read
through before) count as one more use of `index` inside the loop, which gives it EDI, stream EBP and the counter EBX; the
cast to int in both arms keeps the `movsx`. The first record address in a local of its own (`rec`), all others from the
table again, gives [table + offset] instead of [offset + table] in the five accesses that are read once.
FUNCTION: 0x001add60 ?RenderStreamDecals@@YGXPAVCWorldStream@@@Z (MATCH)
Light chains, instanced scenery and crash props of the stream's second pass; see the notes above.

## 0x001AE2F0 CB3World::BeginReplayFrame

(esc230) The B3_MVP forwarders SetVSConstant4/1 that were here are gone: their callers (viewrender.cpp,
debugdisplay.cpp, environment.cpp, this file) call D3DDevice_SetVertexShaderConstant4/1 by name.

Prepare's frame is aligned (esp,-8) in the game; the call into the lit-stream subtree goes through a wrapper so its
EBX parameters stay direct (esc44).

The environment strips drawn after the scene. Prepare and EntityMgrSetLobbyCursor realign; a call written in an inline
helper carries no aligned context (esc500), so DrawEffect's DrawEffectStrip 0x32580 keeps its EBX mode in the
whole-program link (esc570; the direct call put it on the stack).

The world's per-view records as Prepare indexes them (m4p: indexed members at each use, see the note below).

## 0x001AE340 EntityMgr_Prepare

m1l 68 -> 0: this function holds NO aligned object of its own. Its `and esp,-8` comes from its callees (an R7b provider),
and only while the first caller LTCG visits does not align its stack: BeginFrame reached from CBootTask::Render
0x134D0 (`and esp,-16`, first by address), and after that from the realigning 0x1A6A0 / 0x1AD00 / 0x20B30. With the deleted
CVec2 that stood in PrepareReflect, BeginFrame became aligned-entry for every caller order and passed that on to here.
The driver calls BeginFrame in the same order.
m4p 89 -> 68: the stream and the traffic flag as world->views[flag].. and the cube's position as world->racers[flag].pos at
each use, `racer` as its own sum for the last test.
h13v 233 -> 130: the view base as its own pointer, the mode calls as CB3GameMode virtuals, the blur tail as one negated
condition (no goto), the callee stand-ins (entitymgr.prep.cpp) with the game's registers.
FUNCTION: 0x001ae340 EntityMgr_Prepare (MATCH, m1l)

This aligned caller calls RenderBloom 0x3E520 through a helper without an aligned object, so that the
D3DDevice_SetRenderTargetFast 0x34CEF0 below it keeps its EBX parameter in the whole-program link (esc568).

## 0x001AE6F0 EntityMgrSetLobbyCursor

FUNCTION: 0x001ae6f0 (h18v 400 -> MATCH: the first view's RenderWater expanded in line (BeginLobbyView), the car read
from the world again in each arm, the light sets and the flip as inline helpers, the world's own mesh renderer, one view
pointer for the reflection calls; the last 4 were two undefined driver globals sharing an address)

`CONV_STACK_ASM(mgr);`
esc693: the game pushes both (ret 8); the whole-program link took mgr in ECX (0x14D20)

Link-only (g9, docs/research/batches/g9.md): this function is NOT in the image; nothing references it and
/OPT:REF drops it. It stands for an unreferenced function of the original that we cannot recover. LTCG walks
every function in reverse link order, unreferenced ones included, and the member of a call cycle the walk
enters first keeps its declared convention. CMusicStream::Stop 0x155C00 <-> Update 0x155900 is the game's only
call cycle; the game pins Update (this=ECX) and customises Stop (this=ESI), so its walk entered through
Update. Every function of the image from CB3World::Release 0x1AA990 (the last one in link order that reaches
the cycle) down enters through Stop, so the first walker was a function later in link order than
CB3World::Release that is not in the image. Whole-program link only: the harness contexts do not need it.
It only works in a file BEHIND the one with CB3World::Release (b3world.cpp) on the link line, and ltcgfull.py orders the files by
their lowest address: 0x1A98C0 / 0x1A98D0 at the head of this file put it in front of b3world.cpp and lost the five functions (q24x).
