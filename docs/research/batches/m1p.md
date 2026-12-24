m1p (Opus): physics, debug, online menu screens
STATUS: complete. 2 new MATCH, 3 improved, 0 lost.

va | status | before -> now | builds | note
0xA0BF0 | MATCH | 2 -> 0 | 13 | rule 24: `input ? X : X` on the else arm's 16-bit sum
0xA9A90 | MATCH | 16 -> 0 | ~28 | rule 24 on the compare call's entry address (16 -> 11), then the entry as two full member paths, no slot pointer (11 -> 0)
0x131F60 | NONMATCHING | 181 -> 59 | ~100 | rule 33: one function-scope `centre` passed by reference to both ticks; loop 2 copies m.row[3] first. Left: &q in EDI across operator- in loop 1, one-step EAX/ECX/EDX rotation in loop 2
0x12D640 | NONMATCHING | 126 -> 70 | 23 | RotateAbout's parameter order is (m, b, origin). Left: first PartFxRand's `fild [ebx]`, `add ecx,eax` in the second step, three base/index orders
0x12A210 | NONMATCHING | 6 -> 2 | ~35 | ScaleVecSplatFirst on the last sum's first product. Left: game `mulps xmm3,xmm0`, ours `mulps xmm0,xmm3`
0xA76D0 | NONMATCHING | 3 | ~41 | equal arms, clamp helper forms, store in both arms: 3-78
0xA3460 | NONMATCHING | 2 | 25 | equal arms on the block pointer, clamp helper forms: 2-34
0x9BF20 | NONMATCHING | 2 | 12 | word copies, reference, equal arms: 2-53
0x9C910 | NONMATCHING | 16 | 36 | volatile read of `players` before the pair 15 (not kept), pair setters 16-30
0xA9D10 | NONMATCHING | 19 | ~52 | equal arms and two-arm stores 19-200
0x9C360 | NONMATCHING | 10 | 14 | 10-148
0x97520 | NONMATCHING | 9 | 10 | 9-74
0xB1EA0 | NONMATCHING | 14 | 11 | walked pointers 204-213, equal arms and references 14
0x95190 | NONMATCHING | 39 | 9 | 0xB27 block moved to the end with goto 42 (295 with equal arms), early prompt 69, ternaries 49-108
0xB0AC0 | NONMATCHING | 32 | 11 | equal arms on dst / list entry / count 32-94, volatile count read 87
0x12FEE0 | NONMATCHING | 6 | 11 | 6-440
0x130C80 | NONMATCHING | 22 | 12 | 22-39, some forms cost 0x127340 its match
0x12B390 | NONMATCHING | 337 | ~70 | nothing kept, leads below
0x1AB820 | NONMATCHING | 183 | 22 | node pointer returned from each exit 244, with equal arms 244-440; triangle load orders 183-690
0x1ADD60 | NONMATCHING | 110 | 12 | rule 30 / equal arms on stream, index, vis: 110-290
0x12C860 | NONMATCHING | 10 | 0 | diff read only
0x1AE340 | NONMATCHING | 89 | 0 | diff read only: entry order / frame, and EDI against ECX at 0x1AE615
0x9CB60 | NONMATCHING | not built | 0 | diff read only, see lead below
0xA4220, 0x90FC0 | NONMATCHING | not built | 0 | diff read only
corona*.cpp | not mine.

LIMIT OVERSTEPPED (40 builds, 60 while the score falls): 0x131F60 ~100 (fell steadily), 0x12B390 ~70 (did not fall: over
the limit without a result), 0xA9D10 ~52, 0xA76D0 ~41.

RULES
1. Parameter order of a pinned callee: when callers push a stack argument between the set-up of two register arguments,
   the stack argument sits between them in the declaration. The callee's own MATCH does not show it (0x1295B0 matches with
   both orders). Evidence: 0x12E07D, 0x12E0CB, 0x12E1C1, 0x12E31D; 0x12D640 126 -> 70 with nothing else changed.
2. After an equal-arm ternary has turned the registers, retry the forms noted as useless before it: 0xA9A90 stood at 11
   until the slot pointer was dropped, then 0.
3. Rule 33, further case: 0x131F60 (a vector of an inlined tick helper belongs to the caller, passed by reference).

LEADS
0x12B390: with `moved = TransformPoint(B, mp)` before the damage read the block comes out right but fx goes to EDX. An equal-arm
  ternary on fx->model at the loop head brings fx back to EBX and the frame to the game's 0x294, score 369. A volatile damage
  read gives 243 with only stack slots and the wheel-loop sum left; with `CVec4 axes[4]` the axes sit in the game's slots
  0x130-0x160 (264). Still wrong there: mp (game 0x110) and dir (0x100) rank after B.
0xA76D0, 0xA3460, 0xA9D10: all three part right behind the clamp `if (pos >= n) pos = n - 1`. One form may settle all.
0x9CB60: apart from registers, the 16-bit sum at 0x9D20C reads +0x1B04 then adds +0x1AF8 in the game, ours the reverse.
0xB0AC0: count is EBX and the names cursor EDI in the game, ours the other way round.

CHECKS
- Harness, forced rebuilds: ABF34 45/47, ABE74 14/15, physics_002 52/58, physics_003 3/4; tuscore against the saved baselines:
  2 gained, 0 lost. Users of partfx.h rebuilt: boottask 20/20, crashprops 21/21, playercarrumble 51/58 (another agent has
  that file in work; I have no baseline of it, so its 51 is not compared).
- The five changed functions: branchmap --slack 0 --matches 5 checked, 0 rows; argroles 97 call sites, 0 rows; constset and
  --tunables 0; switchcheck 10 dispatches the same; annbind clean; gate 0 errors. fieldcheck 0 on the 3 NONMATCHING ones.

WHOLE-PROGRAM LINK (one relink, build/relink/m1p_a against build/ltcgfull_i13, my four src files replaced): 4001 -> 4002.
Gained 0xA0BF0 and 0xA9A90. Listed as lost: 0x19F1C0 (world/trafficmodels, not mine). Not a real
loss: dllcmp scores it 0 in this link and in the snapshot; its annotation now names the bool signature (m1w), which the old
object does not have. In the link 0x12A210 = 2, 0x12D640 = 70, 0x131F60 = 59, 0x1295B0 = 0, as in the harness.

BEHAVIOUR DIFFERENCES: none found. The unmatched functions I only read or tried were not checked systematically.

MERGE ITEMS
- config/symbols.csv row 0x001295B0: the convention text can say the declared order is (m, b, origin); registers unchanged.
- include/physics/partfx.h: the old RotateAbout(m, origin, b) declaration is still there (added declarations only); no body and
  no caller is left, so it can be deleted.
SYMBOLS: none. SPLIT CORRECTIONS: none.

FILES CHANGED
src/frontend/online/C_vt_003ABF34.cpp, src/frontend/online/C_vt_003ABE74.cpp, src/physics/physics_002.cpp,
src/physics/physics_003.cpp, harness/physics/physics_002.drv.cpp, include/physics/partfx.h
