i2b (Opus): render, fx, frontend/render

0 new MATCH, 5 functions improved, 0 lost in the four changed TUs' harness builds.

va | status (harness old -> new) | link (h20 snapshot -> relink i2b) | attempts | note
0x40820 | NONMATCHING, no score (old draft 556 once built) -> 6 | 560 -> 423 | ~330 | builds in the harness now; one product order left
0x4A740 | NONMATCHING, 354 -> 329 | 354 -> 329 | ~1,390 | climb over set-up order, pair forms, operand order
0x4B4D0 | NONMATCHING, 339 -> 331 | not linked (landed after the relink) | 98 | two statement swaps. The first climb (520 builds) had no
        score at all, with the slimmed copy of the TU: not a result
0xF9CE0 | NONMATCHING, 417 -> 410 | not linked | 301 (13 failed) | colour first in three products
0x33740 | NONMATCHING, 131 -> 128 | 144 -> 141 | 405 | ghost half width before its y
0x32DC0 | NONMATCHING, 8 | - | 12 built, 5 did not compile | coordinator's lead: one __m128 tree, GetX/GetY/GetZ, inline scale: 8 in all
0x2F650 | NONMATCHING, 74 | - | 18 | by-value accessors, locals, MulF 74; Set 152; constructor / operator 624
0x41EC0 | NONMATCHING, 636 | - | 55 | order / operand / parenthesis climb: nothing. Slow TU (~5 s a build), a thin search
0x41480 | NONMATCHING, 375 | - | 103 | same climb: nothing
0x32020 | NONMATCHING, 184 | - | 726 | same climb: nothing
0x3AAD0 | NONMATCHING, 101 | - | 366 (29 failed) | same climb: nothing
0x17CBB0 | NONMATCHING, 29 | - | 152 (6 failed) | same climb: nothing
0x31AB0 | NONMATCHING, 21 | - | 119 | same climb: nothing
0x34130 | NONMATCHING, 42 | - | 101 (4 failed) | same climb: nothing
0x365D0 | NONMATCHING, 68 | - | 103 | same climb: nothing
0x461C0 | NONMATCHING, 59 | - | 84 | same climb: nothing
0x2EF90 | NONMATCHING, 37 | - | 81 | same climb: nothing
0x17C170 | not-attempted, 92 | - | 0 | source and the h19c lead read only (about 1,200 earlier forms are on record)

WHAT WAS NOT DONE
- No annotation was added in src/ for the functions without a gain; the numbers above are the only record.
- 0x4B4D0 and 0xF9CE0 have not been in a whole-program link.
- Hand-written forms were tried for 0x40820, 0x4A740, 0x32DC0 and 0x2F650 only; the others got the automatic climb, which cannot change
  types, helpers or block structure. "Nothing" means nothing from order and operands.

0x40820: WHAT IT TOOK
1. The harness never called it, so it had no score: harness/render/water.drv.cpp calls it as 0x161AA does.
2. The link crash came from our stand-ins: without <xgraphics.h> in water.load.cpp their XGSwizzleRect / XGBytesPerPixelFromFormat had
   other linkage, so the library's own objects were pulled in. With it the harness link works. The library order the brief suggested was
   already in HARNESS-LINK.
3. Real bodies for CTexDict::Find and CFileDevice::OpenFile, native _snprintf / malloc / free.
4. Source: level 0 written out in front of a loop over levels 1..2 (one loop with `if (level)`: 447), the texture read from its array
   slot at every use (a walking pointer: 57-225), D3DDevice_CreateTexture through the out parameter (assigning CreateTexture2's result:
   220), one D3DSURFACE_DESC for both copies. No address pin on the function in the driver: pinned 14, not pinned 6.
Left: the loop's byte count starts from bytes-per-pixel, the game's is width * bpp * height (~40 forms).
A change to know about: the draft passed its own width / height to XGSwizzleRect; the source now passes desc.Width / desc.Height, as the
game does. For these 128x128 textures I expect equal values; not run.

LINK (both relinks of the batch are used)
- relink i2b (water, C_vt_003AB368, render_006 replaced; before 0xF9CE0 and 0x4B4D0 landed): 3799 -> 3798.
  Gained 0x49AD0, 0xBA6A0, 0x186030. Lost 0x66C40 (0 -> 2), 0xB4B10, 0xCF0D0, 0xFF650. None of the lost is in a file I changed.
  0xCF0D0 and 0xFF650: other batches' reports give the same losses, from symbols renamed since the snapshot; I did not re-check that.
  0xB4B10 is a known layout flipper (tuscore 8 -> 35 here). 0x66C40: also 2 in build/relink/coord1 and lost in i1p's link, but 0 in i2w's.
  Cause NOT found; this change may be what moves it here.
- relink i2b_sw, with 0x40820's swizzle switched on (plus unchanged skids and render_019): LNK1000 "Internal error during BuildImage", the
  same address 0047BDCE as in g8's note. relink.py still printed "ok" and failed only when scoring. So the swizzle stays off under
  B3_WHOLE_PROGRAM, and 0x40820 cannot match in that link yet.

CHECKS
progress.py --force and tuscore --cmp against the baselines on render/water, render/C_vt_003AB368, render/render_006,
frontend/render/render_010: 0 lost. argroles: no crossed arguments in the five. constset and switchcheck printed no row for them.
websubst_check: 16 replacements, 0 bad. No full-tree run, no play test, the port was not built.
Behaviour bugs found: none proven.

LEADS (one function each, not laws)
1. Do not pin a function by address in the driver without trying it unpinned (14 -> 6).
2. XG stand-ins need <xgraphics.h>; otherwise the real library objects enter the harness link and kill it.
3. Before reading a climb's "no gain", check that its base copy has the src/ score. i1b's 0x32020 / 0x3AAD0 / 0x17CBB0 copies never compiled
   (ax.py split hex constants: fixed in build/agent_i2b/ax.py) and my own first 0x4B4D0 climb scored None 520 times.
4. In BoostFlameDrawA the climb wanted some pairs assigned per component, others constructed: make the pair's form a gene, not only order.

MERGE ITEMS
- harness/render/water.load.cpp and water.file.cpp include src/track/track_006.cpp and src/cg1/fs/filedevice.cpp: changes there now reach
  water's harness.
- port: 0x40820 now calls D3DDevice_CreateTexture (declared in port/include/xbox/xd3d8.h); build the port before a play exe.
- tools/relink.py: report LNK1000 as a failed link.

FILES
src/render/water.cpp, src/render/C_vt_003AB368.cpp, src/render/render_006.cpp, src/frontend/render/render_010.cpp
harness/render/water.drv.cpp, harness/render/water.load.cpp, harness/render/water.crt.nogl.cpp (new), harness/render/water.file.cpp (new)
symbols.csv rows: none. Split corrections: none.
