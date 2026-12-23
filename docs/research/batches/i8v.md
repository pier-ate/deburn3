i8v (Opus): traffic, world, game modes, app, profile and small folders
RESULT: 2 new harness MATCH, 0 lost. 41 functions assigned: 15 worked with my own variant builds, 5 more read in full (scope.py
builds only), 21 with only the diff (and for some the source) read.
  0x12AC0 CBootTask::Update          52 -> MATCH   src/app/boottask.cpp
  0x1AD120 CMeshRenderer::RenderWater 12 -> MATCH  src/debug/entitymgr.cpp
  0x1AE340 EntityMgr_Prepare        120 -> 89      harness only
NOT MEASURED: the whole-program effect of the two matches. Both relinks of the batch went to 0x1AE340's root-order rows (no
effect), so no relink with the changed boottask / entitymgr objects was run. Both changes are source forms inside one function,
no signature or convention changed. Relink them with the next batch.

SCORES (harness; link = ltcgfull_i6 where it differs)
("last batch" = the last wave-i report that worked on it; these reports only MENTION it later: 0x1AD120 and 0x1ADD60 i5v / i6v,
0x1AB820 and 0x1B58E0 i7v)
va       | size insns | start | end   | attempts | last batch before | note
0x12AC0  |     | 52    | MATCH | ~25 | i5v | see rule 1
0x1AD120 | 172 | 12    | MATCH | 24  | i4v | see rule 2
0x1AE340 | 258 | 120 (link 87) | 89 | 24 + 2 relinks | i7t | BlurSetup stand-in; rest = missing `and esp,-8`
0x134D0  | 331 | 56    | 56    | 26 + scope | i5v | indexed arrow writes in loop 2: soft 25 -> 17 but 83 and 5 instructions short
0x1A13F0 |     | 5 (link 17) | 5 | ~60 | i5v | 1 with field order length, force, damping, height and the LITERAL 5000.0f; not applied (rule 3)
0x26C20  |     | 7 (link 9) | 7 | 22 | i5v |
0x1A20F0 |     | 49 (link 181) | 49 | 20 + scope | i5v |
0x23DE0  | 245 | 42    | 42    | 20 + scope | i4v | all 42, one 50
0x107950 | 369 | 65    | 65    | 22 + scope | i4v | types / order of the counters, axis 0 forms, exits: 65-190
0x1A7910 | 517 | 43    | 43    | 20 + scope | i1v | g_frameTime read in the arm 103-189, row 2 early 53
0x2C640  | 563 | 4 (link 10) | 4 | 23 + scope | i4v | 15 names and 8 scope forms for `len`: all 4
0x167150 | 65  | 27    | 27    | 14 + scope | i4v | width of the key's flags: no effect
0x122500 | 74  | 11    | 11    | 22  | i4v | records as a struct with Set, named / literal / table constants, bool flags: 34
0x1ADD60 | 361 | 110   | 110   | 35 + scope | i4v | flags forms 110-251; `int fl` read once: 124 but fewer unmasked rows (47 -> 38)
0x1AB820 | 773 | 211   | 211   | 20 + scope | i6v | near-triangle helper forms 211-348
0x1F450  | 162 | 51    | 51    | scope | i4v | read in full: cases 0-2 keep the counter in a slot, only case 3 in EBP; ours keeps case 2's in EBP too
0x156AB0 | 163 | 45    | 45    | scope | i4v | read in full: game makes rows 2 / 3 in XMM1 / XMM0 and copies them at the loop end
0x125E20 | 358 | 141   | 141   | scope | i1v | read in full: home of `right` (game XMM3, ours XMM4), then slots
0x1B58E0 | 162 | 47    | 47    | scope | i1c | read in full: game re-reads m_pending for the multiply
0x1C340  | 485 | 289 (link 296) | 289 | scope | i5v | read in full
Unchanged, diff / source read, scope.py run where slots differ, no other builds:
0x13D10 76; 0x21790 11; 0x1C8F70 8; 0x25CC0 18; 0x2A720 21; 0x2B690 18; 0x1EFE0 10; 0x166C90 10; 0x122830 12; 0x126520 54;
0x121B50 27; 0x19FFA0 3; 0x1A3AE0 44; 0x1A2B20 29; 0x19F560 357 (link 448); 0x1A6A30 6; 0x1A3470 52; 0x1A4710 396 (link 410);
0x18A170 87; 0x19B890 15; 0x19D400 26.

AUDITS
- convscan: only 0x1AE340 had callees with another convention: BlurSetup 0x459C0 (game player=EAX, p=EDI; ours ESI for player).
  Fixed. DrawDebug 0x13FB0 (this=EDI in both; the game's ECX is only forwarded) needs nothing. 0x134D0's row is ECX forwarded to
  the library function 0x244C10.
- fullscore on ltcgfull_i6: no FULL-MATCH / FULL-BETTER. switchcheck, constset, argroles, storec --sites, annbind: clean for the
  changed functions. foldaudit: one false row (0x2A720). xmmclobber --gp: no `!` row. unresaudit.py: not run.
- ptrescape: ESCAPES-OURS MakeMatrix 0x121BC0 in 0x126520. PINNED-OURS (not tried with i8p's pinorder.py): SplineBasis (0x19FFA0),
  QueryB pins a, b (0x19D400), CTrafficAxle::Follow pin target (0x1A7910), CB3TrafficVehicle::Update pin racers (0x1A20F0),
  ClipPolyAxis pins dst, src (0x107950).
- scope.py over 28 functions with 90 s each: no better form in any. The rule finds nothing more in these TUs.

RULES
1. Two bases can reach the same address: use the base of the game's `lea`. 0x12AC0: the fade table is `body + 0xf60`
   (`lea ebx,[edi+0xf60]`), we had `matrix + 0xfe0`: 52 -> 36 alone. With one `pos` at function scope for both spawn blocks (i8p's
   lead) 16, the six flag bytes cleared by a byte loop instead of memset 10, the list read through `matrix` 0.
2. `test byte [x+odd],imm` in the game is probably a 16-bit flags word tested with imm << 8. As source it is not equal to a byte
   test: VC narrows the word test late, so the address folds into the test and the test stands BEFORE the `lea` of the pointer.
   0x1AD120: `*(unsigned short *)(ty+0x24) & 0x200` 12 -> MATCH; `unsigned char` at +0x25 & 2: 12; `int` & 0x200 or a bit-field of an
   unsigned int: 16. build/agent_i8v/oddtest.py [--even] lists such rows that differ: no other near miss in the tree has one now.
3. Load order of hoisted float constants (0x1A13F0, five field orders): named const objects rank before literals, and the first of
   that list is loaded last (it reuses XMM0). LTCG keeps one symbol per float value for the whole program, so a literal can still
   load from a named object. The literal 5000.0f that brings 0x1A13F0 to 1 breaks CBreakerState::AwardTotal 0x17DBE0 in the link
   (f39d). Not tested: the literal plus a root-order row that compiles a reader of the named 5000.0 first.
4. A stand-in that uses a register argument after its first opaque call gives it a callee-saved home and so a wrong entry
   register. Read an argument the game drops early BEFORE the first call (BlurSetup: 0x1AE340 120 -> 89).
5. (negative) 0x1AE340: root-order rows for it alone or for its callers 0x1AE2A0 + 0x1AE2F0 do not bring `and esp,-8` back in the
   link (87 both times), and neither do 13 places for the dead aligned object in the harness.

LEADS
- build/reports/dispset.tsv (build/agent_i8v/dispset.py, no compile, ~3 min tree-wide): per NONMATCHING function, displacements and
  immediates that only one side has. Made for rule 1; it also shows possible WRONG FIELDS. Not checked by me, outside my folders:
  0x5F0A0 SetupSingleRace (game 0x80, ours 0x84), 0x365D0 CTrail::AddPoint (0x94 / 0x54), 0x15BD10 (0xF8 / 0x138),
  0x175B10 UpdateTarget (0x1D4 / 0x1D8), 0x12D640 (0x558 / 0x538), 0x12B390 (0x294 / 0x2A4), 0xF5D50 (0x20 / 0x24),
  0x5C380 (0x154 / 0x164), 0x1C59A0 (0x74 / 0x64), 0xA3D80 (0x47B, 0x5AD / 0x11EC). Many will be frame sizes or folded bases.
- 0x1C8F70: one row; the third light's [ecx+0x38] store belongs after the third lane load. The fourth light also delays its stores.
- 0x19FFA0: the game squares t itself and keeps the copy in XMM1.
- 0x2C640: two equal-rank scalar slots (0x158 / 0x15C) of the inlined `dir * len`; names and scopes of `len` do not move them.
- 0x1ADD60: `movsx ecx,byte [rec+0x62]` in the game, `xor ecx,ecx; mov cl` in ours; homes index EDI / stream EBP / j EBX.
- 0x1AB820: slots of the two edge vectors are crossed and `c - a` is computed first in ours.

BEHAVIOUR BUGS: none found. SPLITS: none. SYMBOLS: none. SHARED HEADERS: not changed.
MERGE ITEM: the 0x28-byte material type record (stream index +8): flags at +0x24 are `unsigned short` (0x10 = blocks front to back,
  0x200 = scrolling UV from +0x1C). DrawTypeBlocks in entitymgr.cpp still reads the low byte; the word form is neutral there (110).
UNSAFE FORMS: none. No behaviour change in either function.

FILES CHANGED
  src/app/boottask.cpp
  src/debug/entitymgr.cpp
  harness/debug/entitymgr.prep.cpp   (BlurSetup stand-in; the other files that name it do so in comments only)
CHECKS: progress.py --force and tuscore --cmp for both TUs: 2 gained, 1 better, 0 lost. The other 20 owned TUs were not rebuilt; their
last builds still equal the baselines. After the last rebuild only comment lines were added to entitymgr.cpp (0x1AE340's note).
Scratch: build/agent_i8v/ (v.py variant runner, d.py diff, dispset.py, oddtest.py, specs a1-q2). build/relink/i8v_a can be deleted.
