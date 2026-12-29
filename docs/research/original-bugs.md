# Likely mistakes of the original game

Places where the code of Burnout 3 itself does something that its programmers can hardly have meant.

- **The matching source must keep every one of them.** `src/` has to compile to the bytes of the original file, so a mistake there is part of the job. Do not correct
  one in `src/`.
- **None of them was tested in the running game.** The list comes from reading the code. What a player would see is worked out from the code too, and says "not known"
  where that was not possible.
- **This is a list, not a list of work**: new finds are only written down here (decision of 2026-12-29). The PC version keeps them too and corrects only what breaks the game, with an override under
  `port/` and a row in `port/README.md` ("Bugs of the original game fixed"). So far that is one: the lobby's player list (0x216810).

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
| 0x110AF0 | UpdateEntityPhysics | The list of the boxes that lie side by side along x has 256 places and no test, while the table of cars, props and parts has 1224; the list of contacts beside it (also 256) is tested | The same test | Memory behind the list overwritten, perhaps a crash, if more than 256 ever lie side by side; not shown to happen | the missing test is sure, the rest is not |
| 0x12ACC0 | SCarPartFx::BendRear3 | Hands the strength of a hit to the sound, where the functions beside it hand over the loudness | The loudness | The rear part of the car bends with a sound louder or softer than the others | read in the code |
| 0x130C80 | SCarPartFx::GetHullPoints | Tests the upper point of the car's one side once with the direction of the other side's roof edge | Its own edge | Nothing seen: the shape for collisions may differ a little on that side when the roof is bent | read in the code |
| 0x10FCE0 | SegmentSegmentDistance | Gives 1000 ("far away") for two ways that cross at exactly 90 degrees, meant for ones without a length | The distance | A car that is not crashed could pass for one step when it meets traffic at a right angle; the limit is so small (0.000015) that it will hardly ever happen | read in the code |
| 0x110420 | ResetEntityTable | Clears 6 of the 16 bytes of each list of near cars | All | Nothing: the counts are cleared | read in the code |
| 0x119D60 | CVehicle::DoCrashBreaker | Chooses another direction for the kick when `flags & 0x60` is set, which it never is | Kicks to the side as well | The car always gets the same kind of kick | read in the code |
| 0x115130 | DoCrashBreakerBlast | Wants the four nearest cars of local players to follow the blast, but goes through a list that holds only crashed traffic, so it finds none. The sorting of the four compares with the wrong entry too | The list of the racers' cars | A second player's car near a crashbreaker does not blow up in turn | probably |
| 0x112E70 | VehicleTrafficResponse | A car that also touches a wall crashes into traffic however slow the hit is, and without asking whether this crash is allowed | The same tests as away from a wall | Slow touches of traffic beside a wall are crashes | probably |
| 0x11AEF0 | CVehicle::DoDrivingWorldCollision | When another racer pushes a car along a wall, reports the hit as kind 2 (grinding), with the other car as the attacker | Perhaps a kind of its own | The other racer gets the credit for grinding | probably |
| 0x122D00 | CarGatherContacts | When there is no room for the faces of a crash ramp, switches off the flag of the other kind of ramp | Its own flag | Not known; needs more than 90 triangles near the car | read in the code |
| 0x1239C0 | CVehicle::CollideWheels | On a 50 Hz PAL console the longer frame is taken into account in the shock absorber's speed only | The same frame time everywhere | Slightly other suspension on PAL consoles | probably |
| 0x11D460 | ApplyDrivingForces | The limit on turning in a drift goes from the "fast" value at 60 mph to the "slow" one at 110 mph, and back to the "fast" one above that | The "slow" value above 110 mph | In a drift the car turns differently from one moment to the next as it passes 110 mph | read in the code |
| 0x12C5F0 | SCarPartFx::LatchBrokenPoints | For each point where steam can come out it looks at the first point's place; the pointer is never moved on | The next point each time | All steam points start together, by the wear beside the first | read in the code |
| 0x12C860 | SCarPartFx::UpdatePartStates | A last step should let a pushed-up bonnet hang loose, but it uses the index that the loop before left one past the last part | The bonnet's index | The bonnet stays on in some crashes | read in the code |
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
| 0x17DD20 | CB3CrashScore::ShareContact | Shares a wreck between two players by their shares in the other car; if neither has one, divides by zero | A test in front | Not known; perhaps wrong shares in the crash modes for two | probably |
| 0x17CE70 | CB3CrashRamp::Setup | A ramp of an unknown kind gets sizes that were never set | No unknown kinds | Nothing | read in the code |
| 0x2BE90 | CB3OnlineTurnBasedCrashLogic::SetGameModeStatusMessageDelivered | Writes the first player who answers into all eight free places of the list, for want of a `break` | One place each | Nothing: in this mode the others always count as dropped, so the owner does not wait for them (0x100440 sets the mark, 0x101C90 clears it only for a player with a car). With that mark forced off the owner waits for ever | tested in the PC version with two and three players (`batches/cp1.md`) |
| 0x29F30 | CB3OnlineStageLogic::OnRaceCarCollision | For a light bump returns a yes or no that was never set | `true` or `false` | Not known; in an online Road Rage the bump may or may not count as damage | read in the code |
| 0x2BFE0 | COnlineCrashMode::OnCrashStart | Writes the place of the crash into an array of two by the racer's number, which can be higher | One entry for each racer | Not known; the bytes behind the array are overwritten | probably |
| 0x2C070, 0x28440, 0x28940 | IsAftermathPlaying of the three online crash modes | Each asks for a state that its mode never enters (8, 8 and 9; the modes go from 7 to 9, 9 and 8) | The state in which the results are exchanged | Online, the values over the crashed cars are not shown after the crash (CB3CrashScore::Render) | probably |
| 0x29140 | CB3OnlineRoadRageRaceLogic::OnWorldPrepared | For a track that is not in its list the time limit is never set | A time for every track | Nothing with the tracks on the disc | read in the code |
| 0x157C20 | CrashEventHelpTextId | Crash event 89 is said to open a junction "in the USA", like the last events of the other ranks, but the last of its rank is 99 | The ordinary text | A wrong line on the map for this event | read in the code |

## Cameras

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0x164200 | FlowEntryScore | A racer coming up from behind counts more for the camera the further back it still is (up to 500 m) | The nearer, the more | The crash camera may look at a far racer and not at the near one | probably |
| 0x1645A0 | CB3CrashAnalyser::UpdateCollisionOdds | Compares each car with as many rows as there are entries, although fewer rows were filled | The number of filled rows | Not known; now and then a wrong choice of what to look at | read in the code |
| 0x15F0A0 | CB3BehaviourRotate::Prepare | Sets the angle to start at but does not use it for the first picture | The first picture at that angle | One picture from another side when this camera starts | probably |
| 0x15D7C0 | CFlowTimer::TrackPose | Moves the camera towards a point that was never set | The place of the camera | Not known; perhaps a jerk while one camera passes into another | read in the code |
| 0x165EF0 | FlowKindCallback | When the crash camera looks whether something hides its new place, it ignores the kind of surface that is called "camera collision only" | Such a surface counts | Not known; perhaps the camera glides through one where it should cut | probably |
| 0x15F550 | FovFromDist | Halves the angle under which 10 m are seen at the car's distance and takes that as the whole field of view | The whole angle | Cameras beside the road are zoomed in twice as far | probably |
| 0x1629A0 | CameraRayFilter | For one kind of surface it tests a share of the way (0 to 1) against 10, which it can never reach | A smaller number, or metres | Nothing that can be told | probably |

## Effects and drawing

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0x453F0 | DrawScrapes | Multiplies the width of a scrape mark by the place of its strip in the texture (0, 0.25, 0.5, 0.75) | The width alone | One scrape mark in four has no width; the others are narrower than set | read in the code |
| 0x44170 | DrawSparkList | Sparks fade with the world's z coordinate, not with the distance from the camera | The distance | How bright sparks are depends on where on the map they fly | read in the code |
| 0x17FB10, 0x18AF90 | FxWreckedCarSmoke, UpdateSparks | Hand over the present place as the beginning of the way and the last frame's as its end, so that the age of the puffs along it runs backwards; FxLoosePartSmoke and others have it right. In the first the three puffs of a local player's car also share one rest | The other order; a rest for each | Hardly anything: the smoke's puffs of one frame age the wrong way round | read in the code |
| 0x1820D0, 0x182920 | FxSpawnSteam, FxSpawnImpact | Give one particle too few to the second ring (`n > n0` after `n--`); FxSpawnGlass has `>=` | `>=` | Hardly anything | read in the code |
| 0x186030 | FxSlidingCar | Compares the way a car slides in one frame with a limit of 12 meant for a speed in m/s | The speed | Sliding traffic cars leave no scrape marks | probably |
| 0x1797F0 | CBoostBar::UpdateEffects | Two values of the blur should move slowly to what is wanted; the direction is wrong, so each step ends exactly there at once | A slow change | The blur changes at once with the speed | read in the code |
| 0x41480 | SpeedBlurPassA | The third of three vertical blur steps uses the horizontal size (0x4150C) | The vertical size | The blur at the edge is slightly uneven | read in the code |
| 0x1AE340 | RenderWorldView | Leaves out the blur in a crash mode for two after its intro, but asks at the same time that the session is another one, which can not be | Without the second question | The blur is not left out there (0x1AE629) | read in the code |
| 0x33F20 | the drawing of the light trails | Divides the colour of the larger group by 128 again for each point (0x37C8D) and never uses it | Once | Nothing | read in the code |
| 0x18BF70, 0x18B250 | the event's markers, CB3GameData::Prepare | Start markers are drawn only if they are marked as finish markers, which they never are | Start markers drawn | No marker at the start line | probably |
| 0xF6DC0, 0xF7C20 | FeTextDrawB, FeTextDrawA (table at 0x408FE0) | Of the eight places at which the glow of a text is drawn, the last repeats the sixth, (-0.8, 0.8) | (-0.8, -0.8) | The glow of a text is weaker at one corner | read in the code |
| 0x1C2D90 | Draw2DTextBoxShadowA | "To the last line" sets the last line to -1, but the test for it looks at the first line | The last line | Nothing: such a text would not be drawn at all, so nobody asks for it | probably |
| 0x1C3380, 0x1C34A0 | FeGridLinePos, FeGridLineSize | A line number equal to the number of lines gets through the test (`index > lines`) | `>=` | Nothing that can be told | probably |
| 0x40B90 | InitCubeProbe | Clears 0x8000 bytes of each side of the reflected surroundings, which has 0x10000 | All of it | Nothing: each side is drawn before it is seen | probably |
| 0x1AFF70 | WalkMesh | Marks the sides already tested with other bits than it clears; the box round a sphere is worked out with 0.577 divided by the radius | The same bits; multiplied | Nothing: it only costs time | probably |
| 0x1B1370 | CastSegmentFloatMeshNearest | Begins with the largest number as the nearest hit so far and does not look at the one it was given | The hit given | Not known | probably |
| 0x1BF6E0 | CSphereQueryTree::Visit | For the parts of a sphere that lies wholly inside it hands on a hit record that was never set | A record that is set | Not known | read in the code |
| 0x1C92C0 | CXmvMovie::Open | Takes the pictures per second divided by 60 as the time of a picture, which is right only by chance | 1 divided by the pictures per second | Not known; the films on the disc play at the right speed as far as known | probably |

## Menus and profile

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0xE83C0 | CB3PostEventComponent::CentreItemY | Moves a row's bar, texts and icons, but not its shadow | All of them | While two rows of the standings change places, their shadows stay behind. Not tried in the game | read in the code |
| 0xC4AC0 | CB3EventSummaryComponent::Show | Keeps 10 characters for the text of a target; "$1,000,000" needs 11 with its end mark | Room for the longest | Only for a crash event with a target of a million or more: the next text would be joined to the amount. Not known whether there is one | the size is sure, the rest is not |
| 0xD80E0 | the map's list of events (widgets/satnav.cpp) | Counts a crash junction with a car to win also after its gold medal; a race then no longer counts | As for races | The map would go on showing the car's sign there; not known whether a junction has a car to win | read in the code |
| 0xEC920 | FeFitText | Measures a name in the ordinary font to cut it to its column, but it is drawn in the small one | The small font | Long names in the records are cut a little too early | read in the code |
| 0xEFF90 | CB3VOptionsSelectComponent::UpdateFrame | At 0xF0372 it also colours the values of the chosen row when none is chosen (-1), and reads in front of its lists | A test | Nothing known | read in the code |
| 0x628D0 | NextNewSpecialEvent | Goes through the newly opened special events with the length of another list (that of new gold medals) | Its own length | When one race opens several special events, only the first may be announced | read in the code |
| 0x82BB0 | CB3MyBurnoutSettingsAudioPage::Update | The volume of the effects stops at 5 on the way down (`> 5`), that of the music at 0 (`>= 5`) | 0 for both | The effects can not be switched off in the options | read in the code |
| 0x1B45E0 | CSaveDevice::FindSave | Closes a handle for searching files with the function for ordinary handles | FindClose | Nothing: a little memory is lost | read in the code |
| 0x1B4A30 | CSaveDevice::Read | Moves the file's pointer to the wanted place, then reads with an "overlapped" record whose place is always 0 | The wanted place in the record | Nothing if every read begins at 0, which was not looked up | probably |
| 0x1B36E0 | CDvdFile::Read | Reports an error only if the error number is 3, but the reading sets 2 (3 is the number of the file's state) | 2 | Nothing: a file read at once from a bad disc is simply short | read in the code |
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
| 0xB1190 | CB3OnlineRecordsDisplayMenuPage::UpdateBrowsing | Near the end of a table the right trigger moves the cursor to the last line on the screen without moving the table | The table moved to its end | The trigger stops before the end of the table | read in the code |
| 0xAE320 | CB3OnlinePlayerStatsPage::Update | Numbers of cars and tracks are refused only above 0x43 and 0x24, which are the numbers of entries | From these numbers on | Nothing unless the server sends such a number | read in the code |
| 0xAF9E0 | CB3OnlineReadMailMenuPage::SendEnteredText | Shows "sending" when the mail could not be sent, "not delivered" while it is under way | The other way round | The wrong message for a moment; if the sending fails, one without a button | read in the code |
| 0x92E70 | CB3OnlineBuddiesMenuPage::OnKeyboardCancel | Does nothing in the state in which a password is typed | Back, as in the others | The keyboard for the password can not be left with "back" | read in the code |
| 0x93F40 | CB3OnlineBuddiesMenuPage::PollRemovePrompt | If nothing applies to the chosen friend, uses a result that was never set | An error | Not known; perhaps a wrong message | read in the code |
| 0x919F0 | CB3OnlineDupNameMenuPage::Update | "Accept" on one of the offered names does nothing | The name taken | An offered name can not be chosen this way | probably |
| 0x91F10 | CB3OnlineDupNameMenuPage::ConfirmName | Asks whether a text in a buffer of 16 bytes is longer than 16 | A lower limit | Nothing that can be told | read in the code |
| 0x98050 | CB3OnlineGameCreateOptionsPage::Activate | Takes the text for the password twice and loses the first | Once | Nothing: a little memory is lost until the screens are left | read in the code |
| 0x8E8D0, 0x8EF30 | CB3CreateAccount1MenuPage::OnKeyboardDone, IsFormValid | The two passwords are compared without regard to capital letters | An exact comparison | A password mistyped only in its capitals is accepted | read in the code |
| 0x7A6C0 | CB3MultiplayerNamesPage::Update | Gives back the list `m_vSelect`, but the screen uses `m_vOptionsSelect` | The list in use | Not known | read in the code |
| 0x6B240 | CB3OnlineEndOfRaceState::ButtonsAllAtOnce | For the pages 2 and 3 the buttons to show were never set | None | Not known; nobody may ask on these pages | read in the code |
| 0x6B380 | CB3PartyCrashSetupState::OnMessage | A loop over all places clears the same one (`m_index`) each time | `[i]` | Not known; perhaps an old choice left over | read in the code |
| 0x95510 | CB3OnlineBuddiesMenuPage::BuildFriendMenu | For a player who was just found by name and is not in the friends list, neither the state (GetBuddyState 0x1BDCD0 writes nothing) nor "plays this game" (0x956B8) is set, but both are tested (0x95950) | "Not online" | The menu may offer to join that player by chance. Not tried in the game | read in the code |
| 0xA3D80 | CB3OnlineLobbyPage::BuildGameOptionsText | With the series lock "Same as Host" a guest looks up the host and reads the host's car without testing whether the host was found (0xA4080); CheckCarClassLimit (0xA3C40) has that test | The test | The game would crash if the lobby knows the host and the session's list of players does not, just after joining or while the host leaves; not known whether that can happen | the missing test is sure, the rest is not |
| 0x9BF20 | SelectOnlineTrack | On a track without laps it opens the row of the laps when the limit of players does not fit the mode | Closed always | Nothing: the next step corrects it | read in the code |
| 0x9A3A0, 0x9A8D0 | CB3OnlineGameOptionsPage::ChangeTrackOption, ChangeCrashOption | Read a byte as the mode before the change (`m_oldMode`) that nothing writes, so it is always "race" | The mode before the change | Going from a race or road rage to a crash mode keeps the number of the chosen track as the number of the junction: with the fifth track chosen, the fifth junction is selected and not "random"; with fewer junctions unlocked, an entry behind the list is read. Not tried in the game | read in the code |

## HUD

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0xB6F90 | DrawTallySprite | Writes 5000, 10000 or 20000 into a text with room for four characters | A longer text | Nothing on the Xbox: the bytes behind it are free. **Fixed in the PC version** (12 characters, `port/src/frontend/widgets/crashtallysprites.cpp`), where it stopped the game | read in the code |
| 0x526C0 | CB3HUDManager::Construct | Sets the upper left corner of each player's area twice and the lower right one never | Each once | Nothing: every mode sets the corners itself | read in the code |
| 0x5B670 | PromptDrawArriving | Hands the number of corners (4) to the step that joins the strips of a text, not the number of strips (0x5BD36, 0x5C24E) | The number of strips | Small gaps or overlaps in large texts, if anything | read in the code |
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
| 0x140D30 | CSfxPlayer::PlayTakedownHit | From the sixth level on the pitch is never set | The highest pitch | Nothing: both callers stay below that level | read in the code |
| 0x14F690 | CTrackAudio::PlayCarCrash | Multiplies the random numbers that shift the two copies of a crash's sound by 2^-32 twice, so each is shifted by -2 m and never by another way | Once: between -2 m and +2 m | Nothing that can be told: the copies are always at the same place | read in the code |
| 0x136610 | CVehicleAudio::UpdateRoadNoise | Takes the slip of the left front and the last left wheel for the right and the left front wheel | The two front wheels | Not known; the noise of the road follows the wrong wheel | read in the code |
| 0x146FA0 | CAmbientSlot::UpdateSlot | The level of a traffic car's horn may rise only until its first tone is full (`m_hornRising` is set once, when the horn starts). Each pause takes 0.25 a frame off it, and a level below the wanted one is left as it is | The horn rises again after each pause | A car that honks in bursts is heard once; after a pause of 4 frames or more its horn stays silent | read in the code |
| 0x145F60 | CAmbientSlotsPlace::Update | Works out how much each local player boosts, but hands on the first player's value for all | Each player's own | Split screen: how loud a passing car is for the second player follows the first one's boost | read in the code |
| 0x137E20 | CVehicleAudio::UpdateHorn | Starts the horn with volume 0; the updates that follow set no volume, which leaves it at 0 | A volume | The horn of the player's car is silent | read in the code |
| 0x142690, 0x1462B0 | CB3SoundCrashedTraffic::Update, KeepWreckNoise | A sound for sliding wrecks keeps its owner after its time is over, and only one without an owner is given to a new wreck | The owner cleared | Once 16 places of the wreck pool have had such a sound, wrecks in other places are not heard until the sounds are set up again | read in the code |
| 0x146530 | UpdateWhoosh | Compares the speed at which two cars come nearer, which is negative here, with positive limits; the volume and pitch for slow passing are never used | The speed without its sign | Slow and fast passing cars are equally loud | probably |
| 0x149B30 | CVehicleSoundBank::Start | Sets up the filters by the number of the entry, but later counts only the filters | The same count | Nothing if the filters are the first entries of a bank | probably |
| 0x1CCED0 | PoolVoiceUpdate | The fade of a sound before and after a pause: each frame it multiplies the volume that is already faded by the fade again; after the pause the first factor is 0, so the volume stays 0 for the five frames | The sound's own volume times the fade | Sounds go quiet faster than evenly before a pause, and after it come back at once and not little by little; new settings from the sound's owner may hide it. Not tried in the game | probably |
| 0x1CE6A0 | CAudioStream::Play | Notes from where in the song to begin, but nothing reads it | A start in the middle | Nothing: songs begin at their start | read in the code |
| 0x1CE6A0 | CAudioStream::Play | Does not go on when a bank's table is longer than the first read (0x800 bytes) and LoadBank has not opened it before: it says "not yet" for ever | The rest of the table read | Such a sound would never start; not looked up whether the disc has such a bank | read in the code |
| 0x18E3E0 | RepositionCarInLane | Counts the way between two points of the road from the wrong end: 0 is the next point here, but the present one wherever else the number is used (aiavoidance.cpp, entitymgr.cpp) | The same end | A car that is put back on the road may stand up to one road point off | probably |
| 0x1CD200 | RemapMixBin (inlined) | Gives a value that was never set for an output it does not know | A default | Nothing: such outputs do not occur, and the value would be 0 | read in the code |
| 0x1CE9F0 | CAudioStream::Resume | A second call while a stop is still under way drops the request of the first, so that the stream ends paused | Kept | Nothing: no caller found that does it | read in the code |
| 0x1C9660 | BankRead | Also when the file could not be read it works out the bank's entries and reports success | "Failed" | Nothing with a good disc | probably |

## Network

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0xFCE80 | CNetSession::UpdateHostKeepAlive | When a new host is named, looks up who knows it already in the last message read, not in the one that won | The winner's list | Some players are told twice or not at all; a change of host may fail with several players | read in the code |
| 0x102C00 | UnpackResult | Leaves out why a player finished, although it is sent | All values | Not known; perhaps a wrong result line for an opponent | probably |
| 0xFDE90 | HandleStartCountdown | Uses the message's time and list even when there was no new message, and they were never set | Return at once | Nothing: it is called for new messages | read in the code |
| 0xFD830 | ProcessNATData | Notes 15 as the time at which it began to look for a player's address, not the present time, and gives up after 15 s | The present time | Nothing: the present time is written over it before the two are compared (0xFD9B4, 0xFDA12) | read in the code |
| 0x1B9230 | LobbyMsgCallback | For a message without any of the known marks it hands on the text of `g_lobbyRecord`, not the text that came | The text that came | Not known; perhaps an old text in the chat | probably |
| 0x1BA7E0 | CLobbyClient::LogInToServer | Writes name, password and the consent to the terms into a record, then begins the record again before it is sent | Not known; perhaps left from an earlier way to log in | Nothing: the game logged in this way | read in the code |
| 0x1BD420 | CLobbyClient::SubmitRanking | Limits what it appends to a text by the size of the whole buffer, not by the room left | The room left | Nothing with the texts of the game | read in the code |
| 0xB4B10 | CB3OnlineUploadResultsPage::SubmitRanking | For the damage of a crash event it reads the values of the mode for a team, and for a team those of the event played in turns; the takedowns are sent as the "distance survived" | The other way round; not known | Perhaps 0 or a wrong damage in the online rankings | probably |
| 0x1BBF20 | LobbyOnlineCallback | A reply without a game's number notes an error, but does not call back whoever asked where a friend is, as every other case does | The call | Not known; perhaps a search for a friend that does not end, if the server ever sends such a reply | read in the code |
| 0x1B5EE0 | CXNetLink::UpInterface | Makes the text of the console's address with a byte behind the address in the second place | The third byte | Nothing: the next step writes the text again | read in the code |
| 0x1B5EE0 | CXNetLink::UpInterface | Takes an error of XlUserGetAcceptedInvite (0x210D80) for "there is an invitation" | Only 1 | Not known; the game would act as if it had been started by an invitation | read in the code |
| 0x1B2C60 | Utf8ToUnicode | Does not test the text: one that ends inside a character of several bytes is read past its end, and a byte from 0xF8 up is never stepped over, so that it fills the target; Utf8ToUnicodeChecked beside it tests for the first | The checked one | Odd characters behind such a text; no case found | read in the code |
| 0x1BE020 | BuddyUnmuteCallback | Hands its caller the address of the function to call, not the value that belongs to it | The caller's value | Not known | read in the code |
| 0x1B7AB0 | CNetSession::SetGameID | In the second ten of a list it tests entry 10 + i but clears entry i | Entry 10 + i | Not known | read in the code |

## Found in the readability reviews (since 2026-12-28)

The reports `batches/rv*.md` have the details. **Readers**: 2 means that a second reader found it in the disassembly again; 1 means that one reader saw it in the code. None was tried in play.

| Address | Area | What the code does | What a player would see | Readers |
|---|---|---|---|---|
| 0x169E80 | AI | After a slam the driver should steer away again, but m_hit is set only for the player's kind of racer | An AI driver never steers away after a hit | 2 |
| 0x163040 | AI, cameras | The search for the ground takes the first surface in a leaf of the tree, not the nearest | Not known | 2 |
| 0x1634A0 | AI | No check for "no lane" (0xFF) | Not known | 1 |
| 0x170260 | AI | Where the two edges of the road meet in one point, m_acrossDir points right; everywhere else left | Not known | 1 |
| 0x1785C0 | AI | The last node asked for is not tested for being blocked | Not known | 1 |
| 0x109560 | Cars | Above 100 rad/s the spin is divided by its length twice | A body that spins very fast all but stops turning for a step | 2 |
| 0x11A490 | Props | m_contacts is left on the shared list, so the triangles kept are those of the last other body | Not known | 2 |
| 0x10CD10 | Cars | The limit for the extra roll is compared with the square root of the sideways speed, so it needs 225 m/s | The roll never comes | 2 |
| 0x10A490 | Cars | The traffic car's inertia is made from the other body's box and matrix | Not known | 1 |
| 0x10DAC0, 0x10DD20 | Cars | A ramp is taken at half a width where its length was probably meant | Not known | 1 |
| 0x104E20 | Cars | The pause between two revs on the start line has no effect | None noticed | 1 |
| 0x106F20 | Damage | A wheel that comes off gets its spin as a torque, not as a momentum: 1/60 of it is left | It hardly spins | 1 |
| 0x106F20 | Damage | A piece of load takes the swing of the hinged part of the same number, from the seventh on read behind the table | Not known; whether a load has so many pieces is not checked | 1 |
| 0x12BEB0 | Damage | A front hit on a deformable model without a bonnet uses the index -1: reads wheelState[5], writes wheelWear[5] | Nothing, unless a six-wheeler has no bonnet; not looked up | 2 |
| 0x12CEF0 | Damage | A ratio of two lengths takes x only on the undamaged side | Not known | 1 |
| 0x10B500 | Cars | When the normals of a contact cancel out, a normal of the world is turned into the world a second time (0x10BB41) | With opposite faces and a deep contact the push goes the wrong way | 2 |
| 0x15F0A0 | Cameras | The orbit camera's first pose is in front of the car | Not known | 1 |
| 0x159750 | Cameras | The fixed path reads a clip that has been cleared | None: it seems nothing leads there | 2 |
| 0x17C170 | Score | A stealer who was taken by a network car ends the loop | The other racers are not tested in that frame | 1 |
| 0x17BBC0 | Crash names | A close pair of spins and flips gets no name; one branch is dead | A crash led by flips is never a "Cannonball" | 1 |
| 0x186030 | Cars | The way of one frame is compared with 12 m/s | Not known | 1 |
| 0x5C380 | HUD | The black edge of a dissolving letter jumps to half strength when its fade starts | As said | 1 |
| 0x114910 | Traffic | No check that one of the 64 places for wrecks is free | Not known; not shown that 65 can happen | 1 |
| 0x19B890 | Traffic | In the state with two crossing cars it reads the empty m_lane3Car (0xFF) and then address 0x4B (also listed under Traffic) | A crash of the game, if a car that turns across comes up while another crosses | 2 |
| 0x19E160 | Traffic | After walking down the path it takes the length of the segment before; for the second one, the word before the table | Not known | 2 |
| 0x1A62FD | Traffic | A new car is moved at random by 30 % of its whole place on the path, not of the space between cars | Far along a path many cars start at the edges of the stretch; how it looks was not tried | 1 |
| 0x1A0404 | Traffic | A car that is put into its lane's list again while it turns or crosses gets the mode "stopping", without a light that would release it | It might stand still for good; how often it happens is not known | 1 |
| 0x1A41F0 | Traffic, online | The ring of waiting times has 32 places and is not checked | A 33rd vehicle removed within 120 frames overwrites one; not known whether so many go at once | 1 |
| 0x4D130 | HUD | The boost messages' time is compared the wrong way round, so they never grow (UpdateBoostMessage, render/hudboostbar.cpp) | They stay at one size | 1 |
| 0x5665F | HUD | The height of an award's title is worked out from the end of the stage (0.75 s), not of its own 0.2 s (AwardMessageSquashOut) | A small jump when an award goes; not looked at in the game | 1 |
| 0x4D310 | HUD | A boost message whose time is up leaves the list before the loop goes on from it (MessagesUpdate) | The messages behind it stand still for one frame, hardly visible | 1 |
| 0x73490 | Crash results, two players | The kinds of the multiplier rows are shared, but the pause before a heartbreaker is placed by each player's own count (QueueMultiplierRows) | When one player has a multiplier and the other a heartbreaker, the big picture of that multiplier may not appear; the amounts are right | 1 |
| 0x7E660 | Loading a profile | A device error closes the message box and opens no other (ProcessLoadPageCardEvent), as at 0x7DBD0 and 0x7FC60 | The screen cannot be left; only with a faulty hard disk. Not tried | 1 |
| 0x3AAD0 | Drawing | The sun's direction is multiplied with the turned axes component by component, so it is not turned (DrawMeshInstancesLit, 0x3AF14 to 0x3AF32) | Things beside the road that are lit and stand turned get their light from a wrong side; the data has such things on 13 of 18 tracks; not looked at in the game | 2 |
| 0x32020 | Sky | Writes 264 corners where 263 are used and, by our reading, have room (BuildSkyDome) | Nothing: the last triangle is seen from its edge | 1 |
| 0x185360, 0x186030, 0x1868A0 | Damage | Compare 0.707 (the cosine of 45 degrees) with a value that also holds the speed | Dark grit flies only when a body hardly moves into the ground | 1 |
| 0x19F560 | Traffic | Forgets the car that turned off with 0, which is vehicle 0, and not with 0xFF, which is "none" (UpdateSpeed) | A car may brake for vehicle 0 for a moment | 1 |
| 0x1A33B0 | Traffic | Goes round the loop of the track only for the first and the last slice; else it walks back stretch by stretch (StepRacerSection) | Traffic late behind the start line at most | 1 |
| 0x19F1C0 | Traffic | At the very end of a path it may read the entry behind the last point (Advance) | Not known; not shown that the table has no such entry | 1 |
| 0x149270 | Engine sound off the road | The share of the speed is clamp(speed, lo, hi) / (hi - lo); probably meant: (clamped - lo) / (hi - lo) | It runs from 0.6 to 1.6 instead of 0 to 1, so the engine's shake is louder than meant at every speed; only heard | 1 |
| 0x6C920, 0xA4CB0 | Menus, online | "Back" after a friend's lobby refused the player is handled for no screen (0x6CA3D) | An empty menu; only a lost connection ends it (if a list of lobbies was loaded before, A still enters the chosen one, unseen). Read in the code, not tried | 2 |
| 0xAA8F9 | Menus, online | OK on an error of the game browser goes back to browsing with the text "retrieving games", but asks for nothing | The text stays; "back" leaves | 2 |
| 0x1BBF8C, 0x1BBFCA | Joining a friend | The lobby's id is kept in a signed char | A friend in a lobby whose id is above 127 cannot be joined: "joining failed", or the wrong lobby | 2 |
| 0x1BC031 | Joining a friend | An answer about the friend's game without the field "G" never reaches the callback | "Joining friend" stays and no button helps; not known whether the server sends such an answer | 2 |
| 0x3E520 | Drawing | The bloom's threshold is always the constant 0.75 (0x3A55F8, at 0x3E529); the track's own "Threshold" (TrackBloom) is copied to the view and never read | On five tracks (V1) the glow is not as set: less on EU_C1 (0.685), EU_C2 (0.725) and EU_C4 (0.65), more on AS_C1 (0.875) and EU_C3 (0.77); not looked at in the game | 2 |
| 0xB31D0 | Menus, online | The 720 frames of waiting for the sign-in are not set back for a new try | After a wrong pass code a later try can be given up early | 2 |
| 0xB3C40, 0xB4590 | Menus, online | "Read the message now?" yes, "leave the game?" no goes on connecting although the sign-in stopped before its end | With an unread Live message: an error after up to 15 seconds, back to the main menu | 2 |
| 0xA6820, 0x8F580 | Menus, online | Cuts the last character of a downloaded text that is already ended | The news lack their last character, mostly a line end; the second page is never opened | 2 |
| 0xA4CB0 | Menus, online | The box "joining" of a friend's lobby shows CANCEL, but nothing asks for the answer | Cancel does nothing | 1 |
| 0xB0E50, 0xB22DB | Menus, online | "My leaderboard" puts the cursor two rows above the player's own; for the first two of a list longer than five it falls below 0 | The wrong row is marked; for those two none, and down does nothing | 1 |
| 0x901E2 | Menus, online | Terms that failed to load while the player waits are read through a null pointer | Nothing: the page is never opened | 1 |
| 0xF8480 | Menus | The menu's name in the heading is measured in the ordinary font and drawn in the font of the headings (0xF848B, 0xF8BA1); the width comes out up to 9% too large | The title at the right gets up to 22 of 640 points less room, so a long one is made smaller a little too early | 2 |
| 0xF31E0 | Menus | The globe is drawn with 65 strips on 64 columns; the last has no width, and its lowest row reads behind the table (DrawGlobe) | Nothing | 2 |
| 0x62DE0 | Menus | When a slot gets the car it already has, its new colour is not stored | The car's icon in the standings of a Grand Prix, a Crash Party or online games can still have the colour of an earlier event | 2 |
| 0x8B440 | Menus, online | The row of a team's name is worked out only for 1 to 5 players; for 0 or 6 a loop's last value is used | Nothing: that name lands below the last line. With six in one team its name would be missing, but the lobby starts no game without both teams | 2 |
| 0xB6BB0 | Crash results, two players | The number of player 2's icon is made from player 1's bonus (0xB6BD2 takes ESI again, not EBX; FeTallyAwardRows) | The number that rises from player 2's icon is player 1's, or none when that player has no bonus | 2 |
| 0x1B2B90 | Online | UnicodeToUtf8 writes no end when the text fills the buffer (0x1B2BE3 jumps past 0x1B2C3D) | Odd characters behind a game's name of 31 letters with an œ at its end; a wrong e-mail address when an accented letter falls on its 63rd byte | 2 |
| 0x13F3F0, 0x1CA9A0 | Sound | The "take" loop hands over its fade in m_volume together with an m_gain; PlaceVoice then ignores m_volume (0x1CAC8E) | The loop starts and stops at once instead of fading | 1 |
| 0x1CA9A0, 0x1CAD10 | Sound | A sound with m_gain begins at 0.375 of it, and the next update sends it in full | Not known | 1 |
| 0x1CEA80 | Sound | Stop tests for a loading song inside the case of a playing one, so it is ignored | Not known; Close covers it | 1 |
| 0x1CE290 | Sound | Tests only the first byte that the decoder wants; a request across the ring's end is copied behind the ring, over the second stream's header | Not known | 1 |
| 0x1C120B | Text | A line broken inside a word gets the width of one letter too many | Such a line, centred or right-aligned, stands a little off | 1 |
| 0x241E0 | Race | The reset of the race statistics leaves counts[14] | Revenge takedowns carry over into the next race's count | 2 |
| 0x25850 | Road Rage | Gives rivals difficulty type 2, which they have already | "Harder after a takedown with the boost bar locked" does nothing | 2 |
| 0x23DE0 | Road Rage | Would loop for ever if a model had the same front part twice | None with the game's cars, as far as known | 1 |
| 0x2D6C0 | Crash modes | Two humans with equal points would be swapped for ever | Not known | 1 |
| 0x199AB0 | Score | CRASH ESCAPE! needs more than 15 m, but only distances under 8 m are noted | The message and its 25 points never come | 1 |
| 0x197430 | Score | A racer who slams a rival and crashes within a second gives that rival a takedown | As said; perhaps meant so | 1 |
| 0x165F0 | Profile | Adds one tick a picture to the time played | The time shown is too short where the game draws fewer than 60 pictures a second | 1 |
| 0x3C390 | Effects | The colour of crash debris is loaded once, before the loop | All pieces of a pool have the first one's colour | 2 |
| 0x17EA0D | Effects | The sparks' red starts at 1.9 and is multiplied by 255 without a limit; the drawing keeps the low byte | By the arithmetic the red jumps from 0 to 255 after about 75% of a spark's life | 1 |
| 0x19A580 | Effects | Asks this view's IsPlayerVisible for every player's car | On a split screen the other car also loses its shadow while this view is on its own bumper | 1 |
| 0x50F60 | HUD | The step is added twice to the lower bar and once to its line | The lower letterbox bar moves twice as far as its line | 2 |
| 0x5A920 | HUD | A size code in the last two places puts the final 0 one behind the buffer | Not known | 2 |
| 0x59716 | HUD | The width of the ellipsis is not multiplied by the letter height | A shortened name can reach into the distance beside it | 1 |
| 0x5A640 | HUD | The timer takes its other pool flags from the first view's pool | Not known | 1 |
| 0x4F020 | HUD | The label is placed before the icon beside it | Not known | 1 |
| 0x51910 | HUD | After the finish the lap is above the one shown, so each picture starts the pulse again | The number stays a quarter larger until the HUD goes | 1 |
| 0x521F0 | HUD | In a later lap, with a medal won and the next one missed, time and picture belong to two medals | The missed target's time beside the medal already won | 1 |
| 0x5EC40 | Events | Would divide by zero for a class without cars | None with the game's data, as far as known | 1 |
| 0x66490 | Menus | The class of a special car is looked up by the car chosen last | On a split screen, player 1's special car can give opponents of the wrong class | 2 |
| 0x70400 | Menus | The autosave screen closes its box after some disk errors and then waits for an answer from it | The player would be stuck, but only "no device" leads there, which a hard disk does not normally give (`batches/rvy.md`) | 2 |
| 0x707CC (0x36) | Menus | The autosave screen does nothing when a load fails | "Autosaving" stays for ever; only after a read error of the disk | 2 |
| 0x7DBD0, 0x7FC60 | Menus | New profile and save page: after a device error the box is closed and no other one opens; the autosave flow (0x64580) drops the same report | The player is stuck. From the code, not tried: disk too full, a profile in slot 3, a new profile whose save fails, then CONTINUE | 2 |
| 0xEDDC0 | Menus | The hints of the loading screen are counted one too few in two groups (14 of 15, 10 of 11) | "BURNOUT CRASH EVENTS?" and "DODGING THE HEARTBREAKER?" never appear | 2 |
| 0x776D0 | Menus | Choosing Swedish does nothing | None: nothing found enters that screen | 1 |
| 0x38FC1C | Menus | The cars' first hint is the text of a track | Not known | 1 |
| 0x155FD0 | Sound | On a split screen both players share the whoosh's times; its pitch is 1.2 to 1.6, the constants say 0.8 to 1.2 | One player under a roof and one in the open: it repeats every half second | 2 |
| 0x15207C, 0x1521A2 | Sound | A car alarm that got no free voice is kept as a null pointer and updated all the same | A crash of the game is possible; not seen | 2 |
| 0x135740 | Sound | The volume of the effects never goes below a tenth | Effects are still heard with the option at 0; perhaps meant so | 2 |
| 0x137950 | Sound | The registered volume for the rivals' "BoostOut" is never used | That sound comes only from local players | 1 |
| 0x14E780, 0x14FC30 | Sound | The sound of a loose or lost part tests the part's number in the model as if it were the part's type | In 18 of the 107 car models a part has the wrong sound (a bumper that of a door, or the other way round) | 2 |
| 0x1512C0 | Sound | The heartbeat's voice is read (0x1513AA) before the test whether there is one (0x1513BA); 0x142B00, 0x135DC0 and 0x146FA0 have no test (these three: 1 reader) | A crash of the game is possible with no free voice; not seen | 2 |
| 0x151990 | Sound | A crash without the sticking horn can suppress it in the next crashes too | Not known | 1 |
| 0x147700 | Sound | Release does not take a train off g_activeTrains as Retire does | Which train squeaks can change over the events | 1 |
| 0x135F40 | Sound | With surround sound the gear change gets 1.2 times louder in every other call, in every frame while the recordings load | Its volume depends on the loading time | 2 |
| 0x136610 | Sound | The slip factors on volume and pitch are never put back to 1 | The voices after a wheel on loose ground keep them | 2 |
| 0x1407B0 | Sound | SPEED UP is of the kind "bad news"; the branch with its own sound (0x140A8C) is never reached | It gets the sound of bad news | 2 |
| 0x1CBF30 | Sound | With no voice free, Acquire goes on with address 8 and writes behind it | A crash of the game would be possible; no way into it was found | 2 |
| 0x157C20 | Menus | The map's text for crash event 89 names a junction in the USA; the event stands among Europe's | The text for a bronze medal names the wrong continent | 2 |
| 0x16EF0, 0x1B57A0, 0x17C50 | Input | After a pause a steady rumble is not started again until its strength changes | The controller stays still for that long; not tried | 2 |
| 0x1B3850 | Files | OpenFailed returns a number that was never set for errors it does not know | Not known | 1 |
| 0x11240 | Files | With all 24 places of the load queue taken, m_tail stays on m_head | The other 23 files are never loaded; no case of 24 waiting files is known | 2 |
| 0x1AED70 | Debug values | The search for a free place never ends when all 1,736 are taken | Not known whether that can happen | 2 |
| 0x1AED30 | Ids | Reads one byte in front of the buffer for an empty id | None | 1 |
| 0x1B58E0 | Network | A bonus step to catch up with another console is made, but not counted, so it is made twice | One step of 1/60 s too many each time | 2 |
| 0x1024C0 | Network | A recording whose size is a multiple of 1000 is sent with an empty block in place of its last 1000 bytes | Online Crash Party: the end of the replay shows old data on the other consoles; by estimate one replay in 1000 | 2 |
| 0x100E80 | Network | The sixteenth waiting car message sets the count to 0, so all are forgotten | Only on a very bad connection, while both cars are wrecks | 2 |
| 0xFD7D0, 0xFE1E0, 0xFE230 | Network | A refused connect or snapshot message counts as delivered | Mostly nothing | 2 |
| 0xFE320 | Network | Uses the game mode's value although it was never set if the message had been taken already | Nothing: it is called for new messages only | 2 |
| 0x86452 | Menus, online | "Leaving ends this session" asks who was host at the start, not who is now | After a change of host the new one gets the plain question | 2 |
| five online modes | Network | They clear `held` of the accept button when they send the result; probably `pressed` was meant | Not known | 1 |
| 0x284E0, 0x28840 | Network | Double Impact, online: the wait for the order of the next round takes any delivered message for the order | Only if the order's packet is then lost: the other player stays on the results page | 2 |
| 0x287F0 | Network | Double Impact and Team Crush, online: with no network car the pointer is 0, and +0x218 is read all the same (0x2882C) | Nothing in the PC version's tests: a player who has dropped out still counts as a car, and the owner plays the next round alone (`batches/cp2.md`). Forced to no car the game crashes; that would need a drop-out in the moment when the race starts | 2 |
| Road Rage, online | Network | The time limit is not set for a track that is not in the list | None with the game's tracks, as far as known | 1 |

## EA's online library

**The PC version still runs this code.** `tools/portbuild.py` builds all of `src/eaonline/`; `port/src/eaonline/lobbyapi.cpp` only adds fields to it, and `port/online/`
replaces the console's network functions below it. What decides whether a mistake can be reached there is `docs/research/pc-port-online.md`:

- The lobby connection is plain TCP to our own server (`port/lobbyserver/`), so the marked rows can be reached. The one that matters is **0x216810**: a server that lies
  about the number of players writes past the end of a block of memory. Our server allows no game with more than 8 players, so this takes a hostile or foreign server.
  **Limited in the PC version since 2026-12-29** (port/README.md; tools/test_lobbylimits.py shows both: 200 players wrote 5,281 bytes behind the record, now none).
- SSL is used only for a server name that begins with `*`, which the game never passes for the lobby. There is no server for friends, rankings or web pages.

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0x216810 | LobbyApiGameDecode | Reads as many players (COUNT) and parts (NUMPART) as the server says into arrays of 8 and 2, without a test. Fixed in the PC version | At most 8 and 2 | Nothing with an honest server; otherwise a crash, or worse | tested |
| 0x224400 | SslUpdate | Accepts a record of up to 0x7FFF bytes and more into a buffer of 0x4000; copies the server's connection id with the length the server gives into 32 bytes; does not compare the server's last two answers with what they must be | Tests of the lengths and of the answers | Nothing with an honest server | read in the code |
| 0x223500 | SslCertVerify | Stores the dates of a certificate but never compares them with the clock; an unknown kind of signature passes | Out of date or unknown: refused | Nothing | probably |
| 0x224B40 | SslRecv | A record with a wrong checksum stays and is read again at the next call; what is left of a record of up to 4 bytes after a short read is overwritten by the next | An error; the rest kept | Not known; the game asks for enough at once | read in the code |
| 0x224C50 | SslControl | For two states with the connection open it answers "not yet" to 'stat' | Open | Nothing | probably |
| 0x219570 | ProtoHttpRequest | Chooses HEAD or GET by the way of the request before this one | By this one's | Nothing: the game always asks in the same way | read in the code |
| 0x219020 | ProtoHttpCreate | When the buffer or the SSL part cannot be had, it returns the address of an object that was not cleared (0x21908D) | 0 | Nothing: there is always memory | read in the code |
| 0x2190E0 | ProtoHttpUpdate | When the header of an answer is longer than the buffer it goes on asking for 0 bytes for ever | An error | Nothing with EA's server | read in the code |
| 0x219B40 | RankQueryViewDone | Trusts the numbers of groups and entries from the server, and fills an array of 8 without counting | Tests | Nothing with an honest server | read in the code |
| 0x21A5D0 | RankQueryOpen | Compares with the name of the open product, which nobody ever stores, so the same product is always asked for again | The name stored | Nothing; perhaps a short wait | read in the code |
| 0x21A770 | RankQuerySelectBoard | Uses the lists without a test that the reply has come | An error before that | Nothing: the game waits for it | read in the code |
| 0x21A8B0 | RankQueryRequest | Marks the rows as held before the request is sent, so after a failed request they count as there | Marked after sending | Nothing: every caller clears the rows first | read in the code |
| 0x21A2B0 | RankQueryStepIndex | The command -95 returns the count, one past the last entry | The last entry | Nothing: the game does not use it | probably |
| 0x214910 | SocketLookupPoll | A lookup that failed counts as "not ready yet", for ever; the handle of the first step is not closed | "Failed" | A wait that only the caller's own time limit ends | read in the code |
| 0x212C60 | BuddyApiChatDispatch | Copies the text of a chat message up to the length limit without an end mark | An end mark | Nothing with short messages | read in the code |
| 0x220550 | BuddyUtf8Decode | Reads characters of four bytes and more as if they were three bytes long | Skipped by their length | Not known; such characters do not occur in names | read in the code |
| 0x21CAF0 | BuddyNameSplit | Splits "name/resource": cuts the text at the slash first and copies the resource from the cut, so it is always empty | From behind the slash | Nothing: nobody reads it | read in the code |
| 0x21DD10, 0x225B20 | BuddyClientCreate, BuddyXboxNew | Clear the new object before testing whether there is one | The test first | Nothing: there is always memory | read in the code |
| 0x21F630 | BuddyClientUpdate | Tests only the first open request for being too old | All of them | A lost request of another kind waits for ever | probably |
| 0x21F630, 0x21D9F0 | BuddyClientUpdate, BuddyClientClearFlags | When the server refuses a new friend (list full) or takes one away, the friend's record is freed, but not the roster entry that BuddyApi made for it, with its list of messages | Both freed | Nothing: a few dozen bytes stay taken each time | probably |
| 0x2207E0 | BuddyXnetResult | Counts "connection reset by the other side" as "nothing there yet" | A lost connection | The loss of the friends' server is noticed late | probably |
| 0x221630 | ProtoAriesUpdate | The second attempt to connect, after 30 s, is made with the cipher off | As the first | Nothing without a cipher | read in the code |
| 0x210D80 | XlUserGetAcceptedInvite | Copies the text of the friend who invited without an end mark, and does not test the size | An end mark | Not known | read in the code |
| 0x2151D0 | NetConnStartup | Returns -3 without freeing what it has already made | Freed | Nothing | read in the code |
| 0x214FC0 | NetConnIdleProcDirty | After '-gat' (no way out to the network) it goes on with the next step instead of ending | The end | Not known | probably |
| 0x216D50 | LobbyApiOnce | With no free place for the handler it returns -1 but keeps the memory for its record. Reached in the PC version | Freed | Nothing | read in the code |
| 0x216DB0 | LobbyApiCancelOnce | Accepts only the numbers 0 to 5, although the numbers it has given out begin at 0x1000 | The numbers it gave out | Nothing | read in the code |
| 0x217360 | LobbyApiUpdate | A '+uss' record is made and then lost when the list it belongs to is not open; at a '+rom' for a known room the old record is freed before the list lets go of it. Reached in the PC version | Freed; the other order | Not known | read in the code |
| 0x217070 | LobbyApiUserDecode | Without the field MA it makes the address text of the IP address plus the room's number. Reached in the PC version | The address alone, or another number | Not known | probably |
| 0x215EB0 | LobbyApiPingDone | Has a way to try a failed ping three times, but never hears of one: 0x2268C0 gives 0 for it, which PingManagerUpdate takes for "nothing finished" | Three tries | After a failed ping the old delay stays until the next one | read in the code |
| 0x2265E0, 0x2265A0 | ProtoPingStepUser, ProtoPingRemove | A failed request for the user's session counts as "not ready yet" for ever; taking a ping out of the list does not close its request | "Failed"; closed | The bars of one player's connection stay empty | read in the code |
| 0x21B140 | LobbySessionPoll | When the redirector names no server ('down'), the callback is called again in every update until the time limit; after a time-out ('time') it is not called at all | Once, in both cases | Nothing: the game has its own handler for the lost connection (0x1B9180) | read in the code |
| 0x214FC0 | the sign-in to Xbox Live | The state stays '+xbl' when Xbox Live answers and EA's server does not | A time limit | The sign-in screen waits, and no time limit was found; not tried | read in the code |
| 0x217010 | LobbyApiCancel | Does not cancel requests whose number has the bit 0x1000 | All requests | Nothing: it needs over 4096 requests in one connection | read in the code |
| 0x221320 | ProtoAriesBufReserve | A size that came in damaged and is negative makes it read in front of the buffer | A test | Nothing with an honest server | read in the code |
| 0x220DF0 | the state of a buddy socket | Answers 0 for a connection that has failed | The error | Whoever asks waits for its time limit, 30 s | read in the code |
| 0x224240, 0x224551 | the start of an SSL connection, SslUpdate | If the name look-up cannot be started, a null pointer is called | A test | Practically nothing: a crash needs a malformed address from the server, or no memory left (`batches/rwc.md`) | read in the code |
| 0x225980 | the mute list | Its request is not closed on a stop, and the next start overwrites the handle | Closed | Nothing: a little memory is lost, when a race starts before the list has come | read in the code |
| 0x21E3A0 | the Xbox friends list | "Appear offline" chosen during an online race does not start the list again, nor does going online later | A new start | No invitations in or out until the end of the next online race, or the next sign-in | read in the code |
| 0x21B830, 0x21B860 | LobbyTrackerSetCells | Asks for memory for one column of cells, but places the columns only 32 bytes from each other, so they overlap | Rows times columns | Nothing: the game does not show such a table | read in the code |
| 0x222AE0 | EaSortCtx | The table of the sorted runs is one or two entries too short from 511 elements on | A larger table | Nothing: the lists are shorter | read in the code |
| 0x222E60, 0x213DF0 | CryptStrCmpI, TagFieldGetFlags | Use a character with its sign as an index, so characters from 0x80 on read in front of the table. TagFieldGetFlags is reached in the PC version | Without the sign | Nothing: these texts are plain ASCII | read in the code |
| 0x21C680 | EaCallbackAdd | Puts a function into a table of 32 without a test that there is room | A test | Nothing: there are never so many | read in the code |
| 0x21C550 | NetTimeZoneOffset | For the time zone's offset it works with the seconds of the month, so the result is wrong while the local date and the date in Greenwich are in different months | The full date | Times of messages off by a month, for some hours at the end of a month, if the game is started then | read in the code |
| 0x213630 | TagFieldSetNumber | Writes "-0" for the smallest number there is | -2147483648 | Nothing | read in the code |
| 0x2142B0 | TagFieldGetStruct | Called without an output (only to count) it takes its own memory, but works out the end from the missing one, and stops after the first item | From its own memory | Nothing: the game always gives an output | read in the code |

## RenderWare (graphics)

RenderWare is a bought library, and most of these need memory to run out or a function used in a way the game does not use it. That is why the fifth column says "Nothing" so often.

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0x1F3260 | _rpXbVertexFormatGetShader | When the table of vertex shaders is full it grows the block but leaves the entries behind the new place where they are, so one is overwritten | Moved up | Nothing with the few formats of the game | read in the code |
| 0x1F4B40 | _rxXbInstance | When the callback fails, the entry is freed but its owner still points to it; a strip of fewer than 2 indices gives a huge number of triangles | The pointer cleared; a test | Nothing | read in the code |
| 0x1F1310, 0x1F1250 | _rpNativeRead, _rpNativeWrite | A failed read leaves a half filled entry behind; a failed write leaves the entry's pointers as offsets | The state before the call | Nothing | read in the code |
| 0x1EFDB0 | WorldDeInitLightExt | A light that is destroyed is taken out of the world's sectors but not out of the world's own list | Out of both | Nothing if the game removes its lights first | read in the code |
| 0x1EE0D0 | SortPolygons | Reads the picture's format of every texture, also of one without a picture | A test | Nothing | read in the code |
| 0x1DF8C0 | RwImageCopy | When it cannot convert between two depths it goes on with a null pointer | "Failed" | Nothing | read in the code |
| 0x1E2930 | TextureRasterDefaultBuildMipmaps | After a failed reduction to a palette, a `return` inside the loop leaves all images but the first | All freed | Nothing | read in the code |
| 0x1E2390, 0x1E2480, 0x1E5470 | PalettizeImage, PalettizeMipmaps, _rwXbImageQuantize | One of the two things they allocate is kept when the other cannot be had | Both freed | Nothing | read in the code |
| 0x1E9E60 | RwPalQuantResolvePalette | When the colours can be divided no further, the rest of the palette is made of boxes that were never set | Black, or a shorter palette | Nothing: no pixel uses these entries | read in the code |
| 0x1E5870 | _rwXbRasterSetFromImage | Leaves the raster locked when its palette cannot be locked | Unlocked | Nothing | read in the code |
| 0x1DD330, 0x1DD200 | _rwFrameDeInit, RwFrameDestroyHierarchy | The children of a destroyed frame keep their links to it and to its root; a destroyed tree stays in its parent's list | Unlinked | Nothing: the game destroys whole objects | probably |
| 0x1E0BF0 | RwFreeListPurge | Returns the number of freed blocks times the size of one entry | Times the entries of a block too | Nothing: nobody reads it | read in the code |
| 0x1E18B0 | _rwPluginRegistrySetStaticPluginsSize | Compares the plugins' part with the limit for the whole object | Object and plugins together | Nothing | probably |
| 0x1EAE60 | _NodeCreate | Tests the number of outputs against the largest number of nodes in a pipeline | The number of nodes | Nothing: the pipelines are short | read in the code |
| 0x1EB320, 0x1E8B10 | RxLockedPipeUnlock, _rwIm3DCreatePlatformTransformPipeline | After a failed test the pipeline stays packed and locked, and its creator loses the address | Unpacked or destroyed | Nothing | read in the code |
| 0x1E83A0 | PipelineNodeDestroy | Moves the nodes' sorting data from the first node on, not from the deleted one; outputs that name a deleted last node stay | From the deleted one | Nothing: nodes are not deleted in the game | read in the code |
| 0x1E8640 | _rxPipelineDestroy | On a locked pipeline the nodes move up while the loop also steps on, so every second one is left out | Always the first | Nothing | read in the code |
| 0x1EC0B0 | _PropagateDependenciesAndKillDeadPaths | Goes through a list from which it deletes; the last entry moves into the free place and is skipped | Looked at again | Nothing | read in the code |
| 0x1EB9F0 | _rxXbSubmitNoLightNode | Its table of primitive kinds ends before the point list | Points too | Nothing: the game draws no points this way | read in the code |
| 0x1DDB40 | clearWithRectangle | After clearing it sets the mask of the colour channels to "all", whatever it was | The mask before | Nothing known | read in the code |
| 0x1DD3D0 | getFormatDepth | Does not know the format A1R5G5B5 and returns 0 for it | 16 | Nothing | read in the code |
| 0x1DBDE0 | _rwXbRasterLock | A lock for writing only gives out a copy that was not filled, and all of it goes back; for a part of a picture the rest is lost. A raw lock of a part fails after it has locked | Filled first; unlocked | Nothing: the game writes whole pictures | read in the code |
| 0x1DC760 | createTexture | Does not test whether it got the memory for the texture's header | A test | Nothing | read in the code |
| 0x1E7790 | _rwXbRasterClearPixels | To clear any camera's raster it clears the one that is drawn to at the moment | The raster given | Nothing | read in the code |
| 0x1E67B0, 0x1E6A60 | _rwXbNativeTextureWrite, _rwXbNativeTextureRead | Writing a texture without a raster crashes; after a failed read the raster is kept | Tests; freed | Nothing | read in the code |

## RenderWare Audio

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0x20B550 | VoiceFindSubmix | Looks for a voice of a certain kind among all objects, but answers "stop" at every other object, so it finds only the first of the list | "Go on" for the others | Not known; nothing if no submix is used | read in the code |
| 0x20B610, 0x20D130 | VoiceEncodeLevels, VoiceEndFrame | When DirectSound refuses the outputs, the first frees the buffer, and the second goes on with a null pointer | A test | Nothing: it is not refused | read in the code |
| 0x20A540 | DeviceConstruct | With memory given by the caller it only notes that, not the address; it reads the settings for the coded sideways sound, which the defaults (0x20A120) never set | The address kept; defaults for all | Nothing: the caller sets them, or has none | read in the code |
| 0x20E170 | XboxWaveRead | Copies the whole length of the wave, whatever part was asked for | The part | Nothing | probably |
| 0x20E640 | WmaSourceGetBuffer | When a piece of music is shorter than the buffer, the rest of the buffer used before is cleared; the new one is given out with what it held | The new one | A short bit of old sound at the end of a piece; for the first piece it clears foreign memory | read in the code |
| 0x20E750 | WmaSourceGetPosition | Takes a position counted in bytes for milliseconds | Divided by the bytes per second | Not known | read in the code |
| 0x20F030 | WmaSourceConstruct | Converts the description of a piece with the length of the author's name | Its own length | Nothing: the text is only a name for the stream | read in the code |
| 0x1FC130 | SoundUpdateAudibility | A sound without a position counts as full volume unless its volume is 0 | Its volume, as for a sound with a position | With more than 24 sounds, a quiet one can keep a voice from a louder one | read in the code |
| 0x1FBDF0 | _rwaSoundManagerTick | Cuts each frame's time to whole milliseconds and drops the rest (0x1FBE39) | The rest kept | Sounds that have no voice for a while run about 4% slow at 60 frames, so they come back a little early in the recording | read in the code |
| 0x203080, 0x203610 | RwaFileStreamSeek, RwaFileStreamGetStatus | At a repeat the count of buffers begins anew (0x20325F) while old ones still wait | Counted from the first buffer of the new round | Nothing: the game sets "repeat" only before a stream starts | read in the code |
| 0x20B4B0 | VoiceResetBuffer | Looks for the reverb among the mix bins before they are filled, so a voice's first wave has none | Filled first | Nothing: the game's voices do not need it there | read in the code |
| 0x201E90 | _rwaStreamCommandResetVolumes | Sets all volumes to 1 when a file is ready, also those set meanwhile | Kept | Nothing: the game sets them in every frame | read in the code |
| 0x1CA820, 0x20B610 | CreateChannelVoice, VoiceEncodeLevels | The levels are in the order front, back, centre, extra send; the voice takes them as front, centre, subwoofer, back | One order | Probably nothing: the same frame writes the levels over them (0x20D9C3) | read in the code |
| 0x1FC3A0 | _rwaSoundManagerUpdate | Gives the voice the sideways place as -127 to 127, where -1 to 1 is wanted | Divided by 127 | Nothing where the place is 0; otherwise a sound only on one side | read in the code |
| 0x1FBE70 | RwaSoundManagerSetVoices | When one voice cannot be used, the block for all is kept | Freed | Nothing | read in the code |
| 0x1F5C40 | _rwaObjectForAllBeginFrame | Tests a result that was never set if the first class has no function | "Good" to begin with | Nothing | read in the code |
| 0x1F5D40 | _rwaObjectDisconnect | Ends at the last connection, not behind it, so one always stays | All of them | Not known | read in the code |
| 0x1FDA50 | _rwaTypeDestroy | Frees a type before it takes it out of the list; without "the derived ones too", a type with derived ones makes it run for ever | The other order | Nothing | read in the code |
| 0x1F8B70 | RwaClassSetAttributes | Without tables it allocates them but does not note how long they are | The two numbers stored | Nothing: the game's classes bring their tables | read in the code |
| 0x1F5670 | _rwaFindExtension | With an empty name it runs backwards through memory until it meets a dot | An empty result | Nothing: no empty names | read in the code |
| 0x1FD130, 0x1FCA50 | _rwaFileOpen, FileStep | A file that cannot be opened is written into a text nobody reads, and the request goes on; the number of bytes read is replaced by the number wanted, so a failed read is not noticed | "Failed" | With a dirty disc, old sound again and again, or silence | read in the code |
| 0x1F6CA0 | _rwaWaveDictReadData | In one of its two ways every piece is read to the beginning of the block | One behind the other | Nothing with waves read in one piece | read in the code |
| 0x1F6EB0 | _rwaWaveDictReadHeader | Notes only for one call that a file has the other byte order, so a dictionary that needs a second read is not converted | Kept in the reader | Nothing: the Xbox files have the right order | read in the code |
| 0x1F6C40 | RwaWaveDictReadCreate | Notes that it allocated the reader, then clears the note, so the reader is never freed | The other order | Nothing | read in the code |
| 0x1F6720 | RwaWaveDictDestroy | Destroys every wave twice when it is the last dictionary | Once | Not known; only for dictionaries not made as one block | read in the code |
| 0x2024A0, 0x203910 | FileStreamClose, _rwaFileStreamCallBack | The table of the buffers lies inside the stream's own memory, but is freed as a block of its own; the second memory is allocated with one function and freed with the other | Not freed; the same pair | Not known | read in the code |
| 0x2043F0 | RwaFileStreamOpen | Copies the caller's memory functions first, and puts in its own for missing ones after that | The other order | Nothing if the caller gives them | read in the code |
| 0x203610 | RwaFileStreamGetStatus | Notes where in a buffer to begin only when that differs from the last time, so after a second jump to the same place it begins at the buffer's start | At every jump | A piece may begin a moment too early | read in the code |
| 0x202310 | _rwaBufferRingAdd | With no buffer free it still writes, to an address near 0 | A test | Nothing: the callers ask first | read in the code |
| 0x200B00 | EngineSetRates | Halves the highest rate while the stream's rate equals it, not until it does, so there are only two results | Until equal | Not known; only for streams of different rates | read in the code |
| 0x200E90 | _rwaStreamEngineFindConverters | Joins two converters the wrong way round: the first gets its data from the second | The other way round | Nothing: the game's streams need one at most | read in the code |
| 0x2011B0 | _rwaStreamEngineAddConverters | Takes the last class of the list instead of the cheapest, and does not free the list of converters | The cheapest; freed | Nothing; some lost memory if a stream needs a converter | read in the code |
| 0x201500 | _rwaStreamEngineBuildGraph | Notices different sample rates only when a later one is higher | Also lower | Not known | read in the code |
| 0x1F9170 | RwaStreamSetPosition | Keeps copies of the name and the number of a segment, but goes on using the caller's | The copies | Nothing if the caller's are still there | read in the code |
| 0x2049D0 | _rwaConvertGetSizeAndOffset | When no converter fits it returns a size that was never set | 0 | Nothing | read in the code |
| 0x2051F0 | ConvertSampleRate | Rounds to whole groups of channels with a mask that is right only for 1, 2, 4 or 8 | A division | Nothing: the game has no such sounds with six channels | read in the code |
| 0x2051F0 | ConvertSampleRate | Notes the "last" sample after every sample it writes, so when several new samples lie between two old ones only the first is mixed from both | Noted when the next old sample is reached | Nothing seen: the game's sounds need no conversion | read in the code |
| 0x207820 | IMAEncode | A block has one place more than samples; it is filled with a coded 0, which changes the step that the next block begins with | The place left out of the count | Nothing seen, as above | read in the code |
| 0x202700 | FileStreamCopy | Tests the units for copying in the wrong order, so that a block is copied by one or two bytes at a time and never by 4, 8 or 16 | The biggest first | Nothing: only slower | read in the code |
| 0x1FCFE0 | FileFindChunkStep | To pass over a chunk it moves the file, but reads the next header from the request's own position, inside the chunk, so only the first stream of a file can be found | Both moved | Nothing: the game always takes the first | read in the code |
| 0x1FD480 | RwaInterfaceSetAttributes | Without tables from the caller it makes an empty block for both, but does not note how many entries they have | The two numbers noted | Nothing: every caller gives both tables | read in the code |
| 0x1FE420 | _rwaStrnicmp | The test for capital letters has the wrong sign for the second string, so a digit, full stop or hyphen there differs from the same one in the first | As for the first string | Nothing: it only compares file name extensions made of letters | read in the code |
| 0x20EB60 | WmaThreadRun | Counts the full packets as the empty ones, so it decodes when none is full or too many are | The empty ones | Nothing: the game opens no WMA file through RenderWare | read in the code |
| 0x205560 | ConvertDepth | Subtracts a number of bytes from a number of samples | Both in samples | Nothing when it begins at 0 | read in the code |
| 0x207430, 0x207A40, 0x207110 | ConvertVAG, ConvertIMA, ConvertGameCube | The first two ignore the place in the target when the channels are mixed, and always decode all blocks, wherever they begin; the third keeps its memory after a failure | The place used; freed | Nothing when they begin at 0 | read in the code |
