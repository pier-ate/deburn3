m8v (Opus): vehicle code and the core folders. Worktree wave-i. No new MATCH; one large improvement (0x1C340).

va | before -> after | builds | note
0x1C340 | 189 -> 23 (NONMATCHING) | 98 | plain C++, behaviour unchanged; 485/485 instructions, every stack slot right; 10 rows left (see below)
0x115130 | 159 -> 159 (NONMATCHING) | 122 | equal-arm form 145 harness; the 146 variant that was linked gave 96 in the link (src form: 109), not kept; in the note
0x10AC20 | 36 -> 36 (NONMATCHING) | 40 | two slot pairs found separately (38, 53)
0x11A810 | 18 -> 18 (NONMATCHING) | 25 | volatile car reads 17, not kept
0x10FCE0 | 89 -> 89 (NONMATCHING) | 60 | `w` form 99 with all slots and instructions right, only XMM roles left; in the note
0x1EFE0 | 10 -> 10 (NONMATCHING) | 61 |
0x1F450 | 51 -> 51 (NONMATCHING) | 13 |
0x1B2F90 | 16 -> 16 (NONMATCHING) | 18 |
0x1CC130 | 22 -> 22 (NONMATCHING) | 14 |
0x1C8510 | 71 -> 71 (NONMATCHING) | 9 |
0x105BD0, 0x123FD0 | 51, 338 | 0 | source and diff read only
not attempted: 0x11C7C0 0x11D460 0x11AEF0 0x18F060 0x118410 0x11ECF0 0x112E70 0x1084E0 0x18D790 0x1AF280 0x1AF980 0x1AFC90 0x1C8870
  0x1C1CB0 0x1C1060 0x1CBE00 0x1CC910
Over the 60-build limit: 0x115130 (122), 0x1C340 (98) and 0x1EFE0 (61). The first two kept falling.

LEFT
- 0x1C340 (10 rows): the first `g` store sits in front of the `jle` in the game; `add edx,eax` against `add eax,edx` in the second key loop's
  test; two pairs of loads exchanged (+0x55b, +0x64a). Specs build/agent_m8v/p8.py-p10.py run on the source as it is now.
- 0x10FCE0: start from the `w` form (spec build/agent_m8v/g5.py). 0x115130: spec k9.py.
- 0x123FD0, real differences outside slots: a dead product store at +0x204..+0x209, an extra reload of `up` at +0x26d, `lea esi,[edi-20]`
  early at +0x3b6, `mov edx,[esp+3c]` at +0xac4.

RULES (each seen in one function only, so leads rather than rules)
a. Stack slots off by 4 because a loop's walk pointer stays in a register at the loop entry (the game reloads it): write
   `int k = -1; while (++k < n)` instead of the for loop; the pointer is then reloaded and its slot rank changes (0x1C340 226 -> 155).
   It did nothing in 0x1F450.
b. `add ecx,eax; cmp ecx,n` against `add eax,ecx; cmp eax,n` in a strength-reduced loop test: index through `const int &n = k;`
   (0x1C340, first of two expansions only; 64 -> 55, and 32 -> 23 on the final form).
c. Zero register: the game uses the memset's EAX zero for later stores, the test and the loop counter, ours makes a second zero and jumps
   into the loop: put the stores behind the last memset and write the loop as `if (n > 0) { g = 0; do { } while (++g < n); }`
   (0x1C340: 155 -> 23 together with rule b, not measured alone; `g = 0` in front of the test 170).
d. Equal arms on a member itself (`p->m ? p->m : p->m`) in a `->row[3]` copy-initialisation raised the owning parameter to EBX and left the
   scratch rotation right (0x115130).

CHECKS
progress.py --force and tuscore --cmp on every TU touched: 0 lost (log build/agent_m8v/final.log). branchmap --slack 0, fieldcheck, argroles,
switchcheck, constset on 0x1C340: no rows. annbind src/profile: clean.
Relinks 2 of 2: m8v1 (0x115130 scratch form only; compared for that function, not scored for the rest); m8v2 = profile_001.cpp in ltcgfull_i16:
4048 -> 4048; it prints 0x12AD60 lost (known rename) and 0x1824C0 gained (corona.cpp, not touched by me: another flipper).

MERGE ITEMS: none. symbols.csv rows: none. Split corrections: none.
BEHAVIOUR: no difference from the game found, none introduced.

FILES CHANGED
src/profile/profile_001.cpp (0x1C340 code and note). Notes only: src/profile/profile_002.cpp, src/vehicle/surfaces.cpp,
src/vehicle/vehicle_004.cpp, src/vehicle/playercarrumble.cpp, src/cg1/string/string_001.cpp, src/cg1/audio/audioengine.cpp,
src/cg1/render2d/render2d_006.cpp.
