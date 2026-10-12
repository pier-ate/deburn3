p544_veh report

va | size | status | attempts | note
0x0011D460 | 0x188a | NONMATCHING | 4 compile-and-compare (score 2973 -> 2804 -> 2763) | complete compiling body (the former B3_MVP draft, now built in the harness too; stand-in removed). Frame 0x344 vs game 0x2f4; game uses CVec4 SIMD ops throughout, ours scalar lanes in probe/wheel loops; Dot at 0x11E1E9 (HEVYCAR block) is out of line in the game.

Changes
- src/vehicle/playercarrumble.cpp: Func_11D460 moved out of #ifdef B3_MVP (helpers MvpScale/MvpAddTo/MvpAbs/kMvpSlipNorm now unconditional; #ifdef B3_MVP reopened before Func_11BE50). MvpScale/MvpAddTo now SIMD. Local macro MvpDot3 -> .Dot() around the function only (#undef after). Added extern g_modeA/g_modeB near g_fe_5A3759 (also declared inside the MVP block; same type).
- harness/vehicle/playercarrumble.standins.cpp: removed the Func_11D460 stand-in (now real). Callers in the TU (line ~1866) call the real body; TU still 24/58 matched, no regression.
- harness/vehicle/playercarrumble.drv.cpp: defined g_modeA/g_modeB (0x74 bytes each).

New matching rules: none proven.
Split corrections: none. NOTE the function is not contiguous in xbedis linear output: 0x11D460 ret at 0x11DB52, body continues 0x11DB55..0x11ECEA; xbedis stops at 0x11E455 for a 1291-instruction request (834 lines), start again at 0x11E455 to see the tail (TorqueAt calls at 0x11E53C, 0x11E63A).
Merge items: none (no shared header changes).
symbols.csv rows: none.
Context pack gaps: the disassembly snippet in the pack is cut at 40 lines (no tail); harness.py --only does not filter the --show output (all targets printed; locate the function's block by the status line); missing declarations for g_modeA/g_modeB in this TU outside B3_MVP.

Next steps for a match: rewrite probe/wheel loops with CVec4 operator* / Vec4 helpers like the game (mulps by splat), keep side/mph spilled, find which Dot calls are inlined vs the single 0x13C60 call, then permuter.
