esc54_names2: name/signature unification, second pass (final-link cause 9)
=========================================================================

Baseline: build/esc54_before.txt / build/esc54_before.json (2592 / 4239; C_vt_003A939C errors at baseline)

Mismatches handled (old -> new; files)
--------------------------------------
Pattern used (new rule): a view class's method that is really another class's method becomes an inline
forwarder in the view, `void F(..) { ((CReal *)this)->G(..); }`; callers keep the view, the call lands on
the one definition, and harness stand-ins are renamed to the real class. No codegen change (the cast is
a no-op and /Ob1 inlines the forwarder). Where the view class only existed in one TU, the TU calls the
real object directly instead.

1. ?GetFrame@CTrafficRoute -> CTrafficCar::GetFrame (0x19FFA0): forwarder in include/traffic/trafficcar.h;
   stand-ins renamed in harness/traffic/traffic_004.drv.cpp, traffic_005.drv.cpp.
2. ?InitCommon/UpdateCommon@CVehicleAudioAI -> CVehicleAudio (0x136F80/0x1372F0): forwarders in
   include/audio/vehicleaudiomgr.h; pinned stand-ins re-homed in harness/audio/vehicleaudioai.drv.cpp.
3. ?Func_11F890/Func_1204C0@CPlayerCar -> CVehicle (0x11F890/0x1204C0): forwarders in
   include/vehicle/playercar.h; stand-ins renamed in harness/vehicle/vehicle_001.standins.cpp,
   vehicle_005.slot0.cpp, surfaces.drv.cpp.
4. ?Func_11F890@CPlayerCarRumble (void view) -> CVehicle::Func_11F890: local view deleted in
   src/vehicle/vehiclemodel.cpp, calls cast to CVehicle; harness/vehicle/vehiclemodel.drv.cpp stand-in
   now CVehicle::Func_11F890 (returns bool).
5. ?Func_1711B0@CModelSlot1 -> C_vt_003B1204::Func_1711B0; ?Func_1706A0@CAIDriverSlot0 ->
   C_vt_003B1204::Slot0 (qualified, non-virtual call `->C_vt_003B1204::Slot0()`; aidriver.h already
   declares it bool): src/vehicle/vehiclemodel.cpp, harness/vehicle/vehiclemodel.drv.cpp (the existing
   C_vt_003B1204::Slot0 stand-in serves both).
6. CGameObjStartup::Init/LoadStep/Update/Shutdown -> CRaceObj::Init/LoadStep/FrameStep/ShutdownRace
   (0x15A60/0x15F10/0x165F0/0x16D00) and CNetSessionShutdown::Shutdown -> CNetSession::Func_FC9F0
   (0xFC9F0; g_netSession): views deleted from src/assets/assets_001.cpp (main), which now includes
   net/netsession_min.h; harness/assets/assets_001.drv.cpp stand-ins re-homed (g_netSession via storage +
   /alternatename). 0x156400 still MATCH.
7. CChoiceView::Show -> ChoiceViewShow (0x89950) and CExtrasList::Close -> ExtrasListOpen (0x813B0):
   the B3_MVP-only forwarders in include/frontend/flowscreens.h are now unconditional; stand-ins
   re-written as the stdcall free functions in harness/frontend/flow/C_vt_003AC1F4.drv.cpp and
   C_vt_003AC138.drv.cpp.
8. CPopupView::Show (void) -> one bool CPopupView::Show (0x70BF0): +0x0C m_saveCount moved into
   CPopupView (flowscreens.h), CPopupViewEx is now a typedef (include/frontend/p17_fe.h), definition
   renamed in src/frontend/screens/C_vt_003AC0E8.cpp; stand-in in harness/frontend/flow/C_vt_003AC1F8.drv.cpp
   returns bool.
9. CFeObject::Reset -> CFeFade::Reset (0x63670): CFeFade moved to new include/frontend/fefade.h
   (screenmgr.h includes it), forwarder in include/gamemodes/modec.h; stand-ins renamed in
   harness/gamemodes/gamemodes_009.drv.cpp, gamemodes_013.drv.cpp.
10. CHudView::Reset -> CSpriteView::Reset (0x1C66F0): CSpriteView moved to new include/cg1/spriteview.h
   (render/eatrax.h includes it), forwarder in include/hud/hudwidget.h; stand-ins renamed in
   harness/frontend/loadscreen.drv.cpp, harness/hud/hud_009.standins.cpp.
11. CSplitView::Apply -> CGraphicsManager::SetView (0x2F380): view deleted from src/race/race_003.cpp,
   which calls g_graphicsManager.SetView(lead); harness/race/race_003.drv.cpp stand-in re-homed.
Checked after 1-11: incremental progress over every affected TU: lost 0, gained 0.
12. CStatusTable::V00 / StatusTable_Update (fastcall view) -> C_vt_003AAE48::V00 / Update (0x22F60/0x23800):
   the derived class moved from src/gamemodes/C_vt_003AAE48.cpp into new private header
   include/gamemodes/statustable_aae48.h (p534b: included only by its TU and src/game/gameobj.cpp); gameobj.cpp
   calls `static_cast<C_vt_003AAE48 &>(g_statusTable).C_vt_003AAE48::V00()` / `::Update()` (direct, qualified);
   harness/game/gameobj.init.cpp stand-in renamed (and includes the header).
13. CAILanePicker::Init/Update -> CB3AIAvoidance::Prepare/Update (0x16C3B0/0x16C450): methods removed from the
   view in include/ai/aiplanner.h; src/ai/ai_005.cpp casts m_lanes to CB3AIAvoidance; harness/ai/ai_005.drv.cpp.
14. OpenPauseMenu (stdcall view) -> C_vt_003AC054::Open (0x722C0): src/frontend/flow/C_vt_003AC124.cpp calls
   g_screenMgr.m_s0C0C.Open(..) (was B3_MVP-only); declaration removed from include/frontend/screenmgr.h;
   stand-in in harness/frontend/flow/C_vt_003AC124.drv.cpp is now the member (0x66B70 still MATCH).
15. OnlineListOpen (stdcall view) -> COnlineScreen3AC08C::Activate (0xA4900): the B3_MVP macro is now
   unconditional in src/frontend/flow/C_vt_003AC164.cpp, C_vt_003AC170.cpp; stand-ins are the member with
   CONV_STACK_THIS in harness/frontend/flow/C_vt_003AC164.drv.cpp, C_vt_003AC170.drv.cpp (+ include).
16. Func_E54F0 (free view) -> C_vt_003AB500::Func_E54F0 (0xE54F0): src/frontend/screens/screens_026.cpp
   (B3_MVP branch made unconditional), free declaration removed from include/frontend/screens_026.h, stand-in
   in harness/frontend/screens/screens_026.drv.cpp is the member.
17. Func_CED80 (uchar,int,int view) -> Func_CED80B (uchar,bool,bool) (0xCED80): callers in
   src/frontend/online/C_vt_003ABF34.cpp, C_vt_003ABF94.cpp; int view removed from include/frontend/C_vt_003AB5A8.h;
   stand-ins renamed in harness/frontend/online/C_vt_003ABF34.stubs.cpp, C_vt_003ABF94.cb.cpp.
Alias rows: 78 -> 51 in build/finallink_esc54/aliases.csv (27 gone, none new).

Left, and why
-------------
- SetItemOn(int,int) vs (int,bool) 0xF0CB0: the fix touches harness/frontend/widgets/C_vt_003AB4C8.drv.cpp
  (B3_NET005_DRAWFEBAR_STANDIN, the other agent's file). MERGE ITEM: make the definition
  `SetItemOn(int item, int on)` in src/frontend/widgets/C_vt_003AB4C8.cpp, drop the bool overload in
  include/frontend/C_vt_003AB4C8.h, rename the bool stand-ins (screen_standins.h, eatos.8e8d0.cpp, ABECC.drv).
- Vec4LerpPlain / Vec4NegPlain: kept. The original really calls the out-of-line copies 0x340E0/0x11570 of
  header inlines; the same name cannot be both inline and called out of line in one TU, so the alias is the
  right resolution (R6e twin).
- ICF folds (NullFunction group, CGameMode::V22 slot-0 group of 7 widgets, Render_End, ShadowBeginState,
  DrawDebugLines/TriStrip, DrawDebugDisplay116CB0, NetSessionCallback1/2, ShowDiscErrorCallback, BreakerId,
  BreakerAddHit, Func_1318F0Part, Func_4DD00, DrawShapePool, KeyLookupP): need `{}` bodies + checking that the
  final link's ICF folds them where the original does; not started (budget).
- C_vt_003A9AEC -> CChildGroup (5 rows): CChildGroup is align(16) (CVec4 m_10); embedding it would change the
  alignment of C_vt_003AB4E8 and CWidgetMgr, and Slot4(float) vs Notify(int) differ in argument type. Needs
  a harness check of carstats (0xBFB50 etc.) before changing.
- Placeholder screens (C_vt_003AC084/AC094/ABFFC/ABEFC Slot0/1, Activate@C_vt_003ABFA4, Release@C_vt_003AB4B8):
  not started.
- FlowStepA (stdcall C_vt_003AC15C* view in flow_003.cpp vs flow_018's (CFlowSel1C4*, int)): different
  signature; needs convprobe on 0x64BD0. Not started.
- CHudSprite vs CFeSprite/CFeSpriteDef (5 rows): not started (one class across ~30 TUs).
- Func_109560 int view (C_vt_003B1108.cpp): unchanged (costs 0x106D00, esc53).
- Draw2DPoly in render_003.cpp: still the other agent's file (esc53 merge item).
- _Mvp_RenderStreamCube_1ADA40@4: MVP-only shim.

Verification
------------
progress before: 2592 / 4239 (build/esc54_before.json; app/C_vt_003A939C.cpp already erroring, LNK2005 g_textBank,
  not this task: 0x20930/0x20970/0x20AC0/0x20C70 uncounted).
progress after (full run, build/esc54_after.json): 2592 / 4239. Per function (build/agent_esc54/cmp.py):
  lost 0, gained 0; the only error is the same C_vt_003A939C one. Transients seen mid-task (score.cpp
  0x194550 during an edit, game_010 Set2DMode unresolved from the other agent) were clean on rebuild.
finallink (build/finallink_esc54): src-other-name 78 -> 51; traps 319 -> 313; LNK4037 58 -> 55.
finaldiff vs esc53: identical 467 -> 464, masked-equal 1034 -> 1027, differs 2651 -> 2664, not emitted 94 -> 91.
  Other agents' promotions (p552-p554) landed between the runs, so the deltas are not attributable to this
  task; not investigated (budget).
mvplink: NOT rerun (budget; coordinator said skip). Needs `python tools/mvplink.py --out build/mvp_esc54`
  before landing: check unresolved 0 and traps <= build/mvp_esc53. The B3_MVP-only forwarders made
  unconditional (flowscreens.h, C_vt_003AC124/164/170, screens_026) are the same code the MVP already used.

New rules
---------
- A view class whose method is really another class's method: make the view's method an inline forwarder
  to the real class (or call the real object directly) and re-home the harness stand-in to the real class.
  Codegen unchanged (0 lost over ~240 TUs rebuilt); the final link needs no alias. (RULES.md candidate.)
- A free-function view (stdcall, object first) of a member: call the member; the stand-in becomes the member
  with CONV_STACK_THIS() when the original passes `this` on the stack (0xA4900), or a plain member when it
  arrives in a register (0x722C0 ECX, 0xE54F0 EDI). Matches kept (0x66B70).

Split corrections: none.  New symbols.csv rows: none.

Every file changed
------------------
New (untracked): include/frontend/fefade.h, include/cg1/spriteview.h, include/gamemodes/statustable_aae48.h
include/traffic/trafficcar.h
include/audio/vehicleaudiomgr.h
include/vehicle/playercar.h
include/frontend/flowscreens.h
include/frontend/p17_fe.h
include/frontend/screenmgr.h
include/frontend/screens_026.h
include/frontend/C_vt_003AB5A8.h
include/gamemodes/modec.h
include/hud/hudwidget.h
include/render/eatrax.h
include/ai/aiplanner.h
src/vehicle/vehiclemodel.cpp
src/assets/assets_001.cpp
src/frontend/screens/C_vt_003AC0E8.cpp
src/frontend/screens/screens_026.cpp
src/frontend/flow/C_vt_003AC124.cpp
src/frontend/flow/C_vt_003AC164.cpp
src/frontend/flow/C_vt_003AC170.cpp
src/frontend/online/C_vt_003ABF34.cpp
src/frontend/online/C_vt_003ABF94.cpp
src/race/race_003.cpp
src/gamemodes/C_vt_003AAE48.cpp
src/game/gameobj.cpp
src/ai/ai_005.cpp
harness/traffic/traffic_004.drv.cpp
harness/traffic/traffic_005.drv.cpp
harness/audio/vehicleaudioai.drv.cpp
harness/vehicle/vehiclemodel.drv.cpp
harness/vehicle/vehicle_001.standins.cpp
harness/vehicle/vehicle_005.slot0.cpp
harness/vehicle/surfaces.drv.cpp
harness/assets/assets_001.drv.cpp
harness/frontend/flow/C_vt_003AC1F4.drv.cpp
harness/frontend/flow/C_vt_003AC138.drv.cpp
harness/frontend/flow/C_vt_003AC1F8.drv.cpp
harness/frontend/flow/C_vt_003AC124.drv.cpp
harness/frontend/flow/C_vt_003AC164.drv.cpp
harness/frontend/flow/C_vt_003AC170.drv.cpp
harness/frontend/screens/screens_026.drv.cpp
harness/frontend/online/C_vt_003ABF34.stubs.cpp
harness/frontend/online/C_vt_003ABF94.cb.cpp
harness/frontend/loadscreen.drv.cpp
harness/hud/hud_009.standins.cpp
harness/gamemodes/gamemodes_009.drv.cpp
harness/gamemodes/gamemodes_013.drv.cpp
harness/race/race_003.drv.cpp   (also edited by someone else during the task; my edit is intact)
harness/game/gameobj.init.cpp
harness/ai/ai_005.drv.cpp
docs/research/final-link.md
(Not touched: the other agent's files; RULES.md line not added — coordinator to file the rule above.)
