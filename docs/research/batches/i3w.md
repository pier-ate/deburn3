i3w: front-end widgets, the pass after i2w

before = build/agent_i3w/<4C8 etc>.base.json (tools/tuscore.py)

== Results (harness scores)
va | size | status | builds | note
0xE12D0 | Func_E12D0, 456 insns | MATCH (234 -> 0) | ~1,500 | see rules 1-3
0xC7FF0 | FeTitleBackDraw, 358 insns | MATCH (113 -> 0) | ~500 | the arc's four points are a loop over the uvs just stored; CVec2::Set
0xDDCF0 | Func_DDCF0, 326 insns | NONMATCHING 48 -> 2 | ~330 | every pair of sprites is a loop of two; left: parent in EAX (ours ECX) at the Alloc loop
0xEF600 | SetItem, 431 insns | NONMATCHING 44 -> 14 | ~900 | frame 0x40 = game; uv0 shared, one width local; left: text pivot slot, three XMM reloads after the type 5 call
0xDA0B0 | Func_DA0B0, 535 insns | NONMATCHING 112 -> 81 | 221 | third icon byte before the pivot offset; left: pt / size slots, zero in XMM0 (game XMM2)
0xD8530 | Func_D8530 | NONMATCHING 713 -> 689 | escprune + snapshot objects | g_fe4A1D54 no longer escaped in the driver
0xDB4E0 | Func_DB4E0 | NONMATCHING 783 | snapshot objects | no single object or escape explains the link's 749
0xD6980 | 207 insns | NONMATCHING 11 | 144 | last sum's x / y store order; no form of the sum, the offset or the colour moves it
0xC28B0 | NONMATCHING 267 | 26 | pure ECX / EDX tie: the list pointer is always in ECX in the game; same class as 0xC5670, 0xB5AE0
0xD77A0 | NONMATCHING 109 | 61 | the game gives each rotation-row temporary its own slots, ours share
0xD5AD0 | Release (C_vt_003AB5D0) | NONMATCHING 121 | ~350 | 102 with a second pointer per loop, but that form spills other registers; not applied
0xE0250 11, 0xDAED0 9, 0xD3060 6, 0xC5670 16, 0xC9460 19, 0xDF6E0 16, 0xDC3E0 1154: diffs read only, no forms tried
0xEFF90 58, 0xB5AE0: not attempted. 0xDF6E0's `short` base: the type's other users were not checked.

== Rules
1. Repeated blocks that differ only by an index are a small loop, which VC unrolls completely. Written out by hand the
   instructions are the same but the stack slots, the order of the integer copies and the SIB order differ. 0xC7FF0 113 -> 15
   with one `for (i < 4) q[i] = tex * uv[i] * s;`, 0xDDCF0 48 -> 2 with four `for (i < 2)` loops, 0xE12D0's zero colour
   (`for (i < 4) (&none.x)[i] = 0.0f`: 63 -> 58).
2. Two CVec2 values computed first and stored afterwards (`size = ..; pos = ..; spr->size = size; spr->pos = pos;`) give the
   game's late heap stores; one statement per member stores each at once (0xE12D0 50 -> 23, alone).
3. A CVec2 constructed twice in one expression is not the same as a named local: its two loads come in another order
   (0xE12D0 98 -> 66).
4. A phase tree whose arms store the same set of floats: each arm has its own order, and an assignment written once after
   the arms may belong in every arm. A generator with one gene per "line i to position j", scored one at a time first, found
   them in about 300 builds (0xE12D0 235 -> 98).
5. A width / length used in a test and again in the loop below it is one variable, assigned inside the test: with two locals
   VC adds into the dead one (0xEF600 28 -> 14).

== Harness
- C_vt_003AB4D0.drv.cpp: g_drvEscapeE0E80 (g_fe4A1D54) removed. escprune of the whole TU: no other entry helps.
- build/ltcgfull_i1's objects one at a time in front of the 4D0 build (stopped before the end of the 73 objects):
  render2d_004 (the real SUiPanel::Init) takes 0xDAED0 9 -> 78, the cause of its link score 82: the real body only reads its
  pointers, our stand-in keeps them. camera_001 takes 0xDF960 8 -> 99 (known merge item).

== Merge items
- SUiPanel::Init's stand-in in the 4D0 harness should be the real body (render2d_004) before 0xDAED0 is tuned further.

== Unsafe forms
none.

== Behaviour bugs
none found.

== Files changed
src/frontend/widgets/C_vt_003AB490.cpp, C_vt_003AB4C8.cpp, C_vt_003AB4D0.cpp; harness/frontend/widgets/C_vt_003AB4D0.drv.cpp

== Checks
progress.py --force on the C_vt_003AB4* TUs and tuscore --cmp for 478, 480, 488, 490, 4C0, 4C8, 4D0: 2 gained, 0 lost.
annbind, websubst_check, switchcheck, argroles, constset on the changed functions: clean.
Relink of the three changed TUs in build/ltcgfull_i1 (build/relink/i3w): 3,814 -> 3,815; gained 0xC7FF0, 0xE12D0; lost
0xFF650 (net/C_vt_003AC6E8), which is not ours: the scorer finds no symbol for it since its signature changed after the
snapshot, and earlier batches record a null relink losing it too. No null relink was run here.
Link scores: 0xDDCF0 6, 0xDA0B0 83, 0xD8530 573 (unchanged by the escape edit, which is harness only).
518, 530, 540, 5B8, 5C8, 5D0 are untouched and were not re-run.
