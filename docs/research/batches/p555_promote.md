p555_promote report (stopped at the turn limit; 6 of 11 drafts promoted harness-visible NONMATCHING, 0 MATCH, 1 reverted, 4 not attempted)

va       | draft                         | outcome
0x014860 | CFeLoader::Start              | harness-visible NONMATCHING (app/feloadtask 8/12 before and after). Gate removed; driver calls g_feLoader.Start(); `// HARNESS-LINK: /FORCE:UNRESOLVED` added (34 unresolved callees otherwise). 1 run, not tuned.
0x0496E0 | BoostFlameSide0               | harness-visible NONMATCHING (render/C_vt_003AB368 10/27 before and after). Gate split: MvpLerp4 and the Side0 block are outside B3_MVP; stand-in deleted; data (g_bf3B0/424/460, g_boostSideRows, g_boostSideColA/B) defined in flames.cpp. 1 run, not tuned.
0x04E450 | HudDrawPopupBar              | harness-visible NONMATCHING (hud/C_vt_003AB32C 1/7 before and after). Gate removed, stand-in deleted, HARNESS-LINK /FORCE:UNRESOLVED in the driver. 1 run.
0x026D30 | C_vt_003A9D50::Func_26D30     | harness-visible NONMATCHING (gamemodes_007 64/76 before and after). Gate removed; stand-in body deleted but the PIN_METHOD kept: without the pin the caller 0x24BB0 lost its match. 2 runs.
0x194A80 | DetectNonSlamTakedowns        | harness-visible NONMATCHING (score/score 49/73 before and after). Renamed MvpDetectNonSlamTakedowns -> DetectNonSlamTakedowns (non-static; caller in the MVP block updated). The big Update-draft gate was split: externs/structs/ScoreMode/P_ now unconditional, drafts gated after. HarnessEntryTakedowns + g_timeStep added.
0x194600 | ScoreLapEvent                | harness-visible NONMATCHING (49/73 unchanged). Gate removed; stand-in deleted but PIN_FUNC(ScoreLapEvent) kept (without it ScoreGateCheckA 0x194550 lost its match). New stand-ins: CRacer::Retire (this=EAX, reason stack), g_mode4D4BD8 as alternatename storage.
0x1989A0 | SlamImpl                      | REVERTED to B3_MVP (original stand-in restored): visible, it costs ScoreMarkMet 0x1979E0 (ret 8 vs ours ret 0xC) and Func_197BE0 0x197BE0 their match. Extra runs not spent. Harness has leftover unused stand-ins for it (CSfxPlayer::Func_140480/140610 pos=EAX car=EDX this+other on stack, g_boostBarSizes, g_playerFlows storage) ready for a retry.
0x1891F0 | Mvp_EnvPrepareView            | not attempted
0x05B670 | PromptDrawB                   | not attempted
0x1674B0 | EntityMgr_ResetPlayerFlow     | not attempted

TU counts (before = after, forced runs): app/feloadtask 8/12; render/C_vt_003AB368 10/27; hud/C_vt_003AB32C 1/7; gamemodes/gamemodes_007 64/76; score/score 49/73 (score_001..008 unchanged); ai/ai_003 3/11, ai/ai_016 45/82 (include score.cpp).

Files changed:
 src/app/feloadtask.cpp, src/render/C_vt_003AB368.cpp, src/hud/C_vt_003AB32C.cpp, src/gamemodes/gamemodes_007.cpp, src/score/score.cpp
 harness/app/feloadtask.drv.cpp, harness/render/C_vt_003AB368.flames.cpp, harness/hud/C_vt_003AB32C.drv.cpp, harness/hud/C_vt_003AB32C.standins.cpp, harness/gamemodes/gamemodes_007.drv.cpp, harness/score/score.drv.cpp

New rules:
 - A draft that calls many unresolved callees: `// HARNESS-LINK: /FORCE:UNRESOLVED` in the driver instead of ~30 stand-ins.
 - Promoting a function whose stand-in was address-taken for a matching caller: keep the PIN_METHOD/PIN_FUNC on the real body (0x26D30, 0x194600), else the caller loses its match.
 - A global of a class with virtual functions that a draft only addresses: char storage + /alternatename on the mangled name (g_mode4D4BD8, g_playerFlows).
Merge items: none. Split corrections: none. symbols.csv rows: none.
Pack gaps: none beyond the task text; 0x194A80's gate also held the 0x1935F0 Update draft's externs.
