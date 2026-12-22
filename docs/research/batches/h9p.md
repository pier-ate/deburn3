h9p: menu drawing, world, game modes, core (Opus)

RESULT: 1 new MATCH, 6 improved, 7 tried of the 40+ listed; 0 lost. Only the front-end menu drawing was worked on.
World, game modes, core, app, flow, fx and profile targets: NOT ATTEMPTED (see the end). Stopped at the call budget.
All scores are harness scores; no whole-program link was run on the new forms.

va      | size  | status (old -> new)          | attempts            | note
0xF8B90 |       | MATCH (296 -> 0)             | ~1,300 forms        | DrawTextSpriteCb (render_005)
0xF7C20 |       | NONMATCHING (337 -> 4)       | climb + hand forms  | FeTextDrawA (render_004). Left: stack slots of y0 / inv crossed in the vertical arm
0xF6DC0 |       | NONMATCHING (664 -> 2)       | climb + hand forms  | FeTextDrawB (render_004). Left: operand order of size.x * invX
0xF86A0 |       | NONMATCHING (410 -> 282)     | climb + hand forms  | BuildTextSpriteStrip (render_005). Left: homes of count and the uvs - 1 pointer, tail / font reloads
0xF7710 |       | NONMATCHING (473 -> 375)     | 1,463+ forms        | BuildFeTextStrip (render_004). Left: same cause as 0xF86A0
0xF6B40 |       | NONMATCHING (149 -> 130)     | h8p's form applied  | BuildFeTextRects (render_004). Not tuned further
0xF9CE0 | 0x7FC | NONMATCHING (475 -> 417)     | ~1,500 forms        | DrawFeTextSprite (render_010). Left: slots of the head temporaries; the 0x20 arm's four products are merged in ours

Every function above has an h9p note in the source.

NEW RULES (evidence: harness scores)
1. Where an address-taken CVec4 local is declared decides whether it shares a slot. c0 / c1 at function level instead of in the
   gradient arm: 0xF7C20 144 -> 13; the same move with pts / uv / cols shared by both arms: 0xF6DC0 664 -> 66.
2. One CVec2 reused for two passes, not one per pass: 0xF7C20 11 -> 4.
3. Local arrays filled in place, element by element, in the game's store order (pts[2] before pts[1]): 0xF6DC0 29 -> 2.
4. A product VC would reuse can be kept separate by building the other value in two statements first:
   `slant = k * -0.2f; slant *= w;` before `offs[0] = dims * CVec2(k, k)`: 0xF8B90, the last 55 rows -> 2.
5. `CVec2 dims` for a width / height pair, where the game keeps them in a stack slot: 0xF8B90.
6. Pass a global array to a call by its name, not through a local pointer that also points at it: 0xF9CE0 477 -> 417.
7. Harness data: a .bss array next to another one can make one address of ours stand for two of the game's
   ("addresses map inconsistently"). Giving the array its real initial values moves it to .data: 0xF8B90 2 -> 0.

BEHAVIOUR
No difference from the game found. Leads checked:
- 0x12AC0, argroles CROSS rows at SpawnDebrisPiece (sites 0x12DE9, 0x12EC9): false positive. The game passes body in EAX (from
  [esp+0x18]) and matrix (EBX) as def, as our source does; only the homes of the two differ.
- 0xF29B0, constset "-0.0 game only": the source has the -0.0f factor (base.y); at most the sign of a zero differs.
- 0x18A170, constset "0.0 game only": a compare against 0.0 in memory (0x18AAE5). I did not check it against our source.
- fieldcheck rows in 0x12AC0, 0x32020, 0x1A4710, 0x1A13F0 look like wrong pairings; not checked row by row.

HARNESS CHANGE
harness/frontend/render/render_005.data.nogl.cpp: g_titleGradient (0x4090C0) now has the XBE's 24 values. The 0xF8B90 MATCH
depends on it: without it the instructions agree but the address check fails.

COMPARISONS (forced rebuild, against scores saved before each edit)
render_004.cpp: C_vt_003AB478, C_vt_003AB568, C_vt_003AB5C0, widgets_011, hud/awards, hud_006, hud_008, hud_012, hud_013,
  render/render_004: all unchanged.
render_010.cpp: C_vt_003AB498, C_vt_003AB4C8, C_vt_003AB5A8: all unchanged.
annbind on src/frontend/render: clean. No DRIFT line for any changed TU.

FORMS NOT USED: none reached by dead code, linker switches or duplicate constants. Removed from render_004.cpp / render_005.cpp:
two helpers that became unused (FeFindGlyph, Opposite).
MERGE ITEMS: none. SPLIT CORRECTIONS: none. SYMBOLS ROWS: none.

NOT ATTEMPTED (scores as given; only the read-only checks above on some of them)
render_003 0xF29B0; world_001 0x18A170 0x189D50; world_008 0x19B890; world_006 0x19B1E0; pickups 0x18B250; trafficmodels 0x1A3AE0
0x1A3470 0x1A2B20 0x19F560 0x1A13F0 0x1A4710 0x1A20F0; worldtime 0x1A1E0; app_001 0x13D10; boottask 0x12AC0 0x134D0; vec4 0x11900;
flow_018 0x6B920 0x6BC40; C_vt_003B122C 0x17C170 0x17CBB0; C_vt_003AAE48 0x22F60; gamemodes_013 0x2A180 0x2A720; gamemodes_003
0x23DE0; gamemodes_007 0x24400 0x25CC0; fe3d 0xF5D50 0xF59B0; worldstream 0x19D400; profile_001 0x1C340; flow_003 0x64580 0x655A0
0x65BF0 0x64BD0; C_vt_003AC150 0x6A130 0x6AAC0; flow_004 0x66C40.
Lead for the next batch: 0x6B920 scores better in the build/ltcgfull_h6 snapshot (281) than in its harness (290).
The template climber that found most of the above: build/agent_h9p/{hc,tm,vb,sb}.py, with specs fa, fb, dt, bs2, ts2, bx.

CHANGED FILES
src/frontend/render/render_004.cpp
src/frontend/render/render_005.cpp
src/frontend/render/render_010.cpp
harness/frontend/render/render_005.data.nogl.cpp
