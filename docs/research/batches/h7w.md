h7w (Opus): front-end widgets, fifth pass
Scores are harness scores (0 = MATCH). "climb" = template hill climb (build/agent_h7w/hc.py + tm.py), 100-700 builds each.

va | size | status (old -> new) | attempts | note
0xE7640 (AB500) | - | 75 -> MATCH | climb | FeGoalRow helper for each case
0xD29C0 (AB538) | - | 104 -> MATCH | 2 climbs | every arm returns its own result, NewerSlot helper, `empty` filled before `stamp`
0xC7CF0 (AB490) | - | 113 -> MATCH | 3 climbs | rotation helper returning a CMatrix2D by value, y row first, field by field
0xC2FC0 (AB4B8) | - | MATCH kept | 1 | coordinator's extra item: whole-program conflict fixed (see BEHAVIOUR)
0xD2020 (AB538) | - | 403 -> 40 | 3 climbs | left: descriptor stores +0x108..+0x114 / +0xF8 pointer spill, cell record pointer base
0xE84E0 (AB500) | - | 91 -> 49 | climb + 40 variants | Func_E8260 is a COMDAT in the game; left: dt re-read from its parameter slot
0xCC080 (AB5A0) | - | 83 -> 13 | climb + ~90 variants | left: the boxA[1] + boxB[1] sum's load order
0xBAB00 (AB560) | - | 178 -> 122 | climb | left: the row loop's strength-reduction bases, one white slot
0xBEC10 (AB578) | - | 33 -> 18 | climb | left: operand-order ties
0xEBE20 (widgets_007) | - | 121 -> 109 | climb | left: frame slot order, owner's register
0xEB5E0 (widgets_007) | - | 72 -> 72 | climb | 70 at best, not kept
0xBE250 (AB4E0) | - | 109 -> 109 | climb | countA is register-cached in ours
0xF1DB0 (AB558) | - | 78 -> 78 | climb | the loop counter always becomes dec/jne
0xD2D50 (AB5C8) | - | 63 -> 63 | 40 variants |
0xE6320 (AB500) | - | 52 -> 52 | escprune + escadd | no driver escape to remove or add improves it: the 8 in the whole-program link has another cause
0xE2D80 (AB588) | - | 52 -> 52 | 6 | 42 with the SetupBar merge item
Read only (diff and notes read, no new forms): 0xE3980, 0xEE490, 0xD5AD0, 0xCE080, 0xCE140, 0xCD7F0, 0xCCC90, 0xE0080, 0xC4AC0, 0xE8BC0, 0xD0860.
Not reached: 0xD3060, 0xCA8F0, 0xECB60.

BEHAVIOUR (hidden by the harness's address masking)
- 0xC2FC0 CreateEntry: g_fe_406E10 was declared `extern float` (4 bytes) and read as a CVec2, so in a linked image the badge
  frame's y padding was whatever the link placed next (g_fe_570394 in build/ltcgfull_h5; the game reads 0x406E14 = 6.0).
  The game's globals themselves were right: the object was declared too small. Now `extern CVec2 g_fe_406E10` in the TU and
  its driver, g_fe_406E14 dropped (no other user). Harness still 6/6 MATCH. NOT confirmed in a whole-program link: I ran none.

MERGE ITEMS (proved in scratch copies only, not applied)
1. CFeSpriteSetup::SetupBar 0xFB810 parameter order (anchor, pivot, width, a, b, colour), now (anchor, pivot, a, b, colour,
   width): 0xE32F0 22 -> MATCH, 0xE2D80 52 -> 42, 0xE33B0 332 -> 322 (AB588), 0x95510 329 -> 314 (ABF94); nothing lost in
   AB558, AB5A0, AB538, AB4E0, AB4D0, AB4C8, ABEBC, ABF94. `python tools/reorderargs.py SetupBar 6 015234 --apply` (read the
   dry run first). Files: include/net/fesprites.h, src/net/net_005.cpp, harness/net/net_005.drv.cpp, the widget and online
   callers. Those TUs changed in this batch, so re-run the check on the current files.
2. 0xF9410 DrawFeIconSprite (src/frontend/render/render_007.cpp) 117 -> 15: body in build/agent_h7w/f94.best with
   `int pal = c->palette;` instead of `signed char pal` (variant `int` of build/agent_h7w/f94b.py). Same rotation helper as
   0xC7CF0. Left: the game sign-extends the palette index late. Only this function was scored, not the rest of the TU.

RULES (evidence)
- A 2D rotation built in a temporary and copied: a forceinline helper returning CMatrix2D by value, `r.y.x, r.y.y, r.x.x,
  r.x.y, r.t.x, r.t.y` assigned one by one. The CVec2-argument constructors give each temporary its own slot
  (0xC7CF0 113 -> MATCH, 0xF9410 117 -> 15).
- Shared call tails (`push; jmp` into one call): write one call per arm, not a ternary argument (0xD2020 403 -> 257 with the
  walked line pointers in the same climb).
- A walked record pointer based at +4: walk a pointer to that member and index [-1], [0], [1] (0xD2020, both line loops).
- `lea r,[layer*16 + base + 0x14]` for an Alloc on layer + 1: pass the layer by pointer, `m_layers + layer + 1` (0xD2020).
- Panel data slots +0x20..+0x2C written through one `CVec2 *inv = &p->invSize` give the game's 1/x, flags, 1/y order
  (0xBAB00 and 0xD2020).
- fullwhy.py "new X <- orig A and B" can be an object declared too small: a float pair read as a CVec2 (0xC2FC0).

NOTED, NOT DONE
- Escaping g_thousandSep in the AB500 driver gives 0xE7A70 20 -> 13, but config/data_noescape.csv:93 says the game never takes
  its address, so the escape would not be faithful.

CHANGED FILES
src/frontend/widgets/C_vt_003AB490.cpp
src/frontend/widgets/C_vt_003AB4B8.cpp
src/frontend/widgets/C_vt_003AB4E0.cpp (comment only)
src/frontend/widgets/C_vt_003AB500.cpp
src/frontend/widgets/C_vt_003AB538.cpp
src/frontend/widgets/C_vt_003AB558.cpp (comment only)
src/frontend/widgets/C_vt_003AB560.cpp
src/frontend/widgets/C_vt_003AB578.cpp
src/frontend/widgets/C_vt_003AB5A0.cpp
src/frontend/widgets/widgets_007.cpp
harness/frontend/widgets/C_vt_003AB4B8.drv.cpp

symbols.csv rows: none new. 0x00406E10 is one CVec2 (padding 6, 6); the row for 0x00406E14 is its y.
