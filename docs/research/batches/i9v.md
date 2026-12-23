i9v (Opus): traffic, world, game modes + tree-wide wrong-field audit

va | size | status | attempts | note
0x1A4710 | RenderTraffic            | NONMATCHING | ~150 builds | harness 396 -> 152, link 410 -> 166
0x1C340  | Profile_1C340            | NONMATCHING | ~125 builds | harness 289 -> 189, link 296 -> 191
0x19F560 | CTrafficCar::UpdateSpeed | NONMATCHING | ~45 builds  | harness 357 -> 320, link 448 -> 417
0x107950 | BoxContactTriangles      | NONMATCHING | 9 builds    | 65 holds
0x1A20F0 | TrafficUpdate_1A20F0     | NONMATCHING | read only   | 49 in the harness, 181 in the link: reason below
No new MATCH, 0 lost. More than 60 builds each for 0x1A4710 and 0x1C340: every round still gave a large drop.
Read but not built: 0x125E20 141 and 0x1A3470 52 and 0x134D0 56 (each has several hundred earlier forms in its note; no new lead).
Not reached: 0x1ADD60, 0x18A170, 0x1F450, the middle group (0x1B58E0, 0x156AB0, 0x1A3AE0, 0x1A7910, 0x23DE0) and pinorder.py on
0x19FFA0, 0x19D400, 0x1A7910, 0x1A20F0, 0x107950.

PART 1: WRONG-FIELD AUDIT (whole tree, 368 NONMATCHING functions; dispset, fieldcheck, --absset, constset, datacheck, a new
displacement scan and a struct layout check over 917 files / 8,253 members). One real bug:
Bug 1 (not my folder; owner of src/frontend/screens): 0x759F0 LayoutResultCells, src/frontend/screens/screens_008.cpp:105 and :226.
  SResultStyle declares `const UTF16 *text; // +0x28` then `CVec2 m_2c; // +0x2C`. CVec2 is align(8), so the compiler puts it at +0x30.
  Game: 75d2c mov edx,[0x56d68c] / 75d45 mov eax,[0x56d690] -> 75d54 mov [0x56d75c],edx / 75d67 mov [0x56d760],eax  (+0x2C, +0x30).
  Ours: +0x30, +0x34. The harness masks absolute addresses. FeTextBoxSize 0x8A610 / DrawPromptText 0x8A340 read +0x2C as the index into
  g_hudPromptTable (0x8A66D) and get 0 (never written) instead of 1.
  Player effect: the name cell of the online results board's header row is measured and drawn with the wrong prompt-table value.
  Correct form: `int m_2c, m_30;` copied one by one. Score 43 = 43, nothing lost (build/agent_i9v/s759.py). NOT applied: not my file.
Wrong comment only: include/frontend/online/screens_C_vt_003ABE74.h:88 (the offset in the comment, not the code).
Checked in the disassembly and NOT bugs (do not re-open): 0x5F0A0, 0x365D0, 0x15BD10, 0x12D640, 0x12B390, 0x5C380, 0x1C59A0, 0xF5D50,
  0xB6F90, 0x18F060, 0xC6720, 0xA3D80, 0x7C060, 0x13FE10, 0xB4930, 0x175B10, 0x176AF0, 0x171E30, 0x111750, 0x176290, 0x115130, 0x112E70,
  0x15C130, 0xCE2B0, 0xD4C80, 0xDB4E0, 0x123FD0, 0x131F60, 0x1A4710, 0x1A13F0, 0x1834E0, 0x5B670, 0x58F80, 0x169540, 0x11D460, 0x11C7C0,
  0x16D420, 0x33130 / 0x34130 / 0x41EC0. MATCHes with a datacheck WRONG row: 0x48760, 0x4C390, 0x1121F0, 0x123000, 0xA0BF0.
Not verified either way (other folders, datacheck rows that look like alignment or operand order): 0xB9180, 0xE3B70, 0xF9CE0, 0xFAE00.

PART 2: WHAT MOVED EACH FUNCTION
0x1A4710
 1. A part of an object that is tested or updated by code which also exists as a function on that part (0x314F0: the view at
    car+0x1360, driver+0x70) is an inline taking the part's pointer. Offsets off that pointer stop VC from keeping `&d->pos` in EBX: 396 -> 338.
 2. A store repeated in each arm instead of after the if/else: 338 -> 282. The result byte read back from the object after the inline: -34.
 3. `d = lod; d *= scale` 248 -> 234. `a = cross(); a *= s` for `a = cross() * s`: 234 -> 200.
 4. A global pointer array indexed again at the call (g_worldStreams[view].ForEachB) although a local holds the pointer: 200 -> 159.
 5. An index for the light mask words instead of a walked pointer: -10.
 Worse: one vel/origin pair for the function 434+ (frame 0xE84), one function-level loop counter 165, scope blocks no effect.
 Left: scalar stack slots, vel/origin sharing, the LOD constant loaded before [view+0x90].
0x1C340
 1. g / c / i / group / cls / e declared once for both loops: 289 -> 282 (slot rows).
 2. A counter cleared between the two memsets: 261. VC still emits both stores after the second memset, as the game does, so
    h9c's / h18c's objection to this form does not hold.
 3. The flag-0x10 value of UnlockByKeys is one caller variable passed by reference to both expansions: 226.
 4. `level = 0` before FindVehicleIdByKey: 189. It then meets `any`, which stays in its stack slot as in the game instead of EBP.
 Left: that `xor ebp,ebp` is one call later in the game; `v` in EBP (ours EDI) in the second loop; the zero shared in EAX at the head.
0x19F560
 `fr` computed after the early return (0x19F5F0) is 419 alone (h16c / h17c), but 320 together with a counter per loop and separate
 copies of the frame and driver pointers for the second half. Not kept: 336 with only 105 rows differing when stack slots are masked
 (189 in the kept form): `frame` indexed again and the driver copy started at the owner block (build/agent_i9v/t5.py fn_own2_drv). The
 next attempt should start from that form too. An inline for both per-car tests: 479-520.
0x1A20F0 in the link
 The harness calls UpdateSpeed 0x19F560 with `this` in EDI as the game does; the link gives it EAX. That removes EDI from the lane-car
 loop, so the bitmap loop in front of it takes other registers and one more slot moves down by 4. It is not a fault of 0x1A20F0's
 source: it needs 0x19F560's entry to agree first.
0x107950
 The zero kept in EAX at the loop head stays with every form of the counters, the axis constant and the loop (65-190).

PART 3: CHECKS
Two relinks on build/ltcgfull_i8 (build/relink/i9v_a, build/relink/i9v_b = the final sources): 3906 -> 3906, 0 gained, 0 lost.
 0x1A20F0 stays at 181 in the link (the entry of 0x19F560 is still EAX there).
Harness: tuscore --cmp trafficmodels.cpp 2 better, 0 lost (57/66 at 0); profile_001.cpp 1 better, 0 lost (46/47 at 0).
constset: no game-only or ours-only constant in the three functions. argroles: no crossed argument. annbind: no row. gate.py: 0 errors.
switchcheck: 0x19F560 has one weak `ARMS?` row (default arms only, same case groups); I did not compare it with the old source.

General rules (candidates for ltcg-matching.md; evidence above)
 - A value that ours keeps in a register and the game reloads from its slot: look for another variable that is live at the same time in
   the game, and declare or clear it earlier (0x1C340 `level`).
 - A change that is worse alone can be needed: retry "computed after the early return" forms together with per-half pointer copies.
 - When a clear lands after a `rep stos` in the game, the source can still have it before that memset.

FILES CHANGED: src/world/trafficmodels.cpp (0x1A4710, 0x19F560), src/profile/profile_001.cpp (0x1C340). No header, no harness file.
UNSAFE FORMS: none.
MERGE ITEMS: bug 1 above (screens_008.cpp). build/agent_i9v/layoutcheck.py (struct member `// +0xNN` comments against the compiled
 offsets, 34 s for the tree) is worth moving to tools/: it is what found bug 1's cause.
SYMBOLS: none new.
