# dr4: eleven long files read from the top, every comment compared with the code

Follows dr2. Comments only: `tools/commentcheck.py dc427822e` finds no changed code and no address gone. All eleven still match
in full in `tools/progress.py`. Wrong or misleading comments corrected (rough counts, file with its headers):
- corona 60, partdamage 90, trafficmodels 60, vehiclemodel 70, aiplanner 60 (its "lane steps" are look-ups in the corner table),
  playercarrumble 40 (the file is the car physics), surfaces 45, streaks 20, cartags 15, vehiclefire 14, carmodel 14.

## Unclear
- Traffic types 6 to 10; who sets CB3TrafficSystem::m_active; its m_37400 to m_37408; the 0x6C0 bytes per spark in AllocTrailMemory;
  g_collideKind 1, 3, 4; part types 3, 5, 6; who reads SCarPartHit::kind; CBgvModelView::m_133c; node kind 4; planner m_293 to m_295.

## Wrong names
- AI: IsBefore (at or ahead), LanesAreSideBySide (may the driver use it), CRoadSeg::Point and AILanePoint's neighbours (a direction),
  GetDirection (a point), LateralOffset and m_carAcross (along), StepLanes / AILaneStep (next corner), CAINearEdgeView::m_cornerRadius (speed).
- Cars: CompareFloatsDescending (ascending), ClearTowing, `replay` (crash mode or slam shake), g_debrisScale (dent), "cue", "rumble",
  CDebugBox min / max crossed, m_impulse / m_force and m_angImpulse / m_torque crossed, m_frontFacesOn / m_allFacesOn (ramps).
- Effects: SpawnCrashSmokeTrail makes sparks, FxWheelLineSparks smoke; SFxSteamKind::sizeMin / Max (opacity); SFxBodyBox lo is the maximum;
  litColourScale and unlitColourScale swapped; CVehicleModelSet and its lights (the event's markers, pickups, ramps).
- Tags and traffic: TAG_BUMP and `chevron` (car health), g_hudCars (crashed cars), m_free* and m_pending* bitmaps (in use),
  g_trafficFrozen (timed sections), g_trafficNoBlink (scripted), SetLaneByKey / g_laneValues (crash value), CTrafficCar behind / ahead.

## Likely mistakes in the game's code
- RoadAdvanceNode and AdvanceNode drop the node reached on a new lane. CheckSunkBelowRoad crosses the two edges of the lane.
  AILaneAfter has no effect. LanesAreSideBySide tests the node's kind for the player in one of three loops only.
- DoCrashBreakerBlast: "four nearest cars" never taken, sort wrong. VehicleTrafficResponse: a wall touch skips canCrash.
- CarGatherContacts clears the wrong ramp flag. The PAL factor is on the damper only. Yaw limit jumps back above 110 mph.
- UpdatePartStates uses its index after the loop; LatchBrokenPoints never steps on; UpdateWearLevel's rear shares stay 0;
  PartProbeExtents fills all four from out[0]; UpdateWobble takes degrees as radians; UpdateSpeedSpread uses the position.
- FxSlidingCar compares metres per frame with 12 m/s. CRaceResults::enabled is indexed by drawing order, not by racer.
