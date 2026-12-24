m5c (Opus escalation, wave i): larger HUD / prompt / panel / 2D drawing functions. STATUS: finished
1 new MATCH (0x1C59A0, 119 -> 0), 4 score drops kept in src, 0 lost in the harness.

BUILD LIMIT EXCEEDED: the limit was 60 per function. 0x5CA10 has about 73 forms (7 to place the constant object, 12 after it)
and 0x58F80 has 67 (it fell from 417 to 255 in the last 15). I counted only after the runs. 0xFAE00 stopped at 60.

va | size | status | attempts | note
0x001C59A0 | DrawFeCameraSprite | MATCH (119 -> 0) | 27 | src/cg1/render2d/render2d_006.cpp; steps in the FUNCTION note. One equal-arm ternary (defined C++)
0x00058F80 | Func_58F80 | NONMATCHING 417 -> 255, kept | 67 | registers and frame now mostly the game's; 72 rows besides slots. Best lead of the batch
0x0005CA10 | DrawGradientQuads | NONMATCHING 136 -> 73, kept | ~73 | cut factor first (133), 0.51f as g_k389DD0 at all seven reads (73, m3b's lead)
0x0005B670 | PromptDrawB | NONMATCHING 291 -> 281, kept | ~40 | 2.5f as g_k3A2D50 (m3b's lead); vectors assigned or copied in blocks 286-367
0x0005C380 | StrikeSpriteDraw | NONMATCHING 124 -> 122, kept | 26 | quad pointer before the random seeds, b before a; stack slots left
0x0005AC20 | PromptDrawA | NONMATCHING 79 | 58 | operand order of `xAxis * h.x` and `yAxis * offA.y`; 79-645
0x000FAE00 | DrawFePanelEx | NONMATCHING 54 | 60 | 22 in scratch, one pair of rows left; recipe in the FUNCTION note, not kept (does not reach 0)
0x000FA840 | DrawFePanel | NONMATCHING 88 | 11 | 88-156
0x001C8870 | TexProjection | NONMATCHING 93 | ~55 | 90 with two volatile reads of -0.5f, not kept
0x001BB6B0 | QueryPlayers | NONMATCHING 49 | 37 | 44 with equal arms that leave a dead load, not kept
0x000837F0 | C_vt_003ABED4_Layout | NONMATCHING 48 | 7 | 48-103
0x00055150 | StrikePipDrawNear | NONMATCHING 67 | 23 | m1c's volatile form stays at 41 with every addition; not kept
0x000759F0 | LayoutResultCells | NONMATCHING 27 | 37 | m3c's 35 form stays at 35
0x0005F0A0 | SetupSingleRace | NONMATCHING 59 | 6 | item 4, below

ITEM 4 (0x5F0A0, 58 -> 59). It is the named constants in include/game/input.h, but neither one in particular: g_k384148 alone
gives 59, g_k384150 alone gives 59, both back as literals gives 58 (scratch copies of the header, with and without the two
declarations). Nothing to fix in 0x5F0A0; the note says so.

NEW RULES (proposed; not written to RULES.md). Each rests on ONE function.
1. A spilled value may be memory-resident for another reason than the one that looks spilled: try CONV_EXPOSE on the OTHER long-lived
   locals, one at a time, and re-test the exposures already in the source. 0x58F80: exposing `buf` turned w / slot to the game's
   EBX / EDI; then dict and idx exposed with r's old exposure removed gave 255 (with r kept 365, with r alone 322).
2. A product used after another inlined helper but computed before it: form its component INSIDE that helper (as an extra
   reference parameter). 0x1C59A0: 18 -> 4. Written before the call in the source, the store lands in front of the helper's
   constant arguments.
3. The order in which one constant is stored into several by-value parameters follows the parameter order (last first).
   0x1C59A0 4 -> 2 by exchanging hx and hy.
4. A member operator result copied to a temporary in its own block (`{ CVec2 q = p; d = a + q; }`) gives the game's extra slot and
   frame where a named vector alone does not. 0x1C59A0 213 -> 25; no gain in 0x5B670.
5. Equal arms on an ADDRESS (`*(p ? &g : &g) * x`) stop VC sharing two equal products (0xFAE00 54 -> 28, scratch only). A condition
   held in a stack slot leaves a dead load (0x1BB6B0).

SPLIT CORRECTIONS: none.

MERGE ITEMS
- include/core/rdataconst.h: `extern const float g_k389DD0;` ADDED (0x389DD0, 0.51f; value checked in the XBE). Its data definition for
  the port and the final link follows the other g_k<addr> names; I did not build the port.
- include/frontend/feheap.h FreeInline: reading `block->next` before `&m_layers[layer].blocks` was worth 28 in 0x58F80's
  local copy. Not tried in the shared member.
- docs: 0x5F0A0's score is 59, not a regression of its own.

BEHAVIOUR: no difference found. branchmap --slack 0 has 0 rows for the five changed functions, constset 0 rows, argroles 0 rows
over the three files (45 paired call sites).

CHECKS
- progress.py on the 37 TUs that build render2d_006.cpp or hud_013.cpp: 0 lost; gains 0x1C59A0 and 0xF6DC0. 0xF6DC0
  (frontend/render/render_004.cpp) is NOT from an edit of its file by me; I did not look into which change turned it.
- tuscore --cmp on game_010, render2d_006, hud_013, strikeout, movieplayer: 0 lost.
- annbind clean, gate 0 errors / 0 warnings.
- Links against build/ltcgfull_i14 (two, the batch's limit):
  m5c_a, my three files only: 4018 -> 4017, +0x1C59A0, -0x458C0, -0x1C81C0. Both losses come from the old snapshot objects: Draw2DTriangles
  0x1C81C0 now has the new parameter order while the snapshot's caller (C_vt_003AB368) still used the old one (LNK2001 in the log),
  and 0x458C0's object was compiled before m3b's edit.
  m5c_b, also with C_vt_003AB368, render_022 and graphicsmgr compiled fresh: 4018 -> 4021, +0x1C59A0 (mine), +0x3C8A0 and +0x459C0
  (m3b's), 0 lost. g_k389DD0 is unresolved in both (the snapshot has no data stand-in for it).

FILES: src/game/game_010.cpp, src/cg1/render2d/render2d_006.cpp, src/hud/hud_013.cpp, include/core/rdataconst.h; notes only in
src/hud/strikeout.cpp, src/cg1/render2d/movieplayer.cpp, src/cg1/online/C_vt_003AC6F8.cpp, src/net/net_002.cpp,
src/net/net_004_panelex.cpp, src/frontend/screens/screens_008.cpp, src/frontend/screens/C_vt_003ABED4.cpp, src/game/eventrecords.cpp.

SYMBOLS: none new to propose with a name; 0x00389DD0 is a pool-style const float.
