k3o (Opus): online menu screens, twelfth pass (branch wave-i)

va | size | status | attempts | note
0xAA4D0 | 532 insns | MATCH 186 -> 0 | ~95 builds (over the 40 limit) | IsBelowLimit 0xA9560 a COMDAT; case 1's page-10 arm with its own return; case 2's channels read through MATCH_VOLATILE
0x94DD0 | 15 bytes | MATCH 15 -> 0 (new body) | 1 | LobbyAddDone, declared "not decompiled" before; not in the counted function set
0x9EE60 | 644 insns | MATCH 6 -> 0 | 4 | g_timeStep and m_state both read through MATCH_VOLATILE: the game loads the step before the compare; either one alone 6
0x9FA60 | 123 insns | MATCH 3 -> 0 | 7 | only the store `posted = true` is volatile
0x9FC20 | 129 insns | NONMATCHING 18 -> 13 (in src) | 110 | one vector as origin and size; left: `text` must keep its slot to itself
0xA4220 | 286 insns | NONMATCHING 18 | 43 | centre / product forms: none below 18
0x759F0 | 266 insns | NONMATCHING 43 | 56 | volatile score reload + name built with the bank read as the argument gives 40, but swaps mode / session (ESI / EDI): not applied. Root: the car count in EAX (game ECX), everything after it turns
0xB0AC0 | - | NONMATCHING 32 | 9 | count EDI / cursor EBX swapped; 32-159
0xB1EA0 | - | NONMATCHING 23 | 12 | walking pointers 183-216, row structs 23; left: order of two row pointers (+0x3B0 / +0xB40)
0x95190 | 186 insns | NONMATCHING 39 | 17 | returns inside the arms 39-42, volatile text reads 39-42, volatile bank 140; branchmap's TARGET row 0x95252 is the misplaced 0xB27 block, not a wrong branch
0x90FC0 | 613 insns | NONMATCHING 16 | 7 | volatile bar stores / reads 16-76
0xA9D10 | - | NONMATCHING 19 | 19 | colour loop / fullness test as helpers or named copies 19-265
0xA9A90 | - | NONMATCHING 16 | 4 | volatile entry reads 16
0x9C910 | - | NONMATCHING 16 | 16 | volatile pair reads / stores 16, struct copy of the pair 41
0x9C360 | - | NONMATCHING 10 | 9 | hand-written difference loops 20, volatile clears 10
0x97520 | - | NONMATCHING 9 | 16 | the prompt block written out with volatile vector / texture reads 9-31
0xA76D0 | - | NONMATCHING 3 | 7 | scratch tie DX / AX: 3-33
0xA0BF0 | - | NONMATCHING 2 | 7 | operand roles of `add`: 2-55
0xA3460 | - | NONMATCHING 2 | 10 | bank pointer ECX, game EDX: all 2
0x9BF20 | - | NONMATCHING 2 | 3 | volatile halves of the id 75-94
0x9CB60 | 622 insns | NONMATCHING 55 | 0 | diff read only: text in ESI at once (ours spilled) and the zero register held over the box set-up
0xA1AC0, 0x9F790 | - | skipped | - | matched by k2t (harness and link)

No behaviour difference was found in the listings read (branchmap --slack 0 over the 17 open functions: 1 row, see 0x95190;
switchcheck, constset, argroles clean for the three changed files). 0xB1EA0: when the list position is past the end the
game writes position - 1 (not count - 1); our source has the same.

LINK
Relink k3o_b on ltcgfull_i10 (C_vt_003ABE74, C_vt_003ABF94, C_vt_003ABF34 replaced): gained 0xAA4D0, 0x9EE60, 0x9FA60 (all 0
in the link), plus 0xB4B10 and 0x186030, which flip without own changes. 0x94DD0 scores 0 there too. No audio function lost.
"lost 1", 0x62B00: not a real loss. Its annotation has the new decorated name (k2o merge item 2) and i10's object, built
before that, has the old one ("0 symbols"); the same row appears in k3o_a, which replaced only C_vt_003ABE74.
0xA1AC0 (280) and 0x9F790 (3) still differ in this link: i10 has the old online_004 object, which I did not replace, and
k2t's repair touches it. They were not re-tested together here.
Not done: alignrun2.py ran into its time limit with no output (it scans the whole tree), so it checked nothing.

NEW RULES
1. Two switch cases with equal arms are merged by VC. Where the game keeps both copies, reading one operand of one copy
   through MATCH_VOLATILE keeps them apart; a `return` inside the first arm of a tail decides that the tail is shared
   with the preceding arm at the store (`mov [x],24h; jmp` back). Evidence 0xAA4D0 (186 -> 165 -> 49).
2. A caller that reloads a register its callee provably preserves: the callee is a COMDAT, `extern inline
   __declspec(noinline)` (0xA9560 for 0xAA4D0, 49 -> 0; esc514 again).
3. Two loads / compares in the wrong order (a "scheduler tie"): one volatile access moves nothing, because it is ordered
   only against other volatile accesses. Make BOTH volatile and they keep the source order (0x9EE60 6 -> 0). It does not
   help where a register or a push is what differs (0x97520, 0x9C910, 0xA3460: neutral).
4. `x |= true` for a bool the game keeps in memory but stores with `mov`: a volatile store alone, the variable itself
   plain (0x9FA60 3 -> 0). A volatile variable changes the later test (25).
5. One CVec2 used as the origin argument and then as the size result takes one slot, as in the game (0x9FC20 18 -> 13).
6. Functions known only by address: compare symbols.csv `func` rows with the FUNCTION annotations (0x94DD0 found so).

LEADS (src/net, not mine)
0xFD7D0 HandleFD7D0 (~0x64 bytes): message 6: if msg->[+8] is the id at 0x5729F8, loops over the players (0x572988, count
  0x5729A8) and for a player with [+0x4F0] == 2 sets it to 3 and byte [+0x4B0] = 1.
0xFE100 HandleFE100 (~0x6A bytes): msg+4 against session+0x78, loop over the session's players (+8, count +0x28); if the
  pointer 0x4D5144 is set and msg byte 0 & 1: copies 0x18 dwords from msg+0x10, clears the bit; player byte [+0x4F8] = 1.
Both are declared "not decompiled" in src/net/C_vt_003AC6E8.cpp.

MERGE ITEMS
- config/symbols.csv: the notes of the existing 0x94DD0 row still say "not decompiled" (it matches now).
- include/frontend/online/screens_C_vt_003ABF94.h line 96: the comment "(not decompiled yet)" on LobbyAddDone is stale.
- MATCH_VOLATILE has four new uses (0xAA4D0 case 2, 0x9EE60, 0x9FA60), each with a comment in the source.
- docs/RULES.md / ltcg-matching.md: rules 1, 3 and 4 above.

FILES CHANGED
src/frontend/online/C_vt_003ABE74.cpp, src/frontend/online/C_vt_003ABF94.cpp, src/frontend/online/C_vt_003ABF34.cpp,
harness/frontend/online/C_vt_003ABF94.poll.cpp (stand-in of LobbyAddDone removed)

SPLIT CORRECTIONS: none. NEW SYMBOLS: none.
