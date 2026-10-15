esc75_drafts report

Summary: 3 of 17 drafts promoted out of B3_MVP (0x52AB0 CHud::Setup, 0xE8BC0, 0x17F7E0 CoronaFxDraw), all
NONMATCHING real source, no harness MATCH lost; 1 more attempted and reverted with the exact cause written at its
#if (0x44170); 13 not attempted (budget). 0 new MATCH from this task.

Per-function compare (build/pfcompare.py build/esc75_before.json after a full progress.py --jobs 4):
  matched 2622 -> 2623 (the gain, 0x1AE2A0 entitymgr, is a concurrent agent's); LOST: none.
  status 0x52AB0 symbol not found -> differs; 0x17F7E0 symbol not found -> differs.

MVP link (python tools/mvplink.py --out build/mvp_esc75): pass 2 rc=0, unresolved=0, traps=216, duplicates=0.

Final link (finallink.py --data-at-orig --data-redirect --blob-libs --out build/finallink_esc75):
  before (esc74): identical 921 / masked-equal 1385 / differs 1909; harness-MATCH-differs 308
  after  (esc75): identical 922 / masked-equal 1389 / differs 1904; harness-MATCH-differs 308
  per function vs esc74: 6 better, 0 worse: 0x52CE0, 0x53300, 0x53420, 0x538B0 differs -> masked-equal (Setup's
  neighbours), 0x24DF0, 0x1B64E0. 0x52D50 still differs. 0xE8B70 still differs in the final link: there its
  `this` arrives on the stack (`push ebx; push ebp; mov ebp,[esp+0xc]`) where the game has EDI: a final-link
  context cause beyond E8BC0 (E8BC0's caller chain), not investigated.

Files changed:
src/hud/hud_009.cpp
harness/hud/hud_009.drv.cpp
src/frontend/widgets/C_vt_003AB500.cpp
harness/frontend/widgets/C_vt_003AB500.stubs.cpp
src/render/render_006.cpp
harness/render/render_006.drv.cpp
src/render/render_020.cpp
harness/render/render_020.drv.cpp
docs/research/final-link.md
docs/RULES.md
(none of these had uncommitted changes from another agent when I edited them; src/vehicle/vehiclemodel.cpp,
render_010/023, traffic_003 were modified by another agent and I did not touch them)

New rules:
- (esc75) A game callee that realigns itself (`and esp,-8`) although its caller is aligned at the call
  (alignscan: caller at-this-call=A, callee realign8) holds its CVec2 as a temporary stored into a member, not a
  named local. A named CVec2 makes it W, the caller pads for it, and the `and esp` disappears (ResetView 0x538B0
  under CHud::Setup 0x52AB0).
- A caller's own CVec2 locals (W) re-home register params of callees two levels below; moving them into a
  static __forceinline helper (m10/esc44) fixed HudInitLayoutWidgetsA/B 0x53300/0x53420 (player EDX).
- Tooling: check a draft's neighbours from a private copy of the src file (build/agent_esc75/chk.py); the shared
  build/harness/src__<tu> dir gives flaky results while other agents run progress.py.

Split corrections: none.
Merge items: none (no shared header changed).
Proposed symbols.csv rows: none (no new addresses).

Details per draft:

Baseline: build/esc75_before.json (copy of build/progress.json at start).
Final link before: identical 921 / masked-equal 1385 / differs 1909; harness-MATCH-differs 308.

va | size | status | attempts | note
0x52AB0 | 560 | promoted, NONMATCHING (own body: ESI/EDI zero/counter homes) | 6 | hud_009 12/16 kept (0x52CE0/0x52D50/0x53300/0x53420/0x538B0 all MATCH with Setup compiled and called). Causes: (1) Setup's own CVec2 locals made it W -> widget Inits below LayoutA/B got `player` on the stack: CVec2s moved into forceinline HudSetRootRect; (2) ResetView 0x538B0 had a NAMED CVec2 local -> W -> Setup aligned for it, it lost `and esp,-8`: now a temporary stored into the member (esc30 rule), ResetView still MATCH. Driver: CallSetup() { ALIGN_PROVIDER(); g_hud.Setup(); } (game caller 0x26050 realign8).
0xE8BC0 | 3392 | promoted, NONMATCHING (own body) | 4 | C_vt_003AB500 26/61 kept. Cause: E8BC0's 16-aligned body (R11/esc57) re-homed the EBX item parameter of 0xE8A70 two levels down (via SetItemsOfType 0xE8B70, `push ebx` before `call 0xe8a70`), so SetItemsOfType lost its MATCH. Fix: the three SetItemsOfType calls go through `static __forceinline CallSetItemsOfType` (esc44/esc43_traffic). Harness stand-in of E8BC0 removed from C_vt_003AB500.stubs.cpp. Note: p570's earlier test linked the draft next to that stand-in.
0x17F7E0 | 816 | promoted, NONMATCHING | 2 | render_006 3/11 kept. No neighbour cost any more (the p553 reason, types/decls inside the block, was already solved). Driver: HarnessEntry4(fx, view) -> CoronaFxDraw (game 0x1AE4CB pushes both).
0x44170 | 768 | still B3_MVP | 4 | Promoted then reverted: DrawSparks 0x44860 MATCH -> differs. Cause: in the harness module LTCG inlines lib D3DDevice_BeginPush into DrawSparkList; the pressure takes EBX so `pool` comes on the stack (DrawSparks pushes it; game passes EBX). Final link (esc74, ours 0x3F570): BeginPush out of line like the game, only `push ebx; mov ebx,[ebp+8]` differs at entry -> a final-link (R7a) problem, not the body. Cause written at the #if in render_020.cpp.
0xFAE00 | 2576 | still B3_MVP, not attempted | 1 | 26 harness files define their own DrawFePanelEx stand-in next to the net_004.cpp include (p568 note: needs an #ifndef B3_NET004_DRAWFEPANELEX_STANDIN in all of them). Out of budget.
0xD2020 | 2464 | still B3_MVP, not attempted beyond diagnosis | 2 | Final link (esc74, ours 0xC27D0): this=EAX + pos on the stack vs game this=ECX/pos=EAX, frame 0x54 vs 0x44, different call (0xDC0A0 vs 0xED140) right after entry: the body itself is far (R3c: entry registers follow the body allocation); harness drafts-on needs ~25 extern stand-ins. Body-matching work, not an interface fix.
0x18C940, 0xC3E90, 0x1662A0, 0x1659A0, 0x16E5E0, 0x1989A0, 0xEF600, 0x187E40, 0x10DD20, 0x41480, 0x118E60 | - | still B3_MVP, not attempted | 0 | Out of budget. Causes as recorded at each block (esc58/59/60). 0x118E60 needs the real 0xF88-byte member-wise struct (CCarStateBlock::operator= 0x119A10 inside); 0x18C940 also carries a `volatile bool found` that must go before promotion. My first sweep over these TUs (build/agent_esc75/sweep.log) is NOT evidence: it ran in the shared build/harness dirs and with the stand-ins still linked.
