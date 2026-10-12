p588_lit: literal-vs-const-object operands

RESULT: datacheck --all LIT 117 -> 80; FLOAT/STR/WRONG 0 -> 0 (WRONG? 8 unchanged).
Per-function compare of a full progress run vs the pre-edit progress.json: 0 regressions, no TU error (9 TUs hit the C1083 build race in the full run and were rebuilt alone with --force).
Per-TU harness counts: none dropped (the per-function compare above covers every TU).

OBJECTS REFERENCED: g_k3A5600 (0.8), g_k3A69B4 (0.2), g_k39BF24 (pi), g_k39A25C (pi/2), g_k395D78 (57.29578), g_k3A69C4 (0.1), g_k3A7950 (20), g_k3A69BC (0.05),
 g_k3A2808 (500), g_k3A7F34 (10), g_k3A7ED8 (0.01), g_k3925A4 (1.4), g_k3A2928 (100), g_k38994C (2.2369363), g_k39922C (0.875), g_k395BE0 (128),
 g_k3A5FF0 (1800), g_k3A69B4, g_k395D54 (140), g_k3A5A58 (0.28), g_k3A1234 (115).
NEW in include/core/rdataconst.h (add only): g_k3A2AB4 1.45f, g_k395D58 2500.0f, g_k3A5FF4 2400.0f.

OPERANDS CONVERTED (TU: what):
- camera_010: 0.8 x2. render_020: 0.8. world_002: 0.8. C_vt_003AC014: 0.2, 0.8.
- render_009: 57.29578. C_vt_003AA0C4: pi/2. C_vt_003AA118: pi x2. C_vt_003AB510: pi.
- C_vt_003B1108: 0.1 x3 (0x106D00, 0x1069C0 only; -0.1f and the sites in unmatched functions kept).
- physics_002: 20.0f x5 (positive only; -20.0f kept), 0.05f x9 (all).
- ai_014: 500.0f x3 plus ClampF(500,-500,500) arguments (hi limit; -500 kept; the ClearTables inline needed them). math_001: 500.
- audio_020: 10.0f x3, 0.01f. input_001: 0.01f x2. race_001: 10.0f x5. ai_016: 0.01f x9 (all but kAISteerGainB), 1.45f (new object).
- ai_003: 2.2369363f x7. fe3d: 0.875f x3 (positive only). entitymgr: 1800, 2400 (new). audioengine: 0.2f x4, 2500 (new).
- C_vt_003A94F4: 1.4f x2. screens_010: 100. render_007: 128 x4. fx_001: 140 x3. trafficmodels: 0.28. screens_026: 20, 115.

KEPT / NOT DONE:
- profile_003/profiles 0.8: the literal is in include/game/input.h SendRumble (shared header, not changed).
- net_018, score, carstats, C_vt_003A93D0, cameratuning 57.29578/pi/2: they come through include/core/maths.h inlines (RAD_TO_DEG macro; shared header, not changed).
- pitfall sites per the task left alone: pad, FxBeginResult 0x17ABB0 (0.1), AB578, audio_015, playercarrumble, gamemodes_005, strikeout, 0x19FEC0, environment, race_003, awards.
- game_009: literals not in the .cpp (come from an include); corona 0.8 not attempted (many unrelated 0.8f sites, 0x188720 only needs line 64); vec4 128, worldtime 2^-16, eatrax 330, AB558 0.75, ai_018/AB518/AB5D0/flow_001/moviegains and others need new objects (not added).
- Remaining new-object candidates: 0x3A5A48 3.5f (trafficmodels 0x1A0F50), 0x3A5A44, 0x3A5A08, 0x3A1248, 0x38F6A4 1560.0f?, 0x39CC08, 0x384028, 0x3A2D7C.

NEW RULES: unchanged from p585: a g_k object is pooled with remaining same-value literals (datacheck shows __real@ for the symbol) until EVERY positive same-value literal in the TU uses the object; a negative literal (-20.0f) is a separate pool entry and can stay. ClampF/min/max limit arguments and inlined helpers count (ai_014 ClearTables).
SYMBOLS/SPLITS/PACK GAPS: none. MERGE ITEMS: rdataconst.h additions above.

FILES CHANGED
include/core/rdataconst.h
src/camera/camera_010.cpp
src/render/render_020.cpp
src/world/world_002.cpp
src/frontend/screens/C_vt_003AC014.cpp
src/render/render_009.cpp
src/camera/C_vt_003AA118.cpp
src/camera/C_vt_003AA0C4.cpp
src/frontend/widgets/C_vt_003AB510.cpp
src/vehicle/C_vt_003B1108.cpp
src/physics/physics_002.cpp
src/ai/ai_014.cpp
src/cg1/math/math_001.cpp
src/audio/audio_020.cpp
src/input/input_001.cpp
src/race/race_001.cpp
src/ai/ai_016.cpp
src/debug/entitymgr.cpp
src/ai/C_vt_003A94F4.cpp
src/frontend/screens/screens_010.cpp
src/ai/ai_003.cpp
src/frontend/render/fe3d.cpp
src/cg1/audio/audioengine.cpp
src/render/render_007.cpp
src/fx/fx_001.cpp
src/world/trafficmodels.cpp
src/frontend/screens/screens_026.cpp
harness/camera/camera_010.drv.cpp
harness/render/render_020.drv.cpp
harness/world/world_002.drv.cpp
harness/frontend/screens/C_vt_003AC014.drv.cpp
harness/render/render_009.drv.cpp
harness/camera/C_vt_003AA118.drv.cpp
harness/camera/C_vt_003AA0C4.drv.cpp
harness/frontend/widgets/C_vt_003AB510.drv.cpp
harness/vehicle/C_vt_003B1108.drv.cpp
harness/physics/physics_002.drv.cpp
harness/ai/ai_014.drv.cpp
harness/cg1/math/math_001.drv.cpp
harness/audio/audio_020.drv.cpp
harness/input/input_001.drv.cpp
harness/race/race_001.drv.cpp
harness/ai/ai_016.drv.cpp
harness/debug/entitymgr.drv.cpp
harness/ai/C_vt_003A94F4.drv.cpp
harness/frontend/screens/screens_010.drv.cpp
harness/ai/ai_003.drv.cpp
harness/frontend/render/fe3d.drv.cpp
harness/cg1/audio/audioengine.drv.cpp
harness/render/render_007.drv.cpp
harness/fx/fx_001.drv.cpp
harness/world/trafficmodels.drv.cpp
harness/frontend/screens/screens_026.drv.cpp
