p583_lit: literal-vs-const-object operands

RESULT
datacheck --all: LIT 208 -> 137; FLOAT/STR/WRONG 0 -> 0; WRONG? 8 (unchanged advisory).
Whole tree after: 2611 matched / 4247 attempted (same as before); no TU dropped (re-checked per TU after each edit, then whole-tree progress).

TU MATCH counts after (before == after for each; recorded before first edit for the first 10 TUs, others checked against the whole-tree total):
audio_021 10/11, C_vt_003AB4C0 6/13, strikeout 12/23, C_vt_003ABF04 14/21, hud_007 2/3, gamemodes_007 64/76, hud_008 2/6,
physics_001 2/3, game_009 2/3 (untouched), radialblur 16/28, audio_014 29/53, ai_016 45/82 (reverted), profile_001 36/47,
worldtime 13/18, audiostream 22/26, C_vt_003ABF1C 6/7, C_vt_003AC0F8 10/12, C_vt_003AD188 42/50, aituning 1/1, ai_004 2/3,
C_vt_003AC6E8 34/58, C_vt_003B122C 13/21, fe3d 4/8.

OBJECTS REFERENCED (existing): g_k3A7950 20, g_k3A2928 100, g_k3A55F8 0.75, g_k3A7F34 10, g_k3A2D50 2.5, g_k3A795C 25, g_k387C04 0.06,
g_k3A69BC 0.05, g_k388F08 22, g_k398CC0 240, g_k3A7964 30, g_k396EB0 320, g_k39B2B0 0.35, g_k39CC00 0.85, g_k3A5600 0.8, g_k3A69B4 0.2,
g_k3A69C0 0.9, g_k3A69C4 0.1, g_k3A69B8 0.95, g_k3A7ED8 0.01.
NEW in include/core/rdataconst.h (add only): g_k3A2D54 0.65f, g_k3895C8 0.33f, g_k3925A4 1.4f, g_k3A1234 115.0f, g_k389CB8 47.0f,
g_k389CB4 56.0f, g_k388E90 112.0f, g_k385A00 4.8f, g_k395E88 2.8f, g_k3A5FF0 1800.0f, g_k3A340C 10000.0f, g_k3A292C 200.0f,
g_k39C514 1360.0f, g_k39922C 0.875f (declared, unused: see kept), g_k3A69D0 65535.0f, g_k3A3360 3.2f, g_k3A3364 2.55f, g_k39A34C 10240.0f,
g_k39BF24 pi (3.1415927f). Values verified with tools/xbedata.py.

OPERANDS CONVERTED (whole TU where possible; harness drivers define the objects)
- C_vt_003AB4C0: 20, 100, 0.75, 10 (all sites). audio_021: 20, 100 (inline GainToMillibels). strikeout: 0.33 x2, 0.65 x2, 2.5 x2, 0.05 x2, 20 x2, 0.75 (0x56B30's `t<0.75`).
- C_vt_003ABF04: 1.4 (CVec2 x4), 25 x2, 115 x2, 20. hud_007: 47, 0.06, 56, 2.5. gamemodes_007: 4.8 x2, 2.8 x2, 2.5 x2, 1800.
- physics_001: 0.8 x2, 0.2 x3, 0.9, 0.1. hud_008: 112 x2, 22 x2, 100 x4.
- C_vt_003ABF1C, C_vt_003AC0F8: 240 (3 sites each). audiostream: 20, 100. worldtime: 30 x3, 320. radialblur: 30 x2, 10000 x3, 0.35.
- C_vt_003AD188: 0.06 x3, 0.05. profile_001: 100 x4, 10000 x2. aituning: 200, 25 x2, 0.95. ai_004: 2.5, 0.05 x2.
- audio_014: 0.85, 0.35 x3, 1360. C_vt_003AC6E8: 10240, pi x3, 0.01 x2. C_vt_003B122C: 3.2 x2, 2.55 x2, 100. fe3d: 65535 x4.

KEPT LITERALS
- strikeout 0x56B30 `t >= kStrike_50` (the game reads 0x3A55F8 there): converting it to g_k3A55F8 lost the 0x56B30 match (12 -> 11); kept kStrike_50 (LIT removed for the `t < 0.75f` at line 887 only; the compare site now no longer listed because datacheck sees the other load).
  Note the final datacheck shows no remaining LIT for strikeout. Also StrikeIconHold's 0.75f (line 699) and the CVec2(0.75f,0.75f) ctors left as literals (not in the orig LIT list).
- ai_016 0x172BC0/0x172D20: `k = 0.01f` -> g_k3A7ED8 changed nothing (LIT stayed; the compare already used the object); reverted, file untouched.
- fe3d 0x0F3000: 0.875f (g_k39922C declared, not applied; clamp sites mix +/-0.875f literals; not attempted).
- game_009 0x19900: the source has no matching literals (the function is shaped differently); not touched.
- worldtime 0x19FB0 IsNearZero is a HEADER_INLINE; 2^-16 literal lives in the header (not edited).
- not attempted: environment/pad (known pitfalls, WRONG?), trafficmodels (0x19FEC0 pitfall), C_vt_003AB578 (p581 pitfall), vehicle_001, world_002, camera_010, strikeout other, remaining 1-2 operand TUs.

NEW RULES
- Do not insert an #include between a `// FUNCTION: 0x..` comment and its function: the annotation detaches and the harness silently drops the target (physics_001 went 2/3 -> 1/2 until fixed; progress then reports one fewer attempted). Put the include with the others at the top.
- tools/datacheck.py needs --verbose to list LIT findings per function (the summary line alone has the counts).

SPLIT CORRECTIONS: none. SYMBOLS: none (objects carry their address in the name). PACK GAPS: none.
MERGE ITEMS: include/core/rdataconst.h: extern declarations added (add only), listed above.

FILES CHANGED
include/core/rdataconst.h
src/ai/ai_004.cpp
src/ai/aituning.cpp
src/app/worldtime.cpp
src/audio/C_vt_003AD188.cpp
src/audio/audio_014.cpp
src/audio/audio_021.cpp
src/cg1/audio/audiostream.cpp
src/frontend/render/fe3d.cpp
src/frontend/screens/C_vt_003ABF04.cpp
src/frontend/screens/C_vt_003ABF1C.cpp
src/frontend/screens/C_vt_003AC0F8.cpp
src/frontend/widgets/C_vt_003AB4C0.cpp
src/fx/C_vt_003B122C.cpp
src/gamemodes/gamemodes_007.cpp
src/hud/hud_007.cpp
src/hud/hud_008.cpp
src/hud/strikeout.cpp
src/net/C_vt_003AC6E8.cpp
src/physics/physics_001.cpp
src/profile/profile_001.cpp
src/render/radialblur.cpp
harness/ai/ai_004.drv.cpp
harness/ai/aituning.drv.cpp
harness/app/worldtime.drv.cpp
harness/audio/C_vt_003AD188.drv.cpp
harness/audio/audio_014.drv.cpp
harness/audio/audio_021.drv.cpp
harness/cg1/audio/audiostream.drv.cpp
harness/frontend/render/fe3d.drv.cpp
harness/frontend/screens/C_vt_003ABF04.drv.cpp
harness/frontend/screens/C_vt_003ABF1C.drv.cpp
harness/frontend/screens/C_vt_003AC0F8.drv.cpp
harness/frontend/widgets/C_vt_003AB4C0.drv.cpp
harness/fx/C_vt_003B122C.drv.cpp
harness/gamemodes/gamemodes_007.drv.cpp
harness/hud/hud_007.drv.cpp
harness/hud/hud_008.drv.cpp
harness/hud/strikeout.drv.cpp
harness/net/C_vt_003AC6E8.drv.cpp
harness/physics/physics_001.drv.cpp
harness/profile/profile_001.drv.cpp
harness/render/radialblur.drv.cpp
