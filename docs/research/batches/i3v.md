i3v (Opus): large vehicle and world functions (the pass after i2v). STATUS: complete
0 matched, 5 improved, 6 tried, 15 assigned (0x116E30 only re-checked, 8 not attempted); 0 MATCH lost in the four changed TUs (tuscore --cmp).

va | size | status | attempts | note (harness before -> after)
0x11D460 | 1291 insns | NONMATCHING | ~3,500 | 1040 -> 674. Rewritten from the game's code; in place and shared vectors, one `fl` for
         every force, dT reduced in place. Left: zero register XMM5 / XMM6, slon in XMM3 to its store, two unread stores,
         a dead comiss, frame 0x2E4 / 0x2F4.
0x123FD0 | 938 insns  | NONMATCHING | ~290 | 407 -> 372. Last loop's matrix through row pointers, m_17c clamped in place, `ca` in two steps.
         Left: two extra low scalar slots, the record pointer set up before the loop test, sumN's product in lp's slot.
0x18F060 | 723 insns  | NONMATCHING | ~430 | 458 -> 428. Half the bar height reuses window.x, the screen y through a named value, bound on the
         left of the early outs, one line height, tri declared first. Left: frame 0x194 / 0x1B4, window copies before the size conversion.
0x112E70 | 409 insns  | NONMATCHING | ~400 | 158 -> 138. `mb` read before pb.y, depth stored after speed, order qa qb pa pb. Left: slotB / pair in EDI / ESI.
0x10DD20 | 517 insns  | NONMATCHING | ~400 | 144 -> 140, frame 0xC8 as in the game. Left: slots {la} and {lb, v, q} exchanged, the record's address.
0x11C7C0 | -          | NONMATCHING | ~600 | 687 unchanged: the climb (scored without the slot mask) reached 693 only. Nothing landed. Leads: v reused
         for TransformDirection's result, inv * g formed twice, the brake product not above the branch.
0x116E30 | 0x27E      | NONMATCHING | 0 new | 60 in the harness, 0 in ltcgfull_h20 (checked again); esc675, h5v, h10v and h16v already swept
         link orders, stand-ins, single objects and escapes: not repeated. The faulty stand-in was NOT found.
0x1C340  | - | not-attempted | 0 | 289; read only (about 1,100 climbed forms in h8p, h16c, h18c, i1c)
0x19F560 0x1A4710 0x115130 0x18A170 | - | not-attempted | 0 | diffs read only. Masked ("soft") counts: 319, 142, 571, about 20
0x11AEF0 0x126520 0x1121F0 | - | not-attempted | 0 | not looked at beyond the baseline

LEADS for the untried ones
- 0x1A4710 (396): the game copies the eye and up vectors in the other order at entry (`view` in EDX at once), DrawModelAtLod's lod is loaded
  in a different place, the 0x373E4 store is in two arms (0x1A522B / 0x1A5233), the near list stores car, dist2, model in another order.
- 0x18A170 (87): real differences only at 0x18AABA-0x18AB19 (XMM1 / XMM2); the rest are slots.
- 0x123FD0: `bool doImp` takes the climb's hard count 176 -> 139 but the game stores an int, so one 4-byte value too many is elsewhere.

RULES (candidates)
1. Climb on the diff with stack offsets and addresses masked, plus a quarter of the plain score. On a function with hundreds of slot rows
   the plain score hides each code fix behind slot moves. 0x11D460 stood at 1040 for several passes: 674 with this measure. The final
   decision is still the plain score.
2. Scoring took 4.6 of 5.2 seconds per build in the climber; scoring only the target gives 3-4 builds a second.
3. A TU cut down to the needed functions must reproduce the full score first (0x10DD20: 386 / 211 cut against 144): inlining changes.
4. Results the game reduces in place, and one vector at function scope used for every force, save slots and code (0x11D460).
5. Close the block of an address-taken vector at its last use (0x10DD20: frame 0xD8 -> 0xC8). h16v had found the opposite for the score.
6. A matrix filled through `float *e` gets its stores delayed; through one CVec4 pointer per row they keep the source order (0x123FD0).
7. Run argroles after a climb: the climber had exchanged Dot's two arguments at 0x11E1E9 (score-neutral on its measure); put back, 676 -> 674.

BEHAVIOUR
- 0x11D460: T = T0 + (dT + up * target); the draft added T0 + dT first. Rounding only.
- No other change of behaviour intended; the exit tests of the powerslide are now `>=` / `<=` instead of negated compares (NaN only).

MERGE ITEMS: none. No shared header, no harness file changed. No unsafe form added.

FILES CHANGED
src/vehicle/playercarrumble.cpp (0x11D460, 0x123FD0), src/vehicle/crashprops.cpp (0x10DD20), src/vehicle/vehicle_012.cpp (0x18F060),
src/vehicle/surfaces.cpp (0x112E70)

CHECKS
progress --force and tuscore --cmp on the four TUs: 0 lost. switchcheck, constset, argroles: no rows on the five functions
(argroles on 0x18F060 included). websubst_check: 0 bad. annbind: no output.
LINK: one relink against ltcgfull_h20 (four objects replaced): 0 gained, lost only 0xCF0D0 and 0xFF650 (the two to ignore).
In the link: 0x11D460 1044 -> 678, 0x123FD0 377 -> 342, 0x10DD20 144 -> 140, 0x18F060 519 -> 430, 0x112E70 158 -> 138.

SCRATCH: build/agent_i3v (hc.py climber with the masked measure, best.py side by side view, pts.py single / pair variants, d1 / e1 / f1 / b3 specs).
Proposed symbols rows: none.
