i7p (Opus): physics, HUD, game, camera, 2D drawing (after i6p)
STATUS: complete. 1 new MATCH (0x12E4D0, in the harness and in the link), 2 improved, 6 more tried, 0 lost.

va | size | result | attempts | note
0x12E4D0 | 403 insns | MATCH (26 -> 0) | ~75 | r1 / r2 written by the first HitEdgeDots (26 -> 12), `this` without a local copy (12 -> 6), PartMeshRefit (probe, hull, src) (6 -> 0). Link: 310 -> 0
0x57040 | 958 insns | NONMATCHING 304 -> 272 | ~230 | from 0x571F0 on only jump distances differ (~193 rows). Link: 288 -> 272
0x12D640 | 787 insns | NONMATCHING 257 -> 217 | ~70 | PartFxRand steps a local seed, posA0 used for both measurements, box0 at function scope. Link: 257 -> 217
0x58F80 | - | NONMATCHING 496, unchanged | ~190 | structure named below
0x4E450 | - | NONMATCHING 35, unchanged | ~40 | dead aligned objects in the callees, wrappers, forms of at.x: all 35 or worse
0x12B390 | 597 insns | NONMATCHING 336, unchanged | ~25 | link measured, see below
0x15C130 | 709 insns | NONMATCHING 210, unchanged | ~65 | mode-2 switch 377 in every combination; Turn taking the input 331
0x131F60 | 556 insns | NONMATCHING 181, unchanged | ~30 | six ways to address the pose rows give the same code
0x15F5E0 | 626 insns | NONMATCHING 148, unchanged | 3 | BlendKeys as `extern inline` 184
0x1C59A0, 0x5B670, 0x5C380, 0x130C80 | - | unchanged | 1-3 each | only the "local cast copy" sweep of rule 1 (0x5B670 470, 0x1C59A0 132: worse)
Not opened: 0x5CA10, 0x50F60, 0x50A70, 0x5DFD0, 0x54700. 0x5FD30 has no local cast copy; 0x5AC20 could not be built by the sweep script.

What still differs
- 0x57040, all in the first 0x190 bytes: (1) the zero / index is in ESI, the game's in EBX with `bl` flag stores. One dword zero store inside
  the first loop flips it to EBX (experiment only, the game has no such store); byte or float zeros, compares, one i for all loops, types: nothing.
  (2) the game copies `left` (movaps) before the unit factor. A ternary constant scores 270 but is less faithful: not applied.
- 0x58F80: game frame 0xE4, w EBX, slot EDI, pos ESI, r and idx only in memory; ours 0xD4, w EDI, slot ESI, r EBX. Exposing r 471 and
  leaving r uninitialised 485 (the game initialises it): not applied. All progress reads through `&r->progress` give frame 0xE4 and 460 but
  spill that pointer, which the game does not do: not applied.
- 0x12D640: frame 0x538 against 0x558; d1 and d2 crossed (0x30 / 0x40); HingeApply's second box is a slot of its own in the game (two locals here
  293-424); the two partInput calls compute the element address before `push &rotHalf`.
- 0x12B390: weight copies of the blend lie below the matrices in the game's frame, ours partly above; frame 0x294 against 0x2a4.
  LINK: the game has no constructor-iterator call, our link has one for `CVec4 axes[4]`. Four named vectors: 508 -> 376 in the link (i7p_b),
  but 336 -> 372 in the harness (four CVec4 378, struct or CMatrix 375, declaration order nothing). NOT applied: coordinator's choice.
- 0x15C130: the switch toggle is exact for its block, but then pitchIn stays in XMM4 across the m_88 merge. Negating it through a reference, a pointer
  or a helper gives the same code; an input struct 423-584.
- 0x15F5E0: after mode 0's last BlendKeys the game reads m_1C / m_18 / m_08 again. BlendKeys is not a COMDAT: the game keeps XMM3 across
  the other call to it, and `extern inline` loses that. The cause of the second reads was not found.
- 0x131F60: the game holds &q in EDI and rebuilds [owner + i*64] for each row; ours keeps the owner in EDI.

Rules
1. `T *fx = (T *)this;` at the top of a member function can swap base and index of `[fx->ptr + i * 64]` accesses whose index is a
   shared subexpression: the game `[ecx+eax+0x730]`, ours `[eax+ecx+0x730]`. Read through `((T *)this)` at every use (0x12E4D0, five rows).
   One case only: the same change did nothing in 0x12D640, 0x58F80, 0x4E450, 0x5C380, 0x130C80 and was worse in 0x12B390, 0x5B670, 0x1C59A0.
2. Two out values averaged with a second pair: `F(.., &r1, &r2); F(.., &o2, &n2); r1 = (o2 + r1) * 0.5f;`. The sign is that the
   result shares the slot of the FIRST call's out value. It also put two unrelated spill slots in order (0x12E4D0, 26 -> 12).
3. Callee parameter order from the instruction that completes each argument: `add` for hull right before `push edi` = hull is the later
   parameter (PartMeshRefit, 6 -> 0).
4. A random step whose sign test is on the register (`test eax,eax` before the store) and whose fmul follows at once steps a local seed and
   writes it back: `int s = f; s = s*0x10000 + (s>>16) + step; f = s; step = step + s; return (float)(unsigned)s * k;` (0x12D640, about 26 of the 40).
5. A 16-byte value that shares one slot across two far-apart measurements is one variable assigned twice. The change scored worse alone (327) and
   better only together with the box at function scope (243): try slot changes in pairs (0x12D640).
6. Two parallel arrays walked by one biased pointer set up after the zero-trip test: take the element pointer from `&arr[i]` in the body and
   derive the second array from it (0x57040).
7. A zero register forms only with dword zero stores in reach; byte and float zeros do not count (0x57040).

Behaviour: no bug found. No unsafe forms (no uninitialised reads added, no dead-temporary slots).

Links (tools/relink.py on build/ltcgfull_i5, 3,878; both allowed relinks used; no null relink made)
- i7p_a: physics_002 + hud_012: 3,878 -> 3,879, gained 1 (0x12E4D0), lost 0.
- i7p_b: the same plus the 0x12B390 scratch form; read with dllcmp for 0x12B390 (376), 0x12E4D0 (0), 0x12D640 (217) only, not scored tree-wide.

Checks
- progress --force and tuscore --cmp: physics_002 51/58 (gained 0x12E4D0, better 0x12D640), hud_012 6/8 (better 0x57040); partfx.h users
  app/boottask, physics/physics_003, vehicle/crashprops, vehicle/playercarrumble: 0 lost (their "better" rows come from earlier batches).
- switchcheck, constset, argroles, storec --sites, annbind on the three changed functions: no rows. storec reports 2 functions checked, since it
  skips the match; constset printed 0 functions with a differing constant.

Split corrections: none. Symbols: none.

Merge items
1. include/physics/partfx.h (shared header, CHANGED declaration): PartMeshRefit 0x1314D0 is (probe, hull, src). It is called only in
   physics_002.cpp and its driver, both updated; port/ in this worktree does not name it.

Files changed
src/physics/physics_002.cpp, src/hud/hud_012.cpp, include/physics/partfx.h, harness/physics/physics_002.drv.cpp
