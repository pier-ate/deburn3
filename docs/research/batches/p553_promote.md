p553_promote report (partial: tool-call budget used up; 0x2F650, 0x488A0/0x49AD0, 0x1A1E0 not attempted)

va       | draft                          | outcome
0x1662A0 | CFlowPartState::Func_1662A0    | kept B3_MVP (costs Update 0x165940: race_001 19/41 -> 18/41). Harness-visible it builds; this arrives in EDI direct (game: EAX copied to ESI) and p/cur swap registers (game p=EBX, cur=EDI, ours p=ESI, cur=EBX), so 0x165FA0's call becomes `mov eax,esi` and Update loses its `mov edi,esi`. Not the const-6 hoist (esc48_constsched) problem: the diff is the this/p register choice. 1 run, no extra runs (earlier bisect mvploop79/81 found the same). Stand-in and gate restored; a comment in harness/race/race_001.standins.cpp records the 18/41.
0x122D00 | Mvp_GatherContacts_122D00 -> CarGatherContacts | harness-visible NONMATCHING (vehicle/playercarrumble 24/58 before and after). Gate moved (the include "vehicle/crashprops.h" is now outside B3_MVP). Stand-in deleted; new stand-in Func_10ED30 (table=ECX, car=EDX); pin `void *volatile harness_keep_gather = &CarGatherContacts` (PIN_FUNC made the symbol ambiguous: its pin variable name contains the function name). ~335 diff lines: game keeps the 4/6 triangle copies as ROLLED loops (movaps x4 per trip, pointer in ECX, `dec edi`), ours unrolls them under LTCG (RumbleCopy64 helper using CVec4 .v rows made it movaps like the game; memcpy gave rep movsd). 3 runs. Renamed to CarGatherContacts (src only).
0x17F7E0 | Mvp_CoronaDraw_17F7E0 -> CoronaFxDraw | kept B3_MVP, not built. Its types (CCoronaFx, CStreak, CGlowPool, CTrail, CScreenFade) and ~13 callees (Begin/DrawSparks, BeginTrails, DrawGlowPool, Mvp_TrailHistory_38200, Mvp_DrawTrail_367C0, ...) live inside the B3_MVP block of render_006.cpp (lines ~497-798) and the draft omits the 0x34130 streak draws; harness-visible needs those lifted out plus about 13 stand-ins. Only the rename landed (src/render/render_006.cpp, src/debug/entitymgr.cpp decl + call).
0x126D40 | CVehicle::Func_126D40         | harness-visible NONMATCHING (traffic/C_vt_003B1188 14/28 before and after). Gate closed before it, reopened after; file-local copies of the three constants (kBrokenPart*) and decls (AngleBetween, Mvp_Func_107950, includes) outside the gate. Driver: HarnessEntry126D40 (this=ESI, part stack). Stand-ins added: Mvp_Func_107950 (10 stack args, caller-pop), NormaliseLook (stack arg). ~200 diff lines: the game inlines the world-matrix product as SSE (call 0x116E0 + movaps), ours calls Mat3/operator* out of line with rep movsd copies of CMatrix; frame 0x178 vs 0x118. 1 run. Symbol annotation is now the mangled ?Func_126D40@CVehicle@@QAEXH@Z (the unmangled name was "symbol not found").
0x1965F0 | MvpDetectCrashNearMiss -> DetectCrashNearMiss | harness-visible NONMATCHING (score/score 49/73 before and after; ai_003 3/11, ai_016 45/82 no DRIFT). Gate closed before the helper block, reopened after; P_ and g_mvpSlotCars64B380 re-declared outside. Driver: HarnessEntryNearMiss + g_mvpSlotCars64B380 storage. 244 diff lines (the game's CVec4 temporaries stay in XMM, ours spills dwords; p/idx convention not yet checked). 1 run.
0x02F650 | RenderLoadingFrame            | not attempted
0x0488A0 | BoostFlameFrame / 0x049AD0 BoostFlameSide1 | not attempted
0x19A050 | ScoreComboStep                 | harness-visible NONMATCHING (score/score 49/73 before and after). Gate closed before the combo tables/MvpComboAward, file now ends without the trailing #endif. Driver stand-in in score.p131.cpp deleted; data tables g_comboRepeatMsg/Slam, g_comboRepeatPoints/Slam, g_comboEventMsg, g_slamMsgOwn/Victim defined in score.p131.cpp (placeholder values, addresses masked). 231 diff lines (order of the kind/victim loads and the byte flags; not tuned). 1 run.
0x118E60 | Func_118E60                    | kept B3_MVP. Harness-visible (stand-in removed) it is a 0x3E2-dword rep movsd (509 diff lines vs the game's member-wise SSE copy + CCarStateBlock::operator= + two 12 x 0x40 loops) and costs 0x118E30 its match (24 -> 23). Reverted. A faithful body needs the member-wise copy.
0x01A1E0 | DrawRaceMessages              | not attempted

TU counts (before / after):
 race/race_001               19/41 / 19/41 (after restore)
 vehicle/playercarrumble     24/58 / 24/58
 render/render_006           3/11 / 3/11 (unchanged; only a rename)
 traffic/C_vt_003B1188       14/28 / 14/28
 score/score                 49/73 / 49/73
 ai/ai_003 3/11, ai/ai_016 45/82 (include score.cpp in comments only; no DRIFT), vehicle/vehicle_001 8/19 (no DRIFT)

Files changed:
 src/race/race_001.cpp (net unchanged), src/vehicle/playercarrumble.cpp, src/render/render_006.cpp (rename + annotation), src/debug/entitymgr.cpp (rename of the CoronaFxDraw decl and call), src/traffic/C_vt_003B1188.cpp, src/score/score.cpp
 harness/race/race_001.standins.cpp (comment), harness/vehicle/playercarrumble.standins.cpp (CarGatherContacts pin, Func_10ED30 stand-in), harness/traffic/C_vt_003B1188.drv.cpp, harness/traffic/C_vt_003B1188.standins.cpp, harness/score/score.drv.cpp, harness/score/score.p131.cpp
 scratch: build/agent_p553/show.py (runs tools/tryfn.py for one VA and prints only that function's diff block + count)

New matching rules:
 - PIN_FUNC(f) defines `harness_pin_f`, whose name contains f and makes `// FUNCTION: 0x.. f` ambiguous in the harness symbol search: pin a promoted function with a differently named volatile pointer, or annotate with the mangled name.
 - tools/tryfn.py prints the whole TU's diffs; the target's block is the one just before its own status line (build/agent_p553/show.py).
 - Fixed-count contact-copy loops (4 and 6 triangles of 0x40 bytes) are unrolled by our LTCG where the game keeps them rolled; this is the main remaining diff of 0x122D00.

Split corrections: none.
Merge items: none (no shared header changed).
Proposed symbols.csv rows: none (names changed are src-local: CarGatherContacts 0x122D00, CoronaFxDraw 0x17F7E0, DetectCrashNearMiss 0x1965F0; all three could be added as 0x%08X,name,func,...).
Pack gaps: the pack's drafts list does not say that the draft's types/callees sit inside the same B3_MVP block (render_006), which makes a promotion a multi-stand-in job; unmangled names in `// FUNCTION:` annotations are "symbol not found" for member functions.
