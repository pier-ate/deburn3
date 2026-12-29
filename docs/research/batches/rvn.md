# rvn: second reading of 32 files of rv9 (world, render)

**14 HOLDS, 15 FIXED, 3 OPEN** (`build/coord/second_rvn.json`, 29 files). Only comments and parameter names of declarations changed. `commentcheck.py` shows
two code rows of mine, both parameter names: `entitymgr.h` and `firesparks.cpp`; `firesparks` (1/1) and `entitymgr` (21/21) were built again and match. No full link.

| Verdict | Files |
|---|---|
| HOLDS | world/`distancetable.h`, `nearestneighbour.cpp`, `trafficpath.cpp`, `statictrack.cpp`, `gamedatareset.cpp`, `meshbatch.cpp`, `meshrenderer.cpp`, `skytexture.h`; render/`shapeparticles.h`, `createshape.cpp`, `addshape.cpp`, `addspark.cpp`, `sparkpool.cpp`, `pushrendertarget.cpp` |
| FIXED | world/`distancepath.cpp`, `markerboard.cpp`, `trafficlight.h`, `trafficjunction.cpp`, `trafficjunction.h`, `statictrack.h`, `firesparks.cpp`; render/`skids.cpp`, `skids.h`, `shapeparticles.cpp`, `sparkpool.h`, `eatrax.cpp`, `eatrax.h`, `zoomblur.cpp`, `blursetup.cpp` |
| OPEN | world/`entitylayout.h`, `entitymgr.h`, `entitytypes.h` |

## Corrected

- **distancepath.cpp** it reads an entry (8 bytes) in front of the table, not a word; the whole first segment gives 0, also without a walk.
- **markerboard.cpp** checkpoint markers are never drawn either: no mode returns their flag (vehicle/eventmarkers.cpp:39).
- **trafficlight.h** `g_paths` is g_trafficPaths; `limit` is for the nearest car in front or behind (trafficcars.cpp:1041); `ownIndex` is the path's own index (b3world.cpp:413).
- **trafficjunction.cpp/.h** on lanes 2 and 3 only cars that turn to `crossingSide` wait (NextCar); krLeastHold is no least time (:161, :207); FirstCar leaves out a car on the line's point; m_lastReleaseTime is not set on the way back to the main lanes; m_crossing is never read.
- **statictrack.h** m_loaded and m_data said only "cleared on reset" (statictrack.cpp:62, :81).
- **firesparks.cpp** an exploding vehicle; fewer and fainter puffs, not thinner; parameters named as in physics/corona.h.
- **skids.h**, and **render/sparks.h** (not in my list) 0x17F110 is inside PrepareEffectsManager 0x17EE00. **skids.cpp** the mark is black at alpha 64, not "nearly black".
- **shapeparticles.cpp** y is the greater of the heights before and after the bounce, not floored at landY.
- **sparkpool.h** the processor moves the sparks, not the graphics chip; colours go above 1 and 255.
- **eatrax.cpp/.h** the panel opens and closes, it does not slide. **zoomblur.cpp** drawn last, not "behind a view" (entitymgr.cpp RenderWorldView).
- **blursetup.cpp** a big vehicle that blows up counts too (crashdirector.cpp:1086).

## What the OPEN files need (their false comments are corrected already)

- **entitytypes.h** `SEntTypeEBody` is a second definition of CVehicleBank (vehicle/vehiclebank.h): merge, or name the members `a`-`f` and the types SEntCarA-D, SEntSimple20/40, SEntRec* after that one.
- **entitylayout.h** `CEntTypeE`, the type of m_cars, says nothing: rename with it. Corrected: when m_clockHeld is set (info screen, raceslots.cpp:242; before the winning replay, onlinemode.cpp:773); m_crashSceneActive explained (listener.cpp:136, trafficaudio.cpp:868).
- **entitymgr.h** `SVehicleFlags` is a second view of CVehicle and holds `EmptyConstructor`, which is no method of a car (0x1A9A36, netsession.cpp:145): move it out, merge the rest. Corrected: the world does not own the effects.

## Possible mistakes of the original

1. **0x19E160 ParamAt: CONFIRMED.** After the walk down it takes the length of the segment before (0x19E1D9-0x19E1DF); for i = 1 it reads `[ecx-8]`.
2. **0x44170 sparks: CONFIRMED.** Half dt squared is added to x and z (0x44249); fade by the world's z (0x4430D); 400 sparks written, 1600 drawn (0x43FF0, 0x441BD, 0x441E9).
3. **0x3C390 debris: CONFIRMED.** The first particle's colour is loaded once before the loop (0x3C3B0).
4. **0x19B890 junction: CONFIRMED, worse than said.** It reads m_lane3Car, 0xFF in this state (0x19B8DD), and then address 0x4B (0x19B8F6): a crash, if a car of lane 0 that turns across comes up while one of lane 3 crosses. m_secondCrossingCar was probably meant. Not seen in play.
5. **New: the sparks' red overflows.** It starts at 1.9 (0x3EADFC), times 255 without a limit (0x17EA0D), and the draw keeps the low byte (0x443B1). By the arithmetic it jumps from 0 to 255 after about 75% of a spark's life. Not looked at in the game.
