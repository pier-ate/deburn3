p585_lit: literal-vs-const-object operands

RESULT: datacheck --all LIT 138 -> 117; FLOAT/STR/WRONG 0 -> 0 (WRONG? 8 unchanged).
Whole tree: no match lost (per-function compare vs pre-edit progress.json); no TU has a build error (full progress run, 65 TUs rebuilt).
Stopped early (about 55 tool calls) after the coordinator asked for the AC03C link fix; remaining candidates below.

OBJECTS REFERENCED: g_k3A7964 (30), g_k3A7950 (20), g_k3A7F34 (10), g_k398CC0 (240), g_k395D54 (140), g_k3A2D50 (2.5), g_k396EB0 (320), g_k3A1A00 (120, NEW).
NEW in include/core/rdataconst.h (add only): g_k3A1A00 120.0f; g_k398DE0 68.0f (declared, unused).
OPERANDS CONVERTED (TU: counts after, none dropped):
- discerror 2/3: 30 x3. pickups 4/5: 20 x2. boottask 18/20: 20 (0x12790 only).
- flow_005 3/3: 10. C_vt_003AB4E0 23/29: 10. gamemodes_013 61/75: 10 x2. boostbar 2/4: 10. hud_012 5/8: 10 x4. crashprops 13/21: 30.
- C_vt_003ABE84 3/5, C_vt_003AC0B8 1/3: 240. screens_027 3/5: 140. hud_009 12/16: 2.5.
- C_vt_003AC150 8/16: 120. C_vt_003AB4F8 2/2: 120. C_vt_003AB4D8 4/4: 120, 320 x2.
- C_vt_003AB538 5/13: 30 x5. C_vt_003AB5A0 4/9: 30 x6. C_vt_003AB4C8 7/12: 30 x2.
HARNESS NOTE: harness/frontend/screens/C_vt_003AC03C.drv.cpp #includes src C_vt_003AB4E0.cpp, so it needed g_k3A7F34 defined (added; 4/5 retained).
KEPT / NOT DONE: pitfall TUs per task (pad, FxBeginResult, ProgressPercent, gamemodes_005, AB578, audio_015, playercarrumble, cameratuning, strikeout, 0x19FEC0, environment) untouched; widgets_002 (120 mixed with +-120 sites); awards (esc68's file).
Not reached (next ideas): 57.29578/pi-2 group (net_018, score, render_009, carstats, C_vt_003A93D0), pi (AA118, AB510), 0.8 group (camera_010, corona, profile_003, profiles, render_020, world_002, AC014), 0.1/0.05 (C_vt_003B1108, carstats, physics_002), screens_026 (115, 20), render_007/vec4 (128), ai_014/math_001 (500).
NEW RULES: a harness that #includes a src .cpp needs the g_k definitions too; progress's per-TU cache catches this (rebuild of dependents shows LNK2001). replace_all or longer context needed when an indented literal is a prefix of another line.
SYMBOLS/SPLITS/PACK GAPS: none. MERGE ITEMS: rdataconst.h additions above.

FILES CHANGED
include/core/rdataconst.h
src/app/discerror.cpp
src/app/boottask.cpp
src/world/pickups.cpp
src/frontend/flow/flow_005.cpp
src/frontend/widgets/C_vt_003AB4E0.cpp
src/gamemodes/gamemodes_013.cpp
src/score/boostbar.cpp
src/hud/hud_012.cpp
src/vehicle/crashprops.cpp
src/frontend/online/C_vt_003ABE84.cpp
src/frontend/online/C_vt_003AC0B8.cpp
src/frontend/screens/screens_027.cpp
src/hud/hud_009.cpp
src/frontend/flow/C_vt_003AC150.cpp
src/frontend/widgets/C_vt_003AB4F8.cpp
src/frontend/widgets/C_vt_003AB4D8.cpp
src/frontend/widgets/C_vt_003AB538.cpp
src/frontend/widgets/C_vt_003AB5A0.cpp
src/frontend/widgets/C_vt_003AB4C8.cpp
harness/app/discerror.drv.cpp
harness/app/boottask.drv.cpp
harness/world/pickups.drv.cpp
harness/frontend/flow/flow_005.drv.cpp
harness/frontend/widgets/C_vt_003AB4E0.drv.cpp
harness/score/boostbar.drv.cpp
harness/hud/hud_012.drv.cpp
harness/vehicle/crashprops.drv.cpp
harness/frontend/online/C_vt_003ABE84.drv.cpp
harness/frontend/online/C_vt_003AC0B8.drv.cpp
harness/frontend/screens/screens_027.drv.cpp
harness/hud/hud_009.drv.cpp
harness/frontend/flow/C_vt_003AC150.drv.cpp
harness/frontend/widgets/C_vt_003AB4F8.drv.cpp
harness/frontend/widgets/C_vt_003AB4D8.drv.cpp
harness/frontend/widgets/C_vt_003AB538.drv.cpp
harness/frontend/widgets/C_vt_003AB5A0.drv.cpp
harness/frontend/widgets/C_vt_003AB4C8.drv.cpp
harness/frontend/screens/C_vt_003AC03C.drv.cpp
