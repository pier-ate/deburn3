h1l: front-end flow, screens and profile (Opus escalation, 2026-12-22)

va | size | status (old -> new score) | attempts | note
0x1E8D0 | 0x104 | MATCH (88 -> 0) | 22 | CompareEntry: 3 and 0 share one return, 2 and 1 return on their own; name compare as an index loop
0x1E9E0 | 0x115 | MATCH (94 -> 0) | 5  | same helper
0x1EBD0 | 0x107 | MATCH (88 -> 0) | 5  | same helper
0x87600 | 0x1A2 | MATCH (55 -> 0) | 14 | if / else with the row setter in each arm instead of a `?:` argument
0x89330 | 0x61C | NONMATCHING (119 -> 6; 0 with merge item 1) | 90 | for loop, full member paths, operator= vector copies, stand-in ECB60 repaired
0x8C670 | -     | MATCH (73 -> 0) | 100+ | one position sum + CVec2(index * w, 0) (9), (float)i in a local (6), in redundant parentheses (0, found by the permuter)
0x8BD20 | -     | NONMATCHING (82 -> 17; 0 with merge items 1 + 2 together, scratch build) | 50 | full member paths, CVec2-pair record copy, b before a per cell
0x64580 | -     | NONMATCHING (85 -> 19) | 80 | results 0x31 / 0x32 leave through `break`; left: result 0x30's `je` + case-3 `dec eax` (2 instructions)
0x6BC40 | -     | NONMATCHING (113 -> 93) | 50 | flags as struct fields, not bool & locals; left: one folded memory add per counter sum, show stored before the language load
0x6A480 | -     | NONMATCHING (90 -> 90) | 40 | no gain: message as struct, key local / pointer / inline post, slot search as inline (92-94), racer kind getters (88, memory compares: not kept). Permuter 230 s: 67, but only with `short numRacers` (adds a movsx the game lacks): rejected; its other edits alone (inverted test, kind re-read twice, swapped id compare) stay 90. 0x64580's permuter run (230 s) found nothing below 19
0x1F450 | -     | NONMATCHING (51 -> 51) | 6 | no gain
0x64BD0 / 0x655A0 / 0x65BF0 | - | NONMATCHING (15 each, unchanged) | 14 on 0x655A0 | casts, parentheses, pointer sum, __int64 (15); switch 34, xor 31, inline item -> movie 43

Merge items
1. include/frontend/widgetmgr.h: declare CB3TableComponent::Func_ECB60 as
     bool Func_ECB60(void *c, void *b, int a, void *d, bool flag, const void *e, const void *f);
   (position, size, arrows, pivot, ...: b before a, c before b). Gives 0x89330 its MATCH. Proved in scratch copies of all ten TUs
   that call or define it, with their stand-ins changed too (build/agent_h1l/sigall.py cbadgef): 0 lost, 1 MATCH, and
   0x8BD20 82 -> 78, 0x759F0 79 -> 73, 0x82010 60 -> 54, 0xAF090 163 -> 158, 0x837F0 518 -> 516, 0x7C210 354 -> 352.
   Callers: frontend/online C_vt_003ABF84, C_vt_003AC094; frontend/screens C_vt_003ABED4, ABEE4, ABF04, screens_008, 021, 026,
   030; body: src/frontend/widgets/widgets_007.cpp (its FUNCTION line holds the decorated name, which becomes
   ?Func_ECB60@CB3TableComponent@@QAE_NPAX0H0_NPBX2@Z); stand-ins: harness files of the same TUs.
2. include/frontend/online/screens_C_vt_003ABF04.h: `void __stdcall BoardApply(bool flag);` instead of the SBoardFlag struct (drop it).
   src/frontend/screens/C_vt_003ABF04.cpp 0x8B300: `bool flag; if (m_active) { ..; flag = true; } else { flag = false; } BoardApply(flag);`
   src/frontend/screens/screens_030.cpp: `BoardApply(true)`, `if (flag)`. Harness C_vt_003ABF04.drv.cpp and screens_030.drv.cpp follow.
   Proof (scratch, build/agent_h1l/flag.py): C_vt_003ABF04 keeps 20/21, 0x8BD20 loses 11 points. Both items together
   (build/agent_h1l/both.py): screens_030 2/3 with 0x8BD20 at 0, C_vt_003ABF04 20/21.
3. Func_ECB60 stand-ins with the a / b registers crossed (rule 8): harness/frontend/online/C_vt_003ABF84.refresh.cpp and
   harness/frontend/screens/C_vt_003ABED4.layout.cpp. Same repair as screens_026.a4slot2.cpp / screens_030.drv.cpp. Not tried there.

New rules
1. The game keeps `mov eax,3; cmp eax,2` at a join while the arms that return 1 and 2 jump past it: the unthreaded values share one
   `return result;` inside the inline, the threaded ones are their own `return 2;` / `return 1;`. A bool inline with an int & out
   parameter works too for the integer rows (41 on the float ones). 0x1E8D0 / 0x1E9E0 / 0x1EBD0: 88-94 -> 6 after 35+ failed forms.
2. `mov eax,base` in the loop preheader AFTER the first `test cx,cx; je` = an indexed string loop (`for (i = 0; a[i]; i++)`), not two
   stepped pointers (which copy the pointer before the je). Same three functions: 6 -> 0.
3. Count / text registers swapped around a setter whose argument is `c ? x : y`: write if / else with the setter in each arm (0x87600 55 -> 0).
4. Table-fill loops over records: a plain for loop with the full member path in every statement, no row / step locals. The record copy's
   form (CVec4 operator=, CVec2 pairs, single ints) decides which template fields stay in registers and in what order they are stored;
   a CVec2 pair at +0x38 changes which ints are hoisted (0x89330 119 -> 6 with the stand-in repair, 0x8BD20 82 -> 17).
5. Constant pairs per cell: try the second pointer argument's vector before the first one's (0x8BD20).
6. `a + b * c + CVec2(shift, 0.0f)` for a position with an x-only shift: the shift is evaluated between the products and y gets no add
   (0x8C670 73 -> 9; confirms h1i rule 3).
7. An intermediate `(float)i` in a local with redundant parentheses, `float index = ((float)i);`, crossed a load pair in a LATER vector sum
   (0x8C670 6 -> 0; without the parentheses 6 in every other spelling, the variable's name does not matter). Cause unknown; one case.
8. A stand-in that takes the address of its aligned local before storing its first parameter crosses the roles of EAX and ECX while the
   conv line still says SAME. Store the first parameter, make the clobber call, then take the local's address (Func_ECB60).
9. `xor eax,eax; lea ecx,[local]` order at a call is the parameter order (evaluated right to left): merge item 1.
10. `push 1` in the game where ours stores a byte and pushes the dword = a bool parameter, not a one-byte flag struct (merge item 2).
11. Tail merging: `break` instead of `return` in the switch arms that share a tail makes the first arm's copy the kept one, so the
   later arm jumps back (0x64580 85 -> 51); keeping an inner case that only returns needs the empty inline call in the other case and
   `return` in this one (51 -> 19).
12. Three `bool &` locals over a state's bytes take part in register choice; a struct pointer with fields gave the counter sum the game's
   EAX / EDX (0x6BC40 113 -> 93).

Split corrections: none. symbols.csv rows: none. Behaviour bugs: none found.

Files changed
  src/profile/profile_002.cpp
  src/frontend/screens/screens_026.cpp
  harness/frontend/screens/screens_026.a4slot2.cpp
  src/frontend/screens/screens_030.cpp
  harness/frontend/screens/screens_030.drv.cpp
  src/frontend/flow/flow_003.cpp
  src/frontend/flow/flow_018.cpp

Checks: progress.py --force --no-map on the five TUs (no DRIFT line): profile_002 16/19 (was 13), screens_026 21/24 (was 20), screens_030 1/3
(was 0), flow_003 3/7, flow_018 8/11 (both unchanged); tuscore.py --cmp against the starting scores: 5 gained, 0 lost. Only these TUs were
checked, no full-tree run.
