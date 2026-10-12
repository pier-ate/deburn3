esc66_ancestors: aligned ancestors, round 2, and tools/ebxhunt.py (2026-10-13)

TOOL: tools/ebxhunt.py (replaces build/agent_esc65/{sublink,convcmp,ancbis,pathfind,cc}.py; imports convprobe,
finalclass, ltcgfull, xdk; workspace build/ebxhunt/)
  python tools/ebxhunt.py snap --dir build/finallink_X      copy X/obj into build/ebxhunt/snap, link sublink 'all' (15 s)
  python tools/ebxhunt.py cc src/a/b.cpp ...                 recompile edited TUs (-DB3_FINAL_DRAFTS) into the snapshot, relink 'all'
  python tools/ebxhunt.py conv --dir D --differs [--out F]   harness-MATCH functions whose register params differ (orig vs 'all')
  python tools/ebxhunt.py show --dir D VA ...                one line per VA: orig vs 'all' register params
  python tools/ebxhunt.py hunt --dir D [--jobs 4] VA[:REG] ... | --losers | --from F
                                                             bisect ancestor objects (depth 8), then print path + WRAP edges
  python tools/ebxhunt.py path --dir D VA OBJ                ancestors of VA in OBJ: A (realigns in ours), oA (in original), paths, WRAP
  Speed: 29 functions hunted in under 4 minutes with --jobs 4 (each check is one 15 s DLL link).
  Workflow: hunt -> wrap the WRAP edge -> cc -> show; if still lost, hunt again (one culprit set per run).

LINK (all --data-at-orig --data-redirect --blob-libs)
run                         identical  masked-equal  differs  harness-MATCH differing
build/finallink_esc66a      910        1,326         1,979    371   (start; A 15, B 356)
build/finallink_esc66b      917        1,326         1,972    364   (end;   A 15, B 349)
Per function: 20 better, 7 worse. The worse ones are not from this escalation: 0x1A590 (worldtime), 0x2ECC0 (radialblur),
0x56B30 (strikeout), 0xCAE20 (C_vt_003AB4C0), 0xF31B0 (fe3d), 0x1414C0 (C_vt_003AD188) are in files p581 was editing
(literal operands: first diffs are `[0x3a....]` constants); 0x5F4A0 SetupMultiRace (eventrecords, untouched; its callees
did not change state): not attributed.

CULPRITS
va       | size | state before -> after | attempts | note
0x63A80  |      | differs -> masked-equal | 1 | C_vt_003ABEDC::Slot0 0x72810 -> FeStartScreenForward: wrapper MsgStartScreenForward
0x3A740  |      | differs -> masked-equal | 1 | CBootTask::Render 0x134D0 -> BeginFrame: wrapper BtBeginFrame (entitymgr.obj only carried the path)
0x1574A0 |      | differs -> identical    | 3 | C_vt_003AC044 Slot0/OpenCarShow -> FeVehicleIndexInClass, Func_BD5E0, BeginPageForward/Back
         |      |                         |   | (4 wrappers), then CExtrasCredits::Show 0x80BD0 -> Func_BD5E0 (CreditsFillList); 0xBCA70 differs -> masked-equal too
0x131780 |      | differs -> masked-equal | 1 | CVehicle::Func_122830 -> SCarPartFx::Func_1318F0: wrapper BindPartFx (C_vt_003B1188.cpp)
0x17DEB0 |      | differs -> identical    | 3 | hud_001 SetCount/Update -> CrashBreakersLeft (HudBreakersLeft), then score ScoreUpdate -> CrashBreakersLeft,
0x17E030 |      | differs -> masked-equal |   | ScoreGateCheckA, Retire (ScoreBreakersLeft/ScoreGateA/ScoreRetire). The Retire wrapper gave Retire's
0x17DCA0 |      | differs -> masked-equal |   | `reason` EBX (original: stack): CONV_STACK(reason) in CRacer::Retire 0x18E050 (stays MATCH, masked-equal)
0x1BF640 |      | differs -> masked-equal | 1 | race_001 0x164C80 and 0x166DA0 -> CSphereQueryTree::Query: wrapper FlowTreeQuery
0x152330 |      | differs -> masked-equal | 1 | audio_015 CTrackAudio::Update 0x14C880 -> CLayeredLoop::Update: wrapper TrackLoopUpdate (file free now)
0x1B2FF0 |      | differs (still)         | 3 | COnlineScreen3ABE74 Activate 0xA9590 / ShowJoinProgress 0xAA2F0 realigned only in ours: CVec2 offset
         |      |                         |   | locals -> scalar stores; Slot0 0xAA4D0 -> ShowJoinProgress (JoinProgress); C_vt_003ABE7C Slot0 ->
         |      |                         |   | FormatWithText (JoinFormatWithText). Next culprit: online_002 OpenOnlineScreen98E80 (not aligned). Hub: 366 ancestors.
0x1C9200 |      | differs (still)         | 4 | StreamReady 0x151D0 callers: C_vt_003ABEFC Slot0, C_vt_003AC06C Slot0, C_vt_003AB4D0 (5 sites), C_vt_003AB4F0
         |      |                         |   | Slot0. EBX is back in the sublink (orig eax ebx esi, ours ebx esi edi): the EAX part is another cause.
0x111680 |      | differs (not fixed)     | 1 | not an ancestor case: ReleaseCar 0x1A3970 loses EAX with trafficmodels.obj alone (SpawnOnLink draft); wrapper tried and reverted
0x158B10, 0x17DC40 | | not fixed | 1 | culprit C_vt_003AB500 drafts (0xE7640, 0xE5B90...), none realigns in ours: not alignment (esc58 group 1)
0x1A0B00 |      | not fixed               | 1 | culprit world_008 junction drafts, none realigns
0x1B8EF0 |      | not fixed               | 1 | culprit C_vt_003ABE74 via OnlineListGames 0xA99F0 (MATCH, not aligned)
0xF8590  |      | not fixed               | 1 | culprit C_vt_003AB490 SetText/FeTitleSetStyle drafts, not aligned
0x172BC0, 0x172D20 | | not fixed | 1 | C_vt_003B1204 Slot1 + vehiclemodel Slot1 0x18C510, neither aligned (as esc65 said: another mechanism)
0xCFCC0, 0xD3F30, 0xD45E0, 0x1976D0, 0x1AD050, 0x165F30, 0x18E2A0, 0x6E0C0, 0x6E220, 0xB50C0 | | not fixed | 1 | lose the
         register with their own object alone: not an ancestor effect (own TU's drafts)
0x16F400 |      | not fixed               | 1 | not reproduced with own + ancestor objects (non-ancestor cause, as esc65)

NEW RULES (docs/RULES.md esc66 line; final-link.md "esc66")
1. Re-hunt after each fix: the bisection returns one culprit set; hubs have several (CountOfClass 2 rounds, StreamReady 4).
   A two-object set is often one aligned caller plus one object that only carries the path (boottask + entitymgr).
2. If the wrapper hands the wrapped callee a register param the original passes on the stack, the original's stack param
   has another cause: pin it with CONV_STACK in the callee (CRacer::Retire 0x18E050).
3. An ancestor that realigns in ours (A) but not in the original (o-) has an aligned object the game lacks: remove it
   (CVec2 locals in 0xA9590/0xAA2F0) rather than wrapping.

HARNESS COUNTS (progress.py --force per TU; per-function compare against the start snapshot: no match lost, none gained)
app/boottask 18/20, screens/C_vt_003ABEDC 0/1, screens/C_vt_003AC044 2/6, screens/C_vt_003ABFB4 2/3,
traffic/C_vt_003B1188 15/28, hud/hud_001 2/6, score/score 49/73, vehicle/vehiclemodel 21/34, race/race_001 19/41,
screens/C_vt_003ABEFC 0/1, screens/C_vt_003AC06C 0/2, audio/audio_015 20/48, online/C_vt_003ABE74 9/15,
online/C_vt_003ABE7C 8/14, world/trafficmodels 32/66, widgets/C_vt_003AB4D0 12/45, widgets/C_vt_003AB4F0 2/8 (before = after).
No harness includes these src files directly. Shared tool code untouched (new tool only), so no delink re-run.

MERGE ITEMS
- The 0x1B2FF0 / 0x1C9200 hubs: continue with `python tools/ebxhunt.py hunt` (cheap batch work; each round = one wrapper).
- 0x5F4A0 SetupMultiRace masked-equal -> differs between esc66a and esc66b: not attributed (check after p581 lands).
- build/agent_esc65/*.py can be deleted (tools/ebxhunt.py replaces them).

SPLIT CORRECTIONS: none.
symbols.csv rows: none (no new addresses).

FILES CHANGED
tools/ebxhunt.py
src/frontend/screens/C_vt_003ABEDC.cpp
src/app/boottask.cpp
src/frontend/screens/C_vt_003AC044.cpp
src/frontend/screens/C_vt_003ABFB4.cpp
src/traffic/C_vt_003B1188.cpp
src/hud/hud_001.cpp
src/score/score.cpp
src/vehicle/vehiclemodel.cpp
src/race/race_001.cpp
src/frontend/screens/C_vt_003ABEFC.cpp
src/frontend/screens/C_vt_003AC06C.cpp
src/audio/audio_015.cpp
src/frontend/online/C_vt_003ABE74.cpp
src/frontend/online/C_vt_003ABE7C.cpp
src/frontend/widgets/C_vt_003AB4D0.cpp
src/frontend/widgets/C_vt_003AB4F0.cpp
docs/research/final-link.md
docs/RULES.md
