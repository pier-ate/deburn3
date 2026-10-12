p581_lit: literal-vs-const-object operands

RESULT
datacheck --all: LIT 265 -> 208; FLOAT/STR/WRONG 0 -> 0; WRONG? 8 (unchanged advisory).
Whole tree after: 2611 matched / 4247 attempted (the 2609 baseline plus 2 gained by another agent). Per-TU MATCH counts
before/after (none dropped): C_vt_003AB5D0 6/12, C_vt_003AB500 26/61, C_vt_003AB4D0 12/45, C_vt_003AB578 5/7, audio_015 20/48,
audio_003 2/3, vehicleaudio 15/25, playercarrumble 24/58, cameratuning 21/42, physics_002 16/58, audio_014 29/53, ai_016 45/82.

OBJECTS REFERENCED (existing): g_k3A69C4 0.1f, g_k3A69B4 0.2f, g_k3A7964 30.0f, g_k3A55F8 0.75f, g_k3A2928 100.0f, g_k3A69BC 0.05f,
g_k3A7ED8 0.01f, g_k3A69C0 (declared new, 0.9f), g_k39B2B0 0.35f, g_k3A7950 20.0f, g_k3A2808 500.0f.
NEW in rdataconst.h: g_k3A35C4 24.0f, g_k388F08 22.0f, g_k395BE0 128.0f, g_k395BF0 232.0f, g_k3983BC 294.0f, g_k398CC0 240.0f,
g_k398378 340.0f, g_k38875C 330.0f, g_k39697C 44.0f, g_k399654 38.0f, g_k39CC00 0.85f, g_k3A2D50 2.5f, g_k39B264 -0.7f,
g_k39B260 -0.9f, g_k39B258 -1.5f, g_k384208 1.5258789e-05f, g_k3A795C 25.0f, g_k3A69C0 0.9f, g_k39A25C pi/2, g_k395D78 57.29578f,
g_k3A7F38 0.375f, g_k3A5A58 0.28f, g_k39D074 0.42f, g_k384A80 0.15f, g_k397EE0 144.0f, g_k396EB0 320.0f, g_k395D54 140.0f.
(g_k3A7F34 10.0f was already declared.)

OPERANDS CONVERTED (all same-value literals of the TU, per the p579 pooling rule)
- C_vt_003AB5D0.cpp: 24.0f (DrawFeTextCB arg, 8 sites + 2 CVec2 sites left? no: only the "DrawFeTextCB, 24.0f" sites). LIT -5.
- C_vt_003AB500.cpp: 22, 128, 294, 240, 232, 340 (3 sites), 330, 44 (2), 38 (5 sites), 30.0f (all), 0.2f (all). LIT -12 (TU now 0).
- audio_015.cpp: 0.85f, 0.1f, 0.2f, 0.75f, 2.5f, 100.0f (replace_all). LIT 8 -> 1 (0x1516c0 keeps 100.0f: the driver's
  call-site literal 100.0f in audio_015.drv.cpp is a pool literal in the DLL; left because it mirrors a push at 0x125AB6).
  harness/audio/audio_015.callees.cpp: CLayeredLoop::Update stand-in reads g_k3A69C4 (needed to clear 0x151490); physics_002.standins.cpp
  now defines g_k3A69C4 because it includes callees.cpp.
- playercarrumble.cpp: 0.35f, 0.2f, -0.7f, -0.9f, -1.5f (objects hold the negative values), 1.5258789e-05f. LIT -7 (0x1204c0 still
  listed; its literal is somewhere else in the DLL, not found).
- audio_003.cpp, cameratuning.cpp: 1.5258789e-05f -> g_k384208. cameratuning also: 25.0f (kShotFovRoadside macro, line 70),
  kShotSide -> g_k3A7F34, 0.9f, pi/2 (2 sites), RAD_TO_DEG -> g_k395D78 (file-local). LIT -3 more there (3 remain: 0x15e060 57.29578,
  0x15f550 10.0f and 57.29578; other literals still in the DLL, e.g. f[]/damping 10.0f or the macro in headers).
- vehicleaudio.cpp: 0.05, 0.75, 0.375, 0.85, 0.2, 0.01, 0.28, 0.42, 0.9, 100.0. LIT -12 (TU now 0).
  harness/audio/vehicleaudio.decel.cpp includes audio_003.cpp so it defines g_k384208.
- C_vt_003AB4D0.cpp: 0.35, 0.15, 0.2 (all), 144, 0.9, 320, 20.0f. LIT -7 (TU now 0).
- C_vt_003AB578.cpp: 0.1f (outside 0xBF5F0), 140.0f, 500.0f. LIT -4 of 6 (0x000bf5f0's 0.1f / 10.0f).

KEPT LITERALS
- C_vt_003AB578 0xBF5F0 (Update): converting the 10.0f (and/or the 0.1f compares/line-94 0.1f) to objects made it differ (5/7 -> 4/7);
  all literal again (matches). The orig LIT list for it (0x3a69c4, 0x3a7f34) is therefore NOT a simple operand swap; the function is a
  candidate for a different shape (object read where our compiler keeps a pool literal). Not retried (budget).
- audio_015 0x1516c0 (driver literal 100.0f), playercarrumble 0x1204c0 (literal not located).
- ones not attempted: gamemodes/hud/render/frontend files with 1-3 operands each; strikeout, game_009 (5), pad.cpp, trafficmodels, profile_001,
  world/environment, and the known p576 pitfall list (0x1B5000, 0x17ABB0, 0x167E10, 0x241E0). ai_014 skipped (uncommitted edits seen earlier).

NEW RULES
- A harness case that #includes a src file or a stand-in which uses an rdataconst object must define it, including indirect includes:
  audio_003.cpp via vehicleaudio.decel.cpp, audio_015.callees.cpp via physics_002.standins.cpp (LNK1120 otherwise; run the
  whole-tree progress after a header change).
- replace_all of the literal in one file is a fast conversion; drop back to a literal where one function loses its match (0xBF5F0).

SPLIT CORRECTIONS: none. SYMBOLS: none. PACK GAPS: none.
MERGE ITEMS: include/core/rdataconst.h: extern declarations added (add only); the g_k3A7F34 etc. definitions live in the harness drivers.

FILES CHANGED
include/core/rdataconst.h
src/frontend/widgets/C_vt_003AB5D0.cpp
src/frontend/widgets/C_vt_003AB500.cpp
src/frontend/widgets/C_vt_003AB4D0.cpp
src/frontend/widgets/C_vt_003AB578.cpp
src/audio/audio_015.cpp
src/audio/audio_003.cpp
src/audio/vehicleaudio.cpp
src/vehicle/playercarrumble.cpp
src/camera/cameratuning.cpp
harness/frontend/widgets/C_vt_003AB5D0.drv.cpp
harness/frontend/widgets/C_vt_003AB500.drv.cpp
harness/frontend/widgets/C_vt_003AB4D0.drv.cpp
harness/frontend/widgets/C_vt_003AB578.drv.cpp
harness/audio/audio_015.drv.cpp
harness/audio/audio_015.callees.cpp
harness/audio/audio_003.drv.cpp
harness/audio/vehicleaudio.drv.cpp
harness/audio/vehicleaudio.decel.cpp
harness/physics/physics_002.standins.cpp
harness/vehicle/playercarrumble.drv.cpp
harness/camera/cameratuning.drv.cpp
