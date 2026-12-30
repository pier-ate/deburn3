# pa1: .data (0x3BFDA8-0x41A7AC) laid down by the linker

State: all functions match in the harness for the files changed. **No SHA-1 proof**: both private links were made from relinks of i87, in which
six replaced files lose their annotations (29 functions come from the original), so their `.text` cannot have the original's bytes.

## Before and after (placerun.py --measure, objects in order / runs)

| block | i87 | link pa1_1 (library part, fonts, moved functions) | link pa1_2 (also g_minusSign and the two second copies) |
|---|---|---|---|
| library .data | 193 objects, 88 bytes in place, 16 runs | 198 objects, **23,424 bytes (194 objects) in place, 3 runs** | the same |
| A | 607 objects, 0 in place, 17 runs | 613 objects, 0 in place, 18 runs | 614 objects, 0 in place, **12 runs** |
| B | 256 objects, 0 in place, 14 runs | 265 objects, 0 in place, 16 runs | the same as pa1_1 |

B has two runs more than in i87; I did not look for the reason. In both links MixF (0x488A0, render/hudboostbar.cpp) scores 719 in the relink;
it did so before my change of that file, and I did not find out why. In both links no byte of `.rdata` and `.data` of the finished file differs from the original (build/agent_pa1/cmpx.py); the other sections do.
A and B have nothing in place because one object, `wmsencrom.obj`'s .data (0x1400 bytes + 4), still stands in front of them: everything is
0x14D0-0x14F0 too far. Behind it the distance changes only by single 4-byte steps.

## What was wrong

- **Library .data.** mvp_stubs.obj's byte in front; the wrong xmem.obj (the game has only the one with XMemAlloc); compstr, heapinit, _newmode,
  nlsdata2 and days were not in config/library_order.txt (now `BY_HAND` in tools/libplace.py, with the reason for each); localtalker.obj, a copy
  from the original, had lost its references, so the voice files behind it were not loaded (`QFE_NEEDS` in tools/finallink.py).
- **The library part ends at 0x3C7DC0, not 0x3C7F70.** The game's own data begins with {0x420AE0, 256, 1, 5} and the fifteen glyphs '!'..'/'.
  Nothing reads them; they are plain definitions now (app/cpumonitors.cpp, app/appstate.cpp). 0x3C6F54 (= 1) is with RenderWare Audio
  (rwasoundheap.c); that it belongs to this very file is a guess.
- **Fonts.** Their owner is render/viewsetup.cpp (order of the strings and of .data), not carmeshdraw.cpp. tools/fontart.py writes
  build/generated/render/fontart.h from the user's own orig/default.xbe, tools/ltcgfull.py gives the folder to the compiler, and viewsetup.cpp
  includes it under `B3_WHOLE_PROGRAM`; the harness sees `extern` arrays. Without the original the tool stops with a message.
  imagestatus.py still counts the range as copied.
- **Block L** (statics in functions): world/firesparks.cpp and SpawnFireBurst (0x18AB50) are in world/vehiclefire.cpp now, which gives the order
  0x41A560, 0x41A570, 0x41A5B8..0x41A798. The kind of list 0x41A7A4 is a static of CLobbyClient::StartListGames.
- **g_minusSign** stands with the other separators in cg1/string/utf8tounicode.cpp, without its native copy. The second copies
  g_breakerRandScale and g_feBackgroundWidth went from blocks A to core/pooldata.cpp, whose data lies behind the game's.

## Left, in this order

1. `wmsencrom.obj`'s .data (0x1400) and .rdata (0x11DC8) are still linked although marked as COMDATs (`QFE_WITHOUT`, tools/finallink.py); the
   same mark works for wmsclc.obj. Only wmslspqnt.obj's .data refers to `_CB_Resid_LSP16_SV2`. Until this is solved nothing in A and B is in place.
2. Extra copies in A: g_hudSafeBottom / g_hudSafeRight (hud/hudmanager.cpp, pb1's file), g_hudFontTextDraw (core/gamedata.cpp, pb1's file; in the
   game slot 2 of g_2dTextDrawB), g_audioDevice (audio/b3xboxfx.cpp; the game's 0x3C1068 is RenderWare Audio's data).
3. 4-byte roundings around 0x3EAF58, 0x3EB150, 0x3EBDCC, 0x3EBEA0, 0x3EC330: several depend on 2, measure again first.
4. B: 0x40A5E0 (-0x60, vehicle/rigidbody.cpp: a second group of header vectors), kHalfPivot 0x4076A0 (pb1's file).

## Not checked

- The PC build. port/src/render/viewsetup.cpp includes our viewsetup.cpp; the fonts' new file and the deleted firesparks.cpp need `portbuild.py`.
- tools/datacheck.py and a full progress.py run over everything at the end (only the changed files were run).
- All readers of the moved second copies in a whole link: config/data_noescape.csv says that an *exported* g_breakerRandScale costs matches, and a
  native definition may do the same. In pa1_2 crashtallysprites, loadingscreen, playvideo, effectsmanager, formattext and lobbypage score 0; the
  other files (traffic, audio, weather ..) were not scored. If one is lost, put g_breakerRandScale back into render/hudboostbar.cpp.
- The other tools that still name 0x3C7F70: datalayout.py, dataplan.py, filerows.py, finalops.py, objextent.py, coverstatus.py.

## Rules

- A function that differs only by a hoisted 1.0 after it moved to another file: the file needs `core/consts/unitscale.h` in front of core/vec4.h
  (0x18AB50: 146 without, MATCH with it). In the whole link it scored 0 either way.
- Original's oddity, only noted: CText3D::Draw (0x141D0) indexes the glyphs of ':'..'@' from '!', so the signs '!'..'/' are never drawn from
  their own table 0x3C7E08.
