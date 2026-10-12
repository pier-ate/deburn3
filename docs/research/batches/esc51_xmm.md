esc51_xmm report: XMM register numbering cluster (2026-10-12)

TU counts before -> after (python tools/progress.py <tu>):
  vehicle_001     8/19 -> 8/19
  C_vt_003B1188  14/28 -> 14/28
  audioengine    56/80 -> 56/80 (edit reverted)
  (also recorded, untouched: C_vt_003AB500 25/61, C_vt_003AB568 2/5, math_001 13/27, C_vt_003AB32C 1/7,
   ai_002 0/1, C_vt_003AD188 42/50)
No match lost, no new match.

va | size | status | attempts | note
0x1049A0 | 0xEC | NONMATCHING | 3 | XMM part now = game: `m_155C = 0.0f` written before the FLT_MAX stores (zero=XMM0, FLT_MAX=XMM1, -1 reloaded into XMM1), store order still the game's. Left: int zero EDX/index ECX in the game vs ECX/EAX ours (true-first tried, no change). Note updated.
0x122500 | | NONMATCHING | 5 | +0xCA0 records as a 2-trip loop (stores in the game's order) and +0x1164 zero store after them (zero XMM0 live, 60000/5000 = XMM2/XMM3, 0.2 = XMM1 as in the game). Left: 0.2 loaded before the +0xC30 store, +0x1164 position, +0x1352 after the byte stores. Diff lines 22 -> 17. Note updated.
0x104890 | 0x109 | NONMATCHING | ~22 (lab + variants + 7-min permuter) | multi-block zero-vs-field tie; reproduces in an isolated lab. Root-cause lead: one extra value live across the nested branches (`float c0 = s->m_a;` at the m_on arm head) flips the head and the ease-out arm to the game's registers; the ease-in arm then differs (game loads m_a late). The game's extra interference is not identified. Note updated with everything tried.
0x1CC2C0 | | NONMATCHING (reverted) | 11 | zero first (any zero field) gives the game's XMMs but the scheduler emits that store right after the 1.0 store (7 diff lines vs 4); reverted to the original source.
0xCB040 | | not-attempted | 0 | looked at only: straight-line block, game X=1,1.0=2,0.5=3,Y=4 vs ours X=1,Y=2,1.0=3,0.5=4; a minimal lab (lab8) does not reproduce the pressure (needs the SetImage argument pushes).
0xE4270 | | not-attempted | 0 | registers already equal; only the xorps/0.5-load order differs (scheduling, not allocation).

Rules found
1. One basic block (incl. unrolled loops): XMM numbers follow the source order of each value's FIRST USE, each taking
   the lowest register free at that point; the scheduler afterwards hoists constant loads and reorders independent
   stores, so the emitted load order is not the allocation order. Evidence: lab4/lab5 Lab_14 vs Lab_1, 0x1049A0.
   A value in a higher XMM than ours = another value still live at its first use (0x122500).
   Caveat: moving a first use can move that store too (0x1CC2C0); then look for an esc48-style loop grouping.
2. Multi-block: numbering follows the interference graph (degree), not operand/statement/declaration order, literal
   kind, use count, flags, or aliasing. One extra value live across the branches gave 0x104890's zero XMM0 (c0_only).
   Non-levers listed in ltcg-matching.md "esc51_xmm".
Written: docs/research/ltcg-matching.md section "esc51_xmm"; docs/RULES.md line "(esc51_xmm)".

Files changed
  src/vehicle/vehicle_001.cpp (0x1049A0 body order + note; 0x104890 note)
  src/traffic/C_vt_003B1188.cpp (0x122500 loop form + note)
  src/cg1/audio/audioengine.cpp (edited and reverted to the original text)
  docs/research/ltcg-matching.md, docs/RULES.md
  research/esc51_xmm/lab1.cpp .. lab8.cpp (new labs)
Scratch: build/agent_esc51_xmm/ (variants files, ours.py column extractor, permuter output perm/).

Split corrections: none.
Merge items for header owners: none.
Proposed symbols.csv rows: none.

Further candidates (same cause per their notes; zero gets a lower XMM in the game):
  0x105150 (vehicle_001: -1.0 XMM3 / zero XMM2 in the game, ours reversed; multi-block: apply rule 2, look for a
    value kept live across the steer clamp / branches)
  0x04EF50 (hud/C_vt_003AB32C: t/zero XMM2/XMM1), 0x1CC910 (audioengine entry zero/one), 0x169490 (ai_002),
  0x1B0500 (math_001 to/from), 0x0CB040 (straight-line, rule 1 with pressure from argument pushes),
  0x1CC3E0 and 0x16C4B0 (zero HIGHER in the game: the reverse case).
  Not touched (another agent's file): src/frontend/widgets/C_vt_003AB4D0.cpp members.
