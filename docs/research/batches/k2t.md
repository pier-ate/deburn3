Batch k2t (Opus): functions that match alone but not in the whole-program link, and shared repairs
Worktree D:/Projects/b3-alloc. Link snapshot: wave-i build/ltcgfull_i10 (3,951). 2 of 8 relinks used.

RESULT
Relink k2t_r2 on i10, all changed source files: 3,951 -> 3,956, lost 0.
Gained: 0x3E520, 0x9F790, 0xA1AC0, 0x13B480, 0x186030.
- 0x3E520, 0x9F790, 0x13B480: caused by this batch, each cause isolated in a sublink.
- 0xA1AC0: probably the Utf8ToUnicode change (it keeps XMM0-6 across that call); not isolated. It is on k2o's list.
- 0x186030: not aimed at; a symbol-count flipper as far as known. Do not count on it.
Other link scores changed: 0x8BFF0 86 -> 33, 0xE33B0 105 -> 38 (both now = harness), 0x5A010 14 -> 12. None worse in the
part of the comparison that finished: the per-function comparison lost a worker process (BrokenProcessPool), so the list of
changed NONMATCHING scores may be incomplete. The matched / gained / lost count is relink.py's own and is complete.
No new harness MATCH: every function gained above already matched in the harness.

TABLE (status = harness; sizes not recorded in this batch)
va | size | status | attempts | note
0x3E520 | - | MATCH | 1 | link 507 -> 0. Aligned caller 0x1AE6F0 now calls it through a forceinline helper (LobbyBloom)
0x9F790 | - | MATCH | 6 | link 3 -> 0. Address taken inside a forceinline helper in BOTH takers (0x9EA20, 0xA6EE0); one alone stays 3
0x13B480 | - | MATCH | 4 | link 9 -> 0. g_skidTuned (0x4A1DC6) is defined in vehicleaudio.cpp instead of only in a link stand-in
0x8BFF0 | - | NONMATCHING 33 | 2 | link 86 -> 33. Utf8ToUnicode is a plain function, not a COMDAT
0xE33B0 | - | NONMATCHING 38 | 2 | link 105 -> 38. CVec4 copies through CopyColour (dst.v = src.v)
0xBA6A0 | - | MATCH | 8 forms, 11 pads | ONLY the symbol count: 3-TU sublink pads 0,5,20,55,60 = 0, pads 10,15,25-50 = 6. No form helps. Leave
0x1434E0 | - | MATCH | - | matches in i10, dropped
0x16EC70 | - | NONMATCHING 34, link 179 | read | follows the XMM clobber set of AIAddSweptBox 0x16D420 (NONMATCHING ~605-640) once ai_016 is linked
0x26A70 | - | MATCH, link 23 | not attempted | needs 0x111750 (NONMATCHING 37, mgr in EDI, game ESI); also behind 0x115130
0x19F560 0x1A20F0 | - | 0x19F560 NONMATCHING 320 | not attempted | no new finding on `this` in EAX / EDI
0xFAC70 | - | MATCH, link 20 | read | 20 with render/water alone; push ebx placement under aligned FeViewPassA/B. Open
0x2AEA0 | - | MATCH, link 7 | sublinks | 3 alone, 2 in 2-13 TU contexts, 7 with 25+ TUs; no single culprit. Open
0x14170 | - | MATCH, link 6 | read | i9t's result stands
0xD4C80 | - | link 219 | sublinks | 157 with its own TU alone, so most of the loss is not another file. Rest not found
0x146530 | - | link 133 with 5 TUs | sublinks | not solved
0xE8BC0 | - | link 138 | sublinks | 53 in 11-16 TUs, 138 full: XMM2/XMM3 swap; spoiler not searched further
0x118410 | - | link 230 | sublinks | 151 at depth 1. Open
0x66C40 0x5F4A0 0x14B600 | - | not-attempted | - | left as asked

ITEM 3 (real bodies in the harness): NOT DONE. No body was added for 0x4E450 or 0xEDDC0, and the scan for by-value matrix/struct
stand-ins and for functions kept only by an address was not run. Why it ranked last: fullscore on i10 gives a link lead of 2
points each for these two (35/33, 46/44); only 10 FULL-BETTER functions remain, none close to matching.
Scanned instead: moving all globals a TU's link stand-ins define into the TU itself, 89 TUs (ownscan.py). Mostly unchanged or
worse. Better in the sublink but not followed up: 0x17E8A0 18 -> 7 (0x183EF0 331 -> 442 in the same build), 0x5F4A0 2 -> 0
(0x5E8C0 33 -> 54), 0x183BD0 159 -> 152. A blanket move is wrong; test one owned global at a time (leads for a follow-up).

ITEM 4
- tools/relink.py: LNK1xxx and "fatal error" count as failure (link_ok), 2 tests in tools/test_relink.py. OK
- include/frontend/freeroot.h NEW: FreeRootInline shared by C_vt_003AB480, 4D0, 578. C_vt_003AB558 has a different one, left.
- tools/layoutcheck.py + tools/test_layoutcheck.py (--build adds a compile test). Change against i9v's: C2466 no longer gives a
  false ERR row. include/audio: 22 files, 0 findings. The whole tree was not run with it.
- tools/test_pinorder.py: 6 tests. OK
- harness/render/graphicsmgr.d3d.cpp deleted (comment-only, unused; two old batch notes still name it). graphicsmgr.align.cpp
  did not exist here.
- SetPromptText: nothing changed. hud_005 is done by k1p in wave-i; C_vt_003AB374 was already real.

NEW RULES
1. Address-taken callback: name the function INSIDE a `static __forceinline` helper, not as the helper's argument, or it gets an
   aligned entry from its aligned taker. Every taker needs it (0x9F790: argument 3, inside 0, one of two takers 3).
2. Define a global in the file that owns it. A definition only in a link stand-in can change entry scheduling (0x13B480 9 -> 0).
   Only for globals really owned: moving everything made 0xD6D20 8 -> 243, 0xC8F10 21 -> 37, 0x82010 39 -> 67.
3. esc568 holds for library register parameters too (0x3E520 507 -> 0).
4. A CVec4 operator= that is called out of line only in the link: `dst.v = src.v` in a forceinline reference helper (0xE33B0).
5. A COMDAT claim (`extern inline`) is refuted by one call site that keeps an XMM value. All 38 checked with
   build/agent_k2t/comdat.py: only Utf8ToUnicode 0x1B2C60 is refuted (0x8BFF0 XMM0 at 0x8C0F9; 0xA1AC0 XMM0-6 at 0xA1F93). The other
   rows are XMM0 float returns. The scan stops at the first jump after the call (0x8BFF0 is exempted by hand, it is the
   control), so it can miss sites like 0x8BFF0's own: no row is not a proof.
   This corrects esc512/esc514's "0 of 14 sites" for Utf8ToUnicode; w49q had already reported 0x8BFF0.

DOC CORRECTIONS for the coordinator (docs not edited): docs/RULES.md esc512, esc514 and ltcg-matching-3.md "esc512"/"esc514":
Utf8ToUnicode is a plain function. IntToWStr stays `extern inline`.

SPLIT CORRECTIONS: none.   CONFIG / SYMBOL ROWS: none.

MERGE ITEMS
- src/frontend/widgets/C_vt_003AB4D0.cpp is newer in wave-i. Take only this hunk: the local FreeRootInline goes, `#include
  "frontend/freeroot.h"` comes. The other listed files differ from wave-i by few lines, this batch's as far as line counts show.
- After k1p lands, harness/hud/hud_prompt_standins.h has no user and can go.

BEHAVIOUR: no differences found, no behaviour changed. No unsafe or compiler-specific forms added.

CHECKS
- Harness, this worktree: C_vt_003AB480 6/7, 4D0 36/45, 578 6/7, graphicsmgr 5/6, entitymgr 36/39, C_vt_003ABF34 41/47,
  vehicleaudio 23/25, online_004 25/26, C_vt_003AB588 5/6: 0 lost. 24 users of unicode.cpp rebuilt: 7 functions are below
  wave-i's builds (0x6D4C0 0x932B0 0xABE10 0xE0740 0x59D20 0x9E880 0x9D580) because wave-i's sources are newer; see next line.
- Merge test: copy of wave-i's working tree + unicode.cpp + utf8_real.h (build/agent_k2t/wt): 0 lost in those 6 TUs, and 0 lost in
  the users of utf8_real.h; 0x5A010 14 -> 12. There progress.py ended with "No module named 'predict'" after the build, so
  those results are tuscore.py scores of the fresh DLLs. The OTHER changed files were not in that copy.
- annbind: exit 0. switchcheck: 11 SAME. constset: 0. argroles on 10 functions: 0 CROSS / ADJ; its 4 low-confidence DIFF rows
  were read against the disassembly and are tool artifacts. No second g_skidTuned under port/.
- Full progress.py was not run. Relinks: k2t_r1 (6 TUs) 3,954; k2t_r2 (9 TUs) 3,956; both lost 0. After k2t_r2 only comments in
  unicode.cpp and the harness header utf8_real.h changed.

FILES CHANGED
src/debug/entitymgr.cpp
src/frontend/online/C_vt_003ABF34.cpp
src/frontend/online/online_004.cpp
src/audio/vehicleaudio.cpp
src/cg1/string/unicode.cpp
src/frontend/widgets/C_vt_003AB588.cpp
src/frontend/widgets/C_vt_003AB480.cpp
src/frontend/widgets/C_vt_003AB4D0.cpp
src/frontend/widgets/C_vt_003AB578.cpp
include/frontend/freeroot.h (new)
harness/audio/vehicleaudio.drv.cpp
harness/cg1/string/utf8_real.h
harness/render/graphicsmgr.d3d.cpp (deleted)
tools/relink.py
tools/test_relink.py
tools/layoutcheck.py (new)
tools/test_layoutcheck.py (new)
tools/test_pinorder.py (new)
