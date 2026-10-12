p572_groupb report

TOOL: tools/finalclass.py  (python tools/finalclass.py [--dir build/finallink_m1] [--out build/reports/finalclass.tsv] [--rebuild-cg])
Classifies harness-MATCH functions that differ in the final link: A = a direct caller/callee is a blob, not-emitted (MVP-only),
trap, or named by blob code / init blob (_f_<va> in g_*.obj, code_*.obj, xcu*); B = context complete (first differing
instruction listed, nm= non-MATCH neighbours, diffnb= neighbours that themselves differ); B0 = B with no differing neighbour.
Output build/reports/finalclass.tsv. Call graph cached in build/finalclass_cg.json.

COUNTS
  build/finallink_m1 (before): A 680 fns / 174,528 B; B 238 fns / 69,216 B (B0 roots 15 fns / 3,344 B). (esc55 vs first link: A 958 / B 212.)
  build/finallink_p572b (after): A 679 / 174,672 B; B 225 / 67,264 B (B0 5 / 1,680 B).

FIX (one new rule, no function body changed)
  Rule p572 "link-only escape": globals that the harness drivers escape (the game reloads them after stores through
  pointers, but no address-taking exists in the original) are externs resolved to the data blob in the final link, so
  LTCG hoists their loads / sinks stores. A `__declspec(selectany) void *volatile g_linkEscape...[] = { &g_x, ... };`
  in a src TU is visible to LTCG and removed by /OPT:REF (no image bytes). Every global must be defined in that TU's
  harness (else LNK2001 in the harness: g_raceOver broke gamemodes_013 once, fixed by moving it to gamemodes_007).
  Placed in: src/race/race_001.cpp (g_numFlowCars), src/gamemodes/gamemodes_013.cpp (g_race2E1F0, g_752D30, g_752D31,
  g_752D80, g_localOwnerId), src/gamemodes/gamemodes_007.cpp (g_60EA24, g_raceOver).
  Link m1 -> p572b, whole link: differs 2505 -> 2488, masked-equal 1189 -> 1205, identical 508 -> 509; 18 differs->masked-equal,
  1 differs->identical. Directly: 0x164040 ForCars, 0x17ACE0, 0x29AE0, 0x29920, 0x28950, 0x27D50, 0x28450, 0x2B5E0,
  0x269D0, 0x2BBB0 differs -> masked-equal (all still harness MATCH).
  Got worse (2): 0xB53F0 DrawFeBar (harness differs, a draft) and 0x19F1C0 CTrafficCar::Advance (trafficmodels.cpp, edited
  concurrently by another agent); not caused by the keepers' globals as far as checked (not investigated).
  Not fixed: 0x25FD0 (g_752D32 = g_raceOver keeper added, still differs; one more unfound cause), 0x24940 OnRacerResult
  (callee SetRaceResult 0x197750 convention, esc55 cause 3), FormatStrUnit/others (WStrFormat is A: blob-code-called),
  ctors 0x603A0/0x64230/0x63b80 (init-blob-called, A).

TU COUNTS (MATCH/total, build/progress.json via harness --force): gamemodes_007 64/76 -> 64/76; gamemodes_009 11/12 -> 11/12;
  gamemodes_011 6/8 -> 6/8; gamemodes_013 61/75 -> 61/75; race_001 19/41 -> 19/41.

FILES CHANGED: tools/finalclass.py, src/race/race_001.cpp, src/gamemodes/gamemodes_013.cpp, src/gamemodes/gamemodes_007.cpp,
  docs/research/final-link.md, build/reports/p572_groupb.txt (scratch: build/agent_p572/*)
MERGE ITEMS: none (no shared headers touched). Proposed symbols.csv rows: none.
Context pack gaps: n/a (no pack).
