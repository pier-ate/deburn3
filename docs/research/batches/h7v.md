h7v: vehicles and traffic, sixth pass
=====================================

va | size | status | attempts | note
0x105BD0 | - | NONMATCHING 284 -> 75 | climbs s2/s3/s8/s14 | tail written out in both arms, inner else for the "off" arm, CRacer *r in the loop, reads b a z x; harness: real WorldSectionAt body
0x10B500 | - | NONMATCHING 417 -> 125 | climbs s4/s6/s13 (over 2,000 builds), namesearch INSENSITIVE | CPlaneList list[4] gives the game's frame 0x3e8; almost only stack slots left
0x10FCE0 | - | NONMATCHING 385 -> 212 | climbs s1/s7/s9/s12 | one variable per role over both halves; 1.0f / len written twice
0x1084E0 | - | NONMATCHING 480 -> 314 | climb s11 | k - k / 3 * 3 instead of k % 3; ClampF; p per arm
0x10AC20 | - | NONMATCHING 414 -> 257 | climb s5 (740 builds) | declaration order of pointers, buffers, asm operands
0x112E70 | - | NONMATCHING 375 -> 222 | climb s10 (320 builds) | one shared !canCrash test (goto into the else arm), sep reduced in place, speed starts as mph
0x10DD20 | - | NONMATCHING 193 (no change) | climb s15, 133 builds | la / lb / inv scopes, copies in blocks, record address forms: none under 193
0x1135E0 | - | harness MATCH kept; whole-program fix proven, needs a header merge item (below) | sublinks |
0x125E20, 0x11AEF0 | - | read only | 0 builds | earlier passes already covered what the diffs suggest
0x113960 (81), 0x115130, 0x111CD0, 0x110420, 0x110AF0, 0x10F8D0, 0x10A490, 0x109560, 0x18D790, 0x18C510, 0x11ECF0, 0x118410, 0x117870, 0x11A810, 0x107950, 0x126520, 0x1A7910 | - | not-attempted (some compared with the whole-program link only)

New MATCH: none. Scores are harness mismatch counts, evidence per function only.

MERGE ITEM: 0x1135E0 in the whole-program link (include/vehicle/surfaces.h, not my file)
---------------------------------------------------------------------------------------
Cause: the callee is Func_113960(world, pair). Its body never reads `world` (the game's body has no [ebp+8] read either), so
LTCG drops the parameter in the link and HandleCarContact pushes one argument; the harness hides it with
PIN_FUNC(Func_113960) in surfaces.drv.cpp. The game keeps both pushes: an unread one-member struct by value (rules esc384, esc688).
Change in include/vehicle/surfaces.h:
    struct SContactWorld { void *table; };      // an unread parameter; a struct keeps its stack slot under LTCG
    void __stdcall Func_113960(SContactWorld world, CSlotContact *pair);
and in src/vehicle/surfaces.cpp the definition's signature plus its 5 callers:
    SContactWorld w = { world };
    Func_113960(w, pair);
A generated example of the source is build/agent_h7v/sf/pod.cpp. It was made BEFORE this batch's edits to surfaces.cpp: take the
change from it, not the file.
Evidence:
 - sublink of 49 objects from build/ltcgfull_h5 (vehicle, traffic, physics, world), surfaces.cpp compiled fresh:
   0x1135E0 15 -> 2 (178 instructions, as the game); the 2 are one [abs] operand that is unresolved in the sublink.
   Also 0x112E70 402 -> 394, 0x113960 382 -> 375, 0x113890 74 -> 71, 0x111CD0 709 -> 710. 0 gained, 0 lost in the TU.
   Not run in a full link, so "matches there" is expected, not shown.
 - harness with the changed header (spec build/agent_h7v/hpod.py, variant h1): every score in the TU unchanged, MATCH kept.
 - the same struct for HandleCrashedPair's `world`: nothing more in the sublink; its harness build was not finished. Not proposed.

Rules
-----
1. The same tail code in both arms of an if (nearest / section / call / result reads in 0x105BD0) is source duplicated by hand or
   by an inline: write it twice. A `found` flag or a flat else-if chain costs 170-200 rows.
2. An expression written twice (`1.0f / len` in both ClampF arguments) is not sunk to its use; one named `inv` is (0x10FCE0).
3. `lea; mov eax,0x55555556; imul` followed by `lea edx,[eax+eax*2]; sub` = `k - k / 3 * 3`. `k % 3` gives `cdq; idiv`
   (0x1084E0, 459 -> 347).
4. A frame short by 0x20-0x30 with a small struct passed as an array: declare it as the array it is. An object of 0x20 bytes or
   more goes to the large area (0x10B500, CPlaneList list[4]).
5. `T *r = &pool[i]` as a local inside the loop fixes the induction variable order (0x105BD0, 112 -> 75).
6. One variable per role across both halves of a function (w, e, a1 / a2, len, n, sq) gives the game's slots (0x10FCE0).

Behaviour bugs: none found.

Notes
-----
- 0x105BD0: `bool blending = a != 1.0f` scores 75, but the game has the int form of that store (mov eax,1 / xor eax,eax), which
  the direct assignment gives at 124. Same behaviour; revisit when z's register is understood.
- 0x10B500: only list[0] of the array is used. The size comes from the game's frame, not from a second use.
- vehicle_012.cpp (coordinator's change at 6f2398c66) was not edited here; no scratch copy of it exists.
- For the whole-program run: the harness for vehicle_001 now has WorldSectionAt's real body, nothing else changed in harness/.

symbols.csv rows: none.

Changed files
-------------
src/vehicle/vehicle_001.cpp
src/vehicle/vehicle_004.cpp
src/vehicle/surfaces.cpp
src/vehicle/C_vt_003B1108.cpp
harness/vehicle/vehicle_001.p289.cpp
