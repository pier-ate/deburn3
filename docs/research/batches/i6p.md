i6p (Opus): physics, HUD, game, camera, 2D drawing; 0xB4B10 link order
STATUS: finished

No new MATCH. 2 functions better, 0 lost in the harness, 0 gained / 0 lost in the whole-program link.

va | size | result | attempts | note
0x12E4D0 | 403 insns | NONMATCHING 315 -> 26 (link 310 -> 26) | ~30 | CSkinData::Skin takes `this` in EBX in the game; our stand-in took EAX, which shifted every register of the caller. Harness now links the real assets_003.cpp. Left: two pairs of slots (sa/sb, n1/n2), SIB base/index order.
0x4E450 | 288 insns | NONMATCHING 42 -> 35 (link 33) | ~75 | one-pass inner loop keeps the corner loop from being unrolled. Left: `add esp,8` right after FormatScoreLine (alignment), size.x before pos.x in at.x.
0xB4B10 | 413 insns | MATCH in the harness, link still 11 | ~45 + 3 relinks | not solved, see "Link order"
0x5AC20 | - | NONMATCHING 79 | ~118 | all slots agree now; only register / operand order rows are left, see below
0x5DFD0 | - | NONMATCHING 34 | 23 | forms of the pen.x step: none lower
0x5C380 | - | NONMATCHING 124 | 1,454 climbed | registers agree, only slots differ: the game ranks strip origins 2-5 together and s1 with strip 1's origin below shadowB (frame 0x154, ours 0x164)
0x12B390 | - | NONMATCHING 336 (link 508) | ~240 | see below
0x57040 | - | NONMATCHING 304 | read only | game: EBX = zero and the loop counter, ESI = player index, EDI = results; ours ESI / EDI / EBX
0x50F60 | - | NONMATCHING 17 | read only | cause as annotated (XMM3 / XMM4 pair)
0x50A70 | - | NONMATCHING 23 | read only | cause as annotated (slot of the clear colour)
0x130C80 | - | NONMATCHING 22 | read only | cause as annotated (0.05 loaded into XMM1 before the first length)
0x5FD30 | - | NONMATCHING 18 | read only | cause as annotated (which of case 0 / 1 keeps the shared arm)
0x58F80 | - | NONMATCHING 496 | read only | the game reads node[-8] into ESI before `add eax,-8` in ScoreListFree and stores with ECX as the scratch; ours keeps node in EAX and uses EBX. Not tried.
not attempted: 0x15F5E0, 0x1C59A0, 0x131F60, 0x5B670, 0x12D640 (link 257, unchanged), 0x15C130, 0x5CA10

Not solved, what was learnt
- 0x5AC20: the ~15 remaining rows are two spots. Rotated centre: the game copies the axis (`movaps xmm5,xmm0; mulss xmm5,xmm3`),
  ours the half size. offA: the game copies offA.y before multiplying by the sine, ours multiplies the sine's register in place.
  All 16 operand orders of the products (h, offA, offB separately) give the same code: the front end orders them itself.
  The half size as a VALUE gives the game's order in the centre but swaps XMM3 / XMM4 (113). 38 forms of the sum, 31 of
  the rotation helper: none below 79.
- 0x12B390: ~75 of the forms were the first Normalise's block and the wheel loop, 165 of 225 a product of declaration forms
  (all built ones that were printed equal the base). The link's 508: LTCG calls the vector constructor iterator for `CVec4 axes[4]`. Four
  plain-struct forms avoid it by construction but score 369-385 in the harness; not applied, not measured in a link.

Link order (step 4)
- In build/ltcgfull_i5 the first three-count sum of 0xB4B10 is `add eax,ecx; add eax,edi; push eax`, the game `add ecx,eax;
  add ecx,edi; push ecx`. The second sum is right.
- Relinks: stepwise sum 11, inline helper with the terms reversed 11, the three counts as fields of one object 11. In
  the harness ~45 forms all stay MATCH, so the harness cannot judge a form.
- Sublinks of the snapshot: statkeys with any of 12 groups, and combinations up to 700 of 849 objects, have the game's
  order; the sublink with all 849 has the other one. I did not find one object that triggers it and did not bisect the
  last 149 objects to the end (a combined effect or the size of the link are both possible).
- 0x5F4A0 (eventrecords) is lost in i5 too (score 2) and stays at 2 in my relink: not fixed, not made worse.
- statkeys.cpp keeps the g_regionSplit form: it removes six made-up names for fields of a known table (0x44D1C4).

Rules
1. A caller whose saved registers are all shifted: compare the callee's `this` / argument registers with the stand-in's. If the
   game's callee takes one in EBX, link the real body and call it through a __forceinline wrapper (0x12E4D0 315 -> 26).
   An audit of the conventions of every NONMATCHING function's callees in my folders (63 functions) found no second case.
2. A one-pass inner `for` in a counted loop stops VC unrolling it by four and keeps its zero-trip test (0x4E450 42 -> 35).
3. The order of the operands of a float product in the source does not reach the code (0x5AC20, 48 forms).

Merge items
1. src/profile/profile_001.cpp:1425-1427, 1521 and harness/profile/profile_001.drv.cpp:129: g_fe_44D1D0 / 44D1F8 / 44D220 are
   g_regionSplit[0 / 2 / 4].byLevel[3]. Two names for one address remain until that file changes too.
2. Callee stand-ins whose convention differs from the game's, in other owners' files (leads; the pairing of calls in high
   scores can be wrong): 0xAEE30 57 GetCarId (game ECX, ours EAX) and WStrNCpy (ECX / EDX); 0xA4CB0 198 ListBuddies, 0x9C360 10
   and 0x9CB60 705 ListGamesRange, 0x9EE60 6 CreateGame / StartGame (`this` in ECX not read by the stand-in);
   0x95510 262 SetupBar; 0x9CB60 SetupFontText. Script: build/agent_i6p/convscan.py <src prefix ..> (reads the last builds). Output:
   build/agent_i6p/convscan_all.txt. The scan of the other folders was cut at 230 s inside frontend/widgets: the folders after
   frontend in the alphabet (fx, gamemodes, net, render, vehicle, world ..) were not checked.
3. harness/online/statkeys.drv.cpp:65 still names the removed globals in an old comment.

Split corrections: none. Symbols: none new.
Behaviour bugs: none found. Constants (constset), call arguments (argroles) and switch tables (switchcheck) agree in the changed
functions.
Unsafe forms: none added.

Checks
- progress --force: physics_002 50/58 (1 better, 0 lost), C_vt_003AB32C 4/7 (1 better, 0 lost), statkeys 2/2.
- relink i6p_c (i5 + the three files): 0 gained, 0 lost. The comment on g_regionSplit in statkeys.cpp was edited after it.
- annbind clean. gate.py and a full progress.py were not run.

Files changed
src/physics/physics_002.cpp, harness/physics/physics_002.p569.cpp, src/hud/C_vt_003AB32C.cpp, src/online/statkeys.cpp,
harness/online/statkeys.drv.cpp
