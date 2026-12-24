m7s (Opus): AI, audio, world, traffic, game modes, profile, race
STATUS: complete

2 new MATCH (0x1A2B20, 0x169E80), 2 lower scores in src (0x176AF0 74 -> 68, 0x1A7910 43 -> 39), 0 lost.
0x23DE0: left alone (solved by m5b, coordinator's message; the coordinator applied the edit).

va | status | builds | note
0x1A2B20 | 6 -> MATCH, src | ~68 (8 over the limit) | one AddCrashedCar behind ||; the m_route store in equal arms, compare of two registers
0x169E80 | 29 -> MATCH, src | ~55 | ClearAttack in both end-time arms + one BLOCK_BORDER
0x176AF0 | NONMATCHING 74 -> 68, src; scratch 44 | ~58 | the result block's source order read off the registers; all its rows equal
0x1A7910 | NONMATCHING 43 -> 39, src | 36 | row 2 read before the axle's stores, splat as the first factor. Trade: rows with registers masked go 2 -> 5
0x19F560 | NONMATCHING 320; scratch 146 | ~60 | one driver variable, its count raised in loop 1, numFlow reused; NOT in src (equal arms; the plain part
         alone is 419). With c raised too every row of both loops but the added test is right. Left: c one more use; 0.0f in XMM3 in the second half
0x176290 | NONMATCHING 91; scratch 13 (was 16) | ~45 (over the 30 for nearest leads) | z ? z : z on HopAlongLink's slot
0x175190 | NONMATCHING 17; scratch 9 (was 11) | ~45 (over the ~25) | ++from in equal arms on `next > 5`; left: loop-head pad, [esi+edx]
0x1C340 | NONMATCHING 189; scratch 213 with 30 non-slot rows | ~56 | level after the id test + volatile any + equal arm on r
0x16EC70 | NONMATCHING 34 (28 known) | 12 | arms on whole statements 45-124
0x149B30 | NONMATCHING 6 | 8 | 6-145
0x1A6A30 | NONMATCHING 6 | 11 | 6-147
0x167150 | NONMATCHING 27 (22 known) | 16 | 22-113
0x13FA60 | NONMATCHING 2 | 14 | 2-55
0x145F60 | NONMATCHING 2 | 10 | 2-188; borders, loop forms, continue: no change
0x178E10 | NONMATCHING 44 | 12 | 44-184
0x1EFE0 | NONMATCHING 10 | 8 | 298-335
0x169540 | NONMATCHING 39 | 14 | 39-397
0x122830, 0x19D400, 0x21790, 0x146530 | not attempted | 0 | rows / notes read only
0x125E20, 0x16D420 | not attempted | 0 | turn budget

RULES
R1 Use count of a register variable raised by one, no instruction: a STATEMENT that stores through it in two equal arms, the condition a
   compare of two values that are in registers anyway (`if ((void *)route == (void *)d) d->m = r; else d->m = r;`, `(int)d > 0`). The
   compare is dropped. A condition on a parameter in memory leaves `cmp [ebp+c],0`; on a value read later it changes that value's class.
   Which statement carries it decides; try each store through the variable (0x1A2B20: 1 of 15 statements).
   Also for a variable in a loop (0x19F560: `(int)drv > 0` puts drv in EBX, 419 -> 158) and for `++x` itself (0x175190: 17 -> 9).
R2 Clearing block written behind both arms of a preceding if (rule 2) raises the ZERO above the pointers; if the first joined store is
   then hoisted above the branch, one BLOCK_BORDER in front of it in one arm (0x169E80).
R3 A run of integer member stores from locals: write the source in the order in which the loads take EAX / ECX / EDX in turn, not in the
   order of the stores (0x176AF0: DX AX ECX EDX AL CL -> b, c, g, h, i, j: every row of the block right).
Evidence: R1 one MATCH and two scratch scores, R2 one MATCH, R3 one block. Leads, not proven in general.

FILES CHANGED (nothing under harness/ or include/)
src/world/trafficmodels.cpp (0x1A2B20; note 0x19F560), src/ai/ai_003.cpp (0x169E80), src/ai/ai_016.cpp (0x176AF0; notes 0x176290, 0x175190),
src/traffic/traffic_003.cpp (0x1A7910), src/ai/ai_014.cpp (note 0x16EC70), src/profile/profile_001.cpp (note 0x1C340)
Results only here, no note in src: 0x149B30, 0x1A6A30, 0x167150, 0x13FA60, 0x145F60, 0x178E10, 0x1EFE0, 0x169540.
Behaviour differences from the game found: none.
Split corrections: none. Merge items: none. symbols.csv rows: none.

CHECKS
progress.py --force on the six TUs: whole tree 4,059 MATCH. cmpall over 1,708 functions against my start: 0 worse; gained 0x169E80 and
0x1A2B20 (mine), 0x23DE0 and 0x1B33A0 (others'). annbind on the six files: no hits. branchmap --slack 0, argroles, constset,
fieldcheck on the changed functions: 0 rows. No switch changed, switchcheck not run.
Relink m7s1 on ltcgfull_i16 (one relink): 4,048 -> 4,050. Gained 0x169E80, 0x1A2B20, and 0x1824C0 (corona.cpp, not replaced by me:
cause unknown, do not count it). Listed as lost: 0x12AD60, a naming artefact: its annotation has the new CgsID signature, the snapshot object
the old name; dllcmp scores it 0 in this link.
Process: one shell command contained a stray heredoc, blocked by the hook, nothing changed.
