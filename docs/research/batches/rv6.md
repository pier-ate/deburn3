# rv6: readability reviews of ai, camera and hud

24 files reviewed (9 ai, 8 camera, 7 hud); fingerprints and evidence in `build/coord/reviews_rv6.json`. Only comments changed; nothing built or linked.

## Read, not recorded

| File | What it needs |
|---|---|
| ai/aiplanner (.cpp/.h) | the corner "speed" is a radius (renames below) |
| ai/b3aidriver (.cpp/.h) | `m_catchupEndLap` and others below |
| ai/aigaps.h, aicar.h, aidriver.h | one header for CB3AICar: aidriver.h holds it, not the driver |
| camera/players (.cpp/.h) | a file name that says free camera |
| camera/cameratuning (.cpp/.h) | a struct for the tuning block (0x160B90 works on `f[n]`); unrelated helpers moved out |
| camera/camerarig.h | meaning of CCamOut's m_14, m_44, m_48, m_4c, m_80 (only copies found) |
| track/gamedata.cpp, track/series.h | file name; CChallengeInfo stands twice |
| ai/aispline.h, hud/hudwidget.h | read, not every claim checked |

Not reached: the rest of rv3's list (crash timer, awards, crash combo, button prompt, orbit and path camera).

## Wishes for renames

| Where | Old | New, and why |
|---|---|---|
| CAIPlanner; SCornerEntry | `m_cornerSpeed`, `m_driftCornerSpeed`; `m_speed` | `m_cornerRadius`, `m_driftCornerRadius`; `m_radius`: the table of C1_V1 has 47, 74, 109, 235, the corners measure 35, 58, 96, 234 m |
| 0x1782B0; 0x178250; 0x178190 | `DistanceToCarSeg`; `DistanceToCarSegFwd`; `UpdateRoadDistance` | `CarAlongShare`; `CarAcrossShare`; `UpdateTargetAcross`: shares, not distances |
| CB3AIDriver | `m_catchupEndLap` | `m_catchupEndShare`: a share |
| CB3AIDriver; racers.h | `m_aggressionGain`; `angerRate` | one name for one thing |
| CAIPlanner | `m_kind4Allowed`, `m_kind4Soft` | `m_restrictedAllowed`, `m_restrictedSoft` |
| 0x3F7228, 0x3F722C | `g_camAimLimit`, `g_camAimStep` | names that say dead zone, sideways and up |
| files | `camera/players`; `track/gamedata.cpp`; `ai/aidriver.h` | `flyaroundcamera`; `championshipchallenge.cpp`; `b3aicar.h` |

## False claims corrected
- Planner: a corner's "speed" is a radius in metres; attack modes 1 to 3 are never set. Behaviour: a more aggressive driver waits longer; m_hit is never set for an AI driver.
- HudSetAllStates: its time limit. Letterbox: black bars in a crash, textured in a takedown. Blend camera: only two curves are used. Free camera: which pad it reads.

## Possible mistakes of the original game (from reading, not tried in the game)
- 0x172FA0: a boost condition that can never hold. 0x171BE0: no absolute value, so only drifts to the right start. 0x170820: an mph factor on a value in m/s.
- 0x169540: more aggression, longer wait; the shortest wait is never read. 0x169E80: an AI driver never steers away after a hit.
- 0x1714F0: a node equal to the count is let through. 0x173790: the share runs backwards where a lane starts at a point. 0x1778C0: the edge search stops one lane short. 0x174960: `idx == -1` never true.
- 0x16C4B0: a loop with `>=` never runs. 0x16FCD0: the kind is looked up at way + channel, past the table on the left half.
- 0x163040: the first surface in a leaf wins, not the nearest. 0x1634A0: no check for "no lane" (0xFF). 0x15F550: nearly always 25 degrees.
- 0x50F60: the lower letterbox bar moves twice as far as its line.
