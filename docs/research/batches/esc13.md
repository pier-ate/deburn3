esc13: one function, two names (header consolidation of ltcgfull-gap.md section (c))
==================================================================================

Result: ltcgfull 1234/2240 -> 1252/2244 (the 4 extra annotated functions came from other agents during
the run). dupsyms: 0. Per-TU progress checks after every group: no DRIFT/ERROR left, no per-file
matched count went down (compared against the start-of-run full snapshot build/agent_esc13/before.txt).
Full after-run: build/agent_esc13/after.txt (comparison at the end of this file).

callee VA | old caller name | new name | files touched | verified
----------|-----------------|----------|---------------|---------
0x0FD660 | CNetSession::Func_FD660 | CNetSession::IsGameOwner | src/gamemodes/gamemodes_009,_013; include/net/netsession_min.h (dup decl dropped); harness/gamemodes/gamemodes_009/011/013.drv | 009 10/11, 011 5/7, 013 58/68 unchanged
0x0FE520 | CNetSession::Func_FE520 | CNetSession::ResetSlots | gamemodes_009/011/013; harness 009/011 renamed; 013's FE520 body merged into its existing ResetSlots stand-in (otherwise 0x2BC40 is lost) | unchanged
0x1A06F0 | CTrafficRoute::Unlink | CTrafficCar::Unlink | src/traffic/traffic_003; include/traffic/trafficcar.h; harness/traffic/traffic_003.drv | 2/2
0x1A3970 | CTrafficNet::ReleaseCar(int) | CTrafficWorld::ReleaseCar(bool) on g_trafficWorld | same (CTrafficNet / g_trafficNet removed) | 2/2
0x1A3A80 | CTrafficNet::FreeRoute(CTrafficRoute*) | CTrafficWorld::FreeRoute(CTrafficCar*) | same | 2/2
0x156F20 | DrawMeshNormals __stdcall (caller) vs __cdecl (def) | __stdcall everywhere (original is callee-pop ret 0x14, convprobe); one decl in include/assets/skeldebug.h | src/assets/assets_005, src/vehicle/vehicle_006, harness/assets/assets_005.drv | assets_005 0/1, vehicle_006 3/5 unchanged
0x120470 | CPlayerCar::SetVelocityRatios | inline forwarder -> CVehicle::SetVelocityRatios | include/vehicle/playercar.h (now includes vehiclesim.h); harness/vehicle/vehicle_005.standins | vehicle/ unchanged
0x1AD4A0 | char WorldSectionAt (vehiclesim.h) | int __stdcall WorldSectionAt (the definition's) | include/vehicle/vehiclesim.h; src/vehicle/vehicle_005 (local decl dropped); harness C_vt_003B1108 / playercarrumble standins | unchanged
0x1B5000 | CPadDevice::Reset | forwarder -> CXInputPad::Init | include/game/input.h (includes cg1/xinputpad.h, so <xtl.h>); src/app/discerror (own XInitDevices decl dropped, xtl's used); harness/app/discerror.standins | 51 TUs unchanged
0x1B50C0 | CPadDevice::SetLargeMotor | forwarder -> CXInputPad::SetLargeMotor | input.h; harness/game/game_006.standins | unchanged
0x1B5120 | CPadDevice::SetSmallMotor | forwarder -> CXInputPad::SetSmallMotor | same | unchanged
0x1CE1F0 | CSoundStreams::StopAll | typedef CAudioStreamPool CSoundStreams | include/audio/soundmgr.h (includes cg1/audiostream.h); harness/audio/soundcore.standins.h | 74 TUs unchanged
0x1CCDD0 | CSound3D::IsPlaying | forwarder -> CVoice::IsPlaying | include/audio/sound3d.h; harness/camera/camera_009.drv | unchanged
(0x1CC3E0) | CSound3D::SetParams(CSound3DParams*) | forwarder -> CVoice::SetParams(CSoundParams*) (same kind of mismatch, not in esc12's list) | same | unchanged
0x01F6F0 | MergeProgress(SGameProgress*) | MergeRecords (__stdcall; decl added to include/profile/records.h) | src/game/savegame; harness/game/savegame.drv | 12/14
0x020860 | ApplyOptions(const SGameOptions*) | CGameOptions::ApplySound | savegame.cpp (+input/options.h); harness savegame.drv | 12/14 (needed one typed local, rule 4)
0x135350 | ApplyAudioOptions(CAudioOptions*, ...) | g_soundMgr.ApplyOptions(const CGameOptions*) | savegame.cpp; harness savegame.drv (CSoundMgr g_soundMgr + 5 virtual stubs) | 12/14
0x022660 | CSaveFlowMaster::InitFlow | inline -> C_vt_003AAE00::Init (qualified call) | new include/gamemodes/saveflow.h; include/game/savegame.h; src/gamemodes/gamemodes_001 (local class -> header); harness savegame.drv | unchanged
0x022EF0 | CSaveFlow::InitFlow | inline -> C_vt_003AAE28::Init | saveflow.h; src/gamemodes/C_vt_003AAE48 | unchanged
0x1575F0 | CTrackList::Find (local struct) | CIdList::Find on g_trackList (assets/idlist.h) | src/profile/profile_001; include/camera/tracktables.h (its ETrackRegion duplicate now aliases idlist.h's); harness/profile/profile_001.drv | unchanged
0x157720 | FindEventIndex | FindVehicleIndex (assets/vehicledb.h) | src/profile/profile_002; harness/profile/profile_002.drv | 6/6
0x19B440 | FixupGeometry(void*) | CMeshBatch::Relocate | src/world/worldstream; harness/world/worldstream.drv | unchanged
0x1B02B0 | RegisterGeometry(void*) | CFixupHeader::Fixup | same | unchanged
0x1C8E20 | CWorldObject::Relocate / CResource::Prepare | CPackedTexture::Fixup (forwarder in include/world/staticworld.h; direct calls in environment.cpp) | staticworld.h; src/world/environment; harness/world/world_007.drv, environment.drv | unchanged
0x038C00 | PoseBones | TransformPointsSSE (decl in include/assets/skeldebug.h) | src/assets/assets_004; harness/assets/assets_004.drv, assets_005.drv | unchanged
0x043BF0 | SetDebugTexture | BindShadowTexture | include/physics/physicsdebug.h; src/debug/entitymgr; harness/physics/physics_003.render (stand-in removed: that file includes the real shadow.cpp) | entitymgr 16/18, physics_003 3/3
0x179FD0 | UpdateBoostEffects(CRacer*, CViewCamera*, CBoostEffectView*) | inline forwarder -> SetupBoostFx | include/app/racetask.h; harness/app/worldtime.standins | worldtime 10/13, C_vt_003A939C 3/6 unchanged
0x1C6850 | CHudView::AllocSprite | forwarder -> CFeTexDict::Alloc | include/hud/hudwidget.h (+frontend/feheap.h); harness/hud/hud_standins.h | hud/ + 9 other TUs unchanged
0x1C68C0 | CHudView::FreeSprite | forwarder -> CFeTexDict::Free | same | unchanged
0x081090 | CExtrasMode::Show | forwarder -> C_vt_003AC03C::Show | include/frontend/flowscreens.h; harness/frontend/flow/C_vt_003AC138.drv | 3/4 unchanged
0x076010 | CScreenView0D10::Func_76010 | forwarder -> C_vt_003ABE6C::Activate | include/frontend/p17_fe.h; harness C_vt_003AC1E8.drv | 2/2
0x089DC0 | __stdcall ScreenRefresh(bool, screen) | inline -> C_vt_003ABE0C::Func_89DC0 | include/frontend/C_vt_003AC150.h; harness C_vt_003AC150.drv, flow_018.drv | 5/7, 5/5 unchanged
0x019FB0 (inverse) | annotation ?IsNearZero@@ matched both overloads | ?IsNearZero@@YA_NM@Z; render_011 0x3B060 ?IsNearZero@@YA_NABUCVec4@@@Z | src/app/worldtime, src/render/render_011 | unchanged

Not name mismatches (esc12 false positives: namemis.json pairs calls by position, which is wrong in NONMATCHING callers):
- 0x0FE6F0 IsClockStable and 0x1B8960 CNetClockSync::Update (from 0x2A440): both names already resolve.
- 0x0146E0 SetState (C_vt_003AC1DC/1F4) and 0x1B4F00 WaitIO (its own TU): resolve.
- 0x1B35F0 DvdFTell: an ICF fold with the lobby's LobbyRequestGetId (identical code, two functions), not a rename.
- 0x1356A0 CSoundMgr::StopAll and 0x194400 CRaceProgress::LapProgress: the header-inline COMDAT was picked from
  another obj (same name, same function). Not a naming problem; leave to the HEADER_INLINE/COMDAT work.
- 0x17DF50: the callers use BreakerId (the fxtypes.h stand-in name) on purpose; the body's entry registers
  differ (C_vt_003B122C.cpp). Needs conv work there, not a rename.

Follow-ups (not done: budget or a blocker):
- 0x1C67D0 CHudView::Render -> CSpriteView::Render: render/eatrax.h's CFont clashes with hudwidget.h's. Merge the CFonts first.
- 0x1C15A0 CSpriteLayer::CreateNode (refs, returns the sprite at node+8?) vs CFeNode::AddChildAt (pointers, returns CFeNode*): check the return value before forwarding.
- 0x1B2DF0 WStrCpyEnd (hud/awardswidget.h) vs WStrCpy: WStrCpy is header-inline and awards calls the out-of-line copy. Needs a non-inlinable alias (W4D pattern).
- 0x2D510 CSeriesNextView::Slot5 -> CSeries::Slot5 (virtual; call it qualified): track/series.h clashes with flowscreens.h (p17_fe.h note).
- 0x70BF0 CPopupView::Show -> CPopupViewEx::Show (returns bool; the Ex class derives from the view, in p17_fe.h).
- 0x722C0 __stdcall OpenPauseMenu -> C_vt_003AC054::Open: the __stdcall form is a register-order device (screenmgr.h note). Try a forwarder plus a member stand-in.
- 0x813B0 CExtrasList::Close -> ExtrasListOpen (__stdcall, p23_fe.h); 0x89950 CChoiceView::Show -> ChoiceViewShow: move those decls into flowscreens.h (p23_fe.h includes it) and forward.
- 0x8A2F0 C_vt_003ABF04::Slot3 called from COnlineScreen3ABF84 (ApplyIncrease/Refresh view names).
- 0xA66A0 C_vt_003ABFA4::Activate (screenmgr.h, void) vs COnlineScreen3ABFA4::Activate (bool).
- Off-limits files (another agent): src/frontend/loadscreen.cpp, widgets/C_vt_003AB5A0/5D0. None was a caller in the list.

New matching rules (docs/research/ltcg-matching.md "One function, two names: forwarders (esc13)"; one line in docs/RULES.md):
1. Keep the caller's view class and make the method a one-line inline forwarder that casts `this` to the
   defining class. Qualify virtuals. About 40 TUs re-verified with no harness result changed.
2. A view class with no members of its own can be `typedef CReal CView;` (CSoundStreams). Stand-ins then
   define the real name unchanged.
3. Stand-ins follow the name. If the TU already had a stand-in under the real name, merge the bodies so the
   one that shaped the caller survives (gamemodes_013 0x2BC40).
4. When a global feeds two calls, cast it once into a typed local (0x18910 LoadGame: the game reuses EDI with `mov ebx, edi`).
5. Overloaded names need full mangled names in `// FUNCTION:` (ltcgfull and the harness look names up by substring).

Split corrections: none.

Merge items for header owners:
- include/hud/hudwidget.h vs include/render/eatrax.h: two CFont definitions (blocks 0x1C67D0).
- include/game/input.h CPadDevice should become CXInputPad (the forwarders are in place; input.h now pulls in <xtl.h>).
- include/audio/sound3d.h CSound3D / CSound3DParams are views of CVoice / CSoundParams (forwarders in place).
- include/traffic/trafficcar.h CTrafficRoute == world/trafficlight.h CTrafficCar (the TODO there).
- include/assets/idlist.h now owns ETrackRegion; camera/tracktables.h's REGION_U/E/A/OTHER are const aliases.
- C_vt_003AAE00/28 (gamemodes/saveflow.h) and CSaveFlow/CSaveFlowMaster (savegame.h) could be one class each.

Proposed config/symbols.csv rows: none (every callee is already in the file).

Full progress comparison (build/agent_esc13/before.txt vs after.txt; JSON build/esc13_before.json / esc13_after.json):
- whole tree: 1708 matched / 2243 attempted -> 1708 / 2244 (the extra attempted function came from another agent).
- No file lost a match and no file gained one. The 3 DRIFT lines in cg1/online/C_vt_003AC6F8.cpp
  (0x1B9050 and 0x1B9070 "symbol ambiguous", 0x1BB4B0 "not found") were already in the before snapshot. Not from esc13.
