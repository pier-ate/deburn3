g2: wrong data in the source that the harness cannot see (worktree wave-i, nothing committed by g2). STATUS: finished (points 1 - 4; point 5 empty).
No whole-program link was made. All 34 touched TUs rebuilt: 0 gained, 0 lost, 0 scores changed. annbind: 0 rows.

A. TOOL  tools/xcuvals.py + tools/test_xcuvals.py (passes)
 Mode 1 (default): compiles every src TU alone (/O2 and /Od, no /GL), runs the object's own initialisers in an emulator (unicorn), and compares every
   data object with the game's bytes after ALL of the game's initialisers ran (all of them run). Floats, ints, vectors, UV rects, structs, arrays, const
   tables, pointers, strings. 524 TUs, about 40 s; 1,860 objects. -> build/reports/xcuvals.tsv
 Mode 2 (--operands): the 4 bytes at every data operand of every function in the last harness builds, game against ours. No names or addresses needed,
   so it covers the LOW rows. 545 TUs, 10 s. -> build/reports/xcuvals_ops.tsv
 --game 0x<va> [n]: the game's start value and the initialiser that writes it.

B. REAL WRONG VALUES
address | name (file) | ours before | the game's | initialiser | effect | PC port wrong too?
0x4087B8 0x4087D0 0x4087E0 0x4087E8 | s_layout[1] [4] [6] [7].x (widgets_011) | 0 0 0 0 | 140 140 570 640 | 0x2B3020 40 60, .. | header image, caps and row bars of
          |   |   |   |   | panel 0xEDDC0 drawn 140 too far left ([6] [7] unused) | YES (no address on the line: literals kept). Fixed
0x56E4C0  | s_scrollHeight (C_vt_003ABF94) | 0 | 272 | 0x295D60 | online list's scroll bar had no height | YES (address only on the line above). Fixed
0x4054E0/E8 | s_popupAnchor / s_popupSize (C_vt_003ABF34) | names exchanged | anchor (48,192), size (544,176) | image | buddy pop-up's panel | YES. Fixed
0x405940/48 | s_joinPanelAnchor / Size (C_vt_003ABE74) | exchanged | (64,112), (513,113) | image | join panel drawn 64 x 112 at (513,113) | YES. Fixed
0x405EA0/A8 | s_errAnchor / Size (C_vt_003ABE34) | exchanged | (64,112), (513,225) | image | error panel, the same | YES. Fixed
0x405EC0/C8 | s_waitAnchor / Size (C_vt_003ABE34) | exchanged | (64,112), (513,113) | image | wait panel, the same | YES. Fixed
          SetupPanelEx 0xFAD30 divides by [ECX] = size; the anchor is ESI. All 8 game call sites of these four pairs agree.
0x407160.. | kUvSel (C_vt_003AB530) | values right | - | - | none in our build | YES: portbuild took 0x407178 from the last line's comment and made the whole
          |   |   |   |   | array a view of it, so all three region icon rects were wrong. Comments moved: the port keeps the literals. Fixed
0x3704C4  | tag "NAME" in the address cache 0x222450 (eaonline_221e80, 2 sites) | "NAME" | "ID" | image | wrong tag in the query sent out | YES. Fixed
0x54FD08  | count text height, CB3HUDTakedowns::Refresh 0x5A010 (awards.cpp:121) | kHudTextHeight 27 | 56 | 0x268360 | takedown count half size | YES. OPEN: merge item 1
0x56EEFC  | menu width, 0xA7FF0 and the call at 0xA8679 (online_004.cpp:169, 992) | kScreenWidth 640 | 192 | 0x29B1C0 | lobby menu too wide | YES. OPEN: merge item 2
0x405E90 0x405EB0 0x405930 0x404D30 0x405630 0x404EA0 0x4060F0 | text box x: s_errPos s_waitPos (ABE34), s_joinBoxPos (ABE74), s_boxPos (ABFAC, AC0C0, xblserver),
          | s_textAnchor (online_003) | 0 | 320 | 0x29E6E0 0x29E700 0x29B820 0x295780 0x299F80 0x296320 0x29F860 | centred text half off screen | no. Fixed
0x408178  | kArrowUpPos.x (C_vt_003AB4D0) | 0 | 112 | 0x2AF880 | up arrow at the left edge | no. Fixed
0x407D60  | s_titlePos.x (C_vt_003AB5C8) | 0 | 610 | 0x2ACB40 | settings panel title at the left edge | no. Fixed
"no" = the port already replaces the static by a reference to the original's storage. Port answers come from running portbuild.addressed_globals on src/, not from a
port build. The port exe is not rebuilt; b3port-clean has the old source.

C. ZERO? ROWS (bare definitions). Given the game's value, all scores the same, port not affected (extern to the original's storage):
 ai_014 g_aiRiskScale 5; assets_002 five axis vectors; AC08C 56ED58 224, 56ECCC 496, 56ECD8 (600,96); AC094 56F230 0.233333334; screens_012 56B1D4 640;
 C_vt_003AB490 15 floats; C_vt_003AB4A0 10 floats; C_vt_003AB500 571A54 -30, 57198C 640, 5719D4 -640, 5719DC 1.25, 571A80 1.6, 5719F0 4, 571998 1, two UV
 rects; AB528 572070 640, 572034 10.1; AB568 four CarArrow vectors; AB570 g_feBlendScale 3.33333325; widgets_002 56FD58 640; widgets_007 two text limits 111.200005;
 hud_009 g_hudSafeRight 610; C_vt_003AB368 g_boostFlameSize (360,28); render_026 grid right 0.9375, left 0.03125.
 Left bare, value in the comment: fe3d g_unitX (1,0,0,0) 0x408F10, g_unitY (0,1,0,0) 0x408F20; C_vt_003AC6E8 g_netWorldMargin (50,50,50,0) 0x40A200. CVec4 has no
 four-float constructor (does not compile); in the game they are static data.

D. CONST TABLES (portdatacheck.tsv DIFFERS / DIFFERS?): none is a real wrong value.
 g_carDescIds, kPlayMovie4: only the alignment padding after the last element differs. s_boostVerts is at 0x3FCF38 (the comment line above named the polygon table
 0x388928), kRowChoices0 at 0x3942A4 (0x3942F8 is kRowValues2): both compared equal, addresses now on their own lines. s_boxPos of C_vt_003ABFA4 is at 0x4057B0 and of eatos at
 0x404C70: equal (0x56EE18 / 0x56E370 are s_scrollAnchor, equal). Mode 1 has no DIFF row left. The 58 small objects without a known address (NOADDR): compared with the game by hand:
 all of hud_012 (31), strikeout (9), hud_013 (2), kPop_5ac, kSongSizeScale, s_listY and the scroll heights are right; not compared: s_boxPivot (2 files), kTextLineHeight,
 the 5 kPrompt* of game_010, 2 overshoots of eatrax.

E. LOW ROWS (222): compared by VALUE in mode 2, not read one by one. Different values: only 0x5A010 and 0xA7FF0 (above). The rest are statics the map does not
 list, bss (both sides zero, so a mix-up of two zero globals would not show), end-of-table pointers, or driver stand-ins. eaonline: 0 rows.
 0x222450 was a WRONG row ("STR"), not LOW: g1's "false alarms only" did not cover the eaonline rows. 0x17EE00: end pointer of a table, false alarm.
 Rows still in xcuvals_ops.tsv (20 OPVAL, 29 OPZERO, 1 OPULP): driver stand-ins and end pointers, except those of merge items 1 and 2. OPULP / ULP 0x4D60EC kBarWidth
 (eatrax): the expression is the game's, ours is rounded once (x87), the game's after each step (SSE); last bit, left.

F. FIELD-OF-ADDR-TAKEN (point 5): nothing done. Every folder in m18w's list belongs to a running batch.

NEW RULES
a. An address comment belongs on the definition's own line: the port reads only the first line and the line of the `;`. An address on the line above leaves the
   literal; one on the last line of a multi-line initialiser is taken as the object's address (kUvSel). Loose vectors grouped into one array get no address on those lines.
b. CVec2 in .data with x = 0 and a plausible y: x comes from a dynamic initialiser. Ten definitions had this.
c. A stand-in or name that calls the panel's position "size" hides an exchange: MATCH stays, because both are masked addresses. xcuvals --operands shows it.
d. After a value change, rebuild before --operands: it reads the last harness build.
e. progress.py filters need forward slashes; a backslash filter builds nothing and still exits 0.

MERGE ITEMS (function bodies; both built in scratch, build/agent_g2/sc/: awards 4/4 MATCH, online_004 25/26 as now)
1. src/hud/awards.cpp: after the includes `static float kCountHeight = 56.0f;      // 0x0054FD08 (initialiser 0x268360)`; line 121 kHudTextHeight -> kCountHeight.
2. src/frontend/online/online_004.cpp: after the includes `static float kMenuWidth = 192.0f;       // 0x0056EEFC (initialiser 0x29B1C0)`; lines 169 and 992
   kScreenWidth -> kMenuWidth.
3. Rebuild the PC port after landing and look at: online join / wait / error panels, buddy pop-up, online list scroll bar, region icon (globe), panel 0xEDDC0, takedown count.
4. port/gamegaps/data_alias.cpp lines 21-24 (PORT-STATIC kRowWindow) can go once kRowWindow / kRowWindowInv carry their addresses on their own lines.

PROPOSED symbols.csv ROWS (not in the file)
0x0054FD08,kCountHeight,data,float,high,g2,56: height of the takedown count text (0x5A010); initialiser 0x268360
0x0056EEFC,kMenuWidth,data,float,high,g2,192: width of the online lobby menu (0xA7FF0 and 0xA8679); initialiser 0x29B1C0
0x0056E4C0,s_scrollHeight,data,float,high,g2,272: scroll bar height of the online list (C_vt_003ABF94); initialiser 0x295D60
0x004087B0,s_layout,data,,high,g2,16 pairs of floats: layout table of 0xEDDC0 (widgets_011)
Changed rows: 0x405940/48, 0x405EA0/A8, 0x405EC0/C8, 0x4054E0/E8 (names exchanged), notes of 0x405930 0x405E90 0x404D30 0x404EA0.
Split corrections: none.

FILES CHANGED (definition lines and comments only, except eaonline_221e80.cpp: two string literals in a body, no batch owns that folder)
 tools/xcuvals.py, tools/test_xcuvals.py (new), config/symbols.csv
 src/assets/assets_002.cpp, src/eaonline/eaonline_221e80.cpp, src/online/online_003.cpp, src/net/C_vt_003AC6E8.cpp, src/hud/{hud_003,hud_009}.cpp,
 src/render/{C_vt_003AB368,render_026}.cpp, src/frontend/render/fe3d.cpp, src/frontend/screens/screens_012.cpp,
 src/frontend/online/{C_vt_003ABE34,C_vt_003ABE74,C_vt_003ABF34,C_vt_003ABFAC,C_vt_003AC08C,C_vt_003AC094,C_vt_003AC0B8,C_vt_003AC0C0,xblserver}.cpp,
 src/frontend/widgets/{C_vt_003AB490,C_vt_003AB4A0,C_vt_003AB4D0,C_vt_003AB500,C_vt_003AB528,C_vt_003AB530,C_vt_003AB568,C_vt_003AB570,C_vt_003AB5C8,
 widgets_002,widgets_007,widgets_011}.cpp
 Already committed with another batch's landing: src/ai/ai_014.cpp and src/frontend/online/C_vt_003ABF94.cpp (my lines are in them).
 At the end no file above held another agent's open edits. Not mine: src/physics/corona.cpp, src/score/score.cpp, src/cg1/audio/audioengine.cpp.
Builds: at most 5 per TU (build/agent_g2/builds.json). One full incremental progress.py run (--no-map): 4126 matched, all agents' work included.
