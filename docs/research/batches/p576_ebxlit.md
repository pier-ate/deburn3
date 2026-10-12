p576_ebxlit report

PART A: FindState EBX loss
  Fix: src/frontend/loadscreen.cpp Func_636D0: `CVec2 scale(sx,sy); *(CVec2*)(root+2)=scale;` ->
  `CONV_ALIGN_NEED(); root[2]=sx; root[3]=sy;` (esc57 rule). Func_63590 got the same change and lost its harness MATCH
  (0x63590 differs), so it was reverted and keeps its CVec2.
  loadscreen.cpp harness 36/44 before and after.
  Final link (build/finallink_p575b -> build/finallink_p576; other agents' commits in between): 17 functions improved,
  0 worse: FindState 0x1B4260 differs->identical; masked-equal from differs: 0x18810 0x18880 0x189C0 0x18AC0 0x22660
  0x22EF0 0x24800 0x268D0 0x2B030 0x2D270 0x2D300 0x2D5B0 0x2D9F0 0x2DAB0 0x1673E0; 0x243D0 masked-equal->identical.
  Totals identical 510->512, differs 2454->2438, masked-equal 1238->1252. Group B (finalclass) 179 fns.
  Not attempted (budget went to Part B): SetRaceResult 0x197750, Breaker* 0x17DCA0/0x17DC40/0x17DEB0.

PART B: literal -> const object
  New header include/core/rdataconst.h: extern const float g_k<hex> objects (names carry the address, so
  mvplink.resolve aliases them to the original .rdata; final link resolved: unresolved=0). Objects: 0x3A69C4 (0.1f),
  0x3A2928 (100), 0x3A69B4 (0.2), 0x3A7F34 (10), 0x3A7950 (20), 0x3A7964 (30), 0x3A2808 (500), 0x3A7ED8 (0.01),
  0x3A55F8 (0.75), 0x3A5600 (0.8). Only the first six of these are used so far (also 0x3A7ED8, 0x3A55F8, 0x3A5600).
  Each harness drv defines the ones its src uses (`extern const float g_k3A69C4 = 0.1f;`).
  LIT count (datacheck --all): 324 -> 294. No new WRONG/FLOAT flags (8 FLOAT, 6 WRONG, 8 WRONG? unchanged).
  TUs touched: ai_003 ai_004 ai_005 ai_014 ai_016 aituning audio/C_vt_003AD174 camera/C_vt_003A93D0 cg1/input/pad
  (reverted, see below) frontend/flow/flow_001 fx_001 gamemodes_002/005/007/012/013 hud/awards hud_007 hud_014
  race_003 (reverted) vehicle_004 world/environment. Harness MATCH counts unchanged in all (cmpprog: total 2606 = base).
  Kept literal: gamemodes_005 0x241E0 (m_timerB = 10.0f: object reference broke the harness match).
  Reverted after the final link (build/finallink_p576b): pad.cpp Init 0x1B5000, fx_001 FxBeginResult 0x17ABB0,
  race_003 ProgressPercent 0x167E10 went masked-equal -> differs with the object load, so they use literals again
  (the includes and drv definitions remain, unused). Other 7 functions improved in that link (mix with other agents' work).
  Harnesses that include src files directly: C_vt_003AB480.show.cpp and C_vt_003AB500.stubs.cpp (flow_001.cpp) needed the
  g_k3A2928 definition (coordinator caught the LNK1120); both rebuilt, counts unchanged.
  Remaining LIT (294) groups: build/agent_esc62/lit_groups.txt; helper build/agent_p576/cands.py lists source lines per
  function/object. audio_014/audio_015/vehicleaudio/radialblur/vehicle_001 have their include after the use sites (mid-file).

NEW RULES
  - A const-object reference can flip a harness match (gamemodes_005 0x241E0) or a final-link match (3 above) even when the
    harness is fine: check both.
  - Any harness that #includes a src .cpp must also define the g_k objects that file reads.

FILES CHANGED
  include/core/rdataconst.h (new)
  src/frontend/loadscreen.cpp
  src/ai/{ai_003,ai_004,ai_005,ai_014,ai_016,aituning}.cpp
  src/audio/C_vt_003AD174.cpp  src/camera/C_vt_003A93D0.cpp  src/cg1/input/pad.cpp  src/frontend/flow/flow_001.cpp
  src/fx/fx_001.cpp  src/gamemodes/{gamemodes_002,gamemodes_005,gamemodes_007,gamemodes_012,gamemodes_013}.cpp
  src/hud/{awards,hud_007,hud_014}.cpp  src/race/race_003.cpp  src/vehicle/vehicle_004.cpp  src/world/environment.cpp
  harness/ai/{ai_003,ai_004,ai_005,ai_014,ai_016,aituning}.drv.cpp  harness/audio/C_vt_003AD174.drv.cpp
  harness/camera/C_vt_003A93D0.drv.cpp  harness/cg1/input/pad.drv.cpp  harness/frontend/flow/flow_001.drv.cpp
  harness/frontend/widgets/{C_vt_003AB480.show,C_vt_003AB500.stubs}.cpp  harness/fx/fx_001.drv.cpp
  harness/gamemodes/{gamemodes_002,gamemodes_005,gamemodes_007,gamemodes_012,gamemodes_013}.drv.cpp
  harness/hud/{awards,hud_007,hud_014}.drv.cpp  harness/race/race_003.drv.cpp  harness/vehicle/vehicle_004.drv.cpp
  harness/world/environment.drv.cpp
  build/reports/p576_ebxlit.txt
  (src/camera/cameratuning.cpp was modified by another agent; not touched by me.)
