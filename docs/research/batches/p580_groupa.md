p580_groupa report

1. 0x80BD0 CExtrasCredits::Show
   - include/frontend/flowscreens.h: Show() now bool (the game does mov al,1 / ret 4).
   - harness/frontend/flow/C_vt_003AC138.drv.cpp: stand-in now bool, returns true (counts unchanged).
   - src/frontend/screens/C_vt_003ABFB4.cpp: body out of `#if 0`, now under `#if defined(B3_MVP) || defined(B3_FINAL_DRAFTS)`
     (the harness has no stand-ins for its 14 callees, so not harness-visible). The draft had never been compiled; fixed:
     added includes frontend/flowscreens.h and frontend/felobby.h, CFeHeapLayer .m_kind -> .mode, widget+0x10 CVec4 copy via
     RawAt<CVec4>. Disassembly 0x80BD0-0x80DCF re-read against the body; offsets agree. Annotation text updated.
   - Only call site: src/frontend/flow/C_vt_003AC138.cpp:59 (result ignored).
2. 0x1AE340 EntityMgr_Prepare (src/debug/entitymgr.cpp)
   - The real-name body (formerly #ifdef B3_MVP) is now the annotated one, under `#if defined(B3_MVP) || defined(B3_FINAL_DRAFTS)`.
   - Removed MVP glue: Mvp_ViewComposite use (now g_graphicsManager.CompositeView directly), the B3_MVP_NO_ENV_CUBE and
     B3_MVP_DEBUG_CLEAR switches.
   - Fidelity fix from the disassembly (0x1AE629-0x1AE698): the blur tail had dropped the 2P-crash-setup / IsShowingReplay /
     session slot 41 / g_tracker branch (goto done); restored from the old address-stand-in version.
   - The old B3_ENTITYMGR_PREPARE_BODY version (address stand-ins, never defined) is left in place but its FUNCTION annotation
     removed (it is only a harness experiment); deleting it was not done (large exact-match edit); can be removed later.
   - MVP link: python tools/mvplink.py --out build/mvp_p580: 0 compile failures, 0 unresolved, link_rc 0, traps 216 (<= 217).

TU counts (progress.py), before -> after: entitymgr 24/39 -> 24/39; C_vt_003ABFB4 2/3 -> 2/3; C_vt_003AC138 3/4 -> 3/4.
Whole tree 2609 matched before and after (full progress run after last edit; 4245 -> 4247 attempted from the 2 newly annotated drafts).

Final link (build/finallink_p580; finallink ended xbe_finalize rc=1 as usual, traps 227):
   finaldiff harness MATCH row: identical 894 / masked-equal 1314 / differs 378 / not emitted 21
   totals: identical 896, masked-equal 1330, differs 1989, not emitted 31 (esc64 baseline 880 / 1150 / 2185; other agents' src changes may be included)
   finalclass: A boundary-affected 15 fns 5104 bytes (esc64 baseline 264); Aw 0; B context-complete 363 fns 116976 bytes.

Context-pack notes: none used. Note tools/ltcgfull imports capstone so `python -I` cannot run it; use plain python.

Files changed:
include/frontend/flowscreens.h
harness/frontend/flow/C_vt_003AC138.drv.cpp
src/frontend/screens/C_vt_003ABFB4.cpp
src/debug/entitymgr.cpp
build/agent_p580/c1.py (scratch)
