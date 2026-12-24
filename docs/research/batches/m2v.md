m2v (Opus): vehicles
STATUS: complete. Matched 0 new; 3 functions closer (0x115130, 0x11ECF0, 0x123FD0); no match lost.

va | size | status | before -> now | builds | note
0x115130 | - | NONMATCHING | 140 -> 88 | ~150 (OVER the limit of 60; it fell 159 -> 121 -> 88 on the way) | position copied word by word through carIn (EBX as in the game); the last loop's target copied by component. Left: one `add eax,0x30` before the position copy, a stray `jmp` over a pad, one mul order in the second pool's BlastObject, slots 0x20 / 0x30 exchanged (~41 rows), clamp slots 0x50 / 0x54 / 0x58 rotated
0x11ECF0 | - | NONMATCHING | 39 -> 23 | 43 (OVER by 3) | GapShare called once in each arm of `if (!useAlt)`. Left: `setne dl` (ours al) at the +0x152A store and the scratch rotation at the two gearbox Step calls, one read [esi+0x80] vs [ebx+0x14c8]. 13 forms of the +0x152A store: 23 at best
0x123FD0 | - | NONMATCHING | 345 -> 338 | ~45 | HARNESS change only: the unfaithful callee is 0x12F8E0 (opaque stand-in; the game's body keeps ECX), now the real body. xmmclobber / rocallee also name 0x12C670, 0x12E450 and 0x128A20 (stand-ins clobber or write more): not repaired. The link's 310 is mostly slot order, not one callee
0x10AC20 | - | NONMATCHING | 36 | ~58 (OVER) | only stack slots. Lead: tmpB at function scope beside tmpA scores 46 but gives the game's shared slot [ebp-0x90] and e0 / f0 / b0; left then: tmpB at -0xa0, tmpA at -0x70
0x112E70 | - | NONMATCHING | 119 | 14 | slotB / pair hold each other's ESI / EDI; the game copies mb into slotB's dead register before the last product
0x11AEF0 | - | NONMATCHING | 144 | 20 | rule 27 on `surf`: CONV_EXPOSE dropped with a volatile read = 144 (same code), with a volatile store only 208. So the exposure is NOT the cause. The game compares m_1920 with the counter's zero (ESI) and keeps no second zero; 17 forms of the counter / compare / counts: 144-356
0x118410 | - | NONMATCHING | 116 | 22 | the music arm's tail written in its own arm gives 115 (not taken). Left: `add esp` grouped 8+0xc in the game, fwd / want both loaded before either store, `movss xmm1,[m_3A78]; addss xmm1,xmm0`, slots
0x1084E0 | - | NONMATCHING | 56 | 12 | 6 forms of the centre difference compile the same; the rest worse (110-361)
0x105BD0 | - | NONMATCHING | 51 | 9 | z against the shared zero (BL / ECX in the game): equal-arm ternaries on z raise z but duplicate the tail (124-154)
0x110420 | - | NONMATCHING | 39 | 9 | `int n` 44 has the game's movsx; the game reads g_cueCounts[sec] again each turn, no form does (44-109)
0x11A810 | - | NONMATCHING | 18 | 5 | volatile reads of `car` in each arm give the game's two loads (17) but the wrong register in the compare block (EAX, game EDI): not kept, as volatile stays only for a MATCH
0x18CBC0 | - | NONMATCHING | 2 | 14 | base / index of two leas; 11 more forms of the Alloc sum compile the same
0x1AF280 | - | NONMATCHING | 8 | 10 | order of the four stores of a side: 8-172
0x1B24A0 | - | NONMATCHING | 46 | 12 | verts read first / second, volatile verts, end from the mesh: 46-82
0x1AFC90, 0x1AF980 | - | NONMATCHING | 10, 15 | 0 | diff and earlier records read (over 1,000 climbed forms): no new idea, not tried
0x10FCE0, 0x18D790, 0x18F060 | - | NONMATCHING | 89, 27, 389 | 0 | diffs read only
0x11D460 | - | NONMATCHING | 602 | 0 | no new evidence about its reference counts (below): not touched
0x11C7C0 | - | NONMATCHING | 599 | 0 | left alone as told

RULE 33 SEARCH (all unmatched functions of vehicle/ but 0x11C7C0, plus cg1/math)
Frame size IN THE HARNESS: ours equals the game's in every one, so rule 33's sign (a game frame larger by whole vectors) is
nowhere. The harness frame does not prove the link's: 0x115130 has 0x10 too much in the link (below). The other functions'
link frames were not compared.
va | frame game = ours | rows not equal with names masked / without registers / mnemonics only (as measured at the start of the batch)
0x1084E0 0x2c4 17/7/6 | 0x118410 0x124 15/12/9 | 0x11A810 none 7/3/3 | 0x123FD0 0x2e4 41/17/13 | 0x11AEF0 0x154 69/13/11
0x11ECF0 0x24 25/6/4 | 0x11D460 0x2f4 180/51/39 | 0x10FCE0 0x3c 71/24/14 | 0x110420 0x8 14/5/11 | 0x112E70 0x2b4 40/13/10
0x115130 0x114 30/13/10 | 0x18CBC0 0x34 2/0/1 | 0x18D790 0x14 14/4/4 | 0x105BD0 0x38 32/6/6 | 0x10AC20 0xff8 0/0/0
0x18F060 0x1b4 131/58/48 | 0x1AF280 0xcc 2/2/2 | 0x1AF980 0x358 4/4/4 | 0x1AFC90 0x358 4/2/2 | 0x1B24A0 0xd4 26/12/7
One game slot serving two of ours: 0x10AC20 only as a clear case (the lead above).

RULES
1. A parameter's callee-saved register follows its reference count. Copying a vector word by word through the parameter (four
   references) raises the count without turning EAX/ECX/EDX (0x115130 121 -> 88); reading a field twice or an equal-arm
   ternary raises it too, but turns the scratch rotation.
2. The copy form of a three-int position (whole struct against component by component) decides the registers of the loop
   behind it (0x115130, last loop).
3. Rule 2 of the brief again: an inlined helper called once in each arm puts the common loads in front of the test
   (0x11ECF0 39 -> 23).
4. A leaf callee that keeps ECX must be the real body in the harness: an opaque stand-in makes the caller load `this`
   again (0x12F8E0 under 0x123FD0).
5. Rule 27 (a volatile store in place of CONV_EXPOSE) is no lever where the read of the local is what must stay: a volatile
   read alone gives the same code as the exposure (0x11AEF0).

BEHAVIOUR: no difference from the game found, none introduced. The edits to 0x115130 and 0x11ECF0 change the form of a copy
and where a call is written, not values.
UNSAFE FORMS: none added; no new volatile.

CHECKS: branchmap --slack 0, fieldcheck, argroles, switchcheck and constset (also --tunables) on 0x115130 and 0x11ECF0: no
rows. annbind: 0 rows. progress.py --force vehicle/: 4022 matched over the whole tree (merged with the json).
gate.py m2v: 0 errors, 0 warnings. All tuscore builds against the start of the batch: 0 lost; mine are the three above. Two
other changes in the comparison (0x126520 54 -> 0, 0x1A20F0 49 -> 34) are in traffic/ and world/, not my files.

RELINKS (two, on build/ltcgfull_i13, surfaces.cpp and playercarrumble.cpp replaced)
m2v_a: 4001 -> 4002. Gained 0x26A70 and 0x111750. Neither is a function I edited, and surfaces.cpp may have changed since the
  snapshot, so I do not claim them. "Lost" 0x19F1C0 is not a real loss: it is "not emitted" because its annotation in the source
  now says Advance(bool) while the snapshot's object still has Advance(int); m1p_a, m1x_a and m2c_a show the same row.
  Link scores: 0x11ECF0 23, 0x123FD0 310 (its harness-only change cannot show here), 0x115130 278 -> 269.
OPEN PROBLEM, 0x115130: the harness gain hardly shows in the link. The harness says 88, the link 269, because the link's frame is
  0x124 where the game, our harness and the i13 snapshot have 0x114: one vector too many, which moves most slots.
m2v_b (the same, position copy as before the batch): 321, frame 0x124 as well. So the word-by-word position copy is NOT the
  cause and helps the link too (321 -> 269). What is left is the component-wise target copy in the last loop, or a change
  made to surfaces.cpp between i13 and this batch (0x111750, which CarMgrCall calls, differs from i13 as well). Not
  separated: both relinks were used. NEXT STEP: one relink with build/agent_m2v/lv/tgt/surfaces.cpp (whole-struct target
  copy, everything else as now). If its frame is 0x114, put that form back, whatever the harness says.
A small sublink of surfaces did not run (ebxhunt found no snapshot under its own directory).

SPLIT CORRECTIONS: none. SYMBOLS: none new.
MERGE ITEMS: none.
FILES: src/vehicle/surfaces.cpp, src/vehicle/playercarrumble.cpp, harness/vehicle/playercarrumble.callees.cpp
