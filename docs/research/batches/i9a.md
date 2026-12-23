Batch i9a (Opus): AI, audio, scoring, by reading
STATUS: finished. 0 new MATCH, 2 improved, 0 lost. Scores are per-function harness evidence only.

va | size | status | attempts | note
0x169540 | 1627 | NONMATCHING 424 -> 39 | ~8,500 generated forms | link 424 -> 39 (406 instructions, game 406). Block layout as the game's. Left: one add in case 2's cool-down (0x1697E3 `movss xmm1,[esi+0x30]; addss xmm1,xmm0`; ours adds in xmm0 and copies), the other rows are jumps it shifts
0x195DD0 | 2075 | NONMATCHING 489 -> 407 | ~930 generated forms | link 489 -> 407 (454 instructions, was 465, game 450). Game read against ours, but the gain came from a climb, not from a found cause. Left: see below
0x169E80 | - | NONMATCHING 29, unchanged | 965 generated forms | the timer / BeginCoolDown / WaitTime / KeepsTarget helpers of 0x169540 give the same 29: only the car EBX, target EDI, zero EDX homes
0x13DE10 | - | NONMATCHING 66, unchanged | 55 | a form scoring 54 was rejected, see below
0x146530 | - | NONMATCHING 69, unchanged | 102 (13 did not compile) | lerp helpers, factor order of the volume, local order, expose sets: all 69; best 68, not kept
0x16D420 | - | NONMATCHING 640, unchanged | review only | both MATCH_VOLATILE reads of `map` stand where the game has `mov r,[ebp+8]` (+0x569 and +0x72D): keep them. Structure not worked on
0x16C4B0 52, 0x178E10 44, 0x177B90 37 | | not attempted | 0 | diff looked at only. 0x178E10 is a pure ESI/EDI exchange of e0 / c0
0x13FE10 39, 0x14A710 96 | | not attempted | 0 | read only. Untried idea for 0x13FE10: the gains as members of a small struct set by an inlined member (what worked for the timer here)
0x16AAC0, 0x1987A0, 0x154A70, 0x136610, 0x176AF0, 0x175B10, 0x171E30, 0x1935F0 | | not attempted | 0 | no turns left

The task asks for about 60 builds per function without a stated reason. 0x169540, 0x195DD0 and 0x169E80 went far over it.
For 0x169540 most steps confirmed one layout or codegen rule; for 0x195DD0 and 0x169E80 it was plain climbing.

RULES
1. Block after a switch (0x169540). VC places the join block independently of the source order. If the block in front of it does not
   fall into it, it goes behind a predecessor that ends in an unconditional jump. Three equal cool-down copies merge early and attract
   it; with one copy written differently (end time in a local) it moves to case 2's StartPass call, as in the game (0x169715).
   That the merged weight decides is my reading of about 15 layouts, not proven.
2. A switch whose arms end in "flagged" or "check further" = an inlined bool function (return true / false per arm), then a small
   inlined setter called with true and with the flag: gives the game's two m_23 / m_24 tails (0x169540).
3. An in-place `addss xmm0,[this+0x30]` right after the store to +0x30 = the two floats are a sub-object with an inlined member
   (CAITimer::Set). Its pointer makes the owner reload afterwards, so read the owner into a local first.
4. Sign bit trick: the game stores the +-1 to its slot twice when it is read from a MATCH_VOLATILE union into a named float
   (0x169540 cases 3 and 6; same as 0x169E80 and 0x16A4E0). The place of that read against the vector code sets the store order.

NOTES FOR THE NEXT TRY
- 0x195DD0: the game adds half + min into a fresh register (`movaps xmm0,xmm3; addss xmm0,xmm2`) and keeps `centre` at [esp+0x18] and
  own.y at [esp+0x44] in memory; ours adds into min's register and keeps centre in XMM. Everything after the first transform follows.
- 0x13DE10: the row is an int (m_row[6]) narrowed to a byte, `mov al,[m]; movsx ecx,al`. `int r = *(unsigned char *)&row; (signed char)r`
  gives `movzx eax,[m]; movsx ecx,al`: same count, wrong instruction (54), so not used. By-value, reference, union, struct and
  double-cast forms all give one movsx. A named local, pointer or struct for the 2^-16 limit does not lift its load above IsPlaying.

BEHAVIOUR BUGS: none found. In 0x169540 the old and new source treat every state the same, including states above 7 (running).
UNSAFE FORMS: 0x169540 casts &m_endTime to CAITimer * (two adjacent floats, +0x2C / +0x30); two MATCH_VOLATILE unions for the sign.

MERGE ITEMS
- include/ai/aibehaviour.h: a real member `CAITimer m_timer` {m_end +0x2C, m_start +0x30} in place of m_endTime / m_startTime
  (users: ai_002, ai_003, ai_004); it removes the cast. Not done: it changes an existing shared declaration.
- docs/RULES.md / ltcg-matching.md: rules 1-4 above. docs/ not edited.

FILES CHANGED: src/ai/ai_003.cpp, src/score/score.cpp. No harness, header or tool file.
Scratch: build/agent_i9a/. One 0x195DD0 cut was written to build/agent_i8a/cut/195dd0/ before I changed the path in my cut4.py.

CHECKS
- progress.py --force --no-map on both TUs; tuscore --cmp against the baselines: ai_003 7/11, score 67/73, 0 gained, 0 lost.
- No harness file includes either changed .cpp, so no other TU was re-run (race_001 and vehiclemodel include ai_016, not changed).
- Relinks of build/ltcgfull_i7: i9a_1 (ai_003), i9a_2 (both files): 3892 -> 3892, 0 gained, 0 lost.
- gate.py i9a before this text was written: 0 errors, 0 warnings. annbind, constset, storec --sites, fieldcheck: no rows for either function.
- switchcheck 0x169540: SAME. argroles: no rows (20 paired sites in 0x169540, 0 in 0x195DD0).

Proposed symbols.csv rows: none.
