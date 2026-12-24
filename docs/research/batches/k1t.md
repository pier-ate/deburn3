Batch k1t (Opus): functions where the harness and the whole-program link disagree
Worktree D:/Projects/b3-alloc; snapshot S = wave-i build/ltcgfull_i9 (3,928). 5 of 8 relinks used.

RESULT
  Harness: 3 new MATCH (0x15BD10, 0xDC3E0, 0x1CA9A0), 0 lost in the changed TUs.
  Link:    3,928 -> 3,932, 0 lost (relink k1_r5: our TUs + the EXPORTs listed under CONFIG ROWS): +0xDC3E0 +0x1CA9A0 +0x17EE00 +0xFDBA0.
           0xFDBA0 needs the g_73B92C row; the other three need only the source.
           k1_r1 (source changes + the first 10 exports): 3,931, 0 lost.
  No link was run with the source changes alone.

va | size | status | attempts | note
0x15BD10 | 113 insns | MATCH 20 -> 0 | 3 | driver only: real LookBasis 0xBFB50 instead of an opaque stand-in (rule 2). Was already 0 in the link
0xDC3E0 | 1001 insns | MATCH 40 -> 21 -> 0, also in the link (was 21) | ~65 | driver: real CFeSprite::SetText (render_004.cpp); source: AssignRef for the CVec2, one struct pointer for the two late ints
0x1CA9A0 | - | MATCH 10 -> 3 -> 0, also in the link (was 3) | ~13 | driver: real caller instead of taking the address (rule 3); source: one `float v` for both volume blocks
0x17EE00 | - | link 0 (was lost), harness still MATCH | 1 | g_fxStamps 0x5492F0 was the `time` field of g_trailCamHist 0x5492B0: one object under two names. BEHAVIOUR FIX
0xFDBA0 | - | link 44 -> 0 with g_73B92C escaped | 1 | config row, no source change
0x40820 | 230 insns | harness 6; link 419 -> 418, or 101 with the optional recipe below | 6 | out pinned with CONV_STACK; the LNK1000 crash is explained
0x15F10 | - | link 37 -> 34 (= harness) | - | through 0x40820's convention
0x115130 | - | NONMATCHING 328/278 | - | no small set of objects gives the link's score; 0x111750's convention is involved
0x123FD0 | - | NONMATCHING 345/310 | - | same
0xEF600 | - | NONMATCHING, 7 in both | - | harness 11 = two undefined symbols folded. Left: the XMM4 constant 0x3B1684 is reloaded in another order after the type 5 call
0x32020 | - | NONMATCHING 130/124 | - | 124 with its TU alone in the link; dropping any one driver escape changes nothing
0x4E450 | - | NONMATCHING 35/33 | - | needs the real render2d_005.cpp in the hud harness (collides with stand-ins); not done, small gain
0xEDDC0 | - | NONMATCHING 46/44 | - | needs render2d_005/006, render_004, track_006 and the caller C_vt_003AC014; not done
0x2AEA0 | - | lost in link, 7 | - | exporting g_snapshotInData gives 0 in a 2-TU sublink but still 7 in the full link: row NOT proposed
0xA1AC0 | - | lost in link, 280 | - | no escape effect (1 global: 284); 280 already with its own TU + string/unicode; harness 0 with every extra file dropped but 2
0x1434E0 | - | lost in link, 32 | - | load of 0x3EC284 sits after three stores, in front of them in the game. The name fix below does not help; export-all makes it 198
0x9F790 | - | lost in link, 3 | - | frame 0x104 for 0x100: the 4-byte alignment pad
0xFAC70 | - | lost in link, 20 | 0 | only the place of push ebx (known: g12 / g16)
0x26A70, 0x14170, 0x13B480 | - | lost in link 23, 6, 9 | - | no escape effect
0x3E520 | - | lost in link, 547 | - | 0 in a 4-TU sublink (own TU, gameobj, track_006, fs_001); the object that spoils it was not searched
0x66C40, 0x5F4A0, 0x186030 | - | left alone as told

BEHAVIOUR FIXES
  1. 0x17EE00: the world-time stamps now reach the trail camera history (they went into a separate array nobody read).
  2. 0x136DA0 (vehicleaudio.cpp): the boost volumes are registered under Sound/Misc.cfg (0x3EC080). The extern was called g_boostCfgPath,
     which is audio_014's name for 0x3EC284 = Sound/Boost.cfg, so in a full link both were one object. Renamed to g_miscSoundCfgPath.
     Scan for the same mistake (one global name declared with two addresses, build/agent_k1t/nm2.py): no other case among externs.

GROUPS OF THE "LINK WORSE" ROWS (78)
  a) 41 are measurement errors (rule 1): e.g. 0xDAED0 0xDDCF0 0x159E80 0x453F0 0x2C640 0x12FEE0 0x151B70 0x151D30 0x3C8A0 0xBBB90 0x1A13F0
     0xEAC60 0xD3060. Harness work on them is fine.
  b) stale: our sources are newer than the snapshot (0xD6D20, 0x50A70, 0xFAE00).
  c) missing escapes, fixed by the config rows (i9 -> k1_r1): 0xE0740 26 -> 2, 0xDF960 26 -> 6, 0x1935F0 35 -> 3, 0x110420 121 -> 98,
     0xC8F10 29 -> 21, 0xC5B20 135 -> 123, 0x59D20 26 -> 18, 0x33740 133 -> 126, 0xC9460 23 -> 19, 0x21790 20 -> 17.
     Five of these now equal their harness score (0xE0740, 0xDF960, 0x1935F0, 0x59D20, 0xC9460).
  d) callee convention: 0x19F560 UpdateSpeed takes this in EAX in the link, EDI in the game; it explains 0x1A20F0 49 -> 179. The harness has EDI
     only because it has two call sites. Reproduces with 3 TUs; no fix found.
  e) 0xE33B0 (38/105): the link calls a vector assign helper the game inlines (3 TUs reproduce it). 0x146530: frame 0x40 larger (one more matrix
     temporary). 0xD4C80: 157 with its own TU alone, another TU spoils it. 0x16EC70: 34 with 2 TUs, 179 in the full link; the search for the
     culprit did not finish. No cause found for 0xE8BC0, 0x118410, 0x461C0, 0x13FE10, 0x13EF40, 0x16D420, 0xCCC90, 0xDB4E0, 0x11D460.
  Exporting makes these worse: 0x17E8A0 (g_trailMemoryUsed), 0xF5D50 (g_globeMesh), 0x13FE10 (g_valueDB), 0xE33B0, 0x13EF40, 0x16D420.

NEAR MISSES (harness 0-20) STILL WORSE IN THE LINK, by folder; rows that differ only in the link
  frontend/widgets  0xC8F10 (2/21): 0x4D5330 loaded through EDI instead of EDX at 0xC91AA; push / lea order at 0xC91C4-0xC91E9
  app               0x21790 (11/17): an address constant kept in ESI, store order
  physics           0x17E8A0 (8/18): three word stores early
  gamemodes         0x26C20 (7/9); frontend/screens 0x80BD0 (16/18): two rows each, not looked at
  render            0x40820 (6/418): see above

CONFIG ROWS (proposed for config/data_cppescape.csv; confirmed together in k1_r5: +0xFDBA0, 0 lost)
0x00464514,g_feTexture464514,k1t: 0xE0740 26 -> 2 and 0xDF960 26 -> 6 (relink k1_r1)
0x00464504,g_feTexture464504,k1t: 0xDF960 (relink k1_r1)
0x005707B0,g_fe_5707B0,k1t: 0xC9460 23 -> 19 (relink k1_r1)
0x004D617F,g_hudWideBar,k1t: 0x59D20 26 -> 18 (relink k1_r1)
0x0057BB38,g_57BB38,k1t: 0x21790 20 -> 17 (relink k1_r1)
0x0073A188,g_scoreRacerCount73A188,k1t: 0x1935F0 35 -> 3 (relink k1_r1)
0x0075DB74,g_rwXbStageTexture1,k1t: 0x33740 133 -> 126 (relink k1_r1)
0x00737686,g_cueRows,k1t: 0x110420 121 -> 98 with g_cueCounts (relink k1_r1)
0x00737688,g_cueCounts,k1t: 0x110420 (relink k1_r1)
0x004D5330,g_textBank2,k1t: 0xC8F10 29 -> 21 (relink k1_r1)
0x0073B92C,g_73B92C,k1t: 0xFDBA0 44 -> 0 (relinks k1_r3 - k1_r5; a field of racerPool[0])

OPTIONAL LINK RECIPE for 0x40820 (relinks k1_r2 - k1_r4)
  LNK1000 "Internal error during BuildImage" comes from xgraphicsltcg's swizzler.obj without __SEH_prolog / __SEH_epilog. libcmt's sehprolg.obj
  alone cures it.
    k1_r2 libcmt.lib on the line, or k1_r3 sehprolg.obj:  5 lost (0x3BFB0 0x3D500 0x40B90 0xBA6A0 0x1C8DA0): swizzler.obj lands behind globals.obj
    k1_r4 sehprolg.obj + `xgraphicsltcg.lib obj\i386\swizzler.obj` in front of globals.obj in ltcgfull_lib_members.txt: only 0xBA6A0 lost,
          0x40820 418 -> 101
  -DB3_LINK_LIBCMT turns the call on. Off by default: the final link needs these calls, but today the recipe costs a match (0xBA6A0, 0 -> 6).

RULES
1. (tools) fullscore.py / tuscore.py / dllcmp.py counted every undefined symbol of a whole-program link (all at 0x10000000) as an address
   conflict: 41 of the 78 FULL-WORSE rows. Fixed.
2. A stand-in that calls opaque code while a by-value result object is live makes LTCG assume the return slot's address is kept. All callers up
   the chain then give each by-value matrix result its own slot (0x15BD10: frame 0x138 for 0xF8). Seen once; the same swap changed nothing in
   C_vt_003A93BC.
3. Taking a function's address in the driver to keep its convention stops LTCG from reusing its dead argument slots. Call it the way the real
   callers do (0x1CA9A0).
4. Two ints stored late in the game: write them through one struct pointer, not through two AssignRefs (0xDC3E0).
5. "Addresses map inconsistently" in the link has two forms: one object under two names (0x17EE00), and two objects under one name
   (g_boostCfgPath). aliasscan.py finds only the first.
6. Any xgraphicsltcg / d3d8ltcg member the link pulls in must be in the member list in front of globals.obj, else library conventions change
   (f41d's rule, seen again with swizzler.obj).

SPLIT CORRECTIONS: none

MERGE ITEMS
  - config/data_cppescape.csv: the 11 rows above.
  - config/symbols.csv, existing row 0x005492F0 g_fxStamps (if present): inside g_trailCamHist 0x005492B0 (+0x40, field `time`).
  - port/render/interp.cpp:1446 names g_fxStamps in a comment.
  - include/audio/vehicleaudiomgr.h: g_miscSoundCfgPath was added; please delete the old line `extern const char *g_boostCfgPath; // 0x003EC080`
    (wrong address for that name; no file in src/ needs it: audio_014.cpp has its own extern with 0x3EC284).
  - config/symbols.csv 0x005492F0 g_fxStamps: remove, or note as g_trailCamHist[0][0].time.

PROPOSED symbols.csv ROWS
0x003EC080,g_miscSoundCfgPath,data,char*,high,k1t,"../export/ValueDB/Sound/Misc.cfg (0x136DA0 boost volume registrations)"

FILES CHANGED (small hunks unless marked NEW)
  tools/harness.py, tools/dllcmp.py, tools/tuscore.py, tools/fullscore.py          rule 1
  harness/common/lookbasis_real.h NEW, harness/camera/players.drv.cpp, src/camera/players.cpp (annotation only)
  harness/frontend/widgets/C_vt_003AB4D0.settext.cpp NEW, harness/frontend/widgets/C_vt_003AB4D0.dc3e0.cpp, src/frontend/widgets/C_vt_003AB4D0.cpp
  harness/cg1/audio/audioengine.emitter.cpp NEW, harness/cg1/audio/audioengine.drv.cpp, src/cg1/audio/audioengine.cpp
  include/render/trailcamhist.h NEW, src/render/render_006.cpp, src/physics/corona.cpp, harness/physics/corona.drv.cpp
  include/audio/vehicleaudiomgr.h, src/audio/vehicleaudio.cpp, harness/audio/vehicleaudio.drv.cpp
  src/render/water.cpp (CONV_STACK(out), the WATER_SWIZZLE condition and its comment)
  Compiler-specific forms added: CONV_STACK (water.cpp) and AssignRef (C_vt_003AB4D0.cpp), both the repo's own macros / helpers.

CHECKS
  progress.py --force and tuscore.py: camera/players, C_vt_003AB4D0, audioengine 77/80, corona 47/54, render_006 8/11, water 17/20,
  vehicleaudio 23/25, audio_014 49/53. switchcheck: 27 dispatches SAME. constset, argroles: no row for the changed functions. annbind: no hit.
