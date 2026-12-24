m9s (Opus): AI, audio, world, traffic, game modes, race, assets
STATUS: in progress

va | before -> after | builds | note
0x2B690 | 18 -> MATCH, src | 32 | m8s's form (7), vtable read into a local in front of the store, equal arms on the snapshot count in state 6
0x169540 | 39 -> MATCH, src | 22 | end time stored in both arms, start read back through volatile in one of them
0x1A4710 | NONMATCHING 5 (scratch 1) | 14 | 15 forms of the [k + ids] row, all 1 or worse
0x175190 | NONMATCHING 17 (scratch 8) | 16 | two copies of the id / next step do not merge (74-76)
0x13FA60 | NONMATCHING 2 | 28 | z local 2 (another row), equal-arm stores 24-49
0x149B30 | NONMATCHING 6 | 0 | m8s's forms re-read only
0x26C20 | NONMATCHING 7 | 18 | 7-9
0x145F60 | NONMATCHING 2 | 8 | 2 or worse
0x149DB0 | NONMATCHING 6 | 18 | 6-87
0x176290 | 91 -> MATCH, src | ~95 (OVER 60; fell steadily 16 -> 13 -> 2 -> 0) | m5s's five equal arms + ushort dnode; HopAlongLink reads slot before next (plain C++); early dead assignment of slot1
0x13FE10 | 39 -> 37, src | 36 | voice fields cleared in the game's order
0x1A7910 | NONMATCHING 39 | 22 | 39-184
0x25CC0 | NONMATCHING 18 | 15 | puns of the kind (unsigned, pointer, enum, bit-field), all 18
0x178E10 | NONMATCHING 44; scratch 39 | 14 | volatile read of m_racer at the two late calls 39
0x175B10 | NONMATCHING 42 | 38 | node read forms of the two first walks 49-194
0x1A13F0 | 5 -> MATCH, src, also in the link | 61 | springs length/force/damping/height with a LITERAL 5000.0f; node clear walks m_110, m_30 reached from it (plain C++)
0x176AF0 | NONMATCHING 68; scratch 24 | ~114 (OVER 60) | m7s's 44 + BLOCK_BORDER at the head of the `chosen = m_216` arm + arms on the half-way track pointer
0x1A20F0 | NONMATCHING 34 | 32 | entity pointer / arm forms 120-291
0x16EC70 | NONMATCHING 34 | 13 | arms on cover / e / racer 34-267
0x178630 | NONMATCHING 14 | 13 | arms on seg / track / index 14-118
0x2A720 | NONMATCHING 21 | 11 | count and id read orders through a shared search helper 76-79
0x156AB0 | NONMATCHING 45 | 26 | copies, arms, borders on the four row sums 45-337; every "old row first" form is 109
0x16C4B0 | NONMATCHING 52 | 12 | reciprocal and last-scan forms 52-236
0x16AAC0, 0x19D400, 0x146530, 0x107950, 0x125E20, 0x171E30, 0x13DE10, 0x1A3470 | not built | 0 | rows read only
0x19F560, 0x16D420 | not attempted | 0 |

RELINK m9s_a (1 of 2, against build/ltcgfull_i17, five changed TUs): 0 lost; gained 0x2B690 0x169540 0x176290 0x1A13F0 0x1A6A30.
0x17DBE0 keeps 0 rows with the literal in 0x1A13F0: f39d's warning does not hold any more.

RULES
R0 `[a+b]` / `[b+a]` in a loop over a record's byte array: walk a pointer over that array itself and reach the other fields from it by offset
   (0x1A13F0 1 -> 0; 25 other forms of the index, the node pointer and the outer loop left it at 1).
R0b "This form is better but breaks X in the link" notes go stale: relink again before believing them (0x1A13F0 / 0x17DBE0).
R1 Stores of spilled locals in the right order but the reloads behind a call reversed (or the other way round): give the local that must be numbered
   first a dead assignment in front (`unsigned char slot1 = 0; slot0 = ..; slot1 = ..;`). A bare declaration does nothing (0x176290 2 -> 0).
R2 Two fields read from one record in an inlined helper: try BOTH orders again at the end; it also decides [a+b] / [b+a] and whether the row
   address gets its own register (0x176290 13 -> 2; the old notes blamed the address form).
R3 A value the game stores after `mov edx,[obj]; mov ecx,obj` of a virtual call: read the vtable into a local in front of the store (0x2B690).
R4 `movss x1,[m]; addss x1,x0` in one copy of a helper and `addss x0,[m]` in the others: write that copy out with the store in BOTH arms and the
   memory operand read through volatile (0x169540 39 -> 0; volatile with one shared store 144).
