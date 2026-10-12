p557_promote report (7 drafts: 4 promoted harness-visible NONMATCHING, 3 kept under B3_MVP because visible they cost matches)

va       | draft                          | outcome
0x1659A0 | CFlowPartState::Func_1659A0    | KEPT under B3_MVP. Visible (stand-in removed): race_001 19/41 -> 18/41, costs Update 0x165940 (this lands in EBX, game ESI; cascade through the body: the game holds a zero in EBX for the `m_20 == 0`, `i180 = 0` and flags-high stores, ours uses immediates). 1 run + diff read; extra runs not spent. Everything restored (19/41).
0x03AAD0 | LightVolumeDrawInstancesLit    | PROMOTED, harness-visible NONMATCHING ("differs"). Mvp_DrawInstancesB_3AAD0 and its wrapper merged into one function with the real signature `__stdcall (char count, const float *m, CLightVolume *lv, char all)` (the callers in src/debug/entitymgr.cpp declare exactly this; unchanged). MVP-only DrawInstances now calls it. Driver: HARNESS-LINK /FORCE:UNRESOLVED plus HarnessEntryLit/HarnessEntryLit2 (call sites like 0x1ACF7F / 0x1ADD12). render/render_010 0/2 before and after (frontend/render/render_010 1/2 unchanged). 1 run.
0x1A2B20 | CTrafficWorld::SpawnOnLink     | KEPT under B3_MVP. Visible (stand-in swapped out, three callee stand-ins Setup 0x1A7210 / CRandomGen::Next / AddCrashedCar added) it is "differs" but costs ReleaseCar 0x1A3970 and AdvanceLink 0x1A5C70: world/trafficmodels 31/66 -> 29/66 (ReleaseCar's this/car re-homed by its second caller). Callee stand-ins saved in build/agent_p557_trafficmodels.spawn.cpp.txt (not in harness/). 1 run, extra runs not spent (p293 tried many forms already).
0x168380 | C_vt_003A9398::OnMessage       | PROMOTED, harness-visible NONMATCHING ("differs", annotation `?OnMessage@C_vt_003A9398@@UAEXHHHH@Z`). Class moved to the new private header include/ai/C_vt_003A9398.h (virtual class, not in a shared header). Driver: HARNESS-LINK /FORCE:UNRESOLVED, global C_vt_003A9398 g_flowState, HarnessEntryMsg calls OnMessage through CState*. ai/C_vt_003A9398 1/2 before and after (Flow_PickSubState still MATCH). 1 run.
0x01C340 | Profile_1C340                  | PROMOTED, "differs". Gate removed; driver's stand-in replaced by a declaration + PIN_FUNC (so ApplyProfile keeps calling it out of line), HARNESS-LINK /FORCE:UNRESOLVED. profile/profile_001 35/47 before and after (ApplyProfile 0x1BE60 still MATCH). 1 run.
0x01D4C0 | Profile_1D4C0                  | PROMOTED, "differs", same change as above.
0x12E4D0 | CPartDyn::Func_12E4D0          | KEPT under B3_MVP. Visible (stand-in removed, /FORCE:UNRESOLVED, PartBoxFit 0x127340 re-gated alone) physics_002 15/58 -> 13/58: Func_12AC70/12ACC0/12AD10 lose their match (Func_14ECB0's pos moves off EBX once 12BEB0 gains the real caller). Tried: __declspec(noinline) on Func_12BEB0's definition, dropping the driver's own 0x12BEB0/0x12C860 calls (no change). Restored (15/58); a short note is in the source.

TU counts (forced runs, before = after): race/race_001 19/41; render/render_010 0/2 (frontend/render 1/2); world/trafficmodels 31/66; ai/C_vt_003A9398 1/2; profile/profile_001 35/47; physics/physics_002 15/58.

Files changed:
 src/render/render_010.cpp, harness/render/render_010.drv.cpp
 src/ai/C_vt_003A9398.cpp, harness/ai/C_vt_003A9398.drv.cpp, include/ai/C_vt_003A9398.h (new)
 src/profile/profile_001.cpp, harness/profile/profile_001.drv.cpp
 Net-zero edits (restored, comment-only differences): src/race/race_001.cpp (race_001.standins.cpp restored to original text), src/world/trafficmodels.cpp (comment on the #if), harness/world/trafficmodels.standins.cpp (restored), src/physics/physics_002.cpp (comment on the gate; PartBoxFit and Func_12E4D0 still gated), harness/physics/physics_002.drv.cpp and physics_002.standins.cpp (restored)
 Scratch: build/agent_p557_trafficmodels.spawn.cpp.txt, build/agent_p557_*.txt

New rules:
 - A virtual-method draft defined only in its src file can be made harness-visible by moving the class to a private header (include/ai/C_vt_003A9398.h) and having the driver instantiate it and call through `CState *`; with `// HARNESS-LINK: /FORCE:UNRESOLVED` its undecompiled callees need no stand-ins ("differs" is the achievable outcome).
 - Pin a real function that a stand-in used to cover with PIN_FUNC in the driver (declaration + PIN_FUNC) so its one caller (ApplyProfile) keeps the out-of-line call and keeps matching.
 - A draft with a wrapper (`Lit` calling a static `Mvp_*` body) becomes the real function by giving the body the wrapper's signature.

Merge items: none (new private header only; nothing existing changed).
Split corrections: none. symbols.csv rows: none.
Pack gaps: no pack existed for this task. harness.py needs all of a TU's files (src, drv, then the other extras) -- progress.py builds that list; there is no single-TU "--show" shortcut.
