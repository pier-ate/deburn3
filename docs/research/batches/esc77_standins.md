esc77_standins report

== Step 1: tool ==
tools/standinaudit.py --conv  (new mode in the existing esc35 audit tool, sharing its definition/VA parsing)
  python tools/standinaudit.py --conv [--tu <substring>] [--jobs 4] [--top N] [--all] [--out tsv]
- No rebuild: reads progress.py's latest per-TU build (build/harness/src__<tu>/case.dll + case.map), so the whole
  tree takes ~40 s with --jobs 4 (convprobe.analyse in-process, one XBE image per worker). STALE column = DLL older
  than a TU file (mtime).
- Stand-ins = definitions in the TU's harness files + harness headers/.cpp they include (not src/, not .nogl.cpp,
  not HarnessEntry/Call*/Drive*). VA from: 0x... on the definition line or a comment line right above; a one-line
  declaration in include/ or harness headers whose trailing comment starts with the address; a unique name in
  symbols.csv / src FUNCTION annotations.
- DIFF parts: regs / xmm / ret / stack; `stack?` = caller-pop stand-in reading a subset of the slots (CONV_STACK'd but
  unread param, varargs CRT): benign, excluded from the ranking. Registers the original only forwards into non-LTCG
  code (e.g. a `push ecx` slot in XAPI 0x1D1608 under RwStreamSetState 0x1F93C0) are not inputs; the original's
  "maybe" registers match either way.
- Output: build/reports/standinaudit.tsv: tu, standin, va, how, orig_conv, build_conv, status, nm_callers,
  target_callers, nm_caller_vas, stale, defined (file:line).
- convprobe.py fix: `or r32,-1` / `and r32,0` no longer count as register reads (0x155330 starts `or ecx,-1`: the
  CMusicPlayer::Func_155330 stand-ins of 10 TUs were false DIFFs with 12 NONMATCHING callers).
- Two VA-resolution bugs fixed during the run (a declaration regex spanning lines gave CFeFade::Reset 0x636D0 instead
  of 0x63670 in 39 TUs; a comment two lines above was read as the definition's address).

== Audit totals (final run, fresh builds, rows = TU x stand-in) ==
stand-in definitions checked: 16726 (522 TUs; 1 TU without a build)
with a known VA: 9928 (6798 without)
SAME 4683 | DIFF 1636 (194 only stack?) | INLINED (no out-of-line copy) 3602 | AMBIG 7
DIFF rows with >= 1 NONMATCHING caller: 409

== Ranked DIFF list (top 30; sum of NONMATCHING callers over TUs, number of TUs, stand-in|va|parts) ==
10  5  CFeSpriteDef::SetupTextBox|0x1c2790|DIFF:regs   (this EAX vs ESI; SAME form exists in 11 other TUs, e.g. C_vt_003ABE34.enter.cpp:63)
6   4  IntToWStr|0x1b2ef0|DIFF:regs+stack
5   4  SetCarMatrix|0x10a440|DIFF:regs
5   2  CHudSprite::SetPromptText|0x5aa60|DIFF:ret     (ret 0x18 vs 0x24: three params dropped/unpinned)
5   1  Draw2DRects|0x1c7430|DIFF:stack
5   1  FlowShotSetup|0x159e80|DIFF:regs
4   4  C_vt_003AB4A0::Refresh|0xd3af0|DIFF:regs        (fixed in flow_003; still ESI in 4 other TUs)
4   4  strncpy|0x243880|DIFF:stack
4   3  C_vt_003AB478::Setup|0xb8850|DIFF:regs+ret
4   3  C_vt_003AB4C0::SetHelp|0xca090|DIFF:regs+ret
4   3  FormatTime|0x63fd0|DIFF:xmm+stack
4   3  LookBasis|0xbfb50|DIFF:regs+stack                (not a stand-in problem, see below)
4   2  C_vt_003AB538::Func_D0890|0xd0890|DIFF:regs
3   3  C_vt_003AB558::Setup|0xf0ea0|DIFF:regs
3   3  CFeLoader::Func_154A0|0x154a0|DIFF:regs         (fixed in flow_003; other TUs remain)
3   3  CNetSession::Func_FCB90|0xfcb90|DIFF:regs
3   3  CNetSession::Func_FE4D0|0xfe4d0|DIFF:regs
3   3  FormatWithText|0x62b00|DIFF:regs
3   2  _snprintf|0x243816|DIFF:stack
3   2  C_vt_003AB498::Setup|0xd0150|DIFF:regs
3   2  C_vt_003AB4C0::SetHelpOne|0xc9f10|DIFF:ret       (fixed in flow_003 with a CL shift use; C_vt_003ABE4C remains)
3   2  CFeCamera::Setup|0x1c57c0|DIFF:regs+ret
3   2  CFeNode::AddChild|0x1c1530|DIFF:regs
3   2  CFeStreamVoice::Open|0x1cb6c0|DIFF:regs
3   2  CRoadSeg::Point|0x174740|DIFF:regs
3   2  CStateMachine::SetState|0x146e0|DIFF:regs
3   2  CVehicle::SetVelocity|0xffc80|DIFF:stack
3   2  D3DDevice_SetVertexShaderConstant1|0x34f840|DIFF:regs  (CIL library: link d3d8ltcg, RULES recipe 17)
3   2  GetCarId|0x158aa0|DIFF:regs                       (fixed in flow_003; other TUs remain)
3   2  IntToWStr|0x1b2ef0|DIFF:regs
Full list: build/reports/standinaudit.tsv (sort: DIFF first, by nm_callers).

== Fixes (harness only; score = harness --score all total of the TU, lower is better) ==
| TU | stand-ins fixed (now SAME) | matched before -> after | score before -> after |
| frontend/flow/flow_003 (stepb.cpp) | Func_154A0, C_vt_003AB4A0::Refresh, Func_1E5C0: ESI->EDI (later local takes ESI); GetCarId ECX (shift count); SetHelpOne b->CL, ret 8->4 | 2/7 -> 2/7 | 2302 -> 2254 (0x655A0 351->307, 0x65BF0 325->319, 0x64BD0 1369->1371) |
| debug/entitymgr (lobby/prep/world/water/prepare.cpp) | PushRenderTarget, CCoronaFx::ResetAnchor, CAppState::DrawDebug (EDI part), CHud::Construct: ESI->EDI; CHud::Setup, CEnvironment::LoadStep, CStreamPool::Open, ResetEntityTable: ESI->EBX (recipe 5 loop); LightVolumeDrawInstances: CONV_STACK all 4 (was EAX/ECX/EDX+1, game stdcall ret 0x10) | 25/39 -> 25/39 | 5853 -> 5476 (0x1ADA40 229->101, 0x1ADD60 467->294, 0x1AA100 411->377, 0x1AE340 296->281, 0x1ACE00 247->223) |
| vehicle/vehiclemodel (p217/p289/p349.cpp) | CLock::TryAcquire (matched leaf body from game/locks.cpp), ClearRecordSpeed (game shape, records=EDX), CIdList::IndexOf (this=ECX, ret 8), CIdList::GetVehiclePath (out=EAX), CLoadQueue::Load (+CONV_STACK(name), ret 0x14), CB3Score::Prepare (this EDI), CB3FinishedScore::Prepare (this EAX); CInput::SetLargeHold partly (xmm0 and this register now; player still on the stack) | 21/34 -> 21/34 | 2462 -> 2416 (0x18D0E0 288->248, 0x18CBC0 720->715, 0x18D790 137->136) |
| hud/hud_012 (show.cpp) | SetupTextBox: tried a third `this` use after the call, no change; reverted | 5/8 | - |

Matches gained: 0. Matches lost: 0. Full progress.py --jobs 4 (473 TUs rebuilt, 679 s): 2624 matched / 4247
attempted (whole tree), per-function compare against build/esc77_before.json: no MATCH status changed, no TU build
error appeared; `python build/pfcompare.py build/esc77_before.json`: matched 2626 -> 2626.

Not fixable at the stand-in: LookBasis 0xBFB50: the game passes the hidden return slot in EBX; the real body
(carstats.cpp, NONMATCHING) gets it on the stack too, so it is the callers' alignment context (R7d/esc43), not the
stand-in. 0x1309F0/0x1293D0 (p599) stay with it.

== New matching rules ==
- R6h (esc77, RULES.md + ltcg-matching.md "esc77"): run `standinaudit.py --conv --tu <tu>` before working a
  NONMATCHING caller; recipes that turned DIFF into SAME: EDI = add a later local live across the same calls (it
  takes ESI); EBX = recipe 5 loop; all-stack = CONV_STACK every param; byte-width first use -> shift count (CL);
  a movsx/byte store of another param stealing EAX -> store the wanted param first; a leaf original stood in by a
  g_fp() body -> copy the matched src body. Stand-in convention fixes moved scores (0x1ADD60 467->294) but gave no
  MATCH in this round: the remaining caller diffs are in their own bodies.

== Split corrections ==
none.

== Merge items for header owners ==
none (no shared header changed). Batch candidates: the remaining 409 DIFF rows, starting with the ranked list; the
same stand-in is often SAME in other TUs (copy that form, e.g. SetupTextBox from C_vt_003ABE34.enter.cpp:63).

== Proposed config/symbols.csv rows ==
none.

== Files changed ==
tools/standinaudit.py
tools/convprobe.py
CLAUDE.md
docs/RULES.md
docs/research/ltcg-matching.md
harness/frontend/flow/flow_003.stepb.cpp
harness/debug/entitymgr.lobby.cpp
harness/debug/entitymgr.prep.cpp
harness/debug/entitymgr.prepare.cpp
harness/debug/entitymgr.water.cpp
harness/debug/entitymgr.world.cpp
harness/vehicle/vehiclemodel.p217.cpp
harness/vehicle/vehiclemodel.p289.cpp
harness/vehicle/vehiclemodel.p349.cpp
(build-only: build/esc77_before.json, build/reports/standinaudit.tsv, build/agent_esc77/*)
