p545_score report

va | size | status | attempts | note
0x00190430 | 0x1eee | MATCH (harness, per-function evidence) | 1 | src/score/score.cpp ResetPlayerSlotsB(): registers the score tuning (82 entries: 36 float, 31 int, 15 float arrays) with the ValueDB. Two static __forceinline helpers (RegisterScoreFloat / RegisterScoreInt) expand RegisterFloat; only CValueRegistry::Register (0x1AEDB0) is a call. TU score.cpp 49/73 (was 48/72); UnregisterScoreTuning 0x192320 still MATCH.

Harness changes (score TU only):
- harness/score/score.valuedb.cpp (new): real src/cg1/valuedb/valuedb.cpp as callee (Register, Apply, IsFileEnabled, Find) plus Notify/sprintf/CFileDevice stand-ins, as boostbar.valuedb.cpp.
- harness/score/score.p510.cpp: removed the Find stand-in (the real one is now included). UnregisterScoreTuning still MATCH.
- harness/score/score.drv.cpp: HarnessEntry k==41 calls ResetPlayerSlotsB().

New matching rules:
- Crash-ratio entry (0x3F73E8): Register flags argument is 2 (push 2), min 0.0, max 1.0 (+4 = max), range flag OR-ed after the call. Int entries store min/max as integer zeros (no xorps), type 1.

Split corrections: none.

Merge items:
- game/gameobj.cpp:471/670 names this function ResetPlayerSlotsB; it really is RegisterScoreTuning. Kept the old name so the existing call resolves; rename declaration, call and src definition together (smoke golden lists ?ResetPlayerSlotsB@@YAXXZ in tools/smoke_golden/*/golden.json).

Proposed symbols.csv rows:
0x00190430,ResetPlayerSlotsB,function,cdecl,high,p545_score,registers the score tuning block 3F73A0..3F75D0 with the ValueDB (really RegisterScoreTuning); MATCH

Pack notes: the pack said "noreturn" for 0x190430; it is a normal void function (ends in ret). The ctxpack disassembly was truncated at 0x190497 (use xbedis in two chunks; xbedis stops ~1330 lines per call). The pack's global list covered all needed externs (they already existed in score.cpp for UnregisterScoreTuning).
