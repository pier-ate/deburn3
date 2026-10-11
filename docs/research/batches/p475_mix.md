Batch p475_mix report

va | size | status | attempts | note
0x00177B90 | 0x561 | NONMATCHING | 2 | CAIPlanner::CalculateEdgePosition (src/ai/ai_016.cpp). MVP draft promoted to real harness-visible source (the #ifdef B3_MVP block now ends before it; its driver stand-in in harness/ai/ai_016.drv.cpp deleted; first lane test uses RoadLaneCheck 0x1785C0, walk loop uses inlined NearLaneCheck, as in the disassembly). Semantics unchanged from the draft. Differs: the game keeps node216=EBX, seg=EDI, lane=ESI, cur/curSeg in [esp+0x1c]/[esp+0x14]; ours homes them differently, so every block shifts (3600 diff lines, whole body). ai_016 stays 43/81 (no regression; 0x176AF0 caller already differed). Candidate for the permuter / a body-shape pass (declaration order of seg/lane/node216).
0x00078DD0 | 0x550 | NONMATCHING | 2 | CScreenView2A08::Func_78DD0 (now returns bool, mov al,1), defined in src/frontend/screens/C_vt_003AC0F8.cpp (placed at file end: uses PickRandomTrackA/InRegion, TrackRegionOf). Logic follows the disassembly in full. Differs: `this` arrives on the stack here (game this=EBX direct, value=EAX, frame sub esp,0x28 without and esp), so homes/frame differ everywhere; 651 -> 615 diff lines after making the unlocked-cars loop a do-while (rolled). Other 8 TU matches unchanged (8/12).
0x000A4220 | 0x565 | not-attempted | 0 | CFeSprite draw callback (no direct callers, 4 stack args: [ebp+8] CVec2*, [ebp+0xC] CVec2*, [ebp+0x14] cell/ctx*, two SetImage calls with g_feIconUVs[2]/[3], g_46469C texture, call through sprite.draw). Stopped at the 70-call budget before a defensible reading of the argument types; no code added to src/frontend/online/C_vt_003ABF34.cpp.

Files changed
- src/ai/ai_016.cpp
- harness/ai/ai_016.drv.cpp (stand-in for 0x177B90 removed)
- src/frontend/screens/C_vt_003AC0F8.cpp
- harness/frontend/screens/C_vt_003AC0F8.drv.cpp (defines SS_FADE/SS_OPEN/SS_REFRESH/SS_D4700, g_fe_559F8C, g_unlocked, g_vehicleIds, a PickRandomUnlocked stand-in, a noinline CallSetup78DD0 helper in HarnessEntry)
- include/frontend/p17_fe.h (CScreenView2A08::Func_78DD0 return type void -> bool)
- harness/frontend/flow/flow_018.drv.cpp (its Func_78DD0 stand-in now returns bool true)

New matching rules
- tryfn on a member promoted from a B3_MVP draft needs the full mangled name on the FUNCTION line; the struct is `PAUCVec4@@` (not VCVec4): check the case.map of an old agent dir when unsure. A bare "FUNCTION: va" followed by a comment mentioning "+0x2444" got parsed as symbol "?+0x2444@@".
- Rolled loop with a retained `cmp eax,-1` guard (IsLocked(i) inlined) = do { } while (i < 100); the for form unrolls x5.

Split corrections: none.

Merge items
- include/frontend/p17_fe.h: CScreenView2A08::Func_78DD0 now bool.
- Func_78DD0 is on the view class CScreenView2A08 (not C_vt_003AC0F8) to avoid touching flow_018's call site; the object is g_screenMgr.m_s2A08, so a later pass could make it a real C_vt_003AC0F8 member (class size <= 0x6C8) with a forwarder.

Proposed symbols.csv rows (not already present, verify)
0x00078DD0,CScreenView2A08::Func_78DD0,function,custom(this=EBX;value=EAX),medium,p475_mix,screen setup: unlocked cars + per-region tracks + menu build
0x00559F8C,g_fe_559F8C,data,,low,p475_mix,front-end screen object compared with g_feCurrentScreen

Context pack gaps
- ctxpack gave class CB3AITarget for 0x177B90 while src/include use CAIPlanner (the mangled name needs CAIPlanner).
- Pack did not say 0x177B90 had an existing MVP draft and a driver stand-in (found by grep).
- 0xA4220: pack lacked argument types and the owning class/vtable for a no-caller callback.
