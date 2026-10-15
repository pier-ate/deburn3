esc96 (opus escalation): the Func_CCC90 alignment class in the frontend/online harness (0xB03B0 State3)

va | size | status | attempts | note
0xB03B0 | 0xAB | MATCH (33 -> 0) | 8 harness experiments | Cause: the harness stand-in of Func_CCC90 0xCCC90 held a CVec2, which made it W. W makes every caller NEED, so State3 became AE through the provider Slot0 0xAF960. Our compiler then gave State3 a fixed frame: a `push ecx` pad, EDI kept for the whole function, and 0x550DA0 CSE'd into EDI for CCC90's ECX. The game's CCC90 is not W; SetPromptTexts 0xCBE40 is W. Fixed with the opt-in ONL_FAITHFUL_W model, used in the C_vt_003ABE14 driver only. The source is unchanged apart from the annotation.
0xAFC00 OnlineShowPrompt | 0xC1 | NONMATCHING (34 -> 74) | 2 | Was NONMATCHING before. Under the faithful model it lost the entry pad and calls CCC90 before `push esi/edi`. Its takers' aligned entry no longer reaches it: ALIGN_TAKE, and calling SendEnteredText from an ALIGN_PROVIDER helper, both left it unpadded. Open.
0xAFF30 State1 | - | NONMATCHING (59, unchanged) | 0 | not touched

How I found the cause
- The original's alignscan marks on Slot0 0xAF960 (realign8, a provider). It has six callees. The four that pad or are aligned (State0, State1, State4, PollPrompt) all call CDDD0 0xCDDD0 or SetPromptTexts 0xCBE40. The two marked "MIXED" (State3 0xB03B0, PollAccept 0xB0160) call nothing but Poll 0xCD2A0, CCC90 and Play 0x141010. So Poll, CCC90 and Play are not W, and Slot0 does not align for State3.
- OnlineSetLeavePrompt 0xB01F0 and State4 0xB0270 pad in the game. Their only candidate W callees are CCC90 and SetPromptTexts, so SetPromptTexts is W: realign16 (CVec4) plus a deleted 8-class object.
- Experiments (scratch in build/agent_esc96/, C_vt_003ABE14 harness):
  * W CCC90 (old default): State3 is 33, the other 9 MATCH.
  * CCC90 without the CVec2 (sv20_02's NOTW): State3 MATCH, but Slot0 loses `and esp,-8` and 8 others break. A deleted double in CCC90 behaves exactly like the CVec2.
  * NOTW, plus State3 called from an ALIGN_PROVIDER helper: State3 still MATCH, so being AE alone does not cause the pad.
  * CCC90 that is only NEED (calls a non-pinned W leaf and pads itself): same as NOTW. NEED is depth 1, so callers of a NEED-only function do not pad.
  * NOTW plus SetPromptTexts W (a deleted double next to its CVec4): State3 MATCH, Slot0, SetLeavePrompt, State4 and PollPrompt all MATCH. 10/12; 0xAFC00 worse, as above.
  * The same model as the default for all frontend/online drivers lost 7 matches: 0xB44D0 and 0xB4520 (C_vt_003ABE34), 0xA98E0 (C_vt_003ABE74), 0xA5E70 and 0xA5E30 (C_vt_003AC0C0), 0xA8E60 and 0xA93B0 (online_004). So it is opt-in per driver.

Before/after counts (progress.py --force online; per-function compare of all 532 online results, only one change: 0xB03B0 differs -> MATCH)
- frontend/online/C_vt_003ABE14.cpp: 9/12 -> 10/12
- every other online TU: unchanged (all 46 TUs in the "online" filter were rebuilt)
- frontend/flow/C_vt_003AC150.cpp (includes online_standins.h): 8/16 -> 8/16 (--force)
- frontend/screens/screens_013.cpp (includes online_standins.h): 1/2 -> 1/2
- The new code is all under #ifdef ONL_FAITHFUL_W, which only C_vt_003ABE14.drv.cpp defines. For every other includer the preprocessed text is unchanged.

New matching rules
- (esc96) Read a callee's W class off the provider's callee marks. Callees of a provider that are not aligned for (alignscan "MIXED") call no W function. A stand-in that is W there gives those callers more than a pad: it also gives them a fixed frame, which keeps a callee-saved parameter register live and CSEs a constant into it (0xB03B0: `push edi ... pop edi` around Poll in the game; ours kept EDI). In docs/research/ltcg-matching.md "esc96" and docs/RULES.md (Alignment frames).
- A realign16 function (`and esp,-16`, CVec4) can also be W. Model it with a deleted double next to the CVec4: SetPromptTexts 0xCBE40.
- NEED through a callee does not make a caller pad (NEED is depth 1, as align.h says). In our compiler, Slot0's provider count (>= 4) counted callees that are only NEED.

Split corrections: none.

Merge items for header owners
- harness/frontend/online/online_standins.h: ONL_FAITHFUL_W selects the game's classes (CCC90 not W, SetPromptTexts W). Open work, per TU: migrate the other drivers (C_vt_003ABE34, ABE74, AC0C0, online_004 first) by adding the W objects their own targets imply. Examples: A84A0's `sub esp,8` AE frame suggests it is W in the game (it is what makes 0xA93B0 pad). 0xA5E70 is reached only by tail jumps from 0xA5E30. Then retire the W CCC90 default.

Proposed symbols.csv rows: none (all addresses already named).

Files changed
harness/frontend/online/online_standins.h
harness/frontend/online/C_vt_003ABE14.drv.cpp
src/frontend/online/C_vt_003ABE14.cpp
docs/research/ltcg-matching.md
docs/RULES.md
