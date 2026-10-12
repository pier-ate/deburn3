p556_promote report (stopped at the turn budget: 6 drafts promoted harness-visible NONMATCHING, 1 kept under B3_MVP (costs a match), 1 not attempted)

va       | draft                         | outcome
0x1891F0 | Mvp_EnvPrepareView_1891F0     | draft DELETED: a duplicate of the real CEnvironment::PrepareView (src/world/environment.cpp, NONMATCHING, same body). Both callers (EntityMgr_Prepare, EntityMgrSetLobbyCursor) now call g_environment.PrepareView(). debug/entitymgr 24/39 before and after.
0x1AE6F0 | EntityMgrSetLobbyCursor       | harness-visible NONMATCHING (progress "differs"); debug/entitymgr 24/39 before and after. B3_MVP gate split in src/debug/entitymgr.cpp: Func_1AA720, Mvp_RenderStreamCube_1ADA40, SetVSConstant4/1 and EntityMgr_Prepare stay gated; the includes/decls and the lobby draft are visible. Driver: HarnessEntry8 + `// HARNESS-LINK: /FORCE:UNRESOLVED`. 1 run.
0x05B670 | PromptDrawB                   | harness-visible NONMATCHING ("differs"); game/game_010 0/8 before and after. Gate split: PromptDrawA (+SinCosVec) stays under B3_MVP, PromptDrawB and PromptFixStripJoins visible; driver stand-in for B deleted, Set2DMode stand-in (mode=ESI) added. 1 run.
0x1674B0 | EntityMgr_ResetPlayerFlow     | harness-visible NONMATCHING ("differs"); race/race_003 15/19 before and after. Gate removed; driver calls it from HarnessEntry, `// HARNESS-LINK: /FORCE:UNRESOLVED`. (harness/debug/entitymgr.prepare.cpp keeps its stand-in for the entitymgr TU, which does not include race_003.cpp.) 1 run.
0x194EE0 | DetectAndScoreNearMiss        | harness-visible NONMATCHING ("differs"); renamed MvpDetectAndScoreNearMiss -> DetectAndScoreNearMiss (non-static; caller in the MVP ScoreUpdate draft updated). Gate removed together with its helpers, including 0x195DD0 DetectNormalNearMiss (renamed from MvpDetectNormalNearMiss, non-static, also "differs"). g_score3F73C0 replaced by the existing g_nearTrafficMargin (trafficcar.h, same address 0x3F73C0). 3 runs (link errors, symbol lookup).
0x195490 | DetectAndScoreCrashEscape     | harness-visible NONMATCHING ("differs"); renamed from MvpDetectAndScoreCrashEscape, non-static, gate split off from the ScoreUpdate (0x1935F0) draft which stays under B3_MVP.
0x175B10 | CAIPlanner::UpdateTarget      | KEPT under B3_MVP. Visible (with 0x176290 UpdateCurrentSegment, which it needs), it costs ai/ai_016 UpdateRoadDistance 0x178190 its MATCH (45/82 -> 44/82: this=EBX becomes a stack parameter; probably via CalculateNextTargetPosition 0x176AF0 getting a second caller). Tried: two call sites each in the driver, PIN_METHOD/PIN_FUNC on both. Extra 3 runs not spent (turn budget). A CAIBehaviour::Update stand-in (this=EAX) was needed; it is not left in the driver.
0x03AAD0 | Mvp_DrawInstancesB_3AAD0      | not attempted (turn budget)

TU counts (forced runs; before = after): debug/entitymgr 24/39; game/game_010 0/8; race/race_003 15/19; score/score 49/73 (score_001..008, boostbar unchanged); ai/ai_016 45/82; ai/ai_003 3/11.

Files changed:
 src/debug/entitymgr.cpp, src/game/game_010.cpp, src/race/race_003.cpp, src/score/score.cpp, src/ai/ai_016.cpp
 harness/debug/entitymgr.drv.cpp, harness/game/game_010.drv.cpp, harness/race/race_003.drv.cpp, harness/score/score.drv.cpp
 (harness/ai/ai_016.drv.cpp edited and restored to its original text)

New rules:
 - A `// FUNCTION: 0x<va> <name>` name must be a SUBSTRING of the map symbol: "CB3Score::DetectNonSlamTakedowns" is not (the map has ?DetectNonSlamTakedowns@@YAXPAD@Z), so progress.py reports "symbol not found" and the function is not compared at all. 0x194A80 (p555) had that bug and was never really harness-visible; fixed to `DetectNonSlamTakedowns` (now "differs"). Other p555 promotions with `Class::name` annotations should be re-checked (grep progress.json for "symbol not found").
 - A static / single-caller draft is inlined into the driver entry (symbol not found): make it non-static and add a second call site (DetectNormalNearMiss, HarnessEntryNearMiss2).
 - A draft duplicated from a real function elsewhere (EnvPrepareView) is deleted, not promoted: call the real one.
Merge items: none (g_score3F73C0 vs g_nearTrafficMargin: same object 0x3F73C0; src now uses g_nearTrafficMargin; no header change).
Split corrections: none. symbols.csv rows: none.
Pack gaps: no pack existed for this task; 0x195DD0 and 0x176290 were inside the gates of the named drafts and became visible with them.
