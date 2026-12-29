# sb6: first reading of cg1, the header constants and the profile

36 files recorded in `build/coord/reviews_sb6.json`. Only comments changed, but for names in place of numbers in moviectl.cpp, movieframe.cpp and profile.cpp; `progress.py` still finds every function. `core/consts/readme.h` now says what the includes at the top of nearly every file are for.

## Read, not recorded

| File | What it needs |
|---|---|
| texelbias.cpp, moviesprite.cpp, twod.h, batch2d.cpp | the "texel bias" is the depth (below); the mode tables have placeholder names; many declarations stand there two or three times |
| sprites.cpp, fenode.h | FeFreeRootSprite; the two sets of draw functions A (strip) and B (rectangles) need a word at the top |
| rendertarget.cpp and .h | the two constants below; CRenderTarget and CViewCamera are one class |
| soundbanklist.cpp | one bank object under two types (CSoundBank, SBankRaw). Its work note is now one plain line |
| unicode.cpp, spriteview.cpp, viewcamera (both), childgroup, groupchild.h, streambuffer (both), viewfrustum (both), the rest of core/consts, render2d, string, movie, src/core and the small files of online | read, not every claim compared |
| core/consts/frametime.h | "20 files" for krHalfFrame: the csv has 18. Not changed, it was reviewed before |

## Wishes for names

| Address | Now | Better | Why |
|---|---|---|---|
| 0x1C8650, 0x4A1AF8 | Set2DTexelBias, g_2dTexelBias | Set2DDepth, g_2dDepth (z, w) | the shader's microcode, decoded by hand, uses constant 95 zw for the depth only; cartags.cpp passes the z and w of a car's place in clip space |
| 0x1C1610 | FeFreeRootSprite | FeFreeNode | it frees nodes that are not roots |
| 0x1C72F0 and its end | HudBeginBatch, HudEndBatch | Begin2D, End2D | not only the HUD |
| 0x4A1A90, 0x4A1AB0, 0x4A1B00, 0x4A1B34 | g_2dModeTab0 to 3 | source blend, target blend, blend operation, colour mask | what Init2DState puts in; the names may decide the order: final link |
| 0x1C32C0, 0x1C35B0 | SetupAnchoredRect, FeDrawAnchoredRect | SetupGrid, DrawGrid | a table of cells |
| rendertarget.cpp | krMovieFadeTime 0.25, krMovieWaitMs 2000 | krDefaultNearClip, krDefaultFarClip | probably the clip distances that the file sets |
| files | childgroup, groupchild; movie/viewfrustum, packedtexture, rendertarget; online/pool, packedtable | gtcamera, gtcamerabehaviour; not under movie or online | what they hold |

## False claims corrected

- frustum.h, spheretree.h: "the traffic code" is the crash camera. raceclock.h, datetime.cpp: the date is a profile's stamp, no online statistics.
- xmvmovie.h, moviectl.cpp: Update does not catch up with a clock; it asks for one picture per call. twod.h: the slant is 0.6, not 0.
- fenode.h: two head comments stood above each other's function. batch2d.cpp: the shader does not use the pixel scale.
- calculateddata.h: g_profileCopyB is what the player has been shown. profile.cpp: LockEverything belongs to the award test screen.
- core/consts: file counts in randomconsts.h and screen.h, "first header" in mathconsts.h, "uses unknown" in movetime.h.
- For tools/gentables.py: the head of uipaths_first.inc probably says "per vehicle" wrongly; satnav.cpp indexes g_crashEventPaths by crash event.

## Possible mistakes of the original (not in original-bugs.md; all only read in the code)

| Address | What the code does | Probably meant | What a player would see | How sure |
|---|---|---|---|---|
| 0x1B2B90 | UnicodeToUtf8 returns without a terminator when a character does not fit | end the text there | perhaps rubbish behind a long name with accents | the code: certain; not seen |
| 0x1C9200 | with the movie heap full the picture gets address 0 and Create still says true | give up | nothing known: whether the heap can fill up was not checked | the code: certain |
| 0x1C1060 | FeWrapLine can return `best` without having set it | a set value | not known | the code: certain |

## Not read

audioengine.cpp, audiostream (both), most of intersection.cpp, lobbyclient (both), netpeers (both), peerjoin (both), netconn.h; xnetlink and buddyclient were only looked at. Known from others: netpeers.cpp near 212 names the wrong file for NullFunction (rv14); audioengine.cpp 552 and 623 say "one-shot" for the looped channel (sa5).
