# rvh: second reading of rv6's files (AI, cameras, HUD)

**13 HOLDS, 11 FIXED, 0 OPEN.** Only comments changed. `commentcheck.py` shows no row for these files; `progress.py --no-map src/ai/aiavoidance.cpp`: all match. No full link.
Evidence: `build/coord/second_rvh.json`.

| Verdict | Files |
|---|---|
| HOLDS | src/ai: aibehaviourstart, b3aicar, ailane; src/camera: carviewcamera, followcamera; include/camera: followcamera.h, roadsidecamera.h, flowtimercamera.h; src/hud: pos, messagewidget, letterbox; include/hud: messagewidget.h, letterboxwidget.h |
| FIXED | src/ai: aiavoidance, aibehaviour, aiplannerreset; include/ai: aiavoidance.h, aibehaviour.h, airoad.h; src/camera: camerarig, blendcamera, roadsidecamera; src/hud/hudmanager; include/hud/positionwidget.h |

## Corrections and their proof

- **blendcamera.cpp** "SMOOTH is never used": the rolling start sets it, without calling Start (rollingstartcamerastate.cpp:111, 128, 165). rv6 had followed only three callers.
- **aiplannerreset.cpp**: two callers were missing (0x18C8A0, 0x18CB81), and three of the seven are the AI taking over a player's car (`xbedis.py --callers 0x179760`).
- **aiavoidance.cpp**: AddBox sweeps nothing along the closing direction (start = end = position; only a crashing racer is swept, along its own velocity). The search for a gap goes on until a car there
  would be clear of where this one is (`leftBack > carHigh`), not until the gap is as wide as the car. The rule for blocked lanes at the edge does not hold for the racer's own lane.
  CalcRiskOfPosition works with the fraction across the whole road (AILaneTotalWidth), not across a lane.
- **aiavoidance.h** m_riskFade: 0 without full physics (aicarphysics.cpp:794-799).
- **airoad.h**: 0x173C40 and 0x173C60 are in ailane.cpp; CAISortEntry belongs to CB3AIDriver::CalcDifficultyIndex; node kind 7 is refused by FindFreeRoadNode (vehiclemodel.cpp:1182).
- **aibehaviour.h, .cpp**: no state follows or overtakes; the horn's members are `m_horn..`; "many names are placeholders" is out of date.
- **camerarig.cpp** FlowShotSetup: mode, pos, angle and look were not explained. **roadsidecamera.cpp** Prepare: where the ALONG_ROAD camera stands beside a missing lane.
- **hudmanager.cpp** Setup: "side by side with the wide bar" is m_splitSideBySide, which viewsetup.cpp:276 clears and nothing sets. **positionwidget.h** m_flashTime counts down from 1 s; the flash is its second half.

## The claims of rv6.md

| Claim | Verdict | Proof |
|---|---|---|
| A corner's "speed" is a radius in metres | CONFIRMED | The planner divides it by the tuning value "Corner radius to give max offset pos" (aiplanner.cpp:2447, aituning.cpp:152). Ran rv6's script again on C1_V1: 47, 74, 109, 235 beside circles of 35, 58, 96, 234 m through the three nodes. It fits only for real corners: long, nearly straight entries differ widely (613 beside 240). 0x176150 does use the number as m/s |
| 0x172FA0 boost never holds | CONFIRMED | 0x173287-0x1732A7: needs gap < 10, gap + target + 5 - own > 10 and own - target > 13.4; the last makes the second less than gap - 8.4 |
| 0x171BE0 only right drifts | CONFIRMED | 0x171D55-0x171D67: both sides share one test `-limit > angle`; the left branch has angle > 0. The time test cannot pass with the built-in 0 s (0x47A1E0). A tuning file could change that |
| 0x169E80 AI never steers away after a hit | CONFIRMED | 0x198E3B-0x198E45: m_hit is set only when the racer's kind is 0 (player); no other place in the source sets it to true |
| 0x16C4B0 loop never runs | CONFIRMED | 0x16CF4E-0x16CF53: `lea eax,[ebx+4]; cmp ebx,eax; jl` past the loop |
| 0x163040 first surface in a leaf wins | CONFIRMED | It returns false when it takes one (0x1630BC), and the leaf walk 0x1B1780 returns at once on false (intersection.cpp); other leaves are still searched and a nearer one replaces it |
| 0x50F60 lower bar moves twice as far | CONFIRMED | 0x51109-0x51112: the step is added a second time to the bar (+0x28), not to its line (+0x2C) |

## Names worth changing (explained where they are used, so not OPEN)

`m_cornerSpeed`, `m_driftCornerSpeed`, `SCornerEntry::m_speed` -> `..Radius`; `g_camAimLimit`, `g_camAimStep` -> dead zone sideways and up (all owned by aiplanner and cameratuning).

## New possible mistake of the original

0x170260 (0x1704C7-0x170516): where the two edges of the road coincide, m_acrossDir becomes `-(up x road direction)`, which points right; everywhere else it points left. Noted in aiavoidance.cpp.
