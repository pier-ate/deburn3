f7b report (escalation tier, 2026-11-19)

Result: 0 MATCH of 8 functions, no score moved, 0 lost. Every TU is at its baseline
(tuscore --cmp against build/agent_f7b/<tu>.json: 0 changed, 0 gained, 0 lost in all seven).
No source or harness code changed; only the FUNCTION notes of the eight functions were extended.
No change adds or removes a call to a helper. No behaviour fix.

va | size | status | attempts | note
0x56DB0  | 654 | NONMATCHING 20 -> 20 | 16 variants | m_c0/m_c4 and m_138/m_13c are two (int, short) pairs of one shape; the game writes the second pair from one fresh zero (xor edx,edx; mov [138],edx; mov [13c],dx). Every form folds that zero into the EBX zero: short/bool/int zero local, reverse chain, copy of *p138 (20), Set/Clear helpers on pointers (36), on a struct view (22), four AssignRef stores (20), no slots (36). m_root's early load not attacked.
0x152F30 | 389 | NONMATCHING 25 -> 25 | 15 variants | the test `mov eax,[f0c]; or eax,[f10]` is a 64-bit != 0 test shape (`*(__int64 *)&g_raceState.f0c` gives the same code, 25). With the song computed in Play's argument list the instruction order is the game's and only register rows are left (29): every scratch register after the dead g_numLocalRacers load is one step off, and the dead load itself is EAX in the game, ECX in ours. No form moved the dead load's register (== 1, > 1, != 0, * 2, n = 1 + if, ternary, bool). 0x1CE140 Allocate does not read EAX and its 6 other callers do not set it, so the load is not an argument.
0x1A09F0 | 263 | NONMATCHING 19 -> 19 | 16 variants | the note's score (33) and its PickOffset-convention suspicion were stale: conv SAME (this=EDI) and 19 today. Left: between PickOffset and NextTable the game evaluates m_4c (EDX), offset (ECX), path reload (EAX); ours reloads path first. Member re-read, assignment in the argument, uchar offset, slot pointer (18), point through `path` (also volatile), cursor local: 19-20; dir local 30-32; m_48 stored after NextTable 104. Untested lead: NextTable's declared parameter order (shared header include/world/roadnet.h, NextTable 0x1A6860 is a MATCH defined in this TU).
0x1A55D0 | 162 | NONMATCHING 25 -> 25 | 6 variants | every pos-first form gives the same 29 (+=/-= on copies, .v copies, reference locals, __m128 locals, one helper for pos and diff). The game creates &t, origin, racer in that order and loads both parameters before the multiply.
0x50790  | 283 | NONMATCHING 22 -> 22 | 13 variants (3 did not compile) | AssignRef(m_sprite, ..) reproduces the game's m_sprite reload without MATCH_VOLATILE but keeps the store ahead of `push FLT_MAX` (30); slot pointer 35; chained call 82-83; pivot through AssignRef / CVec2 pointer / declared first / temporaries as arguments 22. CVec2 by value is C2719 (align 8), so a by-value wrapper is not possible.
0x242E0  | 185 | NONMATCHING 25 -> 25 | 10 variants + 1 driver build | all 25: nested racer test, mode test / goal loop / message stores as forceinline helpers, `if (set)`, const param, a copy for the message, a second call site in the driver (reverted). Ours is the game's code except `push ebp; mov ebp,[racer]` at entry instead of in the block after the mode tests.
0x167BF0 | 160 | NONMATCHING 19 -> 19 | 13 variants | block order only (the outer return-false block before `return ok`). Whole timer part / second timer test / flag test as forceinline helpers 19; ok = false in both arms 26; false-initialised ok 51; early returns 57; ternary return 23.
0x11A810 | 158 | NONMATCHING 18 -> 18 | 5 variants + 1 src/driver build | car as a one-pointer struct by value (esc688 idea) is scalarised: same code, 18 (reverted in src and driver). do/while 18, racer local 18, break + arm after the loop 66, id halves 86.

New matching rules
None proven. Two observations, not rules:
- 0x11A810 and 0x242E0 look like one open problem. In the game a stack pointer parameter is loaded where its uses are: 0x242E0 loads racer in the block that dominates its uses (with the EBP push), 0x11A810 loads car twice (EDI in the compare block, which dominates the found arm; EBX in the new-slot arm), even inside the loop. That is the behaviour of loads CSE'd along dominator paths, not of one enregistered parameter. Ours loads the parameter once at entry in both. Not reached by: a const parameter, copies, forceinline helpers, a one-member struct by value, a second call site, and (earlier rounds) CONV_STACK / CONV_STACK_ASM / CONV_EXPOSE / volatile / reference views.
- 0x152F30: when one dead or extra scratch value shifts every later EAX/ECX/EDX choice by one step, a variant that restores the game's instruction order can score worse (29 against 25) while being closer: all its rows are register rows with one cause.

Split corrections
None.

Merge items for header owners
None. (Lead only: include/world/roadnet.h CRoadNode::NextTable parameter order, see 0x1A09F0.)

Proposed config/symbols.csv rows
None.

Files changed (notes only)
src/hud/strikeout.cpp, src/audio/audio_020.cpp, src/world/trafficmodels.cpp (two notes), src/hud/hud_005.cpp,
src/gamemodes/gamemodes_005.cpp, src/race/race_003.cpp, src/vehicle/playercarrumble.cpp.
harness/vehicle/playercarrumble.drv.cpp and harness/gamemodes/gamemodes_005.drv.cpp were edited for one experiment each and restored to their previous text.

Scratch
build/agent_f7b/: variant files (v*.txt), generators (genrepl.py: variants by text replacement from a spec file; gen1a09f0.py; addtail.py), per-TU baselines (*.json). build/variants/<tu>/*.out hold the last run's diffs.

Not done
- docs/research/batches/f7b.md (the path the f2 brief names) was not written: my own instructions put the report here as plain text and forbid report .md files.
- Full progress.py was not run (per-TU runs only); ltcgfull not run (the brief forbids it; nothing but comments changed).

Follow-ups
- 0x152F30: find what leaves a dead conditional load of g_numLocalRacers in EAX; that one register should clear the function together with the song-in-argument form.
- 0x56DB0: find the source of the second pair's fresh zero (one value stored as int and as short).
- 0x11A810 / 0x242E0: a lab on when VC7.1 loads a stack parameter at its uses instead of at entry would serve both.
