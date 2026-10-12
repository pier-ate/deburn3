p586_alias report

Summary: 3 aliased callers unified (RetireFinishedSlots, BreakerAddHit, SCarPartFx::Func_1318F0); 15 candidates skipped with
reasons. No harness MATCH lost (whole-tree per-function compare against build/agent_p586/before.json, 521 TUs: no change).
About 62 tool calls.

Per candidate (link entry before = build/finallink_m2; after = build/finallink_p586)
- RetireFinishedSlots 0x111850: before: this on the stack ([ebp+8], push esi/edi/ebx). Unified: entitymgr.cpp called it as
  EntityBankPost_111850(void *) (alias); now declares `struct CRetireView; void RetireFinishedSlots(CRetireView *)` and calls
  it. After: this arrives in a register (EDI; the game has ESI), body diff is now the register home only. Harness: 24/39 unchanged.
- BreakerAddHit 0x17E150: before: arguments on the stack. race_001.cpp declared a second overload (CBreakerState*, int); now
  calls the fxtypes.h one `BreakerAddHit((C_vt_003B122C *)&g_breakerState, (char *)best->m_car)`, local declaration removed;
  race_001.standins.cpp stand-in changed to the real signature. After: entry is state=EAX, car=ECX as in the game; the diff left
  is the store schedule (movss placement). race_001 19/41 unchanged.
- SCarPartFx::Func_1318F0 0x1318F0: before: reached via the __stdcall 3-arg alias Func_1318F0Part. vehiclemodel.cpp now always
  makes the real member call (the B3_MVP branch was already this); alias declaration removed; vehiclemodel.p349.cpp stand-in is
  now the member. After: entry differs slightly (an early `mov ebx,[ebp+8]`, was `push esi` mismatch later): neutral. vehiclemodel
  21/34 unchanged. Kept (matches the MVP shape, removes the alias), but no clear final-link gain.
- BreakerIdBody 0x17DF50 / BreakerId: SKIPPED (tried and reverted). Unifying the three callers made BreakerRefresh 0x17E0C0
  lose its harness MATCH (13 -> 12 in fx/C_vt_003B122C): our body takes state=ECX car=EAX (annotated), so an in-TU real call gets
  the wrong registers; the harness stand-in BreakerId only exists to supply the original convention. Needs BreakerIdBody to match first.
- KeyLookup 0x175570 (alias KeyLookupP, race_001.cpp x2): SKIPPED (tried and reverted). Real first parameter is `unsigned short`;
  the game passes a pointer in ECX. Calling KeyLookup((unsigned short)(unsigned)&idx, ...) emits `lea cx,[esp+8]` and loses
  Func_166C30 (race_001 19 -> 18). Needs the shared declaration in include/camera/cameratuning.h changed to a 32-bit first
  parameter (not allowed: header owners).
- Vec4LerpPlain -> Lerp 0x340E0: SKIPPED. The real function is hand __asm and Lerp is a header inline (callers would inline
  it, not call it); the convention (ret slot EAX, caller-pop) exists only via the alias stand-ins.
- DrawSplitBar 0x48430 (HudDrawBar): SKIPPED. Address-taken callback (stored in ->draw); declared convention is right, the
  entry difference is body-level (`and esp` frame).
- ShowDiscError 0x214B0, Func_61FC0 0x61FC0 (SetupFrontEnd), HudLoadSignTextures 0x4DD00 (Func_4DD00), RenderStreamCube 0x1ADA40
  (_Mvp_RenderStreamCube alias, MVP-only name), Func_109560 0x109560 (int/float overload views of one thiscall function): SKIPPED:
  link entry already has the original's convention (diff starts in the body). Func_109560 additionally: esc53 cost 0x106D00.
- DvdFTell 0x1B35F0 (identical), Func_FD710 0xFD710 (identical), NotifyLobbyEvent 0xFD720 (masked-equal), ResetBlurPassStates
  0x39140 (masked-equal), SetupBlobShadow 0x43350 (masked-equal): SKIPPED: already right in the link.
- SetItemOn 0xF0CB0: SKIPPED: C_vt_003AB4C8.cpp belongs to esc69.

TU counts (python build/agent_p586/tu.py cmp: per function, before.json vs after): no TU changed.
  debug/entitymgr 24/39, race/race_001 19/41, vehicle/vehiclemodel 21/34, fx/C_vt_003B122C 13/21, vehicle/vehicle_012 0/4
  (the last two were edited and reverted).

Final link (build/finallink_p586, ran to rc=0: pass 2 unresolved=0 duplicates=0)
  The link had 1 compile failure: src/frontend/widgets/C_vt_003AB4C8.cpp (esc69's SetItem redefinition at
  include/frontend/C_vt_003AB4C8.h(30)), so the whole-link numbers (MATCH identical 900 / masked-equal 1192 / differs 493 /
  not emitted 21) are NOT comparable with finallink_m2 (912 / 1313 / 365 / 21); fdcmp shows ~100 unrelated frontend functions
  "worse" from the tree drift and the missing SetItem. A clean comparison needs a re-link once esc69's file compiles.
  Per target: see the entries above.

New matching rules
1. An alias fix only works if the real function matches in its own TU. If its own body carries a different register choice
   than the game (BreakerIdBody: state=ECX car=EAX), unifying the in-TU callers moves their harness match away: the stand-in
   under the alias name was supplying the game's convention. Fix the body first.
2. A `unsigned short` hint parameter filled from an address (KeyLookupP vs KeyLookup) cannot be unified by casting at the call
   site: it becomes `lea cx`. The declaration must be a 32-bit type.

Merge items for header owners
- include/camera/cameratuning.h: KeyLookup first parameter `unsigned short idxHint` would need to be `unsigned` (or add a
  pointer-typed overload name-compatible) so race_001.cpp's two KeyLookupP calls can be unified (then drop KeyLookupP in
  include/race/flowrecord.h).
- include/fx/fxtypes.h: BreakerId (line 39) stays until BreakerIdBody matches; nothing added.

Proposed symbols.csv rows: none.
Split corrections: none.
Pack/doc issues: the candidate list in the task did not say that harness --only does not filter output; use `--show > file`.
  tools/harness.py takes the TU's src, drv and all drv-sibling stand-ins (see progress.py), not the drv alone.

Files changed
src/debug/entitymgr.cpp
src/race/race_001.cpp
src/vehicle/vehiclemodel.cpp
harness/race/race_001.standins.cpp
harness/vehicle/vehiclemodel.p349.cpp
