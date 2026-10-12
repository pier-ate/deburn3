esc53_names: unify names and signatures across src/ (final-link cause 9)
=====================================================================

Baseline: progress 2596 matched / 4244 attempted (build/esc53_before.txt, build/esc53_before.json)
finallink before: src-other-name 97, traps 322 (161 with VA)

Mismatches handled (old -> new; files touched)
----------------------------------------------
1. FE cell draw callbacks (10 alias rows; render2d_005.cpp definitions are canonical, cdecl, address-only
   uses). Canonical prototypes added to include/cg1/fenode.h. Rewritten with tools/unifydecl.py
   (spec build/agent_esc53/fecell.json) plus hand edits:
     ?FeDrawCell@@YAXXZ, ?FeDrawBlank@@YAXPAX0@Z, ?DrawFeCellFitB@@YAXXZ,
     ?DrawFeCellFitB@@YAXPBUCVec2@@0PAGPBXPAUCFeStyledCell@@@Z     -> DrawFeCellFitB(..., const CFeIconXform *, CFeStyledCell *) 0x1C3750
     ?FeDrawCellText@@YAXXZ, ?FeDrawBlankText@@YAXPAX0@Z            -> FeDrawCellText(CVec2 *, int, CFeStyledCell *) 0x1C4750
     ?DrawFeCellFitA@@YAXXZ        -> DrawFeCellFitA(...) 0x1C3A80
     ?FeDrawCellTextA@@YAXXZ       -> FeDrawCellTextA(...) 0x1C4850
     ?DrawFeCellTextXformA@@YAXXZ  -> DrawFeCellTextXformA(...) 0x1C3DB0
     ?DrawFeCellTextFit@@YAXXZ     -> DrawFeCellTextFit(...) 0x1C4030
   Uses that stored into `void (*)()` fields now cast: `= (void (*)())DrawFeCellFitB;` (no codegen change).
   Harness stand-ins renamed/re-signed (C_vt_003ABF34.drv's duplicate FeDrawCellText removed: rows.cpp has one).
   Result: 0 lost, 0 gained (all 27 TUs rebuilt; online_004/ABE34 failures in the first run were
   parallel-build file races, clean on rerun).
2. ?CarAOf/CarBOf@@YA_KPAUSProfileRecord@@@Z -> const SProfileRecord * (0x1BAB0/0x1BBA0, profile_001.cpp).
   src/frontend/online/C_vt_003ABF9C.cpp, harness/frontend/online/C_vt_003ABF9C.b1a70.cpp.
3. ?TrackRecords/EventRecords@@YGPADPAUSGameProgress@@HH@Z -> STrackRecords*/SEventRecords* __stdcall
   (SRecords *, CgsID) (0x1EF80/0x1EFB0, profile_002.cpp). ABF9C callers use two forceinline helpers
   TrackRec/EventRec reading the id as one CgsID (same pushes). Same two files as 2.
4. ?Func_1E1A0/Func_1E2B0@@...PAUCProfile@@... -> SProfileRecord * (the opaque CProfile renamed to
   SProfileRecord via unifydecl, spec build/agent_esc53/profile.json): src/assets/assets_010.cpp,
   assets_011.cpp, include/assets/events.h, src/frontend/widgets/C_vt_003AB4D0.cpp, harness/assets/
   assets_010.drv.cpp, assets_010.standins.cpp, assets_011.drv.cpp, assets_011.standins.cpp,
   harness/frontend/widgets/C_vt_003AB4D0.drv.cpp.
5. ?Func_1CB900@CStreamVoice@@QAEXXZ -> Func_1CB900b (bool; 0x1CB900): the void view deleted from
   include/audio/trackaudio.h; callers src/app/feloadtask.cpp, src/audio/audio_015.cpp; stand-ins
   harness/app/feloadtask.music.cpp, harness/audio/audio_015.callees.cpp now bool + return true.
6. ?FlowProjectCars@@YIXHPAUCCamPathObj@@PAUCFlowRecord@@PAM2@Z -> (CFlowPathV *, CFlowRecordV *)
   (0x165140, race_001.cpp): src/camera/C_vt_003A93BC.cpp (casts at the call), harness/camera/C_vt_003A93BC.drv.cpp.
7. ?HandleJoinInfo@@YAXPAUCNetMsgHeader@@... -> CNetMsgJoin * (0xFDBA0, net_013.cpp; address only):
   src/net/C_vt_003AC6E8.cpp, harness/net/C_vt_003AC6E8.drv.cpp.
8. ?Draw2DPoly@@... -> Draw2DTexturedStrip (0x1C7710, render2d_006.cpp; same signature). Renamed in
   src/cg1/render2d/render2d_005.cpp, src/frontend/render/render_004.cpp, render_005.cpp, render_007.cpp,
   src/frontend/widgets/C_vt_003AB4C0.cpp, src/game/game_010.cpp, src/hud/C_vt_003AB32C.cpp,
   include/frontend/feicons.h and stand-ins harness/cg1/render2d/render2d_005.drv.cpp,
   harness/frontend/render/render_007.drv.cpp, harness/frontend/widgets/C_vt_003AB4C0.drv.cpp,
   harness/game/game_010.drv.cpp. The alias row stays until render_003.cpp (other agent's file) is renamed:
   feicons.h keeps a marked transitional `Draw2DPoly` declaration for it.
9. Tried and reverted: ?Func_109560@CVehicle@@QAEXH@Z -> the float view. playercarrumble.cpp:556 now calls
   Func_109560(*(float *)&a) (kept, no loss; its int stand-in removed from harness/vehicle/
   playercarrumble.standins.cpp). C_vt_003B1108.cpp:54 calling the float view lost 0x106D00 (DRIFT), so
   that call site, the int declaration (include/vehicle/vehiclesim.h, now marked MERGE ITEM) and its
   stand-in in harness/vehicle/C_vt_003B1108.standins.cpp are back as they were.

Result table (alias rows of build/finallink/aliases.csv, how=src-other-name)
va        | symbol group                         | status
0x1C3750..0x1C4850 | FE cell callbacks (10 rows)  | fixed
0x01BAB0/0x01BBA0  | CarAOf/CarBOf (2)            | fixed
0x01EF80/0x01EFB0  | TrackRecords/EventRecords (2)| fixed
0x01E1A0/0x01E2B0  | Func_1E1A0/1E2B0 (2)         | fixed
0x1CB900           | Func_1CB900 (1)              | fixed
0x165140           | FlowProjectCars (1)          | fixed
0x0FDBA0           | HandleJoinInfo (1)           | fixed
0x1C7710           | Draw2DPoly (1)               | renamed except render_003.cpp (other agent's file)
0x109560           | Func_109560 int (1)          | left: costs 0x106D00
total: 19 of 97 rows gone (97 -> 78).

Left (78 rows) and why
----------------------
- Placeholder screen/widget classes standing in for real classes (screenmgr.h / widget vtables):
  Slot0/Slot1 of C_vt_003AC084, AC094, ABFFC, ABEFC; Activate@C_vt_003ABFA4; Slot0@C_vt_003AB498/528/540/548/
  568/580/5B0 (-> CGameMode::V22: the placeholders must derive from CGameMode); C_vt_003A9AEC Reset/ClearFlag/
  SetItems/Slot2-4 (-> CChildGroup); Release@C_vt_003AB4B8; V00@CStatusTable / StatusTable_Update
  (-> C_vt_003AAE48); OnlineListOpen/OpenPauseMenu/FlowStepA/Func_E54F0/Func_CED80 (free-function views
  of member functions, or vice versa: need the caller's convention re-checked with convprobe).
  Fix = embed/point to the real class in include/frontend/screenmgr.h; the empty 0x20CD0 slots become `{}`
  bodies that ICF folds (the original's NullFunction is an ICF fold of many empty functions).
- View classes (one object, two class names): CPlayerCar / CPlayerCarRumble -> CVehicle (Func_11F890,
  Func_1204C0), CVehicleAudioAI -> CVehicleAudio (InitCommon/UpdateCommon), CTrafficRoute -> CTrafficCar
  (GetFrame), CGameObjStartup -> CRaceObj (Init/LoadStep/Update/Shutdown), CAILanePicker -> CB3AIAvoidance,
  CModelSlot1/CAIDriverSlot0 -> C_vt_003B1204, CNetSessionShutdown -> CNetSession, CHudView -> CSpriteView,
  CFeObject -> CFeFade, CPopupView -> CPopupViewEx, CChoiceView::Show -> ChoiceViewShow, CExtrasList::Close ->
  ExtrasListOpen, CSplitView::Apply -> CGraphicsManager::SetView. Each needs the callers to use the
  defining class and the stand-ins re-homed: a batch task per class pair.
- HUD sprite class split: CHudSprite vs CFeSprite/CFeSpriteDef (Draw2DSprite, SetFontText, DrawHudFontText,
  HudDrawBar -> DrawSplitBar, DrawFeTextCB -> Draw2DTextB): one class under three names across ~30 TUs.
- Same address, different function (ICF / shared body): BuddyNullCallback, Crt_NullSub20CD0, LobbyEventTrace,
  LobbyIgnoreCallback -> NullFunction; Render_End -> ResetBlurPassStates; ShadowBeginState -> SetupBlobShadow;
  DrawDebugLines/TriStrip -> DrawShadowMatrix2/6; DrawDebugDisplay116CB0 -> DrawStreamDebug; NetSessionCallback1/2;
  ShowDiscErrorCallback -> ShowDiscError; BreakerId -> BreakerIdBody; BreakerAddHit (different sig);
  Func_1318F0Part; Func_4DD00 -> HudLoadSignTextures; DrawShapePool -> CShapeParticlePool::Draw;
  KeyLookupP -> KeyLookup (argument order). These need the caller's view checked against the original
  (convprobe) one by one; several are probably genuine ICF folds where an alias is the right answer
  for now.
- Inline vs out-of-line: Vec4LerpPlain -> Lerp, Vec4NegPlain -> CVec4::operator- (out-of-line copies
  of header inlines used to force the call the original makes at 0x340E0/0x11570).
- SetItemOn@C_vt_003AB4C8 (int,int) vs the (int,bool) definition: the definition is the wrong one (0xF0CB0
  takes the full dword, callers 0x9A3A0/0x9A8D0); fixing it changes a definition. Left for a harness check.
- _Mvp_RenderStreamCube_1ADA40@4: MVP-only shim.

Changes needed in the other agent's files (not edited here)
- src/frontend/render/render_003.cpp: Draw2DPoly -> Draw2DTexturedStrip (8 calls), and the matching stand-in
  in harness/frontend/render/render_003.drv.cpp; then delete the transitional Draw2DPoly declaration in
  include/frontend/feicons.h.
- None of the other skipped files declared the FE cell callbacks.

Verification
------------
progress before: 2596 matched / 4244 attempted (build/esc53_before.json, build/esc53_before.txt)
progress after:  2596 matched / 4244 attempted (build/esc53_after.json + the C_vt_003A93BC rebuild merged
                 into build/progress.json). Per function (build/agent_esc53/cmp.py): lost 0, gained 0, errors 0.
                 Note: parallel runs while another agent built in the same tree gave transient
                 "cannot open file" / LNK1104 / LNK1141 errors; every such TU was rebuilt clean.
finallink before (build/finallink): src-other-name 97, traps 322 (161 with VA)
finallink after (build/finallink_esc53): src-other-name 78, traps 319 (161 with VA), LNK4037 58
finaldiff (build/finallink_esc53/finaldiff.txt) vs build/finallink (p5_link1): identical 463 -> 467,
  masked-equal 1049 -> 1034, differs 2640 -> 2651, not emitted 94 -> 94. Causes: not matched yet
  1458 -> 1471 fn; relocated-only 1049 -> 1034; MATCH lost in whole-program link 1182 -> 1180;
  not emitted 94 -> 94. The before run predates the other agent's B3_MVP promotions (blob "decompiled, not in
  our link" 138 -> 128), so the deltas are not all from this task.
mvplink (build/mvp_esc53): rc 0, unresolved 0, traps 220 (= build/mvp_check 220; build/mvp_103 308).

Rules
-----
- Address-only callbacks must be declared with the definition's name and full prototype (shared header),
  stored with a cast `(void (*)())Name`: no codegen change, and no alias in the final link (RULES.md esc53).
- A rename that makes a harness reach a src definition instead of a stand-in can cost a match
  (0x106D00 via 0x109560): check the TU's own definitions before deleting a stand-in.

Split corrections: none.  New symbols.csv rows: none.

Every file changed
------------------
tools/unifydecl.py
docs/research/final-link.md
docs/RULES.md
include/cg1/fenode.h
include/frontend/online/screens_C_vt_003ABE74.h
include/frontend/online/screens_C_vt_003ABE7C.h
include/frontend/online/screens_C_vt_003ABF34.h
include/frontend/feicons.h
include/assets/events.h
include/audio/trackaudio.h
include/vehicle/vehiclesim.h
src/frontend/online/C_vt_003ABE74.cpp
src/frontend/online/C_vt_003ABE7C.cpp
src/frontend/online/C_vt_003AC0F0.cpp
src/frontend/online/C_vt_003ABF34.cpp
src/frontend/online/C_vt_003ABF84.cpp
src/frontend/online/C_vt_003ABF9C.cpp
src/frontend/online/C_vt_003AC094.cpp
src/frontend/screens/C_vt_003ABED4.cpp
src/frontend/screens/C_vt_003ABEE4.cpp
src/frontend/screens/C_vt_003ABF04.cpp
src/frontend/screens/screens_008.cpp
src/frontend/screens/screens_021.cpp
src/frontend/screens/screens_026.cpp
src/frontend/screens/screens_030.cpp
src/frontend/widgets/C_vt_003AB540.cpp
src/frontend/widgets/C_vt_003AB4C0.cpp
src/frontend/widgets/C_vt_003AB4D0.cpp
src/frontend/render/render_004.cpp
src/frontend/render/render_005.cpp
src/frontend/render/render_007.cpp
src/cg1/render2d/render2d_005.cpp
src/game/game_010.cpp
src/hud/C_vt_003AB32C.cpp
src/assets/assets_010.cpp
src/assets/assets_011.cpp
src/app/feloadtask.cpp
src/audio/audio_015.cpp
src/vehicle/playercarrumble.cpp
src/camera/C_vt_003A93BC.cpp
src/net/C_vt_003AC6E8.cpp
harness/frontend/online/C_vt_003ABE74.drv.cpp
harness/frontend/online/C_vt_003ABE7C.drv.cpp
harness/frontend/online/C_vt_003AC0F0.drv.cpp
harness/frontend/online/C_vt_003ABF34.drv.cpp
harness/frontend/online/C_vt_003ABF84.refresh.cpp
harness/frontend/online/C_vt_003ABF9C.cells.cpp
harness/frontend/online/C_vt_003ABF9C.b1a70.cpp
harness/frontend/online/C_vt_003AC094.drv.cpp
harness/frontend/online/C_vt_003AC094.slot0.cpp
harness/frontend/screens/C_vt_003ABED4.layout.cpp
harness/frontend/screens/C_vt_003ABEE4.drv.cpp
harness/frontend/screens/C_vt_003ABF04.drv.cpp
harness/frontend/screens/screens_008.drv.cpp
harness/frontend/screens/screens_021.drv.cpp
harness/frontend/screens/screens_026.a4slot2.cpp
harness/frontend/screens/screens_030.drv.cpp
harness/frontend/widgets/C_vt_003AB540.drv.cpp
harness/frontend/widgets/C_vt_003AB4C0.drv.cpp
harness/frontend/widgets/C_vt_003AB4D0.drv.cpp
harness/cg1/render2d/render2d_005.drv.cpp
harness/frontend/render/render_007.drv.cpp
harness/game/game_010.drv.cpp
harness/assets/assets_010.drv.cpp
harness/assets/assets_010.standins.cpp
harness/assets/assets_011.drv.cpp
harness/assets/assets_011.standins.cpp
harness/app/feloadtask.music.cpp
harness/audio/audio_015.callees.cpp
harness/vehicle/playercarrumble.standins.cpp
harness/camera/C_vt_003A93BC.drv.cpp
harness/net/C_vt_003AC6E8.drv.cpp
(Edited and restored to the original text, so expected unchanged: src/vehicle/C_vt_003B1108.cpp,
 harness/vehicle/C_vt_003B1108.standins.cpp, harness/frontend/render/render_003.drv.cpp; check with git diff.)
