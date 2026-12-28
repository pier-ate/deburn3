# rf3: raw offsets of score, race, profile, gamemodes, hud, game, app, online and input

Lines flagged by `tools/qualitymap.py` in these folders (src/ and include/): raw offsets 900 -> 9 (score.cpp 474 -> 0), placeholder
members 618 -> 573, names 357 -> 343. Full `progress.py`: 4252 of 4254 (the other two are the old "symbol ambiguous" rows of 0x1CC700
and 0x1E3D0) and 433 of 433; data-operand check 83, as before.

**Named**: CRaceProgress / CB3FinishedScore / CRacer (nearly complete), SProfileRecord (complete), CLinkSetup (cars, event, colours),
the crash camera directors, SFeLoaderData, SBootState, the car viewer's part of SCarDefinition / SCarDamage, the EA Trax panel.

**Views merged**: CRaceEvent (now an empty class derived from CRacer), CStrikeProgress, CStrikeCar, CMessageInfo (a CB3FinishedScore), CSlamFlowView (CStateMachine),
SFeLoaderReset, SFeLoaderStream, SFeBuf, CFeSubObject, SBootFade*, SBootModeView, SBootOwnerView, SBestViewA/B, SClampView, SSelectView,
SProfileTotalView, SSessionView, SSessionBase8.

**Left**
- Nine lines: CEventRequest +0x164..0x16C and WorldEnvValue (rf2 edits that class), the PrgData header (must be reached twice), the voice
  wrapper's argument (soundmgr+0x6AB0, +0x88), `series.pad` in raceslots.cpp, CStageBase::VehicleId.
- `RaceField<>` in gameobj.cpp (64 uses; the comments there say why members do not match), `[0x11B]` in crashcombo.cpp (rf5 names it m_takenDown).
- Views: CSessionSnapView, CSessionTaskView, CGmLinkView, CTaskView, SOnlinePad, SOnlineInputView, CNetPlayerNameView, CSessionSlot6View;
  CGoalSet (of SProfileRecord); in score.cpp CWorldRaceView*, SNear*, SSplit*; in profile.cpp four views of one CVehicle record; SRacerRankView (vehicle/raceresults.cpp).

**On merge**: rf4 names some of the same fields otherwise (racers.h: roadSeg, roadFrac, roadSlice, roadDir, visible, wasTouching, lastHitTime,
aiCar; carfields.h: m_driverKind, m_streamSection, m_racerIndex, m_crashResistance; cardamage.h: hingeLimit for partWeight, which boottask.cpp
reads). For cardamage.h take rf4's text plus colour +0x59, colourTexture +0x60, hingeAngle +0xF60. graphicsmgr.h: rf5's is the superset.
racetask.h CLapSource: this one is. rf5's CKeyObj has m_18CC, so CFlowDriver's pad18CC here must go.

**Wrong or doubtful names seen**
- Slots 18 and 21 of CB3StageLogic declare a CRacer * but get the car; slot 21's second argument is a traffic vehicle.
- `ScoreShuntAward` is Boost Start; `Func_197260` is grinding; `SetRaceResult` starts a crash; "met" / `EitherMet` are the revenge flags;
  `ScoreMarkMet` is touching; `startTimer` is a time limit; CRaceProgress::boost is the state of the car; g_scoreAirPoints is for speed boosts.
- CStageBase::VehicleId() is the crash event's id. `AddClamped` (profile) adds Burnout Points. `krBootStartSpin` is the camera's field of view.
- CB3TrafficVehicle::m_leader and m_16c are pointers declared int; CB3TrafficSystem::m_racerFlag is the list of traffic ids in range;
  SCarPartModel::m_a90 holds floats; g_hudCars are traffic cars. CLinkSetup's raceId / raceArg were cars and colours (fixed).
- crashmode.cpp's end of the event called `mode->OnQuit()` where the game calls the owner's OnChallengeFinishDriving (fixed).

**Bug of the game**: CB3Score::Prepare reads through a null road segment for a crash event without a start key.
