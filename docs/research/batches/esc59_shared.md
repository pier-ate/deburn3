esc59_shared report (group 3 of esc58: a draft's body changes code shared with its neighbours)

Outcome: 4 of 8 members solved (draft harness-visible AND neighbour still MATCH); 3 reclassified as group 1
(matching work on the draft's entry), 1 not attempted. No MATCH lost in any touched TU.
Before: build/esc59_before.txt / build/esc59_before.json (2596 matched / 4245 attempted / 4269 game).
After: touched TUs rebuilt with --force (per-function compare vs esc59_before.json, build/agent_esc59/cmpjson.py):
  vehicle/playercarrumble 24 -> 24 (0x123000 symbol not found -> differs)
  audio/C_vt_003AD188     42 -> 42 (0x1407B0 symbol not found -> differs)
  frontend/screens/C_vt_003AC044 2 -> 2; frontend/widgets/C_vt_003AB4E0 23 -> 23 (0xBE250 now the real draft);
  frontend/screens/C_vt_003AC03C 4 -> 4 (includes C_vt_003AB4E0.cpp); render/render_020 2 -> 2 (restored).
  No full progress.py and no finallink at the end (the coordinator ended the run at the turn limit). The
  whole-tree totals printed by the partial runs moved because of other agents' concurrent work, not these edits.

va | size | status | attempts | note
0x123000 Mvp_CrashParts_123000 / 0x1202A0 | 0x783 | SOLVED (draft differs, 0x1202A0 MATCH) | ~14 | Module-size effect, not the draft body: bisecting the draft and an unrelated ~20-store probe function in a separate harness file (build/agent_esc59/probe4.cpp) both flip 0x1202A0 (one `imp += c0*f` left as an out-of-line CVec4::operator+=, type ECX->EDX). The final link (finallink_esc57b, ours 0x10E320) has the flipped code. Fix in 0x1202A0: `imp = Vec4Add(imp, c0 * f)` (MATCH both with the draft hidden and visible). B3_MVP guard removed.
0x717B0 OpenCarShow FeSetScreenHeader call / FormatOneString 0x72290 | - | SOLVED (the original's call is in; 0x72290 MATCH) | 2 | esc57/esc44: the aligned OpenCarShow's direct call took EBX below it (WStrFormat arg4). Wrapper `static __forceinline CallSetScreenHeader`. Without the wrapper: 1/6 (reproduced); with it: 2/6.
0x1407B0 PlayAward / Play 0x141010, StartTakeLoop 0x13F2C0 | - | SOLVED (draft differs, both MATCH) | 2 | The driver's PlayAwardAligned held a CVec4, so EBX was taken from 0x1C9E50 inside Play (esc57). The game's caller 0x54700 is realign8, so the driver now uses CONV_ALIGN_NEED(). B3_MVP guard removed; the driver calls PlayAwardAligned().
0xBE250 Func_BE250 / FeVehicleIndexInClass 0xBCA70 | - | SOLVED (draft visible, 0xBCA70 MATCH) | 3 | CountOfClass 0x1574A0's this left EBX because BE250's direct callers hold CVec2s; the four calls now go through `static __forceinline FillEntries`. Guard is now `#ifndef HARNESS_STANDIN_BE250` (C_vt_003AC03C's driver includes the .cpp, so the define was added there); the pages.cpp stand-in was removed.
0x118E60 / 0x118E30 | ~0x8C0 | not solved (group 1) | 0 | The game passes src=EDI and dst=ESI to a member-wise SSE copy (CCarStateBlock::operator= plus loops); the draft's memcpy (rep movsd) wants the reverse. Needs the real struct copy.
0x44170 DrawSparkList / DrawSparks 0x44860 | 0x2E9 | not solved (group 1), reverted | 2 | Visible: lib BeginPush is inlined, so the pool param goes to the stack (game: EBX direct, BeginPush called out of line). A 100-function module filler does not change this, so it is not the size effect. Scratch driver: build/agent_esc59/r20drv.cpp.
0xEF600 SetItem / 0xF0CB0, 0xF0CF0 | - | not attempted (group 1) | 0 | x is in XMM5 from the game body's allocation (xmm2 pivX, xmm3 y, xmm6 xr); the draft gives XMM6.
0xD2020 Func_D2020 / D1660, D2A90, D2B90 | - | not attempted | 0 | Out of budget.

New rules (docs/research/final-link.md "esc59", one line in docs/RULES.md)
- In group 3, look for EBX taken by an aligned caller of the draft first (esc57). The fix is the esc44
  wrapper on the draft's call (0x72290, 0xBCA70). Also check that the driver's aligned stand-in matches the
  game caller's alignscan class: realign8 = CONV_ALIGN_NEED, not a CVec4 (0x141010).
- LTCG inlining depends on module size. Extra code anywhere in the harness module, even an uncalled function in
  another file, can push one call site of a header inline out of line. The final link shows the large-module
  form. Test: an unrelated filler (probe4.cpp) flips the neighbour too; then fix the neighbour's source so it
  inlines at every size (0x1202A0: Vec4Add instead of operator+=).

Split corrections: none.
Merge items: none (no shared header changed).
Proposed symbols.csv rows: none.

Files changed (full list):
- src/vehicle/playercarrumble.cpp (0x1202A0 Vec4Add + comment; 0x123000 B3_MVP guard removed, note updated)
- src/frontend/screens/C_vt_003AC044.cpp (CallSetScreenHeader wrapper; the call no longer under B3_MVP)
- src/audio/C_vt_003AD188.cpp (PlayAward B3_MVP guard removed, comment)
- harness/audio/C_vt_003AD188.drv.cpp (PlayAwardAligned: CONV_ALIGN_NEED instead of a CVec4; call enabled)
- src/frontend/widgets/C_vt_003AB4E0.cpp (FillEntries wrapper, 4 calls; BE250 guard -> HARNESS_STANDIN_BE250)
- harness/frontend/widgets/C_vt_003AB4E0.pages.cpp (BE250 stand-in removed)
- harness/frontend/screens/C_vt_003AC03C.drv.cpp (#define HARNESS_STANDIN_BE250)
- docs/research/final-link.md (section esc59)
- docs/RULES.md (one esc59 line)
Touched and restored: src/render/render_020.cpp (guard line back to `#if defined(B3_MVP)`).
research/esc59_shared/: created, empty (the labs ran as build/agent_esc59/ scratch: bisect.py, probe4.cpp,
probe_big.cpp, r20drv.cpp, v1202.txt, var/*.log).
