# num6: profile, gamemodes, game, hud, score, app, assets, input

**Done:** 48 .cpp files changed, about 1,650 numbers replaced by names (counted in the diff). The other 45 files had nothing to name.
**Checked:** `progress.py` for each .cpp of the eight folders after the last edit of a shared header, and for 20 files outside that use those headers: every function matches. Not done: a run over the whole tree, `datacheck.py`, a full link.

- New lists in headers, among others: `AWARD_`, `HUDTYPE_`, `HUDSTATE_`, `PROMPTSTYLE_`/`PROMPTTYPE_`, `AWARDLOOK_`/`AWARDSTAGE_`, `AWARDKIND_CASH_1`.., `CRASHMODE_`/`RACEMODE_`, `CAMEVENT_`, `MEMMODE_`, `TRAFFICTYPE_`, `CHALLENGETYPE_`, `EVENTTITLE_`, `RACECONTACT_`, `SCOREMODE_`, `EVENTKIND_`, `FELOAD_`, `FEMOVIEID_`, `PARTS_`, `PADPORT_INSERTED`; eight texts in `textids.h`.
- Locals and parameters renamed (not counted): profile, primarymessage, strikeout, stylisedtext2d, hudscore, combo, score, feloadtask.
- Steps written in the long functions: EvaluateChallengeUnlocking, EvaluateMedals (profile), LoadStep, Update (gameobj), Construct (memorytable), Update of onlineroadrage, raceslots, roadrage, crashmode, UpdatePlayingState, OnCarWrecked (roadrage), Refresh (primarymessage), StrikeIconStart (strikeout), UpdateSmallMessage (hudscore), PromptDrawA/B, StrikeSpriteDraw (stylisedtext2d), ScoreUpdate (score).

**A constant can change the code.** `AWARD_TOOK_2ND + (rank != 2)` (enum + bool) broke ScorePositionAwards 0x197180; the plain `0x7D` matched again and stays, with a note. Enum + int (`k + AWARD_..`) matched.

**Numbers that stay**
- `layoutMode == 2`: the number of players' views, a quantity.
- Meaning not proven: saveflow states 2, 7, 8, 9, 0xB, 0x11, 0x12, 0x32, 0x39, 0x3A; locks types 3 and 20; `step == 3` in gameobj; `reason == 3`, `hdr.state != 1` and `m_kind != 0` in score; case 12 and `m_kind == 0` in combo; `type == 2` in hudscore (no such award); `mode != 3` and the flag and stage cases in strikeout; GetRacePositionType, GetResultsPageType, `g_timeScaleMode`, `g_frameTimerMode`, message status bits.
- onlinestage steps 2 to 7: 3 to 5 are empty, so nothing says what they were. headlines: the cases are indexes of events.
- takedownslots `SetState(3)` and `(1)` are HUDSTATE_TAKEDOWN and _DRIVING, but the file includes `hudplayer_min.h`, which keeps `hudwidget.h` out.

**Not finished:** step comments in Update of onlinecrash, onlinecrashtour and onlineturncrash (only the summary above the function is new).

**To look at in the full link:** new includes `world/eventmarkers.h` (onlinemode), `frontend/flow.h` (gameobj, hudscore, discerror), `core/loadsteps.h` (gameobj, hudmanager, discerror, feloadtask, `carviewer.h`), `frontend/frontendrequest.h` (score), `assets/idlist.h` (events), `core/textids.h` (events, headlines).

**Other folders can use these lists:** awarddebug (`GOALTYPE_`, `TDCOUNT_`), loadscreen (`RECORDFLAG_`, `RECORDTABLE_`, `FINISH_`), rankings (`RECORDTABLE_`), raceintro (`EVENTTITLE_`), profilemessagebox (`SLOTCHECK_DAMAGED`), environment (`MEMBLOCK_ENVIRONMENT`), entitytable and playercarphysics (`RACECONTACT_`), the camera states in `src/race/` and b3world (`CAMEVENT_`), cg1/fs/savedevice (`SAVEMODE_`), vehiclemodel (`HUDSTATE_`), crashcount (`CRASHFACTOR_`, `CRASHPICKUP_`), callers of SetPromptText (`PROMPTSTYLE_`).
