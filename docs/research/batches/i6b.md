i6b (Opus): rendering and effects, large functions (after i1b, i2b, i3b, i4b, i5b).
Harness: 2 new MATCH (0x3AAD0, 0x32930), 2 improved (0x459C0 196 -> 122, 0x32020 184 -> 130), 0 lost. All attempts below are per-function harness evidence.

va | size (insns) | status (harness old -> new) | attempts | note
0x3AAD0 | 311 | MATCH 101 -> 0 | ~1,300 builds | LightVolumeDrawInstancesLit. Rules 1, 2
0x32930 | 191 | MATCH 196 -> 0 | ~800 builds | MatrixInverse. Rule 3
0x459C0 | 296 | NONMATCHING 196 -> 122 (masked 72 -> 47) | ~5,700 builds | BlurSetup. Rule 4. Left: the 0.5f factoring of `amount * half + half`, 1.0f loaded too early in the
         early branch, the frame order of q and the divide result
0x186030 | 492 | MATCH (harness), link state dependent | ~430 builds, 1 relink | see "0x186030"
0x32020 | 226 | NONMATCHING 184 -> 130 (masked 67) | ~5,100 builds, most of them duplicates or invalid | BuildEffectDome. Rule 4. Left: the first index loop folds b onto a + 8; 2.0f in
         XMM6 and u in a slot in the game; the inner XMM allocation. (184 -> 130 came after the relink: this file is not in it)
0xF5D50 | - | NONMATCHING 130, not changed | 13 forms | one cause left (13 masked rows): the game pops Rotation's `add esp,4` before the first TransformPoint. A second if, flags,
         helpers, a reference and a ternary argument all give 130
0x461C0 | 893 | NONMATCHING 59, not changed | ~260 builds | `left` read right after `right` is the game's place (masked 19 of 893 rows, but 128 with slots); then the four corner
         copy-outs in tap 1 are scheduled one row early and the spill slots move. 12 forms of a corner, 10 of a clamp: no change
0x33130 | 323 | NONMATCHING 19, not changed | 160 builds | 5 moved rows. The second bind named early / stored late, five colour forms, both binds in one helper: 19
0x365D0 | - | NONMATCHING 68, not changed | ~90 builds + reading | masked 27. The game: `test al,al` first, the pool in EBX (this +0x94 / +0x40), vel loaded late into EBX, pos
         in EBP at entry, z before y
0x17C170 | - | NONMATCHING 84, not changed | read only | masked 30: the game keeps i in memory ([esp+0x14], bytes read at 0x12 / 0x13) and cm in EAX; no form built
0xF9CE0 | 414 | NONMATCHING 410, not changed | 105 builds | masked 227. The harness already links the real render2d_006.cpp bodies (render_010.r2d6.cpp), so the lead about
         CONV_STACK(origin) in a shared stand-in does not apply here. First real difference: the game keeps the first tint in XMM2 and copies it (sum in XMM3), and it reads
         g_2dQuad[..] back into XMM3 / XMM0 / XMM1 where ours stores the four corners from other registers
0x2F650 | - | NONMATCHING 74, not changed | ~80 builds | accessor and un-name sweeps only
Sweeps without a gain (automatic, 13-135 builds each): by-value accessors on every component read: 0x365D0 0x35A80 0xF59B0 0x2F650 0x34130 0x461C0 0x17CBB0 0x33740 0x4A470
         0x41480 0x41EC0 0x4A740 0x4B4D0 0xF9CE0 0x33130 0x31AB0 0x4D310 0x2EF90 0x488A0 0x49FD0 0x48C00 0x367C0 0xF31E0. Opaque pool constants written as literals: 0x4B4D0 0x48C00
         0x31AB0 0xF5D50 no gain; 0xF31E0 1368 -> 1351 with 0.75f as a literal, not applied (noise at that score).
Not attempted beyond the sweeps: 0x4A740 0x4B4D0 0x41480 (source read) 0x33740 0x48C00 0x41EC0 0xF31E0 0x4A470 0x488A0 0x34130 0x2EF90 0xF59B0 0x17CBB0, and the near misses
         0x4AE40 0x3C8A0 0x453F0 0xF6DC0 0x35A80 0x49FD0 0xF2010 0xF9850 0x393C0 0x367C0 0x4D310 0x31AB0.

0x186030 (corona.cpp), link only
The only difference in the full link is a pair: `xorps xmm2,xmm2` against `movss xmm3,[1.0f]` after the call to 0x44EF0. Two source orders of the vertex set-up are exact opposites:
  A = V0's constants before Q2 (the source as it is): harness 0, relink on build/ltcgfull_i5 6
  B = Q2 before V0: harness 6, relink on build/ltcgfull_i5 0 (relink i6b_186)
~430 further forms (setters, named and opaque constants, store orders) behave like A or like B; none is good in both states. The tie follows link state, not the source, so
the source stays at A. Possible for the coordinator, not applied: order B under `#ifdef B3_WHOLE_PROGRAM` for the final link. It is fragile: i3 and earlier snapshots matched with A.
In the same relink FxGlassSpray 0x183140 scores 78 (227 instructions against the game's 225; the harness has 6). Not investigated.

RULES
1. (0x3AAD0) A row kept in a register over joins, with reloads (M.row[3] in XMM2, reloaded after the arm that changes it and after a call), has more uses in the game's source than
   in ours. Here the copy `C = M` belongs in BOTH arms of `if (hasMatrix)`: VC hoists it into one copy but counts it twice.
2. (0x3AAD0) A 16-byte hole in our frame next to three vectors in consecutive slots: they are three CVec4 locals, not a CMatrix (whose fourth row is the hole).
3. (0x32930) i1p's rule 1 on integer-copied vectors: reading a / b / c through GetX() .. GetZ() took the score from 196 to 30 in one step, with every product in its natural
   order. The opaque pool constants (g_k3B168C[0], g_k3B16C0) an older pass had needed were then in the way: plain 1.0f / -1.0f = 4, and naming the translation
   (`CVec4 pos = ..; row[3] = -pos;`) = 0. Re-test opaque constants after every big gain.
4. (0x459C0) A named copy of a loaded field can cost a register even where the code reads the same: `t = g_worldTime - racer.car->lastBoostTime` in place of `- last` (the named
   copy, already tested against 0) removed 50 of 196 rows, among them the first rows of the function, far from the change. It is worth one automatic sweep
   (build/agent_i6b/unn.py: each use of a local replaced by its initialiser). The sweep then took 0x32020 from 184 to 130. Even brackets count there: `(angle * K) * 2.0f` is the
   same value as u and shares it, `angle * K * 2.0f` is folded into one constant (167). No gain in ~28 other functions of this batch, 0xF31E0 1368 -> 1361 (not applied).
   NOT swept: 0x453F0 0xF6DC0 0xF2010 0xF9850 0x393C0 (I gave the script the wrong source files for them; no result either way).

RELINK (build/relink/i6b, on build/ltcgfull_i5; render_006, render_010, render_022 replaced)
3,880 of 4,253. Gained 3: 0x32930, 0x3AAD0, 0xB4B10 (statkeys.cpp, a link-order tie, not my file). Lost 1: 0x1314D0 (physics_002.cpp, not my file). Cause unknown: physics_002.cpp
does not name MatrixInverse, and I had no relink left to replace the three files one at a time, which would show the file responsible. 0x459C0 scores 114 there. render_004.cpp was changed after it.

FILES CHANGED
src/render/render_004.cpp, src/render/render_006.cpp, src/render/render_010.cpp, src/render/render_022.cpp. No harness or header file. No behaviour change found or made.
No merge items, no split corrections, no new symbols.csv rows.
