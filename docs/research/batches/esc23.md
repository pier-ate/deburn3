esc23 - block layout and lazy register saves (VC7.1 /O2 /GL)

va        | size | status        | attempts | note
0x1785C0  |      | MATCH         | 7  | ai_016 RoadLaneCheck: `if (slot==0xFF) goto none; if (!ClearAhead) goto none; return Lanes; none: return 4;` (two `return 4` get shrink-wrapped apart, `||` puts it last)
0x28310   |      | MATCH         | 9  | gamemodes_009 V52: inlined IsSessionHost() (if/return form) + `V62() >= g_race.current->GetLapCount()` in one expression
0x288A0   |      | MATCH         | 12 | gamemodes_011 V52: IsSessionHost() && state range
0x2BEE0   |      | MATCH         | 5  | gamemodes_013 V52: end with `if (g_752D33) return true; return false;` (not `return g != 0`); annotation symbol fixed to ?V52@C_vt_003A98A0@@ (tryfn could not find "C_vt_003A98A0::V52")
0x1CE920  |      | MATCH         | 4  | audiostream Close: `if (decoder) goto closing; if (file && busy) goto closing; release..; closing:`
0xD6070   |      | MATCH         | 5  | C_vt_003AB598 Slot0: phase>4 tests as the then-arm; plus driver fix: SlideBars stand-in now reads `this` in ECX (shift-count trick)
0x2A440   |      | NONMATCHING   | 3  | layout now matches (IsSessionHost); left: game widens the clock `movzx ecx,ax; push ecx` before Reply -> Reply's stamp param is probably int/unsigned (merge item below)
0xFCC90   |      | NONMATCHING   | 9  | layout now matches (two single-condition `return true`); left: result in AL (`sbb al,al; inc al`) and a dead `test dl,dl` on b
0x9F7D0   |      | NONMATCHING   | 3  | else-if with duplicated Play: 18 lines; `if (m_10||m_1C){if(m_10)..else..}` worse (|| rule). Reverted to the original source.
0x6E370   |      | NONMATCHING   | 3  | case-3-first + goto, || fall-through, if/else: 26-29 lines (memory compares of g_xnetLink.m_18 not reproduced); unchanged
0x1C6850  |      | NONMATCHING   | 3  | goto/early/if-else: 32-35 lines (heap/list registers suggest inline Pop/PushFront helpers); unchanged
0x7DEE0   |      | NONMATCHING   | 0 (research) | lazy-save item: see 'Lazy saves'; toy l04 always shrink-wraps
0xB15A0   |      | NONMATCHING   | 0 (research) | lazy-save item: toy l06 always pops right after the last use (also /O1, /Os)
0xAB750   |      | NONMATCHING   | 0 (research) | reverse case (game shrink-wraps EBP after the switch)
0x7AB90, 0x1C9C80, 0x1B4CF0, 0x8B370, 0xAC760, 0x14FC30 | | not-attempted | 0 | budget; check them against the new rules first

Counts: 6 matched / 11 attempted (+3 lazy-save researched) / 21 assigned (incl. twin 0x28310).
Per-TU (before -> after): ai_016 24->25, gamemodes_009 10->11, gamemodes_011 5->6, gamemodes_013 60->61,
audiostream 19->20, C_vt_003AB598 1->2, netsession 9->9, C_vt_003ABF34 21->21 (restored). No match lost.
No include/ or shared harness header edited (only harness/frontend/widgets/C_vt_003AB598.drv.cpp), so integrate.py not run.

New rules (ltcg-matching.md 'Block layout (esc23)' and 'Lazy saves (esc23, open)'; 5 lines in RULES.md 'Branches'):
1. Source order, then-arm falls through after its test, except `if (A || B) S1 else S2` / `if (A||B) return K; rest`:
   S1 goes LAST (l05 C4/R3/G3, l01 L1). Single conditions and && keep S1 after the last test (l05 C1/C2/C5/R1/R2).
2. Identical exit blocks merge at the last copy; `if (A) goto f; if (B) goto f;` puts f right after the B test
   (l02 L4/L5, l05 G4). Separate `return K;` copies can be split by shrink-wrapping -> use one goto label (0x1785C0).
3. Else-arm after the join that jumps back into it = an inlined bool helper with several returns (jump threading):
   IsSessionHost (0x28310, 0x288A0, 0x2A440). `return a == b;` in the helper gives sete instead.
4. `if (b) return true; return false;` vs `return b != 0;` changes both the setcc form and where other `return true`
   copies merge (0x2BEE0).
5. A named local live across a later call changes which dying register the next load reuses (0x28310 m_state
   ESI -> EAX when GetLapCount is called inside the compare).
6. Lazy saves: VC7.1 shrink-wraps push/pop per register in every toy case (l04, l06, /O1 and /Os too); the game's
   entry-push / pop-at-every-exit (0x7DEE0, 0xB15A0) and our entry-push of EBP (0xAB750) are unexplained.

Experiments: research/phase4/layout/l01_ret.cpp l02_ret_saved.cpp l03_ifelse.cpp l04_shrink.cpp l05_compound.cpp l06_pop.cpp
(run with research/phase4/conventions/run.py <file> -s "?<fn>@" --dis). Variant files: build/agent_esc23/v*.txt.

Split corrections: none.

Merge items for header owners:
- IsSessionHost() is now a static __forceinline in gamemodes_009, gamemodes_011 and gamemodes_013 (identical bodies).
  It was probably a header inline next to LobbyIface()/g_5A375A (include/gamemodes/modec.h); move it there once the
  three TUs are re-checked (plain `inline` should be enough: one use per function). Also worth trying in 0x2A180
  (same Reply/Update decision; its annotation lists the same layout symptom).
- CNetMsgPairTable::Reply (include/cg1/netclock.h, defined in src/cg1/online/C_vt_003AC6F8.cpp, copy in
  harness/gamemodes/gamemodes_013.drv.cpp): the stamp parameter is probably `int`/`unsigned` in the game (both
  callers 0x2A1E1 and 0x2A4AD widen with movzx before the push; Reply stores only the low word). Not changed: a batch
  agent owns C_vt_003AC6F8. Expected to fix 0x2A440 (and the movzx part of 0x2A180).

Proposed config/symbols.csv rows: none (no new addresses).
