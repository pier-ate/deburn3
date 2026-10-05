esc27: the inlining budget (Opus, about 105 tool calls)
=========================================================

Result: 0 matched / 7 attempted / 7 assigned. The mechanism is found, in c2.dll and checked by experiment.
Two targets are much closer. No TU lost a match: C_vt_003B1108 11/22 before and after, with the same set of
matched functions; traffic_005 0/3 before and after.

va       | result      | attempts | note
0x106D00 | NONMATCHING | 5 | Game thresholds (/d2:"-inlT56 -inlfcsw20") out-line operator*=, Dot, operator* and operator= as the game does; `CVec4 d; d = up * ...` gives the game's operator= call. Diff score 81 -> 22. Left: Func_106630 gets the car in ECX (game: EAX), and the TransformDirection temp is read from a local, not through EAX (writing the call inside -= or binding a const ref out-lines the -=).
0x1A9600 | NONMATCHING | 2 | Score 251 -> 213 with the game thresholds. We out-line one Dot more than the game (3 calls vs 2); ltcgfull does the same. The `this` home is still wrong.
0x35A80  | NONMATCHING | 1 | Same score (33) under the driver's T60 and the game thresholds; the out-of-line Normalise reproduces in both. The rest is stack-slot layout (see note).
0x1632E0 | NONMATCHING | 1 | Same (111). Normalise is out of line at <=56, inline at 64. The rest is lerp addressing.
0x14C880 | NONMATCHING | 1 | Same score (64). Switching audio_015 to the game thresholds would lose 0x14CDF0 (game 6 calls, ours 2), so the driver keeps T70. Its harness may be in a larger N bracket (not measured).
0x135DC0 | NONMATCHING | 1 | Same score (20); the remaining diff is ClampF scheduling, not inlining.
0x19F030 | NONMATCHING | 1 | Same score (118); call counts already match (3/3). Scheduling only.

THE RULE (written up in docs/research/ltcg-matching.md, section "Inliner thresholds scale with whole-program size"; one line in docs/RULES.md)
- There is no consumable program-wide budget. Each inline call site is decided on its own in
  c2.dll at 0x1078D1AA:
  - cost = IL size - savings, where the savings include -inlfcsw x a per-site count;
  - if cost < S+5, inline;
  - otherwise score = (cost*1e8/count + 6*cost)/7, where count is the site's static execution estimate;
    inline iff score < -inlT.
  Defaults (0x107085E4) are S 9, T 74, fcsw 30.
- Before inlining, c2 (0x1070C9B9) sums the whole program's IL size N and adjusts T and fcsw:
  - N <= 50k: T+15, fcsw+10
  - N <= 100k: T+10, fcsw+5
  - N <= 500k: T+5
  - N <= 1.5M: T-3
  - N <= 2.5M: T-5
  - otherwise: T-10
  The adjustment applies to a user-given /d2:-inlT as well.
  Verified: research/esc27/e1 vs e7. The same probe flips at T62/64 in a small program and at T81/83 with
  about 2000 filler functions added: an 18-19 step, which is +15 minus -3.
- The game is in the 500k-1.5M bracket: T 71, fcsw 30. Evidence:
  - 0xF3000 matches at harness T 56/54/49 and not at 64.
  - 0x1632E0 and 0x35A80 only get their out-of-line Normalise at <=56.
  - 0x135DC0's TU loses 2 matches at 49.
  - 56 and 54 (the <=2.5M bracket) gave identical results everywhere tried. 1.5M is preferred on the
    estimated size: about 2.5 MB of LTCG x86 code.
- Harness equivalent: `// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"`. link.exe accepts only one /d2:
  (LNK1239), so both switches go in one quoted argument.
- Why esc9's per-harness -inlT values (50-70) varied and some never worked:
  - Only T was lowered; fcsw stayed at the harness's 40 instead of the game's 30.
  - Sites whose savings include the fcsw term stay on the cost < S+5 fast path in a harness at any T.
    0x106D00's operator*= and friends are the example: esc9 tried T 12-65 on it.
  - esc9's "1500 functions consume the budget" experiment had in fact crossed the N = 50k step.
- What decides inline vs out of line at a site:
  - callee IL size;
  - the site's static count (branch structure);
  - expansions already made in the same caller. A second Normalise in another `if (x)` block is called while
    the first is expanded: research/esc27/e5 and e6, probes P_h, P_c and P_i. `if (x == c)` blocks and
    if/else arms behave differently (P_heq, P_ie). Not decoded further.
- It is not program order or helper use-count. Normalise has 167 out-of-line calls and about 44 expanded
  copies, spread over every TU (research/esc27/scan_inline.py).

WHAT THIS MEANS FOR THE FINAL LINK AND FOR THE EXISTING HARNESS-LINK LINES
- The final link (and ltcgfull) needs NO /d2: flag. The whole program lands in the game's bracket by itself.
  ltcgfull already has the original's direct-call count, with no flag, for 0x2C140, 0x35A80, 0xF3000, 0x135DC0,
  0x14C880, 0x1632E0 and 0x19F030 (research/esc27/fullcalls.py on the existing build/ltcgfull: 3024 functions,
  112 with a call-count difference).
  Caveat: if a partial ltcgfull ever fell below N = 500k it would get T+5 and fcsw 30.
  Do not add a flag unless its N bracket differs from the game's.
- Existing esc9 lines are approximations:
  - harness/vehicle/C_vt_003B1108.drv.cpp: changed to the game form (TU unchanged at 11/22).
  - harness/traffic/traffic_005.drv.cpp: given the game form.
  - Not changed (target scores were identical, and audio_015 would lose 0x14CDF0): render_007 (T60),
    cameratuning (T50), audio_015 (T70), vehicleaudioai (T60), fe3d (T60), track_001 (T55),
    physics_001 (T65), physics_002 (T60), graphicsmgr (T60), render_012 (T60).
  - graphicsmgr and render_012 link d3d8ltcg.lib, so their N may be above 50k. Their equivalent is
    71 - adj(N) and 30 - adj(N).
- Follow-up for a cheap batch: for each driver above, run
  `python research/esc27/brackets.py 0x<va> --b DR,G3,G4` and switch to /d2:"-inlT56 -inlfcsw20" where the
  TU's match set is the same or better. New drivers should start with the game form instead of an inlsweep value.

TOOLS / FILES
- tools/harness.py:
  - A `/d2:` in $HARNESS_LINKFLAGS now replaces the driver's. Before, both were passed and link failed with
    LNK1239, and inlsweep silently kept the driver's T.
  - $HARNESS_CALLCOUNT=1 appends orig/ours direct-call counts to each status line.
  - The link_flags docstring is updated.
- tools/inlsweep.py: docstring points to the game form.
- research/esc27/:
  - exp.py: synthetic /GL program builder (EXPFLAGS, default project /Ob1 flags);
  - e1-e8: probe sources (e2_*/e7 have large generated filler.cpp files);
  - scan_inline.py: game-wide inlined/called helper census;
  - c2opt.py, c2refs.py, c2dis.py: c2.dll switch table, defaults and code;
  - brackets.py: per-TU sweep of the six game brackets;
  - score.py: harness --score under several /d2: sets;
  - fullcalls.py: call-count comparison on the ltcgfull DLL;
  - harnessn.py and probe_inl.cpp: a failed attempt to measure a harness's N bracket; the probe's cost
    depends on its context.
- src/vehicle/C_vt_003B1108.cpp: 0x106D00 uses `CVec4 d; d = ...`; its note is updated.
- src/traffic/traffic_005.cpp: note only.
- docs/research/ltcg-matching.md: new section, and the esc9 header is marked superseded.
- docs/RULES.md: the line at 138 is replaced.
- PROGRESS.md: one line.

NEW MATCHING RULES
- RULES.md, under "Inline vs out-of-line": game out-of-line where the harness expands means c2's size-scaled
  thresholds. Use `// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"` (the game's T 71 / fcsw 30 minus a small
  program's +15/+10), and put a single /d2: per link.
- `CVec4 d; d = a * s;` (assignment, not initialisation) gives the game's out-of-line operator= (0x116A0) after
  an out-of-line operator* (0x106D00). This is the same pattern as the documented `CMatrix m; m = f();`.

SPLIT CORRECTIONS: none.
MERGE ITEMS FOR HEADER OWNERS: none (no header changed).
PROPOSED symbols.csv ROWS: none.
