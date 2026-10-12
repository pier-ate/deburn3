p564_promote report: 7 drafts assigned; 6 now harness-visible NONMATCHING ("differs"); 1 kept under B3_MVP (0xEF600) because visibility costs two existing matches; none MATCH. No TU count dropped; whole tree 2596/4245 before and after.

va       | draft                        | outcome | runs
0x0EF600 | C_vt_003AB4C8::SetItem       | KEPT under B3_MVP (annotation updated with the note below). Harness-visible (CONV_STACK_THIS + CONV_STACK_ASM(item,value), bool overloads of SetItem and SetItemOn turned into __forceinline forwarders defined before first use, SetItemOn defined with int `on`, a temporary .setitem.cpp of real callee bodies string_001 + render_010 + track_006, /FORCE:UNRESOLVED) the draft's convention agrees (this/item/value on the stack) and the only difference at the call is x in XMM6 where the game has XMM5 (a real callee stand-in clobbers XMM0-5, so the lowest free XMM is 6). Then 0xF0CB0 SetItemOn and 0xF0CF0 SetSeparatorOn lose their match: their only diff line is `movss xmm6,[g_fe_572104+..]` vs the game's `movss xmm5,..` before the `call 0xEF600` (this, item, value pushes equal). With the old stand-in (XmmBusy5) both match. Reverted fully: src guard restored, driver stand-in restored, .setitem.cpp deleted. | 4
0x0EE710 | C_vt_003AB510::Func_EE710    | PROMOTED, "differs" (?Func_EE710@C_vt_003AB510@@). Guard removed; driver calls g_widget.Func_EE710(); /FORCE:UNRESOLVED. | 1
0x06FDA0 | C_vt_003ABE4C::Slot1         | PROMOTED, "differs" (?Slot1@C_vt_003ABE4C@@). Guard removed (AutosaveBackToAsk helper and includes now always built); driver's empty Slot1 stub removed, driver calls ((CScreen*)&g_screen)->Slot1(); /FORCE:UNRESOLVED. | 1
0x11BE50 | CPlayerCar::Func_11BE50      | PROMOTED, "differs" (?Func_11BE50@CPlayerCar@@). The B3_MVP block around it was split: the declarations (UpdatePlayerControls, g_modeA/B, g_finishKind, Mvp_CrashParts_123000 forward decl, CarGatherContacts, CMvpCarSlots) now always built; the guard re-opens just before Mvp_PlayerCarUpdate_117870 (stays MVP). Mvp_CrashParts_123000 stays MVP (unresolved in the harness). Driver got HarnessEntry4b(CPlayerCar*, int dtBits) calling Func_11BE50. | 1
0x0D0D80 | C_vt_003AB538::Slot0         | PROMOTED, "differs" (?Slot0@C_vt_003AB538@@). Guard removed; driver's empty Slot0 stub removed; CallWidget calls ((CFeWidget*)w)->Slot0(dt bits). Driver already had /FORCE:UNRESOLVED. | 1
0x0E6F60 | C_vt_003AB500::Func_E6F60    | PROMOTED, "differs" (?Func_E6F60@C_vt_003AB500@@). The B3_MVP block (2369..2675) now starts before Func_E8BC0 (still MVP); the summary-row globals, FeSummaryRow and FeClamp04 are always built. Stand-in removed from C_vt_003AB500.stubs.cpp. | 1
0x04A740 | BoostFlameDrawA              | PROMOTED, "differs" (?BoostFlameDrawA@@). Guard removed (block held only this draft and extern decls); CONV_STACK on all six params (all on the stack as the old stand-in); stand-in removed from C_vt_003AB368.flames.cpp; /FORCE:UNRESOLVED added to the driver. The matched caller 0x488A0 BoostFlameFrame is unaffected. | 1

TU counts (before = after, all re-run with --force after the last edit):
 widgets/C_vt_003AB4C8   7/12  = 7/12
 widgets/C_vt_003AB510   2/4   = 2/4
 screens/C_vt_003ABE4C   1/5   = 1/5
 vehicle/playercarrumble 24/58 = 24/58
 widgets/C_vt_003AB538   5/13  = 5/13
 widgets/C_vt_003AB500   25/61 = 25/61
 render/C_vt_003AB368    10/27 = 10/27
Other harnesses that mention the names (stand-ins in their own TUs; none #includes these src files): screens/C_vt_003ABF14 1/3, vehicle/vehicle_001 8/19, vehicle/vehicle_005 9/13 re-run with --force, no error. progress.py --dry: 521 cached, 0 stale.

Files changed (full list):
 src/frontend/widgets/C_vt_003AB4C8.cpp (annotation comment only; net code unchanged)
 harness/frontend/widgets/C_vt_003AB4C8.drv.cpp (net unchanged)
 src/frontend/widgets/C_vt_003AB510.cpp
 harness/frontend/widgets/C_vt_003AB510.drv.cpp
 src/frontend/screens/C_vt_003ABE4C.cpp
 harness/frontend/screens/C_vt_003ABE4C.drv.cpp
 src/vehicle/playercarrumble.cpp
 harness/vehicle/playercarrumble.drv.cpp
 src/frontend/widgets/C_vt_003AB538.cpp
 harness/frontend/widgets/C_vt_003AB538.drv.cpp
 src/frontend/widgets/C_vt_003AB500.cpp
 harness/frontend/widgets/C_vt_003AB500.stubs.cpp
 src/render/C_vt_003AB368.cpp
 harness/render/C_vt_003AB368.flames.cpp
 harness/render/C_vt_003AB368.drv.cpp
 (scratch: build/agent_p564/h.sh, o*.txt; build/reports/p564_promote.txt)

New rules:
 - A harness-visible body with a float register param live across calls (SetItem x, game XMM5) takes the lowest XMM the REAL callee stand-ins leave free; with real-body callees (SetupText, SetImage, SetupFontText ...) it is XMM6, with opaque stand-ins all-stack. A neighbour that matched against an XmmBusy5 stand-in then loses its match on one movss. Stays MVP until the callees' XMM use is matched.
 - A bool overload next to the real int function must be __forceinline (defined before the first in-TU caller), else it is a function of its own and the callers' convention is the forwarder's (item/value in registers, this on the stack); and a draft the game declares with a full int `on` should be the int overload (callers' `movzx` disappears).
 - progress.py output prints each function's diff BEFORE its header line in harness.py --show output (the header closes the block).
Proposed symbols.csv rows: none. Merge items: none. Split corrections: none.
Context-pack gaps: no pack existed for this task; per-TU counts needed `progress.py <tu>` line 2; no helper to run a single TU's harness (build/agent_p564/h.sh does it: src + drv + extras, the progress.py file order).
