p9x: addresses of our data, and how far our .rdata / .data / .bss is from the game's order (2026-12-26)

RESULT
- Part 1. 86 of the 143 globals without an address (final link p2f; the task said 129, the table also counts the standin_end marks) now have one,
  and 32 of the 35 ambiguous strings, 12 of 29 absent strings, 45 of 47 vtables. tools/finaldata.py reads addresses from names and from
  build/reports/dataaddr.tsv. Counted from p2f's data_redirects.csv: NO final link has run with it yet (p6x owns those links).
- Part 2. The form of a definition decides which block of the image it lands in; each file's order can be judged from that.
  build/reports/datalayout.tsv (per file, closest first), datalayout_objects.tsv (per object).
- First batch: 29 files, 81 definitions rewritten, about 20 moved. 0 matches lost in the harness.

                 objects   right   wrong form   wrong order   another file's   hash (not judged)
  before (HEAD)   2,389     659       634            99             618              370
  after           2,389     757       553            82             618              370

RELINKS (both on build/ltcgfull_i30: everything committed since 9cb5003b6 except src/eaonline, plus my files; sources in build/agent_p9x/tree)
- p9x_1 (26 + 1 files): 4,255 -> 4,256. Gained 0x5CA10, 0xF31E0. Lost 0x5C380: the known tie, it came with o1x's game_010.cpp.
- p9x_2 (plus the reordered audio files and o1x's two pad objects): 4,255 -> 4,256. Gained the same two; 0x5C380 matches; lost 0x13F610.
- The task asked for one relink with 0 lost. I made two (the general rules allow two) and NEITHER is at 0 lost.
- 0x13F610: my doing. g_streamNearDist 0x3EC240 left the block "data this file owns", so the link got an /EXPORT for it. Repaired with a row in
  config/data_noescape.csv: the game only loads it, once. Evidence is from the harness only: 38 when it escapes (same as the link), 0 when not.
  A third relink has NOT confirmed it. Next relink: please look at 0x13F610.
- In p9x_2's map, over my files: block E 28 -> 45 of 45 in the game's order, block A 185 -> 202 of 204, 26 of 28 vectors in order in block B.

RULES (docs/research/final-link.md "p9x", one line in docs/RULES.md)
1. address -> form: table K A B C D E F G H I. Experiments build/agent_p9x/exp1.py, exp2.py, exp3.py.
2. SVec2Init / SVec4Init have the right bytes but the wrong block. CVec2 x(a, b) and the new CVec4F x(a, b, c, d) (include/core/vec4init.h) are right.
3. A definition moved out of a "data this file owns" block can get an /EXPORT and cost a match in the link only.
4. An address known only from an inner offset of an object is weak (my first version gave D3DPRIMITIVETOVERTEXCOUNT a wrong one; xcuvals found it,
   the row is out again and the tool checks the first bytes now).

NEW TOOLS: tools/dataaddr.py, tools/datalayout.py, tools/datafix.py, tools/test_datalayout.py (7 tests).
CHANGED TOOLS: tools/finaldata.py; tools/datadefs.py (symbols_csv(skip=), so that rows with source `dataaddr` add no /EXPORT).
Merge item for CLAUDE.md (not edited), one line each:
  python tools/dataaddr.py [DIR]   # (p9x) game address of every data object of a finished ltcgfull dir, with the evidence -> build/reports/dataaddr.tsv (read by finaldata.py); ~80 s, no compile
  python tools/datalayout.py [DIR] [--tu S] [-v] [--no-link]   # (p9x) per file: is each definition written so that it lands in the game's block and order -> build/reports/datalayout.tsv; ~90 s, --no-link 10 s
  python tools/datafix.py --tu S .. [--blocks EFBG] [--apply]   # (p9x) rewrites the clear cases (`= 0`, CVec2 / CVec4F, StartValue); dry run by default; run the harness after it

SYMBOLS.CSV: 18 rows added (source dataaddr): kPlayMovie2-5, g_shapeVerts0-2, g_shapeIndices2, g_eventGroup0-6, g_DefaultViewport,
g_VertexShaderConstants, m_PushBufferSize. No more proposed: the other new addresses are spelled in the name, or belong to objects p8x is joining.
config/ltcgfull_native_refs.txt written again by its tool (one comment: a count 24 -> 20).

TWO NAMES FOR ONE ADDRESS (not joined; p5x / p8x)
0x3830E0 g_lobbyRequestData = the empty string | 0x3E7B9C g_globalFontDict, g_resourceImages | 0x3FA0E4 g_btvSizeA, g_slotStateB
0x406C60 g_fe_406C60 (CVec2, CVec2[]) | 0x44CFC0 g_fe44CFC0_, g_profileResets | 0x460770 g_boostGlowTex, g_signA
0x4607C4 g_boostSpriteTex, g_signCore | 0x4607C8 g_boostTileTex, g_signTex | 0x460848 g_boostFlameTexTable, g_signMem
0x460938 g_boostFlameTex, g_signBits | 0x46093C g_hudBarTexture, g_signElement | 0x460940 g_boostPipTex, g_signStars
0x467980 g_feBoardTracks (3 types) | 0x5576B0 g_feIconUVs, g_feUnitUV5576B0 | 0x557A00 g_feCaptionColour (CVec4, CVec4[])
0x56D660 g_feBoardStyleTemplate (3 types) | 0x56FD98 g_fe_56FD98, g_uvTopLeft | 0x75DB70 g_2dBoundTexture, g_rwBoundTexture | 0x3ABFFC two vtables

LEADS
- MERGE ITEM, wrong values: g_streakDefs 0x4182A0 (src/core/gamedata.cpp:763, in HEAD too). The entry gives no values for the two padding arrays, so
  C++ puts the next numbers into them and everything behind slides (ours at +4: 0x2000301; game: 1, 3, 0, 2.5 ..). The streak definitions are wrong in play.
  In struct CStreakDef (gamedata.cpp:27) the compiler makes the padding itself, so drop the arrays:
    old:  unsigned char hasList1, pad05[3];     new:  unsigned char hasList1;
    old:  unsigned char dim, pad25[3];          new:  unsigned char dim;
  Then `python tools/xcuvals.py core/gamedata` must show no g_streakDefs row. Not tried, the file is in another agent's hands. SStreamGroupDef in the same
  file (exclusive, pad09[3]) is safe only if nothing follows the padding.
- Our const does not have the game's address: g_k395D78 (code reads 0x3B1904, 34 weight), g_k398B94 (0x35BF00), g_k3A1A00 (0x398D88), g_k388E90 (0x388EA8),
  g_k3A55F8 (0x38982C), g_k389CB8, g_k395E88, g_k39CC00: equal values, another copy. g_comboRepeatMsg, g_comboRepeatPoints, g_hudViewBlock0 (0x459C38): check.
- CMenuFlow::ms_states: the code reads three tables, 0x38FBD0, 0x38CF70, 0x38A8F0; we have one.
- Strings the game holds more than once (const arrays per file): HUD_Strikeout, BoostSml, Score.cfg path, " ", L" %", L"---", us_c1_v1, "Max Impulse".
- g_ps3E8xxx / g_vs3E8xxx (54 objects, render/shaderdata) are const in ours and not in the game.
- Not done: CVec4 zero objects that need CVec4F(0,0,0,0) and a header change: g_vecZero4A3830 (physics/corona.h), g_partProbeTZero (physics/partfx.h),
  g_zeroVec4 (cg1/math), g_vecOrigin.
- Next files for datafix.py: frontend/widgets/C_vt_003AB4D0 (58 objects), physics/corona (31), hud/hud_009 (26), render/eatrax (21).

CHECKS
- tuscore --cmp against baselines from before my edits: 30 files (math_001 is in the list but unchanged), every one 0 lost, no compile error, run again
  at the end with the other agents' edits in place (build/agent_p9x/prog3.txt).
- initcheck on p9x_2: 7 rows; g_feOpenSize and g_40AE00 are new there, but only behind the end of the object (+0x8, +0x10).
- xcuvals: no DIFF / ZERO / CTOR row in my files. annbind clean. test_datalayout 7 of 7, test_datadefs 5 of 5. nativerefs --check up to date. gate 0 errors.
- argroles / switchcheck: not run (no code changed, only definitions).

BEHAVIOUR: none changed. Every value is the one that stood there.

FILES CHANGED
src: ai/ai_004 ai/ai_005 audio/C_vt_003AD188 audio/audio_014 audio/audio_015 audio/audio_020 audio/vehicleaudio camera/C_vt_003AA118 cg1/audio/audioengine
  cg1/fs/filedevice cg1/online/C_vt_003AC7CC cg1/online/online_001 cg1/render2d/render2d_005 frontend/flow/flow_003 frontend/online/C_vt_003ABE54
  frontend/online/online_002 frontend/render/render_008 frontend/screens/C_vt_003AC0D8 frontend/screens/moviegains gamemodes/gamemodes_013
  input/rumbletuning net/C_vt_003AC6E8 physics/physics_002 render/render_004 render/render_013 render/skids traffic/C_vt_003B1188
  vehicle/vehicle_006 world/trackbloom   (some also hold other agents' later edits)
harness: frontend/render/render_008.drv frontend/online/online_002.drv net/C_vt_003AC6E8.drv physics/physics_002.drv physics/physics_002.p357
  traffic/C_vt_003B1188.clip
include: core/vec4init.h (CVec4F, comment) core/vec2init.h (comment)
config: symbols.csv data_noescape.csv ltcgfull_native_refs.txt
docs: RULES.md research/final-link.md research/ltcg-data-layout.md
tools: dataaddr.py datalayout.py datafix.py test_datalayout.py finaldata.py datadefs.py
