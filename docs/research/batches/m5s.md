m5s (Opus): AI, audio, world, traffic, game modes, small folders
STATUS: complete, see CHECKS for what ran

Result: 0 new MATCH. Two scores fall in src: 0x176290 100 -> 91, 0x13DE10 66 -> 56. "scratch" = reached in a scratch build, not in src.

va | status | builds | note
0x13FE10 | NONMATCHING 39 | 38 | 65-144 for every element / pointer / statement order, 326-380 without the array. The popup gain's early AssignRef (39) is the only place that keeps 0.2 in XMM2; the game sinks that store behind the pushes
0x16D420 | NONMATCHING 449 | 22 | link 547. cr exposed + a block border before one of the four dot products 451-484, before all four 472 / 473; flags call per arm 536-790; map re-read per channel in SweepFill 665
0x16AAC0 | NONMATCHING 1 | 41 | the corner total's `ja` joins whichever side tail has the plain `return` form last (S3, else S2, else S1), never the non-corner total's tail: 1 / 18 / 58-177
0x171E30 | NONMATCHING 60 | 59 | lead L1
0x13DE10 | NONMATCHING 56 (was 66), src | 35 | SidePitch's row byte through a short
0x176AF0 | NONMATCHING 74, scratch 61 | 60 | equal arms on both word operands of SegIsBefore
0x16C4B0 | NONMATCHING 52 | 34 | equal arms 56, loop shapes 52-177, clamp arguments 174, inverse 52-60
0x1F450 | NONMATCHING 51 | 34 | only case 2's loop counter (stack in the game, EBP in ours); a register choice, not a merge of the case bodies as the old note said
0x176290 | NONMATCHING 91 (was 100), src; scratch 16 | 60 | the 16 form (equal arms on five arguments / rows, unsigned short dnode, position passed directly) is in the note above the function
0x1A3470 | NONMATCHING 52 | 52 | lead L2
0x23DE0 | NONMATCHING 42 | 21 | equal arms on snapA 41, snapB 47, both 59
0x1A4710 | NONMATCHING 5, scratch 1 | 28 | with m3s's volatile reads (1): 28 block changes elsewhere, the [k + ids] row never turns
0x16EC70 | NONMATCHING 34 | 0 | rows read only; not built by this batch
0x146530 | not attempted | 0 | 64, link 113
0x175B10 | NONMATCHING 42 | 9 | equal arms and orders at the first compare and the last store 42-108
0x1A20F0 | NONMATCHING 34 | 14 | entity / physics pointer arms 34-156
0x2C640 | NONMATCHING 4 | 11 (+1 that did not build) | copies, references and scopes of len and dir: the two slots never exchange
0x149DB0 | NONMATCHING 6 | 9 | block borders 20-81
0x178630 | NONMATCHING 14 | 12 | 14-110
0x107950 | NONMATCHING 65 | 8 | 65-97; nothing drops the zero kept in a register
0x156AB0 | NONMATCHING 45 | 12 | 45-175
0x26C20 | NONMATCHING 7 | 11 | 7-29
0x25CC0 | NONMATCHING 18 | 8 | 18-23
0x2A720 | NONMATCHING 21 | 10 | slot count and id read first 69-76, border 24
0x2B690 | NONMATCHING 18 | 8 | volatile store / read and equal arms all 18
0x166C90 | NONMATCHING 10 | 9 | all 10; FlowCopy must stay (without it seven MATCHes of the TU are lost)
0x167150 | NONMATCHING 27, scratch 23 | 15 at least | equal arms on the timer's address
0x122500 | NONMATCHING 11 | 7 | borders 30-44
0x122830 | NONMATCHING 12, scratch 6 | 58 | lead L3
0x125E20 | not built | 0 | 141, rows read only

LEADS
L1 0x171E30: `CVec4 h = own->m_vel;` first, then `fwd.v = own->m_matrix->row[2].v` with the volatile re-read `own`, plain `vel` line kept: 154, but the game's structure; left are racer / car (ECX / EAX, game EAX / ECX), one scratch step, the zero in XMM5 for XMM4. Testing `r->m_car` before `c = r->m_car` (139) puts the mode in the game's register.
L2 0x1A3470: no CONV_EXPOSE(path), `while (end = hi, T <= hi)`, `if (stop <= end) end = stop;` (77): path EBX, node EDI, entry as in the game; frame 4 too big because `end = hi` sits before the latch compare.
L3 0x122830: one store left. `lea edi` belongs between two spill stores; two forms put it after both or before both (6 each). Needs BLOCK_BORDER for the first fault.

RULE CANDIDATES
R1 Equal arms on the `&member` argument between two other pushes fix the EAX/ECX/EDX order of that call only; gains of separate calls add up (0x176290: 100 -> 61 with the four sites). One function; equal arms on call arguments did nothing or worse in 0x23DE0 and 0x166C90, and on other values in 0x175B10, 0x1A20F0, 0x25CC0, 0x2B690.
R2 An `unsigned short` local that scores worse alone can be the right one after the scratch registers are fixed (0x176290: 110 alone, 61 -> 24 on top of the arms). Confirms rule 32.
R3 A by-value result whose address is the argument: pass `&(const T &)Call()` when the game pushes the returned pointer (0x176290: 100 -> 91 alone, 24 -> 18 on top). Plain C++, the temporary lives to the end of the statement.
R4 Equal arms on both word operands of an inlined subtraction give the load before the zero extension (0x176AF0).
R5 A signed char index passed through a short local gives the second widening (0x13DE10 66 -> 56; `movsx ax`, the game has `mov al`).
R6 BLOCK_BORDER (rule 70): it repaired one moved load (0x122830 12 -> 6, only with the zero written out in front of it); in 0x149DB0, 0x122500, 0x156AB0, 0x16D420, 0x178630, 0x2A720, 0x26C20 it scored worse, in 0x1A4710 and 0x107950 mostly no change. Nothing reached 0 with it, so it is not in src.

FILES CHANGED
Code: src/ai/ai_016.cpp (UpdateCurrentSegment), src/audio/vehicleaudio.cpp (SidePitch).
Notes only: src/ai/ai_014.cpp, src/traffic/C_vt_003B1188.cpp, src/world/trafficmodels.cpp, src/audio/audio_014.cpp, src/profile/profile_002.cpp, src/race/race_003.cpp, src/gamemodes/gamemodes_003.cpp.
No harness or include change. No unsafe, volatile or equal-arm form added.

BEHAVIOUR: none intended. Both edits compute the same values.
SPLIT CORRECTIONS: none. MERGE ITEMS: none. SYMBOLS: none.
PROCESS: one `sed -i` on a scratch script of mine was refused by shell_guard; it changed nothing and was redone with Edit.

CHECKS
progress.py --force on the nine changed TUs: all build. cmpall (1708 functions): 0 lost. Its three gains are not from this batch:
  0x1792F0 (m5v's edit), 0x136610 (m2p's FindBankSound order, my base file was older), 0x1C8F70 (m6c).
annbind 0 rows. argroles, fieldcheck, constset: 0 rows on 0x176290 and 0x13DE10. switchcheck not run (no switch touched).
branchmap --slack 0: 0x13DE10 0 rows, 0x176290 1 row, not a wrong branch: the jmp at 0x176516 joins the same last FindClosest call as in
  the game, two pushes later (0x17652C for 0x176524).
relink.py on build/ltcgfull_i15, 2 runs: with ai_016 + vehicleaudio 4031 -> 4031 (gained 0x1792F0, m5v's), with vehicleaudio alone
  4031 -> 4030. Both lose 0x458C0, and so do the relink logs of m4v, m4x, m5c, m5v, m5x and m6c, which replaced other files, so it comes with the
  relink and not with these edits. I did not run a null relink to prove that. It is not on the list of functions that flip without cause.
NOT DONE: 0x146530 and 0x16EC70 got no build; 0x125E20 only had its rows read.
