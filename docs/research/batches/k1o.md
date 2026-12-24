k1o (Opus): online menu screens, tenth pass (branch wave-i)
Matched 1 (0xA3D80), improved 2 (0xAA4D0, 0x9FA60), others tried or read without a gain. No match lost.
Harness: build/agent_k1o/all.py cmp over all 305 functions of my TUs: only the three functions below changed.
Link: relink k1o_b on build/ltcgfull_i9 (both TUs): 3928 -> 3929, gained 0xA3D80, lost 0.

va | size | status | attempts | note
0xA3D80 | 286 insns | MATCH 54 -> 0 | ~150 | harness GetGameInfo let the record escape; inline AppendText; one id variable; lap test. Also in the link
0xAA4D0 | 532 insns | NONMATCHING 327 -> 186 | ~40 | plain colour copies + wrappers on the sound calls; 186 in the link too, no audio loss
0x9FA60 | 119 insns | NONMATCHING 10 -> 3 | ~85 | `posted |= true`; link 16 -> 9. Left: `or byte [esp+12h],1`, game `mov byte`
0x9CB60 | 622 insns | NONMATCHING 55 | 41 | ShowTextPanel / SetupStyledTextInline / own helpers 53-228. 53 = textScale stored as two ints (not kept: 2 rows, no cause)
0x96BA0 | 215 insns | NONMATCHING 19 | 14 | colour / zero / flag forms: none below 19
0x9C910 | 135 insns | NONMATCHING 16 | 38 | pair setters, struct parameters, index forms; j before i gives 14 but in the wrong store order
0xA9D10 | 307 insns | NONMATCHING 19 | 15 | colour / clamp helpers 19-262
0xA9A90 | - | NONMATCHING 16 | 22 | entry view / slot methods / compare helpers: 16-17
0xB1660 | - | NONMATCHING 7 | 47 | positions of the three rotated stores
0xA0BF0 | - | NONMATCHING 2 | 24 | sum order, setter helpers, 16-bit locals: none below 2
0x9BF20 | - | NONMATCHING 2 | 17 | id compare forms in the last loop: none below 2 (reversed 44)
0x97520 | 164 insns | NONMATCHING 9 (0 in the link) | 5 + escprune of 20 entries | harness-only difference: another body or pin of Alloc, or dropping an escape, does not repair it
0xA4220 0x9FC20 0x90FC0 0x9C360 0x9EE60 0xA76D0 0xA3460 0x9D580 | read only | diffs read (stack slots, scheduling, register pairs), nothing built
0x95190 0x759F0 0xABE10 | not attempted | no new idea
0x9F790 | link only, 3 | read | the link pads the frame by 4 (sub esp,104h, game 100h); both of its callees match; caller-side alignment
0xA1AC0 | link only, 280 | read | our link keeps three float constants in registers (xmm2, xmm3) where the game reloads each

The 0xAA4D0 question (item 4), answered: the audio losses were real, not a flip
  Relinks k1o_p (plain colour copies) and k1o_w (the same + three wrappers), both on ltcgfull_i9, scored with tuscore.py
  on the eight audio TUs. k1o_p loses the 13 functions, k1o_w none, and both give 0xAA4D0 186.
  Cause: esc568's rule. CVec4::operator= returns by value, so a plain copy is a 16-byte aligned temporary of Slot0
  itself; Slot0 calls g_sfx.Play, Func_141400 and PlayJoinedGame directly, and an aligned caller takes EBX away as a
  parameter register from everything below it: FindSound 0x1C9E50 loses EBX and its 12 callers change with it.
  Fix: the three calls go through static __forceinline wrappers without an aligned object (JoinSfxPlay, JoinSfxMove,
  JoinSfxJoined). j1o had built the wrapper form in the harness (build/agent_j1o/aa4.py "wrap") but not linked it.
  In the harness the copies first cost 0xA9590 0 -> 8, 0xAA2F0 0 -> 4, 0xA9D10 19 -> 32, because SetupPanelEx's `this`
  moved to EAX; one more caller of SetupPanelEx with a CVec2 of its own (JoinPanelCaller) restores all three.
  Left in 0xAA4D0: the compiler merges the enabled sound arms of case 1 and case 2, the game keeps two full copies.

New rules
  1. CONV_STACK on a pointer parameter of a stand-in makes the caller's struct escape, which hides every other
     difference. Look at the link score first (it shows the code without the escape); pin the stand-in through a
     volatile member-function pointer instead (GetGameInfo in C_vt_003ABF34.stubs.cpp, 0xA3D80).
  2. A dead `add eax,5ADh` / `mov eax,47Bh` next to a table load in each arm = one id variable set in the if/else and
     one table read after it; the compiler clones the read into both arms (0xA3D80).
  3. A thin inline wrapper with pointer parameters around a call moves the callee-saved registers; which sites use it
     matters (0xA3D80: three sites 0, everywhere 16).
  4. Before calling a set of link losses "a flip": if the changed function aligns its stack, put its direct calls into
     the losing subsystem behind aligned-free inline wrappers and relink (0xAA4D0).
  5. `flag |= true` instead of `flag = true` keeps a bool in memory where the compiler would give it BL and spill the
     loop count (0x9FA60: 60 -> 3).

Behaviour bugs: none found. Unsafe forms: none added. Volatile: one harness-only pin (g_f34PinInfo).
Checks: progress.py --force on both TUs ok (whole tree 3964); switchcheck 0xAA4D0 SAME; argroles 0xA3D80 and 0xAA4D0
clean; constset clean for the three; storec 0x9FA60 0 rows; annbind clean. No CVec2 / CVec4 member commented at an
offset ending in 4 or C in frontend/online, screens_008 or textpanel.h (text search on offset comments only).

Merge items
  - Rules 1, 4 and 5 for docs/research/ltcg-matching.md and RULES.md (not edited: outside my files).
  - 0x9F790: which callee or caller makes the link pad the frame (Utf8ToUnicode 0x1B2C60 or Func_C1ED0 0xC1ED0).

Files changed
  src/frontend/online/C_vt_003ABF34.cpp, src/frontend/online/C_vt_003ABE74.cpp
  harness/frontend/online/C_vt_003ABF34.stubs.cpp, C_vt_003ABE74.join.cpp, C_vt_003ABE74.drv.cpp
Symbols: none.
