l2w (Opus): world, traffic, game modes, vehicles, physics
STATUS: complete. 2 new MATCH, 1 improved, 0 lost. Build counts are approximate. "over" = more than the 40-build limit.

va | status | before -> now | builds | note
0x111750 | MATCH | 37 -> 0 | 32 | MarkSlotPair inline once per arm, `obj` local before the test: 7; m_6 store and car load kept in order by two MATCH_VOLATILE accesses: 0
0x18C510 | MATCH | 15 -> 0 | 17 | rule 24 (ternary with equal arms) on the byte argument of the 0x18C940 call
0x115130 | NONMATCHING | 328 -> 209 | 58 (over, still falling) | 234 from 0x111750 alone; no copy of nearCount in the last loop and rv.x in two steps: 209. Left: carIn in EBX from
         entry, 0xF0 in BL, no pad before the last loop, one fmul order, some slot pairs exchanged
0x1A20F0 | NONMATCHING | 49 | 54 (over) | lead: arm 1 with m_69 first and the position read straight from the entity gives arm 1 exactly (score 110); left there: the
         second arm loads the position again where the game hoists one load
0x1B58E0 | NONMATCHING | 47 | 26 | lead: `m_accum += now - (this ? X : X)` with X = m_lastCount.QuadPart: 38, not kept (no MATCH). Left: now / accum registers, m_pending
         read again. Volatile m_pending 78-180
0x167150 | NONMATCHING | 27 | 55 (over) | lead: rule 24 on `flow` at the m_c46 or m_ac4 store: 22, not kept. Free __stdcall Start with 16 parameter orders 27-72
0x112E70 | NONMATCHING | 119 | 28 | slotB / pair exchange ESI / EDI: names 119-266, calls once per arm 165-298, goto forms 125-159
0x11AEF0 | NONMATCHING | 144 | 14 | one counter for both loops 163, zero forms 144-299
0x10FCE0 | NONMATCHING | 89 | 18 | `d2 = *s - *r` 211, with own / temporary difference vectors 229-355; component ctor 104
0x156AB0 | NONMATCHING | 45 | 9 | every form with the old row first in all four sums 109-182
0x1F450 | NONMATCHING | 51 | 24 | one counter for any set of the cases: same code
0x18D790 | NONMATCHING | 27 | 13 | rule 24: 27-87
0x2A720 | NONMATCHING | 21 | 24 | rule 24, FindLocalSlot with a parameter or a count local: 21-172 (the base builds 21; the notes say 7)
0x25CC0 | NONMATCHING | 18 | 10 | rule 24 at the kind reads and the mode: same code
0x11A810 | NONMATCHING | 18 | 17 | 18-65
0x122830 | NONMATCHING | 12 | 14 | def forms for +0x1CC and record-indexed forms 12; others 18-210
0x122500 | NONMATCHING | 11 | 11 | source order with volatile stores 28-34
0x21790 | NONMATCHING | 11 | 12 | rule 24 / rule 2 at the two &g_dvdDevice stores: 11-32
0x26C20 | NONMATCHING | 7 | 12 | rule 24: 7-29
0x1A6A30 | NONMATCHING | 6 | 17 | 6-173
0x1A2B20 | NONMATCHING | 6 | 16 | `mov esi, table` / `mov ecx, ebx` order at the first AddCrashedCar call: helpers, locals, ternaries 6; 46-311 others
0x2C640 | NONMATCHING | 4 | 26 | helper with another temp name, operand order, len copies: 4-95 (12 changed the last arm, 12 a named scale helper)
0x18CBC0 | NONMATCHING | 2 | 14 | byte count forms: 2 or 204-367

Read (diff or source), no builds: 0x1C8F70 8, 0x1EFE0 10, 0x19D400 26, 0x126520 54, 0x1AE340 89, 0x125E20 141, 0x131F60 181, 0x12D640 211; also
0x1A13F0, 0x1A3470, 0x1B24A0, 0x1C340, 0x1B33A0, 0x12A210, 0x12FEE0.
  0x1AE340: the game has `and esp,-8`; its note records that reaching it through an unknown-alignment call gives 72-98 but costs 0x1AE2A0 its MATCH.
Not looked at: 0x11C7C0 599, 0x11D460 674.

RULES (evidence)
1. Rule 2 (inline helper called once per arm) together with the shared value read before the outer test fixes both callee-saved homes at once (0x111750).
2. A load the game does not hoist above a store means the two may alias, e.g. both globals are members of one object in the original (0x111750:
   entity manager 0x60EA00). Two volatile accesses reproduce it here; 7 without them.
3. Matching a callee can move its caller: 0x115130 328 -> 234 with no edit of its own.
4. A copy of a loop counter before the last loop costs rows; `x = r * k; x -= c;` in two steps places the subtraction (0x115130 234 -> 209).
5. Rule 24 (equal-arm ternary): 1 MATCH (0x18C510) and two unkept leads (0x1B58E0, 0x167150); no gain on 10 other functions.

MATCHING-ONLY FORMS kept, both commented in the source
  0x111750: two MATCH_VOLATILE accesses in MarkSlotPair. 0x18C510: ternary with equal arms.

LINK: build/relink/l2w_a on build/ltcgfull_i12, surfaces.cpp and vehiclemodel.cpp replaced: 3988 -> 3991; gained 0x26A70, 0x111750, 0x18C510; lost 0.
  0x26A70 is in gamemodes_007.cpp, which this batch did not change: no cause established. One relink used.
  PROCESS NOTE: two Link.Exe processes (62968, 90788) were running when this relink started: the check was printed but not waited on. They had ended
  before their command lines could be read, so it is not known whether one was another agent's relink. l2x_a's directory was last written 18:10:19,
  l2w_a's 18:14:12. If a relink that ran around 18:12 looks odd, re-run it.

CHECKS: cmpall against the start of the batch: 2 gained, 0x115130 better, 0 lost (1,384 functions). branchmap --slack 0 on the three functions: 0 rows.
  constset 0 rows, switchcheck SAME, annbind 0 rows. argroles printed no crossed row, but covered only 1 function (12 call sites).
  Behaviour differences found: none.

FILES CHANGED: src/vehicle/surfaces.cpp, src/vehicle/vehiclemodel.cpp
MERGE ITEMS: none. SPLIT CORRECTIONS: none. SYMBOLS: none.
