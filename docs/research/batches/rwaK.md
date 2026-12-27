rwaK: the eight open functions of RenderWare Audio's streams (src/renderware/audio/stream/). Checked with tools/rwmatch.py.

  va       | size | file             | rows at the start | state       | note
  0x1F90F0 |      | rwastream.c      |   7 | MATCH | a pointer to the private data, one structure of its own (RwaStreamData)
  0x201B60 |      | rwastreameng.c   |   4 | MATCH | one `failed`, set in every case and tested once behind the switch
  0x202FC0 |      | rwafilestream.c  |  24 | MATCH | the pointer steps in the `for` header; one return
  0x203610 |  763 | rwafilestream.c  |  56 | MATCH | calls itself at its end instead of a loop
  0x203910 | 2780 | rwafilestream.c  |  71 | MATCH | failure exits written out, if / else with one return in READINGID, two named sizes
  0x202700 | 1508 | rwafilestream.c  | 194 | MATCH | count = blockSize >> n in every branch (one `mov` is left in front of the chain), order of the declarations
  0x2010E0 |  202 | rwastreameng.c   |  34 | MATCH | with an ONLY-MATCHING form: four stores of GraphEndNodeCreate in two equal branches; no natural form found
  0x2011B0 |  752 | rwastreameng.c   |  70 | NONMATCHING, 54 rows, 731 bytes | see OPEN
  (sizes of the others: 0x1F90F0 58, 0x201B60 226, 0x202FC0 180)

7 of 8 match. src/renderware/audio: 773 of 775 (752 at the start; other agents worked in it too). Open there: 0x2011B0 and one function of convert/rwaconvert.c.

COMPLETE FILES (rwlink.py --check: the image has the original's SHA-1)
  stream/rwastream.c      36 of 36
  stream/rwafilestream.c  19 of 19
  stream/rwastreameng.c is NOT complete: 34 of 35.

OPEN: 0x2011B0
  The game tests the results 0 of two inlined functions again (`xor eax,eax; cmp eax,ebx; je` at 0x201336 and 0x201342). Our compiler run jumps past
  both tests. It keeps such a test if the same block also puts the result into a variable that is needed later; one form keeps the inner test that way
  (747 bytes), but gets FindConverters' own test wrong and puts the outer result into memory. About 33,000 forms tried (build/agent_rwaK/addc1.c to addc3.c),
  and every value's rank raised and lowered (no help: it is not a matter of registers). The class is now the inline function's result, which is simpler C.
  Next idea: which other variable is set from the result in the block of each test, and dies in the registers.

CHANGED BEHAVIOUR: none. ONLY-MATCHING forms: one, in GraphEndNodeCreate (rwastreameng.c), used by 0x2010E0 and 0x2011B0.

EXTRA TASK, crossed names (coordinator's message): done
  rwanode.h: rwaPOSITIONSEGMENTNAME 1, rwaPOSITIONSEGMENTUUID 2. rwastream.h's own rwaSEGMENTBY* are gone, rwastream.c uses rwanode.h's.
  0x203490 is RwaFileStreamSetSegmentByUUID(stream, const RwUUID *), 0x2034C0 RwaFileStreamSetSegmentByName(stream, RwChar *), no casts; the note in
  rwastream.h is gone. rwastreamsource.c: both switches the right way round (0x209220, 0x209300).
  Checked: all 67 audio files, no match lost; rwastream.c and rwastreamsource.c link to the original's SHA-1. rwawavesource.c did not use the names.

RULES (also in docs/research/renderware-matching.md, "rwaK")
  - A parameter loaded into a callee-saved register in front of a call, though only used behind it: a local pointer computed from it with an
    offset in front of the call, `data = &stream->data;`. The compiler folds the offset into the later uses, the load stays (0x1F90F0).
  - Jumps that go to the copy of an exit at the end of the last case, and a copy of it for `default` alone: the exit is `if (failed) { .. }` behind
    the switch and every case only sets `failed` (0x201B60). Explicit exits, break and goto are three codes in 1,944 forms, none of them this one.
  - 0x202FC0: a pointer that steps with the counter belongs in the `for` header, and `x = c; return x;` with one return, not two returns.
  - 0x203610: the end of a loop repeats the function's beginning (lock and test), and two equal "unlock, return" blocks stand separately: the function
    calls itself at its end. CL turns that into the loop.
  - 0x203910: a goto to a shared failure exit joins two uses of a parameter into one life and changes its rank. The exit written out gives the
    game's registers, and the compiler joins equal ends itself.
  - 0x203910: rwmatch's row count does not see where a jump goes. Conditional jumps to the plain exit (`pops, ret`) all go to ONE copy. Which one
    tells how the source ends its branches: `if (c) { a(); } else { b(); } return;` puts it behind a(), `if (c) { a(); return; } b(); return;` elsewhere.
  - 0x203910: two loads of one sum in the wrong order, and the order in the source has no effect: the numbers of their address temporaries modulo
    4 decide (the larger first). They are given at the first test of the member in the function. A member read into a local in front of its test moves
    them by 3, `x += 16` for `x = 16` by 1.
  - 0x202700: one copy in front of an if chain can be one use in every branch. The compiler moves an instruction that all branches begin with in front of
    the test after the registers are given out; the uses count for the rank.
  - A search over all ranks (keysearch.py) says in about a minute which value is wrong; the shares of its rank then say how many uses are missing.
  - How C2 joins and copies ends and splits memory operands: in the doc, with addresses in C2.Dll.

TOOLS (merge items for the owner of tools/; I did not edit tools/)
  - build/agent_rwaK/keysearch.py: every value's rank raised and lowered, rows counted. Worth moving to tools/ or into rwtrace.py. The doc names this path.
  - build/agent_rwaK/rankscan.py: ranks and shares of some values over the spellings of a rwbatch template (rows do not show a rank that moved a little).
  - build/agent_rwaK/ranks1.py: the shares of round 1. rwtrace.py --ranks shows wrong shares and lines for a value whose number is used again later.
  - regorder.trace() finds the function by part of the name. In a template that includes the real file with `#define Name NameReal`, `--colour`, `--ranks` and
    `--shares` therefore trace the REAL function, not the variant. rankscan.py and picks.py compare the whole name.
  - merge.py, refs.py, ring2.py, full.py (same directory): pairs of equal ends, order of the jumps to a label, the load-splitting pass, jumps that go elsewhere.

SPLIT CORRECTIONS: none. SYMBOLS: none new (config/symbols.csv not edited).
