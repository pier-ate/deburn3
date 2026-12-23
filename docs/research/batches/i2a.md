i2a (Opus escalation): AI, audio, scoring (the pass after i1a)
==============================================================
STATUS: finished. 1 new harness MATCH, 5 functions improved, 0 lost. No relink run (memory: 1.3 GB free when looked at, 2.5 needed),
so no link effect is known. No behaviour bugs found.

va       | size insns | status (old -> new)          | attempts | note
0x1CE290 | 107 | MATCH (8 -> 0)               | 39       | StreamReadData, cg1/audio/audiostream.cpp: ring and dst locals read before the counter updates, m_readPos before m_available
0x16C4B0 | 805 | NONMATCHING 281 -> 166       | ~370     | ai_014: MinF on both values, free space spelled out at each use, minC reused after the scan
0x177B90 | 420 | NONMATCHING 426 -> 377       | 191      | ai_016: curSeg before the three out stores; `if (cur > 0) cur--; else cur++;`
0x176290 | -   | NONMATCHING 370 -> 331       | 176      | ai_016: hop helper reads next then slot by full path; c.Dot(right)
0x178630 | 134 | NONMATCHING 30 -> 14         | ~17,000  | ai_016, micro harness: byte-offset row at the start, link-1 walk with its own index and link 0's walker
0x13DE10 | -   | NONMATCHING 552 -> 545       | 29 + 511 | vehicleaudio: `level` before `sign`; the genes tried move it 2% only, the loop structure is probably wrong
0x149B30 | 113 | NONMATCHING 49 unchanged     | ~5,600   | see item 1; 6 with a changed callee
0x152400 | 128 | NONMATCHING 23 unchanged     | ~2,300   | layer / this copied to locals at any subset of the uses: 35 at best
0x175190 | 63  | NONMATCHING 17 unchanged     | ~10,000  | micro harness; next/count stay in each other's register
0x171E30 | -   | NONMATCHING 72 unchanged     | 75       | accessor, ternary and predicate forms; no one-__m128-tree difference in its diff
0x1959A0 | 171 | NONMATCHING 25 unchanged     | 30       | extra ScoreTailgateAward parameter 47; wants one more scratch temp before the first tracker close
0x1CC130 | 102 | NONMATCHING 22 unchanged     | 5,239    | BuildLangDir (not assigned; looked at as a call-free near miss)
0x136610 | -   | not attempted (28)           | 0        | diff read only: no one-tree difference, just the first push 1 / ECX-EDX rotation
0x13FB30 | -   | not attempted (16)           | 0        | 0 in snapshot h20, 16 in the harness: looks like a harness context fault, not source
0x13FE10 | 248 | not attempted (72)           | 0        | diff read only
0x1935F0 | 663 | not attempted (96)           | 0        | diff read only: the game stores +0x3C8..+0x3CA as three bytes and holds -1 in EAX, ours merges them
0x1CC910 | 363 | not attempted (17)           | 0        | 360 forms by h2h already; XMM1 / XMM2 tie
0x176AF0, 0x154A70, 0x145F60, 0x1987A0 | not attempted
0x16D420 | not attempted: the coordinator's one-tree lead for it was not looked at
Item 3 (0x14B600, 0x13B480, 0x137F50): not attempted.
Attempt counts are generated forms, most of them from random climbs; they include forms that compile to the same code.

ITEM 1: the ignored by-value parameter (0x149B30)
  FindBankSound was NOT changed. The dead counter (49 -> 6) also comes out when the ignored int is a parameter of StartChannel 0x1CAE30
  or StartVoice 0x1CC910. StartChannel has 2 call sites (0x149C71, 0x1CDB5A) against FindBankSound's 56, so it is the likelier and
  cheaper place. This is an inference from the score: no trace of such an argument was found at a call site, and not every
  FindBankSound caller was scored.
  The last 6 is the order of two entry stores ([esp+0x10] before [esp+0x14]); about 5,600 loop / pointer / case forms never beat it.

MERGE ITEM (header owner): include/cg1/audioengine.h:249
  StartChannel(CPlayerChannel *, const CSoundParams *) -> add `, int n` (ignored). Also change: the definition and the call in
  src/cg1/audio/audioengine.cpp, src/audio/audio_014.cpp (`int n = 0;`, `n++` in case 1, `StartChannel(r->streams[i], &params, n)`),
  harness/audio/audio_014.standins.cpp:170, harness/cg1/audio/audioengine.drv.cpp:356.
  Measured only in a scratch audio_014 build. audioengine.cpp (0x1CAE30 itself and 0x1CDB5A's function) was NOT scored with it:
  score both TUs before keeping it (the game's 0x1CAE30 is `ret 8`, so LTCG has to drop the parameter).

RULES (candidates; each rests on the one function named)
  1. Copy into a buffer followed by counter updates (0x1CE290): read both ends of the next memcpy into locals first, then update the
     counters. With the updates first, the first counter's temp takes EDI and the destination load waits (8, held by ~40 earlier forms).
  2. A minimum used in two separate phases of a function can be one variable (0x16C4B0 minC): it raises the reference count and so
     moves the stack slot.
  Tool: a micro harness for functions with stack arguments, 40 bodies per build, 1-2 s, 3,000-8,000 forms in 2 minutes. Compile the
  body from src/ first and check that it gives the real harness score. build/agent_i2a/mc.py is the engine, m178.py / m1ce.py examples.

CHECKS
  progress.py --force and tuscore --cmp against the baselines from before any edit: ai_014, ai_016, audio/vehicleaudio, audio_014,
  cg1/audio/audiostream: 6 functions changed, 1 of them gained, 0 lost. race_001 and vehiclemodel (their harness files include
  ai_016.cpp): 0 changed against their builds from just before the re-run (not a baseline from the start of the batch).
  switchcheck: one weak ARMS? row on 0x13DE10 (same case groups). constset: no rows for the changed functions.
  argroles on ai_016 (--tu, 227 paired call sites): no CROSS or ADJ rows, 10 low-confidence DIFF rows, none on the changed functions.
  The --va run over the other changed functions paired 0 call sites, so ai_014, vehicleaudio and audiostream are not covered by it.

FILES CHANGED
  src/ai/ai_014.cpp, src/ai/ai_016.cpp, src/audio/vehicleaudio.cpp, src/cg1/audio/audiostream.cpp, src/audio/audio_014.cpp (comment)
  No harness, header or config file. No symbols.csv rows, no split corrections.
