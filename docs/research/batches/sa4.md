# sa4: second reading of render, fx, physics, vehicle and renderware

20 files recorded in `build/coord/reviews_sa4.json` (two of them, hudbar.h and hudbar.cpp, only for their difference). 17 files got
other comments; no code and no name changed, `commentcheck.py` lists none of them.

## Read, not recorded

| File | What it needs |
|---|---|
| lensflare.cpp, streaks.cpp, trailstyles.cpp, trails.h | the older words in names (streak, segment, trail, point); lensflare.cpp also g_549280 |
| viewsetup.cpp, trackmesh.cpp | names with "blur" for things that do not blur |
| carmeshdraw.cpp, carmodel.cpp | types and members named after blur (SBlurFile, SBlurTune, g_blurTabA to D), f00 to f1c, setsA to C |
| effectsmanager.h, effectsmanager.cpp | krFxValue.., SFxPoints a and b, SFxSteamKind m08.., second views SFxHitSlot, SFxHitEnt, SFxSurface |
| fxtypes.h | SFxCar is a second view of CVehicle |
| graphicsmgr.h, water.h, blurview.h | claims not all checked; f18, f94, f98 without a name |
| vehiclephysics.cpp | CopyTuning works with bare dword indices; RegisterTuning and Unregister agree (64 values) |
| carphyscallees.h, partfx.h, collidingbody.h, entitycontacts.h, carentity.h, playercar.h | read, claims not compared with the code |

Not read: water.cpp (only parts), partdamage.cpp, cardamage.h, vehiclemodel.h and .cpp, the other RenderWare files on the list.

## Wishes for names

| Address | Now | Better | Why |
|---|---|---|---|
| viewsetup.cpp | krBlurTime0 to 4 | krLodDistance0 to 4 | distances of the levels of detail |
| trackmesh.cpp | krBlurDepthScale | krFarthestDepth | the depth of the water's first pass |
| CGraphicsManager +0x74, +0x78 | m_trafficLodFar, m_trafficLodNear | exchange them | 20 is the near limit, 80 the far one |
| CGraphicsManager +0x86C | m_blurTextures | m_targetTextures | holds the mirrored sky among others |
| carmeshdraw.cpp | g_modelBlurState, g_modelBlurResetState | g_modelDrawState, g_modelDrawResetState | no blur |
| lensflare.cpp, trailstyles.cpp | g_streakDefs, g_trailDefs | g_particleDefs, g_sparkDefs | as their classes |
| CB3EffectsManager | streaks, trails; AddSegment, AddPoint | particles, sparks; AddParticle, AddSpark | the same |
| corona.cpp, FxGlowStreak | parameter vel | colour | it is a colour |
| looseobjects.h m_trailScrape | comment "the sparks" | "the mark" | reviewed file, so left alone |

## False claims corrected

- scrapes.h: "bright streaks along a wall or another car". They are grey marks on near-level ground, drawn only while the view's player crashes.
- breakerstate.h, fxtypes.h: the count of a crash was called the Crash Breaker.
- streaks.cpp: g_trailDefs is in trailstyles.cpp. lensflare.cpp: sparks, not "wall-scrape points".
- meshinstances.cpp: the light is not turned into the instance's axes (below).
- trafficdraw.cpp (another folder, nothing changed): its comments are right. It could say that level 0 is the coarsest model and 2 the finest.

## Possible mistakes of the original (none is in original-bugs.md; none seen in the running game)

| Address | What the code does | Probably meant | What a player would see | How sure |
|---|---|---|---|---|
| 0x3AAD0 DrawMeshInstancesLit | multiplies the sun's direction with the turned axes component by component | spread x, y, z first, so that the direction is turned | props that stand turned are lit from a wrong side | the sums: certain (0x3AF14 to 0x3AF32); the effect: not seen |
| 0x32020 BuildSkyDome | writes 264 vertices, over krSkyTop, and hands on 263 | 264 | nothing: the last triangle is seen edge-on | the write: certain; the array's size is our reading |
| 0x185360, 0x186030, 0x1868A0 | compare 0.707 with speed times normal, the speed not normalised | the cosine of 45 degrees | dark grit flies only when a body hardly moves into the ground | read in the code only |
