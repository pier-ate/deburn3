esc97 (opus escalation): moved the frontend/online drivers to the ONL_FAITHFUL_W model (esc96 follow-up)

Before/after (progress.py online; after = --force, all 46 TUs rebuilt; per-function compare of all 532 results)
- before: 372 matched / 532 attempted; after: 373 / 532.
- The only status change is cg1/online/online_010.cpp 0x1BF040 differs -> MATCH. It is not from this batch
  (nothing here touches that TU; probably another session's edit or a stale cache entry).
- frontend/online per TU: unchanged (ABE04 2/6, ABE14 10/12, ABE34 7/14, ABE74 9/15, ABE7C 8/14, ABF94 21/31,
  ABF9C 5/15, ABFAC 3/4, AC08C 1/4, AC094 1/5, AC0C0 9/13, AC0F0 12/17, eatos 13/17, online_004 15/26,
  online_005 0/1). No match was lost, and none was gained.
- Per-function scores: build/agent_esc97/<tu>.base.txt (before) and <tu>.now.txt (after).
  Scratch scorer: build/agent_esc97/scores.py (harness --score all, optional /D macros).

Drivers (all switched; one consistent model)
Every frontend/online driver that defines ONL_ALIGNED_CALLEE together with ONL_CCC90 or ONL_PROMPTTEXTS now
defines ONL_FAITHFUL_W. Drivers without ONL_ALIGNED_CALLEE (ABDFC, ABF34, password) and drivers without
CCC90/PROMPTTEXTS (ABE84, xblserver, online_002) are not affected by the model.
- C_vt_003ABE04: switched, no change needed. 0x97B40 57 -> 25.
- C_vt_003ABE14: already switched (esc96). 0xAFC00 74 -> 26 (see below).
- C_vt_003ABE34: switched, plus ONL_SETTEXT_ALIGN (SetText 0xCAD00 is W). 0xB4520 is written out; 0xB44D0 keeps
  its MATCH.
- C_vt_003ABE74: switched; 0xA98E0 is written out.
- C_vt_003ABE7C, ABF94, ABF9C, ABFAC, AC094 (slot0.cpp), AC0F0, eatos, online_005: switched, no score changes.
- C_vt_003AC08C: switched. 0xA4CB0 302 -> 202, but 0xA4BC0 17 -> 44 (it is unpadded under both models; making
  RefreshCounts or CAD00 W did not help).
- C_vt_003AC0C0: switched; 0xA5E70 is written out (0xA5E30 tail-jumps to it).
- online_004: switched; CONV_ALIGN_NEED added in ResetMenu 0xA7FF0 and Func_A84A0 0xA84A0. 0xA6EE0 79 -> 27.

va | size | status | attempts | note
0xB4520 | 0x6D | MATCH (kept; 34 under faithful before the fix) | 7 | Cause: FeSetPrompt is an inline wrapper, so the depth-1 NEED test cannot see SetPromptTexts (W). Four SetPromptTexts W variants (double, named CVec2, with or without the CVec4, dead CVec4) all stayed at 34. ALIGN_PROVIDER on the driver helper did nothing. A plain `inline` wrapper fails like the __forceinline one. The written-out call matches: FE_SET_PROMPT_DIRECT.
0xB44D0 | 0x4C | MATCH (kept; 9 under faithful before the fix) | 3 | Cause: B44D0 is NEED through Func_B3340, which calls SetText 0xCAD00. CAD00 is W in the game (callers 0x74750 and 0x81320 pad for it). Fix: ONL_SETTEXT_ALIGN in the ABE34 driver.
0xA98E0 | - | MATCH (kept; 17 before the fix) | 1 | Same cause as 0xB4520: FE_SET_PROMPT_DIRECT.
0xA5E70 | - | MATCH (kept; 31 before the fix) | 1 | Same cause: FE_SET_PROMPT_DIRECT.
0xA5E30 | - | MATCH (kept; 17 before the fix) | 0 | Followed from 0xA5E70.
0xA93B0 | - | MATCH (kept; 13 before the fix) | 1 | Its W callee in the game is Func_A84A0 (`sub esp,8`). Fix: CONV_ALIGN_NEED() in 0xA84A0's src body.
0xA8E60 | - | MATCH (kept; 11 before the fix) | 3 | Its W callee in the game is ResetMenu 0xA7FF0. Fix: CONV_ALIGN_NEED() there. Making the Release 0xF1DB0 stand-in W instead cost CloseMenuWidget 0xA8B80 (a plain tail jump in the game).
0xAFC00 | 0xC1 | NONMATCHING 74 -> 26 | 3 | The pad is back (direct SetPromptTexts call). The first button id is now loaded before the text branches (int, not unsigned). What remains is register allocation only (game button2=ECX, text=EDI, button1=EDX) plus the order of `mov ecx,widget / xor al,al / push 2`. Annotation updated.
0x97EE0 | - | NONMATCHING 27 (unchanged) | 2 | Tried FE_SET_PROMPT_DIRECT without CONV_ALIGN_NEED: 64, and it cost 0x97AF0 (the dispatcher counts 97EE0's W). With both: 27, the same as before, so reverted to FeSetPrompt.
0xA4BC0 | - | NONMATCHING 17 -> 44 | 3 | Unpadded under both models. Tried CONV_ALIGN_NEED in RefreshCounts 0xA5250 and ONL_SETTEXT_ALIGN: no pad. It is a ListBuddies callback (address-taken), so the pad probably follows R7c; open.
0xA6EE0 | - | NONMATCHING 79 -> 27 | 0 | Side effect of the W ResetMenu. Ours still realigns (`and esp,-8`), the game does not.
0xA4CB0 | - | NONMATCHING 302 -> 202 | 0 | Side effect of the model switch.
0x97B40 | - | NONMATCHING 57 -> 25 | 0 | Side effect of the model switch.

New matching rules (written to docs/research/ltcg-matching.md "esc97" and one line in docs/RULES.md)
- The NEED test ("calls a W function directly", depth 1) is judged on the call graph before inlining. A W callee
  reached through an inline or __forceinline wrapper (FeSetPrompt -> SetPromptTexts) does not make the caller NEED,
  so the caller loses its pad. Write the call out at the call site. Evidence: 0xB4520 (4 stand-in variants
  failed; written out = MATCH), 0xA98E0, 0xA5E70, and 0xAFC00 74 -> 26.
- A pad that the stand-ins cannot explain usually means a W src callee. Find it from the game's frame or its padding
  callers, then add CONV_ALIGN_NEED() to that body (ResetMenu 0xA7FF0, Func_A84A0 0xA84A0) or make the stand-in W
  (SetText 0xCAD00). Check the side effects on tail-jump wrappers: a W Release 0xF1DB0 broke 0xA8B80.

Split corrections: none.

Merge items for header owners
- include/frontend/online/onlinefe.h: I added the FE_SET_PROMPT_DIRECT macro (additive). Every FeSetPrompt user in
  a function that pads in the game should be checked for it. The remaining candidate in an unswitched driver is
  0xA1560 (C_vt_003ABF34; that driver has no ONL_ALIGNED_CALLEE).
- harness/frontend/online/online_standins.h: ONL_FAITHFUL_W is now used by every frontend/online driver, so the old
  W-CCC90 default only serves includers outside frontend/online, none of which define ONL_CCC90. The ONL_FAITHFUL_W
  define could become the default in a follow-up (drop the define from the 15 drivers and remove the old branch).
- Open: 0xA4BC0 (callback pad, R7c).

Proposed symbols.csv rows: none (all addresses already named).

Files changed
include/frontend/online/onlinefe.h
harness/frontend/online/online_standins.h
harness/frontend/online/C_vt_003ABE04.drv.cpp
harness/frontend/online/C_vt_003ABE34.drv.cpp
harness/frontend/online/C_vt_003ABE74.drv.cpp
harness/frontend/online/C_vt_003ABE7C.drv.cpp
harness/frontend/online/C_vt_003ABF94.drv.cpp
harness/frontend/online/C_vt_003ABF9C.drv.cpp
harness/frontend/online/C_vt_003ABFAC.drv.cpp
harness/frontend/online/C_vt_003AC08C.drv.cpp
harness/frontend/online/C_vt_003AC094.slot0.cpp
harness/frontend/online/C_vt_003AC0C0.drv.cpp
harness/frontend/online/C_vt_003AC0F0.drv.cpp
harness/frontend/online/eatos.drv.cpp
harness/frontend/online/online_004.drv.cpp
harness/frontend/online/online_005.drv.cpp
src/frontend/online/C_vt_003ABE14.cpp
src/frontend/online/C_vt_003ABE34.cpp
src/frontend/online/C_vt_003ABE74.cpp
src/frontend/online/C_vt_003AC0C0.cpp
src/frontend/online/online_004.cpp
src/frontend/online/C_vt_003ABE04.cpp (net no change: reverted to the original text)
src/frontend/online/C_vt_003AC08C.cpp (net no change: experiment reverted)
docs/research/ltcg-matching.md
docs/RULES.md
