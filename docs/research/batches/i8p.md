i8p (Opus): physics, HUD, game, 2D drawing, vehicles, camera (traffic / world / gamemodes / race / track / assets / app / profile / debug
went to i8v during the run; nothing in those folders was edited)
STATUS: complete

va | size | result | attempts | note
0x10B500 | 482 insns | MATCH (114 -> 0), also in the link | ~560 builds | rules 1-4
0x10A490 | 251 insns | MATCH (6 -> 0), also in the link | ~45 | rule 5
0x10DD20 | 517 insns | NONMATCHING 140 -> 63 | 35 | typed record array (rule 6), Func_10D9E0 0x10D9E0 without its pin; only stack slots differ
0x15F5E0 | 626 insns | NONMATCHING 148 -> 103 | 15 | RoadWalk 0x1634A0 without its pin (rule 1)
0x10AC20 | 426 insns | NONMATCHING 48 -> 36 | ~290 | callee pins (46), tmpB in a block (36); only stack slots differ
0x12B390 | 597 insns | NONMATCHING 336 -> 372 in the harness, for the link | 41 | four named vectors: no constructor iterator (the task's instruction)
0x5C380 | 352 insns | NONMATCHING 124, unchanged | ~110 | s1.x as a scalar (145) or both shadows in a struct (134) give the game's frame 0x154: not kept
0x1C59A0 | 273 insns | NONMATCHING 126, unchanged | 30 | see "Still different"
0x11AEF0 | 577 rows | NONMATCHING 144, unchanged | 12 | contact list typed, the zero shared with i: 144 at best
0x126520 | 483 insns | NONMATCHING 54, unchanged | ~25 | slots only; declaration scopes, callee pins, names: nothing
0x54700 | 262 insns | NONMATCHING 13, unchanged | 8 | only row's slot; declaration scopes nothing
0x18C510 | 100 insns | NONMATCHING 15, unchanged | 16 | dead tests, arms, short index
0x118410 | 570 insns | NONMATCHING 116, unchanged | 5 | source read, scopes of two locals only; not finished
Not attempted: 0x5B670, 0x58F80, 0x5CA10, 0x5AC20, 0x11ECF0, 0x112E70, 0x115130, 0x111750, 0x11C7C0, 0x11D460. Only the first difference looked at,
or only the automatic scope sweep: 0x130C80, 0x50F60, 0x50A70, 0x5DFD0, 0x5FD30, 0x4E450, 0x117520, 0x11A810, 0x59D20, 0x4EF50.

Whole-program relinks against build/ltcgfull_i6 (3,881)
i8p_a (everything above except the typed array of 0x10DD20): 3,884, 3 gained (0x10A490, 0x10B500, 0x12E4D0), 0 lost.
  0x12E4D0 was not touched here; it comes with a fresh compile of physics_002.cpp (0x12B390 was the only edit of this batch there).
i8p_b (final state): 3,884, the same 3 gained, 0 lost.

Checks on the changed functions: switchcheck, argroles, constset, storec --sites, annbind: no rows. Harness re-scored for vehicle_004,
C_vt_003B1108, crashprops, playercarrumble, physics_002, cameratuning, math_001: 0 lost.

Rules (for ltcg-matching.md / RULES.md)
1. A CONV_STACK pin on a POINTER parameter of a callee's real body changes the caller's stack slots, even when the callee matches and the
   conv line says SAME. Drop the pins and find the parameter order that gives the convention by itself (stack parameters first,
   register parameters last): HullPointsBounds 0x10B400 as (centre, mn, mx, pts, count) stays MATCH; its caller 0x10B500 112 -> 6.
   RoadWalk 0x1634A0: the pin alone cost 0x15F5E0 45 points. tools/pinorder.py tests this for one callee. Over 33 pinned callees of
   these folders most were neutral or worse, so test each one.
2. A 16-bit local in a slot at +2 below a vector (0x..32), sharing bytes with a dword temporary = a one-member struct, not a plain
   unsigned short: VC ranks it higher in the frame (0x10B500 114 -> 97, 13 -> 21 of 31 slots right). A constructor or operator= undoes it.
3. lea pair in the wrong order before two register arguments = the callee's parameter order (ClipPolyToPlanes (src, dst, ..), 6 -> 4).
4. The last two slots of equal rank: rename both locals (mn / mx -> cmin / cmax, 4 -> 0). 13 other names did nothing.
5. Two big locals that hold each other's slots: the SCOPE of the declaration decides, not its order. A temporary declared in the inner
   block that uses it ranks differently from one at function scope (0x10A490: `tmp` in d's block, 6 -> 0; the same code with `tmp` at the
   top stays 6. 0x10AC20: tmpB alone in a block, 46 -> 36; tmpA and tmpB both in blocks 96).
6. `imul r,idx,size; lea e,[r+base]` (r survives, base in another register) where ours has `add e,base` = an element of a TYPED array
   (`&table->recs[slot]`), not `(char *)table + slot * size`. The later read is `table->recs[slot].time` again, not `rec->time`
   (0x10DD20 139 -> 63, and the other 3 differing instructions went with it). Not general: 0x12B390's model arrays and 0x11AEF0's
   contact list score the same both ways.

Still different, for the next reader
0x10DD20: {la} at 0x20 and {lb, v, q} at 0x40 are exchanged, the scalars 4 bytes off; no declaration scope moves them.
0x10AC20: tmpA one rank too low; the (first dword of the hull / matB) pair against planesA, planesB against vertsB. The game loads the first
  three dwords of each hull together; a struct copy of them scores 280.
0x15F5E0: after mode 0's last BlendKeys the game reads m_1C, m_18 and m_08 from memory again, ours keeps them; and the game's mode 1 matrix
  shares its slot with the later `look` (one variable for both: the slot is right but 117).
0x1C59A0: the game's frame, from the bottom: vp 0x34, corners 0x38-0x47 (NOT shared with the backdrop's rect), two pairs of temporaries
  0x48 / 0x50, vsize 0x58, rect and the second origin 0x60, uvs 0x70. Ours lets corners share rect's slot, hence 0x10 less.
0x5C380: ours leaves three 8-byte holes (0x60, 0xE0, 0x100); in the game s1 ranks above shadowB and fills the one at 0xE8.
0x12B390: the game copies each axis register before the multiply in the mirror block and loads the axes in another register order.

Lead for i8v (their folder, not applied): src/app/boottask.cpp 0x12AC0: `pos` declared at function scope 52 -> 40.
Lead in my folders, not applied: src/hud/C_vt_003AB374.cpp 0x50A70: `clear` in a block of its own 23 -> 22 (noise-sized).

Merge items (shared declarations changed; the only users are the files listed below)
include/vehicle/collisionhull.h: HullPointsBounds (centre, mn, mx, pts, count), HullPointsCentre (centre, pts, count),
  HullEdgesOnPositiveSide (count, axis, out, hull, xv).
include/cg1/math_001.h: ClipPolyToPlanes (src, dst, n, list, outSum).
port/ names none of these functions in this tree.
tools/pinorder.py is new and has no unit test and no CLAUDE.md line yet:
  python tools/pinorder.py TU FUNC [--mode last|insert|all] [--time S] [--jobs 2] [--keep NAME,..] [--orders 0123,..]: drops a callee's CONV_*
  pins in a scratch copy (build/pinorder/), tries parameter orders, scores the whole TU; 4-90 s per callee.
build/agent_i8p/scope.py TU VA [--time S] (rule 5: moves each uninitialised local to other scopes, keeps improvements, ~40 s per function)
  could become a tool. 67 functions swept (most time-limited to 45 s): it found 0x10AC20, 0x12AC0 and 0x50A70, nothing else.

Behaviour bugs found: none. Unsafe forms: none added. Symbols: none. Split corrections: none.

Files changed
src/vehicle/vehicle_004.cpp
src/vehicle/C_vt_003B1108.cpp
src/vehicle/crashprops.cpp
src/camera/cameratuning.cpp
src/physics/physics_002.cpp
src/cg1/math/math_001.cpp
include/vehicle/collisionhull.h
include/cg1/math_001.h
harness/vehicle/vehicle_004.drv.cpp
harness/vehicle/vehicle_004.clip.cpp
harness/cg1/math/math_001.drv.cpp
tools/pinorder.py
