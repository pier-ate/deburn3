Batch h9a (Opus): AI, physics, camera, score, audio, cg1 maths

Counts: 1 new harness MATCH, 0 lost, 10 further functions lower, variants built for 26 different functions.
All scores are per-function harness scores (0 = harness MATCH). No relink was run on the finished tree, so no
function here is confirmed in a whole-program link.

va        | status                  | attempts   | note
0x128180  | MATCH (266 -> 0)        | ~150       | BuildHull128180 (386 insns): triangles advance the pointer first; edge pairs indexed e * 2
0x1AF280  | NONMATCHING 225 -> 8    | ~640       | BuildFrustumPlanes: helper for the side normals, loop-invariant sum inside the loop; left: one store one place early
0x131F60  | NONMATCHING 315 -> 226  | ~2400      | DrawOverlay: vectors shared by both arrow loops, barbs bound to const references; left: slot order
0x1AF980  | NONMATCHING 90 -> 50    | ~550       | CCollMesh::Query: axis read before the node pointer is taken (rule 7); left: slots of the clip copies
0x136610  | NONMATCHING 68 -> 28    | ~120       | UpdateEngine: wheels[i & 1] in the no-slip test
0x1AFC90  | NONMATCHING 68 -> 30    | ~560       | CShotTree::Cast: as Query; left: copy order of ClipAxis 1 and 3
0x155FD0  | NONMATCHING 34 -> 6     | ~40        | CProximityAudio::Update: const reference; left: order of two pointer initialisations
0x15D340  | NONMATCHING 37 -> 26    | ~90        | CFlowTimer::Update: sum bound to a const reference, then assigned
0x161DE0  | NONMATCHING 148 -> 139  | ~170       | KfsLoadStep: CONV_STACK_ASM(ld) replaces CONV_STACK on ld and buf (without any pin 176)
0x12E4D0  | NONMATCHING 248 -> 241  | 165        | Func_12E4D0: no local for the skinned model
0x145F60  | NONMATCHING 34 -> 32    | ~150       | no `raw` pointer local
0x169540  | NONMATCHING 424         | ~2700      | nothing kept, see lead 1
0x1935F0  | NONMATCHING 101         | ~200       | 81 found and rejected, see "Not kept"
0x15C130  | NONMATCHING 210         | 179        | no gain
0x15D7C0  | NONMATCHING 15          | ~31        | no gain
0x192EA0  | NONMATCHING 43          | 20         | real KeyFind / Score / KeyLookup objects in front give 42; the 30 of the link is not one callee
0x1959A0  | NONMATCHING 25          | one-step   | 24 with `p + 0x598` in a local, not kept
0x1987A0  | NONMATCHING 26          | one-step   | no gain
0x13EF40  | NONMATCHING 21          | one-step   | no gain
0x154A70  | NONMATCHING 28          | one-step   | no gain
0x1634A0  | NONMATCHING 60          | one-step   | no gain (annotation not touched)
0x178630  | NONMATCHING 30          | one-step   | no gain (annotation not touched)
0x178E10  | NONMATCHING 44          | one-step   | no gain (annotation not touched)
0x169E80  | NONMATCHING 29          | one-step   | no gain (annotation not touched)
0x1CC910  | NONMATCHING 17          | one-step   | no gain (annotation not touched)
0x14A710  | NONMATCHING 96          | one-step   | no gain (annotation not touched)
0x13FB30  | NONMATCHING 16          | harness    | 0 in the h7 link; no single real callee object in front changes it (audio_015 and audioengine fail to link). Not solved
0x137F50  | NONMATCHING 6           | harness    | 0 in the h7 link; same result as 0x13FB30. Not solved
0x15F270  | NONMATCHING 35          | 0          | source and diff read only (~140 earlier forms)
0x16C4B0  | NONMATCHING 281         | 0          | source and diff read only
0x1CC130  | NONMATCHING 22          | 0          | read only, NO parameter-order sweep: earlier batches list 8+ declaration orders with the same homes
not attempted: 0x15F5E0 0x195DD0 0x146530 0x1B24A0 0x171E30 0x175B10 0x176AF0 0x16A3E0 0x130C80 0x13FE10 0x1B58E0 0x149B30
"one-step" = every single edit of tools-style mutator mut.py (100-175 per function), no hand-written forms.

NEW RULES (evidence = harness scores above)
1. Stores that look indexed, followed by a dead `add eax,N`, are stores the scheduler hoisted over a real pointer
   advance: write `t += n; t[0] = ..` (0x128180, 266 -> 158 together with rule 2).
2. A tail store shared by two arms and written in both changes which register gets the byte constant (0x128180).
3. Pair arrays indexed `e * 2`, `e * 2 + 1` with `e++` instead of `e += 2` move the counter's init behind the loop test
   (0x128180, 39 -> 31).
4. A by-value vector result bound to `const CVec4 &` before use is not the same as a plain local: 0x155FD0 34 -> 6,
   0x15D340 37 -> 26, part of 0x131F60. In 0x15D7C0 it does not help.
5. Write loop-invariant expressions inside the loop and let VC hoist them (0x1AF280, 60 -> 8).
6. One function-scope vector reused for later results shares its slot (0x1AF280 76 -> 60; the arrow and tick vectors of 0x131F60).
7. `movzx ecx,[eax+ebx+6]; .. add eax,ebx` = a field read through `arr[n].field` from an int index, and the element pointer
   taken after it. It keeps the array base in its register and leaves room for a named float: 0x1AFC90 64 -> 30 (the
   unsigned short index 38, `arr[expr]` twice 66), 0x1AF980 with the same three edits 90 -> 50.
8. A table pointer the game reloads although our local index is unchanged: index again with the original expression
   (`wheels[i & 1]`, not `wheels[w]`): 0x136610 68 -> 28, that one edit alone.

BEHAVIOUR
No difference from the game found, none fixed. fieldcheck was run on 10 functions: 0x169540 +0x64d (1 against 0 stored to
+0x23) is the aligner pairing different exits, checked against the disassembly; 0x15C130 +0xcac is the same field (the game
stores through the quat pointer out + 0x20, +0x10; ours through out, +0x30). constset on 11 functions: no rows. argroles on
the same ones: no rows (it paired 0 call sites in 0x195DD0, so that one is unchecked). Stack-slot arguments were NOT checked by
hand except in 0x131F60 and 0x169540.

NOT KEPT (scores that would need a form the rules exclude)
- 0x1935F0 81: a `char **` to racer + 0x2440 used for one of two reads. The test itself gets worse, only later jump targets realign.
- 0x169540 411: the post-switch block written a second time after case 2's StartPass call.

LEADS
1. 0x169540: SetState(b, state, dur) inlined everywhere, HitByLocalRacer and block-local `dur`s give dur in XMM0. Score 417,
   of which the post-switch block's position is the largest part. Body: build/agent_h9a/g1696.best.
2. 0x13FB30 / 0x137F50: matching in the h7 link only. The TU linked alone from the snapshot scores 127 / 1776, so the context
   is wider than one callee.
3. 0x131F60: the game has red / anchors at 0x20, green and the tick vector at 0x30.

MERGE ITEMS: none (no shared header or harness file changed).
symbols.csv rows: none.

CHECKS
progress.py --force --no-map on every changed TU: no DRIFT line. tuscore --cmp against the start of the batch: 1 gained,
0 lost. annbind clean. gate.py h9a: 0 errors, 0 warnings.
One link of all 849 h7 snapshot objects ran as a side effect of `ebxhunt.py snap` (nothing of this batch in it): count it as
one of the three relinks.

CHANGED FILES
code:
  src/physics/physics_002.cpp
  src/physics/physics_003.cpp
  src/camera/C_vt_003AA0C4.cpp
  src/camera/cameratuning.cpp
  src/audio/audio_014.cpp
  src/audio/audio_022.cpp
  src/audio/vehicleaudio.cpp
  src/cg1/math/geometry.cpp
  src/cg1/math/math_001.cpp
annotations only:
  src/score/score.cpp
  src/camera/players.cpp
  src/ai/ai_003.cpp
  src/audio/audio_020.cpp
  src/audio/C_vt_003AD188.cpp
