esc17 - constant registers (VC7.1 /O2 /GL + LTCG): when 0/1 is materialised into a register, and which one
~110 tool calls. Experiments: research/phase4/constreg/c01_init.cpp .. c10_two.cpp
(run: python research/phase4/conventions/run.py research/phase4/constreg/<file> -s "?<fn>" --dis)

TARGETS (diff lines before -> after; harness MATCH is per-function evidence only)
va        | tu                                   | status       | attempts | note
0x1B5A80  | cg1/timer/timer_001                  | MATCH        | 6 exp    | 14 -> 0. bool Init() { ...; return true; } : kept (ignored) return value pulls the 1 into EAX, zero goes to EDX. Header raceclock.h + driver PIN typedef updated.
0x19CD10  | world/worldstream                    | MATCH        | 4 var    | 146 -> 0. `if (Poll() != 1) return;` -> switch(Poll()){case FILESTATE_OPEN: break; default: return;}; case 1 `if (!m_flush) {...} else m_phase = 2;`; case 3 one shared `m_phase = 0` after the flush block; m_loadedA++ before m_loadedB++.
0x153F80  | audio/audio_020                      | NONMATCHING  | 3 var    | 68 (unchanged; annotated). Cause found: 5 inline StopTrack copies (each m_state = 0) count as 5 zero uses before cross-jumping merges them. Shared labels case 1..5 -> immediates (27 lines) but range check instead of the game's 5-entry table (all entries 0x154050). Original had 5 case bodies with fewer zero stores; not found.
0x1B33A0  | cg1/fs/filedevice                    | NONMATCHING  | 6 var    | 47 unchanged. EBP zero is a non-propagated result variable (only use: mov eax,ebp on the loop-exhausted exit), not a constant CSE. result-var / break-then-if / null-local forms all const-propagate to the same 47.
0x1B6310  | cg1/online/C_vt_003AC7CC             | NONMATCHING  | 4 var    | 13 unchanged (reverted). EBX zero = `result` variable that also serves the zero pushes; `return n` inside n>0 kills the register (93), `result = n` inside the if (14), `int n = 0 ... return n` (16).
0x136C50  | audio/vehicleaudio                   | NONMATCHING  | 3        | 9 unchanged. Not a constant problem: the game keeps the voice in EDX across the out-of-line CSoundParams ctor (0x1CD180), ours ESI, which pushes the zero ESI->EDI. Removing inline_depth(0) + /d2:-inlT 30..80 (inlsweep) gives the same allocation.
0x97E30   | frontend/online/C_vt_003ABE04        | not-attempted| 0        | 9 lines; 1 in EAX vs EDX (register choice with this/m_mode temps, not count).
0x776D0   | frontend/screens/headdu              | not-attempted| 1 look   | 121; game 1 in EBX for 6 uses (byte+dword+push) across calls; ours immediates. Count says register; something else holds EBX in ours.
0x155900, 0x135900, 0x6AAC0, 0x6AC10, 0x6A7C0, 0x848A0, 0x7A030, 0xCCC90, 0x19A10, 0x32CA0, 0x159060, 0xF1320 | not-attempted | 0 | budget; apply the rule below (count uses incl. inline copies and entry compares).

Assigned 19 (the task list has 20 entries; the three C_vt_003AC150 functions counted separately), attempted 7, matched 2.

RULE (written to docs/research/ltcg-matching.md "Constant registers" and one line in docs/RULES.md)
1. The compiler counts the uses of a constant VALUE over the whole function: stores (dword/byte/word),
   pushes, compares of a register against it. Types merge: int, unsigned, enum, pointer null, bool (c08).
   switch case labels are not uses (they lower to dec/sub chains). `cmp [mem],0` didn't tip any count (c07 C5).
2. Thresholds: across calls (callee-saved; byte uses need EBX) ~5 uses (c06 Z4 no, Z5 yes; c07 Z5br, Z6);
   call-free stretch: 3 dword uses (c06 B3, c07 D2B1/D1B2) or 2 byte uses (c06 Bb, c07 Ob2) -> scratch reg;
   2 dword uses -> immediates (c06 B2, c07 D1B1, c10 all). Word stores don't merge with dword (c06 Bh).
3. Uses inside inline expansions are counted BEFORE identical blocks are cross-jumped (0x153F80).
4. Live range split: without an entry-block use, each region (switch arm) with 2+ uses loads its own copy
   (`mov ebx,1` per arm), single-use arms keep immediates (c09 W0, W4). One register compare in the entry
   block (`if (f() != 1) return;`) pins it at entry for the whole function (c09 W1; 0x19CD10).
5. Register choice: scratch EAX, then EDX, then ECX among free ones (c01); a return value pulls its
   constant into EAX even when every caller ignores it (c04; 0x1B5A80). Signature: constant in EAX at
   `ret` with no use there -> the function returns it (bool/int).
6. A zero register whose only uses are `mov eax,reg` on an exit is a non-propagated variable, not a CSE
   (0x1B33A0, 0x1B6310; unsolved).

SPLIT CORRECTIONS: none.
MERGE ITEMS FOR HEADER OWNERS:
- include/cg1/raceclock.h: CRaceClock::Init now returns bool (always true). Done; harness/cg1/timer/timer_001.drv.cpp ClockFn typedef updated. Re-checked timer_001, entitymgr, gameobj, render2d_004 and every TU including uilist.h/modec.h: no regressions.
SYMBOLS.CSV: no new addresses.
REGRESSION CHECK: progress.py per TU (timer_001 5/6 (+1), worldstream 19/23 (+1), audio_020 20/23, C_vt_003AC7CC 9/12, vehicleaudio 7/13, filedevice 34/38, plus the raceclock.h includers): no MATCH lost.
