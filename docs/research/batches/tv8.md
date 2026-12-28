# tv8: do the names say the truth? render, core, cg1/math, cg1/movie, cg1/render2d (second wave)

**Read:** in full every file of `src/render` (without carviewer.cpp and shaderdata.inc), `src/core`, `src/cg1/math`, `src/cg1/movie` and `src/cg1/render2d` with their headers, old text and new. Only looked over: `core/deadlocals.h` and `world/skytexture.h`.

**Checked** (numbers are estimates, kept by hand): about 770 claims, about 120 false.

| | comments | locals, parameters | enum | members | globals | functions, classes, file | constants |
|---|---|---|---|---|---|---|---|
| false | 50 | 36 | 2 | 13 | 17 | 27 | 4 |

New since 1e592264c: few of the false ones. Of the 610 lines that this round took out or changed, 13 did not exist before it; the rest is old text. The first wave's finding holds.

**The worst**
- InitBlurEffects, InitGlassOverlay and CreateEffectTargets are the graphics manager's start-up (fonts, car textures, render targets), without blur, glass or effect. The car model's functions with "Blur" draw meshes.
- g_shadowFlag is the debug drawing's switch; NormaliseLook inverts a matrix; Step2DPool sets the scissor rectangle; SetupScaledRect scales nothing.
- SetupFlareA's parameter `height` is the half width of the test rectangle. CShapeParticle::size is turns per second. SUiPanel::m_count is a texture.
- The boost flame lies over the bar, not behind it; `glow` and `b2` of its Init are "show the messages" and "small".
- ClipAxis had `hi` and `lo` exchanged, SphereBoxClass "min" and "max"; the movie state PLAYING is "waiting for the first picture".
- landY and landVelY of the sparks and debris: height and speed at the start of the path behind the bounce, not at the bounce.
- g_special is the set-up of every two-player split screen, not of the crash mode only.

**Done in the source:** those comments, locals, parameters and the two enum constants; render states, texture stage states, formats and flags by name in batch2d, moviesprite, graphicsmgr, skids and sparks; enums COLOUR_CHANNELS (batch2d) and LAYERFLAG_ (spriteview). The numbers of SBlurTune explained: the reflectance of glass (n 1.5) and paint (n 2.5) in air.

**Checks:** every file of the five folders and one user of each changed shared header match in the harness (4254 of 4254 with the results saved before). No full link; renamed locals want one (tv3).

**`build/names2/tv8.csv`:** 61 rows, all sure: 19 functions and methods, 17 globals, 13 members, 7 classes, 4 constants (order: final link), 1 file. The two classes of sprites.cpp are copies of frontend/fegrid.h's: merge by hand. FeTextCharPos and FeTextCharSize are in tv12.csv.

**Probably mistakes of the game** (a comment says so): WalkMesh sets its flags at one bit place and clears them at another, and divides by the radius where it should multiply; InitCubeProbe clears half of each face; without flag 2 a movie's time per picture is its rate / 60.

**Unclear, or for others**
- krBlurTime0 to 4 (viewsetup.cpp) have the values of SetLodDistances; no code is known to read them, so no row.
- g_blurSlotQueued, Count, List and Value are the arrays of RenderWare's driver (g_rwXbStageState* in rw/rwcore.h), g_rsValueTab is g_rwXbRenderState: one address, two names, to be merged.
- BeginTrailParticles is declared a second time in lensflare.cpp (above CoronaFxDraw) with another calling convention: needed for the match.
