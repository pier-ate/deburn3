p577_data: data-operand fixes (datacheck)

datacheck --all: before 8 flagged MATCHes (FLOAT 8, WRONG 6, WRONG? 8, LIT 294); after 0 flagged
(FLOAT/STR/WRONG 0, WRONG? 8 unchanged advisory: net_016, C_vt_003AB498, environment; LIT 289).
Whole-tree progress: 2604 matched / 4245 attempted before and after (full run; a first full run showed
gamemodes_007 at 0 from a concurrent-build race, rebuilt alone with --force: 64/76 as before). No TU count dropped.

PART 1 fixes (all stay MATCH)
- 0x17F290 corona.cpp: 21.0526f/27.0677f/0.0174533f -> 21.0526314f / 27.0676689f / 0.0174532924f (game 0x3B19C0, 0x3B19BC, 0x3A1248)
- 0x196940, 0x196BE0, 0x196E10, 0x197EA0 score.cpp: 2.23694f -> 2.2369363f (five sites; game 0x38994C)
- 0x1202A0 playercarrumble.cpp: 0.0223694f -> 0.0223693624f (four sites; game 0x3B1C00)
- 0xEF450 C_vt_003AB4C8.cpp: maxW = g_fe_408A28 + g_fe_572104[1] -> g_fe_572104[1] + g_fe_408A28 (operand order, game loads 0x408A28 first)
- 0x18AF90 world_002: source was right. The operands are the function-local statics (gravity 0x754B50, guard 0x754B60)
  placed after the harness g_fx. Harness stand-in CCoronaFx enlarged from 16 to 0x65000 bytes (game sizeof 0x64590) so
  datacheck's "past our object" rule recognises them. No source change.

PART 2 LIT fixes (reference the game's const object; each TU re-run, MATCH kept)
- g_k3A69C4 (0.1f): vehicleaudio 0x137E20, 0x137600, 0x136F80; audio_014 0x148820; cameratuning 0x160840 (spring[1],
  one of several literals left); radialblur 0x30150; hud_012 0x584F0; trafficmodels 0x19FEC0 (+ remaining literals);
  vehicle_001 0x104D30; C_vt_003B122C 0x17DAB0. Net datacheck effect smaller than the site count: 0x160840, 0x162EF0,
  0x104D30, 0x19FEC0 still list 3A69C4 as LIT (another 0.1f in the same function or an inlined callee still uses the
  literal; not diagnosed).
- g_k38994C (2.2369363f, new in include/core/rdataconst.h): audio_014 (mph, 0x147DF0), camera_010 0x? (speedMph),
  hud_014 (speed), ai_005 (0x16AF10).
- Harness definitions added (`extern const float g_k... = ...;`) in every drv listed below.
- Not attempted: remaining ~289 LIT (grouped in build/agent_esc62/lit_groups.txt); pad 0x1B5000 and fx_001 0x17ABB0
  keep literals (p576 finding, not retried).

Note: harness/render/radialblur.model.cpp includes src/camera/camera_010.cpp; radialblur still matches without a
g_k38994C definition there (reference not emitted in the targeted functions), but a TU that includes camera_010.cpp
and calls the changed function would need the definition.

NEW RULES
- datacheck "WRONG g_x+off" with off below sizeof(g_x) can be a function-local static: make the harness stand-in as
  large as the game's object (sizeof_cache.json) instead of touching the source.
- Run a full progress after editing several TUs: concurrent builds can show a TU as 0 (transient); --force rebuild alone.

SPLIT CORRECTIONS: none.
MERGE ITEMS: include/core/rdataconst.h gained `extern const float g_k38994C;` (add only).
SYMBOLS: none.
PACK GAPS: none.

FILES CHANGED
include/core/rdataconst.h
src/physics/corona.cpp
src/score/score.cpp
src/vehicle/playercarrumble.cpp
src/frontend/widgets/C_vt_003AB4C8.cpp
src/audio/vehicleaudio.cpp
src/audio/audio_014.cpp
src/camera/cameratuning.cpp
src/camera/camera_010.cpp
src/render/radialblur.cpp
src/hud/hud_012.cpp
src/hud/hud_014.cpp
src/world/trafficmodels.cpp
src/vehicle/vehicle_001.cpp
src/fx/C_vt_003B122C.cpp
src/ai/ai_005.cpp
harness/world/world_002.drv.cpp
harness/audio/vehicleaudio.drv.cpp
harness/audio/audio_014.drv.cpp
harness/camera/cameratuning.drv.cpp
harness/camera/camera_010.drv.cpp
harness/render/radialblur.drv.cpp
harness/hud/hud_012.drv.cpp
harness/hud/hud_014.drv.cpp
harness/world/trafficmodels.drv.cpp
harness/vehicle/vehicle_001.drv.cpp
harness/fx/C_vt_003B122C.drv.cpp
harness/ai/ai_005.drv.cpp
