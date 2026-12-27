# Matching notes: src/frontend/flow/twoplayer.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0006C410 C_vt_003AC1D4::OnMessage

FUNCTION: 0x0006c410 ?OnMessage@C_vt_003AC1D4@@UAEXHHHH@Z
i3s 17 -> MATCH: f38l's / f42l's twin form applied (ENTER calls an equal second function, folded by the linker).
Older notes: block layout, best 17 (esc254 from ddc: `if (c != 3) {..} else ..` ENTER form + `case 0x19: return` 45 -> 23, real-shaped ReleasePlayer stand-in in twoplayer.drv.cpp 23 -> 17): the game keeps a separate FlowStepD copy for result 3 m_18 0/2 (result 0 jumps to it); ours cross-jumps it into the ENTER path's FlowStepD tail; tried before: return-per-arm vs break-per-arm, case orders, per-branch 463C3C stores, CONV_ALIGN_NEED, esc44 forceinline wrapper on ReleasePlayer; esc291: the game's ENTER arm (`cmp c,3; je` to the shared FlowStepC block) is the last block with its own FlowStepD + epilogue, the result-0/result-3 FlowStepD share one block at 0x6C5EE; ours tail-merges all three: ENTER with `return` after FlowStepD, FlowStepD((CFlowSel1D4 *)this) in ENTER, result-3 case 0/2 `return` (all 17), `if (c == 3) { FlowStepC; break; }` first (39))
f7d (17, unchanged): the three FlowStepD tails are all cross-jumped in ours (one copy, in the ENTER block); the game
merges only result 0 / result 3 (copy at 0x6C5EE) and keeps ENTER's. Also 17: ENTER through a `static __forceinline`
helper, a second `me` pointer for ENTER's FlowStepD, result 3's case 1 before cases 0/2, `return` in every result-0/3
arm; an `if (msg == ENTER) {..; return;}` ahead of the switch 244.
f38l (17, source unchanged): the merge is decided on the callee SYMBOL. The four `FlowStepC; epilogue` tails are
not merged on either side, so identical machine code is not what merges; ours merges the three FlowStepD calls in
every return / break combination (8 more forms, all 17; result 0 falling through into result 3's switch: same code).
With ENTER calling a second function (a full copy of FlowStepD, which the harness link folds as /OPT:ICF does) and
result 0's `case 0: FlowStepD(self); return;` the function scores 0 and nothing else in the TU changes
(build/agent_f38l/s6c410_c.py k1; a twin with another body: instructions agree, 2). So the game most likely had two
identical step functions folded at 0x6C720 (its only two callers are in this function). Not applied: a second
definition for one address needs the coordinator's decision.
f42l (17, source unchanged; the twin form is ready in build/agent_f42l/flow_018_twin.cpp): f38l's twin has two
landed precedents in the sibling flow TUs (FlowState130_PromptResult2 0x6F0C0, FlowState164_Mode4 0x6EBA0). With
FlowStepDEnter (FlowStepD's body written a second time) called from ENTER and `return` after result 0's call the
harness scores 17 -> MATCH with 0 lost in the TU, and the link 17 -> 2 (`orig 0x6C720 -> two of ours` without
/OPT:ICF, the precedents' state). Not landed: every relink with it (twin after FlowStepD, in front of it, last
in the TU) flips CXNetLink::UpdateUsers 0x1B64E0 (cg1/online, lowprio; two independent loads swapped, the known
link-order flipper of esc73 / f41b), which the batch's "relink loses 0" rule does not allow. A shared
`static __forceinline` body under two wrappers also matches in the harness but leaves a third copy in the link.
State at g_menuFlow+0x100 (the four/five-item mode menu): entering it refills the menu (or
goes on at once when c is 3); results come from the menu and the name-entry keyboard.
