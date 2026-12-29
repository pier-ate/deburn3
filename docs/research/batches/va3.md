# va3: numbers and short names in RenderWare, render and camera

Round 8, 2026-12-30. 31 files. Checks: `rwmatch.py` 1376 of 1376; `progress.py` for `src/render`, `src/camera`, `src/audio`,
`src/cg1/audio`, `app/discerror`: every function matches, no `DRIFT`. (Two files of `src/audio` failed once because another
process held a file; the second run was clean.) No full link.

## Named, with proof

| Name | Value | Proof |
|---|---|---|
| `rwaSPEAKERSHEADPHONES` (rwalistener.h) | 3 | `DeviceEndFrame` (rwadevice.c) switches the headphones on for it; no code sets it. The other `rwaSPEAKERS*` moved there from rwavoice.h |
| `rwaATTRIBUTESET`, `rwaATTRIBUTEGET` (now in rwaobject.h) | 1, 2 | were in rwasound.h; the pins of an object are chosen by the same numbers (rwaobject.c, rwaclass.c) |
| `rwaFILETYPENAME` (rwafile.h) | 2 | the only case of `_rwaFileOpen`; rwafilestream.c passes it with a file name |
| `rwaFILEISBUSY`, `rwaFILEISINERROR` (rwacore.h) | 2, 3 | values of the game's `EFileState` (cg1/hddfile.h), which the callback in discerror.cpp returns |
| `rwaFILESTREAMMEMORYBUFFERSONLY` (rwastream.h) | 2 | the one test, in rwafilestream.c: the sizes then do not include the descriptions |
| `rwaWAVEDICTREADMODEFILE`, `..BLOCK` (rwawave.h) | 1, 3 | the two cases in rwawavedictread.c; `RwaWaveDictReadBegin` sets 3, nothing sets 1 |
| `COPYUNIT1BYTE` .. `COPYUNIT16BYTES` (rwafilestream.c) | 1..5 | chosen and used in the same function |
| `PART_FLYING`, `PART_GONE` in carmodel.cpp and carmeshdraw.cpp | 3, 4 | the existing `EPartState` of gamemodes/carparts.h |

Locals: cameratuning.cpp (tangents), roadsidecamera.cpp, carmeshdraw.cpp, carmodel.cpp (sorting), glowsprites.cpp (corners),
hudboostbar.cpp, lensflare.cpp (`BeginTrailParticles`), meshinstances.cpp, skids.cpp, skydome.cpp, sparkpool.cpp (colour),
viewrender.cpp (`SpeedBlurPassA`), zoomblur.cpp.

## What stays, and why

- Meaning not known, now said in a comment: `mode == 2` of the sky dome (nobody passes it), mode 1 of `SetBlendMode` (its only caller
  gives 0), the mesh kinds 6, 7, 8 and 10 in trackmesh.cpp.
- The number is its own meaning: bit depths, sizes in bytes, numbers of channels, sides of a triangle, the first texture stage,
  the number of player views in hudboostbar.cpp. The access 1 of `_rwaFileOpen` is never read.
- Short names left: beside `__asm` (`Dot4`, `TransformPointsForced`); the usual ones of mathematics (`Hermite`, `TransformVec4`,
  a matrix `M`), of colours and of texture coordinates. Not done for want of a clear gain: the rest of `DrawModelAtLod`,
  streaks.cpp, matrix2d.cpp, `SpeedBlurPassB`.
- Members `m_48`, `m_4c`, `m_5c`, `m_60`, `m_61`, `m_7c`, `m_3b8` (graphicsmgr.h), `m_14`, `m_44`, `m_48`, `m_4c`, `m_80`
  (camerarig.h), `m_04`, `m_34`, `m_74` (cameratuning.h), `m_52c`, `m_564` to `m_569` (boostwidget.h), `m_0c`, `m_10` (trails.h),
  `m_2C` (glowpool.h), `m_34` (sparkpool.h): no reader found, so no meaning can be shown.

## For the rename at the end

| Old | New | Proof |
|---|---|---|
| `layoutMode` (include/hud/hudwidget.h) | `numViews` | hudmanager.cpp sets it to the number of player views |

## For the coordinator

`port/web/f2u_fixes.json` names lines of lensflare.cpp (354 to 357) and glowsprites.cpp (92) that hold other text. My changes
moved no line in these two files, so the entries were out of date before; `tools/webscan.py` makes them new.

## Possible mistakes of the original

- `FileStreamCopy` (rwafilestream.c): the tests for the biggest unit stand in the wrong order, so a block is copied by two bytes or
  one, never by 4, 8 or 16. The comment there says so; `original-bugs.md` does not list it. Only slower, nothing wrong is copied.
