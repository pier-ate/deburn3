Batch rw3d: two RenderWare functions that held up two whole files. Both match; both files are complete.

va         | size | status | tries  | note
0x001F3D40 |  630 | MATCH  |   ~30  | xblights.c 3/3. A pointer to light->color in EACH of the two branches. (rw3c: ~900,000 variants)
0x001F34F0 |  669 | MATCH  | ~2,100 | xbvtxfmt.c 27/27. Tables of natural forms, run to see what each choice does. (rw3c: ~440,000 variants)

CHECKS
  python tools/rwmatch.py xblights xbvtxfmt --data   30 of 30 functions, 10082 of 10082 bytes; every variable of the two files known, none differs
  python tools/rwlink.py --check xblights            complete, 0 bytes differ, SHA-1 2b25b18c759f72386917b711291cf2fb79da5d5c == the original
  python tools/rwlink.py --check xbvtxfmt            complete, 0 bytes differ, SHA-1 2b25b18c759f72386917b711291cf2fb79da5d5c == the original
  python tools/rwlink.py --check xblights xbvtxfmt   both in one link: 10,697 bytes of our own, 0 bytes differ, the same SHA-1
  python tools/rwmatch.py (all files)                1323 of 1376; world/pipe/p2/xbox has nothing open any more
  tools/test_rwmatch.py 13 OK, tools/test_rwlink.py 17 OK (1 skipped), tools/test_rwtrace.py 5 OK
No ONLY-MATCHING form is used in either function. No shared header was touched, no file of another agent, no csv.

CAUSES (read from the running C2.Dll on a plain compile)
 0x1F3D40: the four loads behind the ambient sum are put in by the register allocator when it splits the four values that live round the loop. They stand
  in ascending order of the live-range numbers, and the pieces take the numbers of values given up before, last one first, then fresh ones. Ours had one
  such number (`end`): red green blue alpha. The game's order blue green red alpha needs exactly THREE: two more locals that leave no code.
 0x1F34F0: four separate things.
  a) `offset` set in both arms and added to `mem` once behind them (or `mem += c ? f() : g()`). With `mem +=` in both arms mem's rank is above
     header's (113 / 99) and the two exchange ESI and EDI.
  b) header->vertexBuffer in a local (the note at the function had guessed that).
  c) header->stride * numVertices in a variable before RwXbVertexBufferCreate too. As an unnamed product it takes a scratch register of the ring instead
     of a coloured one, and every later scratch register of the function moves by one (26 rows).
  d) _rpXbVertexComponentSize with ONE return of a local instead of two returns. The function itself is the same code either way, but where it is expanded
     the first form has a join of its own; the reload of `format` stands there, not in the arms, so it is not moved in front of the test.
  How d) was found: with that one step of the compiler left out in the debugger the function was a match, so nothing else was wrong any more.

RULES: docs/research/renderware-matching.md, new section "Rules from two files that hung on one function each (rw3d)" (behind rw3c), its rw3c "Open" line
 replaced, point 12 of "Into the final link" corrected (0x1F3EC0 is the middle of 0x1F3D40, only 0x204670 has no reference). Two lines in docs/RULES.md
 ("Inline vs out-of-line"), marked as seen in plain C without /GL and not yet tried on game code.

NEW TOOL: tools/rwtrace.py (+ tools/test_rwtrace.py), about 3 s a run, never writes src/. Which value gets which register and why (--colour, --shares), the
 numbers behind the order of loads (--numbers), the intermediate code (--code N), and two changes inside the running compiler that show which decision is
 wrong (--keys, --nohoist). Takes rwbatch.py templates (--choice). It uses regorder.py, opsort.py, c2dbg.py. Proposed line for CLAUDE.md:
  python tools/rwtrace.py <file> 0x<va> [--colour] [--shares a,b] [--numbers] [--code N] [--keys "name+30"] [--nohoist N|all] [--show]   # (rw3d) why a RenderWare function gets this register / this load order: C2.Dll's decisions from a plain compile, ~3 s; --keys / --nohoist change one decision in the running compiler to see which one is wrong (no source); renderware-matching.md "rw3d" (tests: tools/test_rwtrace.py)

FOR THE COORDINATOR
 - tools/rwlink.py line 475 still says "There are two in all of RenderWare, 0x204670 and 0x1F3EC0" (comment only; the csv row is gone). Not edited.
 - Map corrections: none new. The names of both files' functions are still rw_<address> in config/renderware_functions.csv; ours are guesses (rw2d's list).
 - Worth a try by the agents with open functions: rule 2 (one return / two returns) in every small function that a failing one expands, and
   `rwtrace.py --colour` before any search.

NOT CHECKED: nothing was run in the game; no full final link with --own-rw (only one file at a time with rwlink --check); the rules are from these two
 functions, rule 2 to 4 from 0x1F34F0 alone.

CHANGED FILES
  src/renderware/world/pipe/p2/xbox/xblights.c
  src/renderware/world/pipe/p2/xbox/xbvtxfmt.c
  docs/research/renderware-matching.md
  docs/RULES.md
  tools/rwtrace.py (new)
  tools/test_rwtrace.py (new)
Scratch: build/agent_rw3d/ (can go).
