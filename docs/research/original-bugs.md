# Likely mistakes of the original game

Places where the code of Burnout 3 itself does something that its programmers can hardly have meant.

- **The matching source must keep every one of them.** `src/` has to compile to the bytes of the original file, so a mistake there is part of the job. Do not correct
  one in `src/`.
- **None of them was tested in the running game.** The list comes from reading the code. What a player would see is worked out from the code too, and says "not known"
  where that was not possible.
- **The PC version may correct them**, with an override under `port/` and a row in `port/README.md` ("Bugs of the original game fixed"). So far it corrects one, marked
  **fixed in the PC version** below (crash mode's damage tally).

The columns: **What the code does** can be checked at the address (`grep -rni "FUNCTION: 0x00<address>" src` finds the function). **Sure** says how sure it is that this is a
mistake: *read in the code* means that the code contradicts itself or can never do what it is there for; *probably* means that it may have been meant so.

## Computer drivers (AI)

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0x16C4B0 | CB3AIAvoidance::GenerateTarget | On a clear road it looks for something close on both sides of the car. The loop for the higher side runs while `i >= high + 4`, starting at `high`, so it never runs | `i <= high + 4` | A driver goes straight on when something is close on one side, but not when it is on the other | read in the code |
| 0x16FCD0 | CB3AIAvoidanceMap::GetChannelRisk | Adds up the crowded strips between the car and a strip; the free space is read at `[j]`, the kind of obstacle at `[j + channel]` | `[j]` for both | Not known; now and then a wrong side chosen to pass | read in the code |
| 0x16EC70 | CB3AIAvoidanceMap::CheckCrashingTraffic | Moves the box of a crashed car on to the time of meeting, then moves its end by that time once more | The end moved only by the short time after the meeting | Drivers keep clear of more road than a sliding wreck needs | probably |
| 0x170820 | CB3AICar::Update | After a car was put back on the road, multiplies the tuned "minimum speed" by the factor from mph to m/s, although it is in m/s everywhere else | The value as it is | A car that was put back starts at less than half the speed | read in the code |
| 0x171BE0 | CB3AIDriver::CheckForDrift | Starts a drift when the steering angle is below minus the limit; there is no such test for the other sign | The size of the angle, without its sign | Drivers start drifts to the left later than to the right (only by the time to the corner) | read in the code |
| 0x169D70 | IsLinedUp | Tests `Abs(difference > limit)`, the size of a yes or no | `Abs(difference) > limit` | A driver may line up an attack on a car that is much slower | read in the code |
| 0x169540 | CAIBehaviour::Update (WaitTime) | The pause between two attacks is the driver's aggression times the longest pause; the tuned shortest pause (0.5 s) is never read | Shorter pauses for aggressive drivers, between the two limits | The angrier a driver gets, the longer it waits before the next attack | probably |
| 0x1989A0 | SlamImpl | Notes "I have hit" in the behaviour of the attacker only if that is a player, who has no use for it. So a computer driver never reaches the state in which it steers away after a slam (state 6) | Computer drivers | Drivers do not turn away after a slam | read in the code |
| 0x1714F0 | ResetCarInSlice | On a loop it wraps the node only when it is greater than the count, so node = count, one past the end, gets through. Its callers pass "last good slice - 8", which can be below zero | `>=`, and a wrap below zero | Probably nothing; at worst a car put back at a wrong place near the start line | read in the code |
| 0x174F70, 0x174EE0 | RoadAdvanceNode, CRoadSeg::AdvanceNode | At the end of an open track they step to the lane beside it, but do not hand back the node reached there | `*node` set too | Not known; only at the end of a point-to-point track | probably |
| 0x1712E0 | CB3AICar::CheckSunkBelowRoad | The share across the lane is 0 at the first edge and 1 at the second, but the heights of the edges are mixed the other way round | The two edges exchanged | On a road that slopes sideways, "sunk below the road" is found too early or too late | read in the code |
| 0x178310 | CRoadSeg::GetLaneUseFlags | For a player's own car only the first of three loops looks at the kind of node; the other two count every node as one to avoid | The same test in all three | Not known (concerns only the player's car while the computer drives it) | read in the code |
| 0x176290 | UpdateCurrentSegment | The flag "side 0 was taken" has no first value | `false` | Not known; a car at the end of a lane may not look at the other side | read in the code |
| 0x178B80 | AILaneAfter | Walks from lane to lane and does nothing with the lane it reaches | The point moved to that lane | Nothing that can be told | probably |
| 0x1724F0 | CB3AIDriver::CalculateDesiredSpeed | With no local player it reads the player's data through a null pointer | A test in front | Nothing: there is always a local player | read in the code |
| 0x172FA0 | CB3AIDriver::CalcSpeedMatchSpeed | Works out how much boost the driver lacks and does not use it | Not known | Nothing | probably |

## Cars, physics and damage

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0x117870 | PlayerCarUpdate | Passes the tuned time of the rumble at the start of a boost as its strength and the strength as its time | The other way round | The controller shakes for another time and with another strength than was tuned | read in the code |
| 0x117F90 | CVehicle::GetDrivingControls | Where the player may crash the car on purpose, four buttons stand for the four corners, but two of them are set by the same button (X) | A fourth button | One corner of the car can not be chosen | read in the code |
| 0x119D60 | CVehicle::DoCrashBreaker | Chooses another direction for the kick when `flags & 0x60` is set, which it never is | Kicks to the side as well | The car always gets the same kind of kick | read in the code |
| 0x115130 | DoCrashBreakerBlast | Wants the four nearest cars of local players to follow the blast, but goes through a list that holds only crashed traffic, so it finds none. The sorting of the four compares with the wrong entry too | The list of the racers' cars | A second player's car near a crashbreaker does not blow up in turn | probably |
| 0x112E70 | VehicleTrafficResponse | A car that also touches a wall crashes into traffic however slow the hit is, and without asking whether this crash is allowed | The same tests as away from a wall | Slow touches of traffic beside a wall are crashes | probably |
| 0x11AEF0 | CVehicle::DoDrivingWorldCollision | When another racer pushes a car along a wall, reports the hit as kind 2 (grinding), with the other car as the attacker | Perhaps a kind of its own | The other racer gets the credit for grinding | probably |
| 0x122D00 | CarGatherContacts | When there is no room for the faces of a crash ramp, switches off the flag of the other kind of ramp | Its own flag | Not known; needs more than 90 triangles near the car | read in the code |
| 0x1239C0 | CVehicle::CollideWheels | On a 50 Hz PAL console the longer frame is taken into account in the shock absorber's speed only | The same frame time everywhere | Slightly other suspension on PAL consoles | probably |
| 0x11D460 | ApplyDrivingForces | The limit on turning in a drift goes from the "fast" value at 60 mph to the "slow" one at 110 mph, and back to the "fast" one above that | The "slow" value above 110 mph | In a drift the car turns differently from one moment to the next as it passes 110 mph | read in the code |
| 0x12C5F0 | CPartDyn::LatchBrokenPoints | For each point where steam can come out it looks at the first point's place; the pointer is never moved on | The next point each time | All steam points start together, by the wear beside the first | read in the code |
| 0x12C860 | CPartDyn::UpdatePartStates | A last step should let a pushed-up bonnet hang loose, but it uses the index that the loop before left one past the last part | The bonnet's index | The bonnet stays on in some crashes | read in the code |
| 0x12EBA0 | UpdateWearLevel | How far a rear corner is pushed in is worked out with minimum and maximum exchanged, so it is always 0 | As for the front corners | Hits from behind do not raise the car's damage, and do not knock the rear wheels off by depth | read in the code |
| 0x131780 | PartProbeExtents | Measures four edges of a part, then overwrites all four with the first | Each edge with its own lower limit | Not known; parts drawn or fitted a little wrong | read in the code |
| 0x127180 | CCarView::HitAllSides | Gives points on the car's box as fractions from 0 to 1, but -1 for two sides | 0 | The hits on two sides lie outside the car, so the wreck looks a little different | probably |
| 0x121B50 | CGearbox::Select | With only one gear the engine speed becomes the radius of the wheels | The speed worked out from the car's speed | Nothing as long as every car has more gears | read in the code |
| 0x18DA00 | UpdateWobble | After a slam the angles of the roll and the nod, in degrees, go into sine and cosine, which take radians; they are also set back before the car is drawn | Radians, and drawn | Nothing: only the swing from side to side is seen | read in the code |
| 0x18E710 | UpdateSpeedSpread | Keeps four "speeds" that are the length of the car's position, not of its velocity | The velocity | Not known; the test whether a computer driver is stuck depends on it | read in the code |
| 0x1170B0 | CDebugDisplay::DrawHulls | Draws every triangle of a hull from the same first three points | The triangle's own points | Nothing: a drawing for the developers | read in the code |

## Traffic

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0x1A8640 | CB3TrafficVehicle::UpdateTrailerPosition | For trailers with two axles it advances the rear axle twice and the front one never | Each axle once | A long trailer may tilt a little wrong on hills | read in the code |
| 0x1A8220 | CB3TrafficVehicle::InitaliseTrailerPosition | Adds the trailer to the lists of near cars (8 and 25 places) without looking whether they are full, which the function above does | The same test | Not known; needs many cars near the player when a truck appears | read in the code |
| 0x120F30 | PoolCarUpdate | Works out the impulse between a crashed truck and its trailer and does not use it; the two are only pushed together | The impulse applied | Truck and trailer hang together more loosely | probably |
| 0x19E6D0 | CTrafficLight::Update | A light without an amber phase goes from green to green, for the length of the red phase | Red | At such a light the traffic never stops | read in the code |
| 0x1A0B70 | CalcFormationSpeedChange | The cars on the two lanes beside a car are counted, but the second one's result replaces the first; then it is divided by their number | A sum | Traffic keeps its formation only half as firmly when there are cars on both sides | read in the code |
| 0x1A5F90 | CSpawnEntry::PickColour | Compares a number from 0 to 99 with `<=`, so the first colour gets one per cent more and the last one less | `<` | Nothing that can be told | read in the code |
| 0x1A5E30 | PickSpawnEntry | The same `<=` for the kinds of traffic car; for an unknown kind it reads variables that were never set | `<`; no unknown kinds | Nothing that can be told | read in the code |
| 0x19B890 | CTrafficJunction::Update | While the car of lane 3 crosses, it looks at `m_lane3Car`, which was set to "none" when the car started | The crossing car | Not known; the second car at such a junction may wait without need | probably |
| 0x1A20F0 | the traffic's update | With two players the traffic follows the one who has driven furthest without a crash; if neither has driven at all, the place it follows was never set | The first player's place | Not known, and only at the very start | read in the code |

## Race, score and modes

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0x18E890 | UpdateRacePosition | Looks for the best placed local player with `rank < number of racers` | `<=` | The last place is not noticed; with one player the value stays the same anyway | read in the code |
| 0x2D6C0 | CB3ChampionshipChallenge::Score | Sorts the table by points until nothing changes; two local players with equal points are exchanged each time | Equal players left as they are | Nothing: a Grand Prix has one local player. With two the game would stop here | probably |
| 0x1994D0 | CAwardTracker::Credit | The sixth takedown in the short time for "double takedown" reads one entry past its four, which is the first of the takedown spree's | The fourth entry again | A sixth quick takedown gives other points (300) and the message REVENGE! | read in the code |
| 0x195CE0 | ScoreWindowAwards | "Takedown Denied" is shown to the other racer, but its points go to the racer who escaped | The points to the one who gets the message | The points for both messages go to one racer | probably |
| 0x195490 | DetectAndScoreCrashEscape | The two times it uses have each other's names in the developers' settings | The names exchanged | Nothing; at most the two times were tuned the wrong way round (1 s and 3 s) | probably |
| 0x192EA0 | CB3Score::Prepare | If no road is found at the lap line, reads through a null pointer | A test in front | Nothing: harmless on the Xbox, a crash on other machines | read in the code |
| 0x17B0A0 | UpdateComboSpins | Tests `angle > 50 and angle > 130`, so the first half says nothing. A car that spins on its roof always passes the test and gets "Cartwheel", and "Head Spin" is never reached. The time spent turning counts for one direction only | "Between 50 and 130" for the cartwheel; both directions | The award "Head Spin" is never given | read in the code |
| 0x17DD20 | CBreakerState::ShareContact | Shares a wreck between two players by their shares in the other car; if neither has one, divides by zero | A test in front | Not known; perhaps wrong shares in the crash modes for two | probably |
| 0x17CE70 | CB3CrashRamp::Setup | A ramp of an unknown kind gets sizes that were never set | No unknown kinds | Nothing | read in the code |
| 0x2BE90 | CB3OnlineTurnBasedCrashLogic::SetGameModeStatusMessageDelivered | Writes the first player who answers into all eight free places of the list, for want of a `break` | One place each | With three or more players online the crash party may wait for ever for the others | read in the code |
| 0x29F30 | CModeCOnline::OnRaceCarCollision | For a light bump returns a yes or no that was never set | `true` or `false` | Not known; in an online Road Rage the bump may or may not count as damage | read in the code |
| 0x2BFE0 | CModeCRacing::OnCrashStart | Writes the place of the crash into an array of two by the racer's number, which can be higher | One entry for each racer | Not known; the bytes behind the array are overwritten | probably |
| 0x2C070, 0x28440, 0x28940 | IsAftermathPlaying of the three online crash modes | Each asks for a state that its mode never enters (8, 8 and 9; the modes go from 7 to 9, 9 and 8) | The state in which the results are exchanged | Online, the values over the crashed cars are not shown after the crash (CB3CrashScore::Render) | probably |
| 0x29140 | CB3OnlineRoadRageRaceLogic::OnWorldPrepared | For a track that is not in its list the time limit is never set | A time for every track | Nothing with the tracks on the disc | read in the code |
| 0x157C20 | EventText | Crash event 89 is said to open a junction "in the USA", like the last events of the other ranks, but the last of its rank is 99 | The ordinary text | A wrong line on the map for this event | read in the code |

## Cameras

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0x164200 | FlowEntryScore | A racer coming up from behind counts more for the camera the further back it still is (up to 500 m) | The nearer, the more | The crash camera may look at a far racer and not at the near one | probably |
| 0x1645A0 | CB3CrashAnalyser::UpdateCollisionOdds | Compares each car with as many rows as there are entries, although fewer rows were filled | The number of filled rows | Not known; now and then a wrong choice of what to look at | read in the code |
| 0x15F0A0 | CB3BehaviourRotate::Prepare | Sets the angle to start at but does not use it for the first picture | The first picture at that angle | One picture from another side when this camera starts | probably |
| 0x15D7C0 | CFlowTimer::TrackPose | Moves the camera towards a point that was never set | The place of the camera | Not known; perhaps a jerk while one camera passes into another | read in the code |
| 0x15F550 | FovFromDist | Halves the angle under which 10 m are seen at the car's distance and takes that as the whole field of view | The whole angle | Cameras beside the road are zoomed in twice as far | probably |
| 0x1629A0 | CameraRayFilter | For one kind of surface it tests a share of the way (0 to 1) against 10, which it can never reach | A smaller number, or metres | Nothing that can be told | probably |

## Effects and drawing

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0x453F0 | DrawScrapes | Multiplies the width of a scrape mark by the place of its strip in the texture (0, 0.25, 0.5, 0.75) | The width alone | One scrape mark in four has no width; the others are narrower than set | read in the code |
| 0x44170 | DrawSparkList | Sparks fade with the world's z coordinate, not with the distance from the camera | The distance | How bright sparks are depends on where on the map they fly | read in the code |
| 0x186030 | FxSlidingCar | Compares the way a car slides in one frame with a limit of 12 meant for a speed in m/s | The speed | Sliding traffic cars leave no scrape marks | probably |
| 0x1797F0 | CBoostBar::UpdateEffects | Two values of the blur should move slowly to what is wanted; the direction is wrong, so each step ends exactly there at once | A slow change | The blur changes at once with the speed | read in the code |
| 0x41480 | FeViewPassA | The third of three vertical blur steps uses the horizontal size (0x4150C) | The vertical size | The blur at the edge is slightly uneven | read in the code |
| 0x1AE340 | RenderWorldView | Leaves out the blur in a crash mode for two after its intro, but asks at the same time that the session is another one, which can not be | Without the second question | The blur is not left out there (0x1AE629) | read in the code |
| 0x33F20 | the drawing of the light trails | Divides the colour of the larger group by 128 again for each point (0x37C8D) and never uses it | Once | Nothing | read in the code |
| 0x18BF70, 0x18B250 | the event's markers, CB3GameData::Prepare | Start markers are drawn only if they are marked as finish markers, which they never are | Start markers drawn | No marker at the start line | probably |
| 0xF6DC0, 0xF7C20 | FeTextDrawB, FeTextDrawA (table at 0x408FE0) | Of the eight places at which the glow of a text is drawn, the last repeats the sixth, (-0.8, 0.8) | (-0.8, -0.8) | The glow of a text is weaker at one corner | read in the code |
| 0x1C2D90 | Draw2DTextBoxShadowA | "To the last line" sets the last line to -1, but the test for it looks at the first line | The last line | Nothing: such a text would not be drawn at all, so nobody asks for it | probably |
| 0x1C3380, 0x1C34A0 | FeTextCharPos, FeTextCharSize | A line number equal to the number of lines gets through the test (`index > lines`) | `>=` | Nothing that can be told | probably |
| 0x1AFF70 | WalkMesh | Marks the sides already tested with other bits than it clears; the box round a sphere is worked out with 0.577 divided by the radius | The same bits; multiplied | Nothing: it only costs time | probably |
| 0x1B1370 | CastSegmentFloatMeshNearest | Begins with the largest number as the nearest hit so far and does not look at the one it was given | The hit given | Not known | probably |
| 0x1BF6E0 | CSphereQueryTree::Visit | For the parts of a sphere that lies wholly inside it hands on a hit record that was never set | A record that is set | Not known | read in the code |
| 0x1C92C0 | CXmvMovie::Open | Takes the pictures per second divided by 60 as the time of a picture, which is right only by chance | 1 divided by the pictures per second | Not known; the films on the disc play at the right speed as far as known | probably |

## Menus and profile

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0x628D0 | NextNewSpecialEvent | Goes through the newly opened special events with the length of another list (that of new gold medals) | Its own length | When one race opens several special events, only the first may be announced | read in the code |
| 0x82BB0 | CB3MyBurnoutSettingsAudioPage::Update | The volume of the effects stops at 5 on the way down (`> 5`), that of the music at 0 (`>= 5`) | 0 for both | The effects can not be switched off in the options | read in the code |
| 0x1B45E0 | CSaveDevice::FindSave | Closes a handle for searching files with the function for ordinary handles | FindClose | Nothing: a little memory is lost | read in the code |
| 0x1B4A30 | CSaveDevice::Read | Moves the file's pointer to the wanted place, then reads with an "overlapped" record whose place is always 0 | The wanted place in the record | Nothing if every read begins at 0, which was not looked up | probably |
| 0x1B57A0 | CInput::SetRumbleEnabled | Stops the motors when the rumble is switched on, not when it is switched off | When switched off | A controller that shakes at that moment may go on for a while | probably |
| 0x1C340 | the unlocking of events | One rule asks for all earlier events of a group; without the flag for gold it closes the event if one of them has a medal | It should open then | Not known: whether any event on the disc uses this rule was not looked up | probably |
| 0x1CBC0 | IsCarEarned | For the cars won with all targets and with all special events it also looks through every flag, but if all are set the car is still not earned | `earned = true` after the loop | Nothing: the count that is asked first gives the car | read in the code |
| 0x1BBE0 | CommitPendingMedal | For a crash event it takes the earlier medal from the list of the races | The list of the crash events | Not known; perhaps a wrong "new medal" after a crash event | read in the code |
| 0xE5B90 | FeResultRowText | Shows the crash total of an online opponent in the row for points | The points | A wrong number for the opponent after an online race | probably |
| 0x9EA20 | CB3OnlineLobbyPage::Open | Gives 256 characters to a text that holds "?" and 2 to the line about the game's options | The other way round | Nothing seen: the line runs into the memory behind it | probably |
| 0xA9A90 | OnlineAddGame | After nine games it compares with a tenth entry that does not exist | The last entry | Not known; with many games online a wrong one may be listed | read in the code |
| 0xCFA90, 0xCDAD0 | CB3OnScreenKeyboardComponent::AddCharToString, PrepareObjects | Clears a buffer of 64 characters of two bytes with 0x40 bytes | 0x80 bytes | Nothing that can be told | read in the code |
| 0xD7730 | CFeFlashSprite::SetPhase | A time below 0 gives the outline of the flash a phase below 0, which nothing catches | 0 as the lowest phase | Not known | probably |
| 0xDAED0 | CB3SatNavComponent::OpenEntryView | For a race it uses a point that only the way for crash junctions sets | A place for the race | Not known; perhaps a marker in a wrong place for a moment | read in the code |
| 0x571608 | the follower's gap on the World Tour map (`krFollowerHalfGap`) | The constant is worked out from itself, so it is 0 | From the gap | A sprite of the map stands a few points off | read in the code |
| 0xC5A20 | FeSplitTitleText | If there is no space before the middle of a long title, it cuts at the middle and leaves out the letter there | The letter kept | A letter is missing in a long title without a space; no text on the disc is known to do it | read in the code |
| 0xC9870 | CFeHelpBox::Setup | Works out how far to move the text without the size of the letters | Times the size of the letters | A help text stands a little off the middle | probably |
| 0xBF5F0 | CB3CarStatsComponent::Update | A bar that falls stops only at the smallest value, not at the one wanted, and climbs back if it went too far | A stop at the wanted value | The bars of the car's values swing a little when they fall | read in the code |
| 0xF0EA0 | CB3VSelectComponent::Setup | Gives the "NEW" sprite back to another layer (+2) than it was taken from (+3) and keeps the pointer | The same layer, and no pointer | Not known | read in the code |
| 0xB1190 | CB3OnlineRecordsDisplayMenuPage::UpdateNormal | Near the end of a table the right trigger moves the cursor to the last line on the screen without moving the table | The table moved to its end | The trigger stops before the end of the table | read in the code |
| 0xAE320 | CB3OnlinePlayerStatsPage::Update | Numbers of cars and tracks are refused only above 0x43 and 0x24, which are the numbers of entries | From these numbers on | Nothing unless the server sends such a number | read in the code |
| 0xAF9E0 | CB3OnlineReadMailMenuPage::SendEnteredText | Shows "sending" when the mail could not be sent, "not delivered" while it is under way | The other way round | The wrong message for a moment; if the sending fails, one without a button | read in the code |
| 0x92E70 | CB3OnlineBuddiesMenuPage::OnKeyboardCancel | Does nothing in the state in which a password is typed | Back, as in the others | The keyboard for the password can not be left with "back" | read in the code |
| 0x93F40 | CB3OnlineBuddiesMenuPage::PollRemovePrompt | If nothing applies to the chosen friend, uses a result that was never set | An error | Not known; perhaps a wrong message | read in the code |
| 0x919F0 | CB3OnlineDupNameMenuPage::Update | "Accept" on one of the offered names does nothing | The name taken | An offered name can not be chosen this way | probably |
| 0x91F10 | CB3OnlineDupNameMenuPage::ConfirmName | Asks whether a text in a buffer of 16 bytes is longer than 16 | A lower limit | Nothing that can be told | read in the code |
| 0x98050 | CB3OnlineGameCreateOptionsPage::Activate | Takes the text for the password twice and loses the first | Once | Nothing: a little memory is lost until the screens are left | read in the code |
| 0x8E8D0, 0x8EF30 | CB3CreateAccount1MenuPage::OnKeyboardDone, IsFormValid | The two passwords are compared without regard to capital letters | An exact comparison | A password mistyped only in its capitals is accepted | read in the code |
| 0x7A6C0 | CB3MultiplayerNamesPage::Update | Gives back the list `m_vSelect`, but the screen uses `m_vOptionsSelect` | The list in use | Not known | read in the code |
| 0x6B240 | CB3OnlineEndOfRaceState::StatusMaskA | For the pages 2 and 3 the buttons to show were never set | None | Not known; nobody may ask on these pages | read in the code |
| 0x6B380 | CB3PartyCrashSetupState::OnMessage | A loop over all places clears the same one (`m_index`) each time | `[i]` | Not known; perhaps an old choice left over | read in the code |
| 0x9BF20 | SelectOnlineTrack | Opens the row of the laps where it should be closed and the other way round | The opposite | Nothing: the next step corrects it | read in the code |
| 0x9A3A0, 0x9A8D0 | CB3OnlineGameOptionsPage::ChangeTrackOption, ChangeCrashOption | Read a byte as the mode before the change (`m_oldMode`) that nothing writes | The mode before the change | Not known | read in the code |

## HUD

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0xB6F90 | DrawTallySprite | Writes 5000, 10000 or 20000 into a text with room for four characters | A longer text | Nothing on the Xbox: the bytes behind it are free. **Fixed in the PC version** (12 characters, `port/src/frontend/widgets/crashtallysprites.cpp`), where it stopped the game | read in the code |
| 0x526C0 | CB3HUDManager::Construct | Sets the upper left corner of each player's area twice and the lower right one never | Each once | Nothing: every mode sets the corners itself | read in the code |
| 0x5B670 | PromptDrawB | Hands the number of corners (4) to the step that joins the strips of a text, not the number of strips (0x5BD36, 0x5C24E) | The number of strips | Small gaps or overlaps in large texts, if anything | read in the code |
| 0x5CA10 | DrawGradientQuads | The second colour step is tested with 0.48 again and not with 0.51; on another way the last colour is never set | 0.51; the colour set | Not known; perhaps a wrong colour on single letters | read in the code |
| 0x18F060 | the name tags of the cars | Remembers "near enough for a text" by the order of drawing, not by racer | By racer | A tag may change between text and triangle when two cars change their order | probably |

## Sound

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0x14E7D0 | CTrackAudio::PlayCarHit | When two racers' cars touch, the 2.5 times louder scraping of the first is multiplied once more for the second. A second test for the same kinds can never be reached | Each car by itself | The second car scrapes 6.25 times as loud as set | read in the code |
| 0x14DDF0 | CTrackAudio::PlayPayloadHit | For an unknown load looks up a sound by a number that was never set. The table for drums of hay holds no sound at all | No sound; the hay's sounds | Drums of hay fall off a truck without a sound | read in the code (the drums: probably) |
| 0x142550 | CB3SoundCrashedTraffic::Init | Always returns "failed", also when it went well | "Went well" | Nothing: nobody asks | read in the code |
| 0x147800 | AssignAmbientSlot | The horns of cars and vans use the volume of the car; the setting "Car Horn Volume" is not read | The setting | Car horns are as loud as the passing cars | read in the code |
| 0x151B70, 0x151D30 | CTrackAudio::UpdateRadiatorSteam, UpdateFireLoop | The loop over the local players keeps only the last one's answer | Stop when no player needs the sound | Split screen: no steady hiss or fire when only the first player's car burns | read in the code |
| 0x140D30 | CSfxPlayer::PlayTakedownHit | From the sixth level on the pitch is never set | The highest pitch | Not known; perhaps an odd sound at a very long chain | read in the code |
| 0x1CE6A0 | CAudioStream::Play | Notes from where in the song to begin, but nothing reads it | A start in the middle | Nothing: songs begin at their start | read in the code |
| 0x1C9660 | BankRead | Also when the file could not be read it works out the bank's entries and reports success | "Failed" | Nothing with a good disc | probably |

## Network

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0xFCE80 | CNetSession::UpdateHostKeepAlive | When a new host is named, looks up who knows it already in the last message read, not in the one that won | The winner's list | Some players are told twice or not at all; a change of host may fail with several players | read in the code |
| 0x102C00 | UnpackResult | Leaves out why a player finished, although it is sent | All values | Not known; perhaps a wrong result line for an opponent | probably |
| 0xFDE90 | HandleStartCountdown | Uses the message's time and list even when there was no new message, and they were never set | Return at once | Nothing: it is called for new messages | read in the code |
| 0xFD830 | ProcessNATData | Notes 15 as the time at which it began to look for a player's address, not the present time, and gives up after 15 s | The present time | Not known; the search counts as too long from half a minute after the start of the game | read in the code |
| 0x1B9230 | LobbyMsgCallback | For a message without any of the known marks it hands on the text of `g_lobbyRecord`, not the text that came | The text that came | Not known; perhaps an old text in the chat | probably |
| 0x1BA7E0 | CLobbyClient::LogInToServer | Writes name, password and the consent to the terms into a record, then begins the record again before it is sent | Not known; perhaps left from an earlier way to log in | Nothing: the game logged in this way | read in the code |
| 0x1BD420 | CLobbyClient::SubmitRanking | Limits what it appends to a text by the size of the whole buffer, not by the room left | The room left | Nothing with the texts of the game | read in the code |
| 0xB4B10 | CB3OnlineUploadResultsPage::SubmitRanking | For the damage of a crash event it reads the values of the mode for a team, and for a team those of the event played in turns; the takedowns are sent as the "distance survived" | The other way round; not known | Perhaps 0 or a wrong damage in the online rankings | probably |
| 0x1BE020 | BuddyUnmuteCallback | Hands its caller the address of the function to call, not the value that belongs to it | The caller's value | Not known | read in the code |
| 0x1B7AB0 | CNetSession::SetGameID | In the second ten of a list it tests entry 10 + i but clears entry i | Entry 10 + i | Not known | read in the code |
| 0x216DB0 | LobbyApiCancelOnce (EA's library) | Accepts only the numbers 0 to 5, although the numbers it has given out begin at 0x1000 | The numbers it gave out | Nothing | read in the code |
