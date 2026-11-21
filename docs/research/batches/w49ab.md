w49ab report (Opus escalation, structural repair, 6 functions, 0 lost in all four TUs)

va       | size | status      | attempts | note
0x182CB0 | 0x487| NONMATCHING | 9        | 228 -> 193: named nq for the asm operator- result (insns 277 -> 269), inner block for constants (frame 0x144 = game)
0x181130 | 0x4DF| NONMATCHING | 3        | 226 unchanged: named light*1.75f passed twice = game's 292 insns but frame 0xf4 (243); top-level 293; mixed 227
0x18AB50 | 0xEE | NONMATCHING | 1        | 213 unchanged: inner blocks for B/D hi/lo pairs no effect (function scope already shares by live range)
0x58AD0  | 0x495| NONMATCHING | 1        | 233 unchanged: colB/colA declaration order no effect; frame 0x68 vs 0x58
0x50A70  | 0x4F0| NONMATCHING | 2        | 217 unchanged: last `s_promptPos - CVec2(0,0)` folded by ours, kept per-axis through memory by the game (13 missing insns)
0x3AAD0  | 0x582| NONMATCHING | 0        | 222: not edited (f21a covers 55 variants)

Matched/attempted/assigned: 0 matched, 6 attempted, 6 assigned; 1 improved (0x182CB0).

New matching rules
- (w49ab) The asm CVec4::operator- result assigned to a member is copied out by four integer moves (8 extra insns);
  `CVec4 nq = -quarter; m.base.v = nq.v; m.scale.v = sub(quarter.v, nq.v)` reads r back as movaps like the game
  (0x182CB0 228 -> 200, insns 277 -> 269). Range-setup constants and temporaries in one inner block let later
  locals reuse their slots (200 -> 193, frame 0x154 -> 0x144). A block around one constant with an assigned
  product is worse (248).

Split corrections: none.
Merge items: none (all edits in src/physics/corona.cpp and FUNCTION notes of the four named files).
Proposed symbols.csv rows: none.
