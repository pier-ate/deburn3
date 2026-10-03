esc10: calling-convention cluster (Opus escalation). Matched 4 / attempted 13 / assigned ~12 named + cluster of 79.

== Result table (va | size | status | attempts | note)
0x0018E2A0 | 0x4f  | MATCH        | 2 | IsRacerIdFree: id=EBX direct once the CVec4 Slot5() calls left HarnessEntry (vehiclemodel driver: Slot5Calls helper)
0x00101080  | -     | MATCH        | 1 | RemoveEntry: ring=EBX direct once HarnessEntry lost its CVec4 temporaries (C_vt_003AC6E8 driver: AlignedCalls helper)
0x00100B00  | 0xa9  | MATCH        | 1 | SSampleRing::Add: matched as a side effect of the same driver change
0x001633F0  | 0x4d  | MATCH        | 3 | KeyUpdate: re-homed arg (push ebx; mov ebx,[esp+0xc]) + push ecx pad: CallKeyUpdate helper with escaping CVec4 local + ALIGN_PROVIDER, ALIGN_NEED in the Score (0x173790) stand-in
0x0018E050 | -     | MATCH (kept) | 1 | CRacer::Retire: the reverse case; lost its match when HarnessEntry became unaligned, regained by calling it from the aligned helper
0x000FA4E0  | 0x10d | NONMATCHING  | 5 | SetupMeter: convention now right (d=EBX, ret 0xC); left: XMM constant load order + c/d/b store interleave (98 store-order permutations tried, all 12 lines)
0x000FA5F0  | 0x185 | NONMATCHING  | 1 | DrawFeMeter: aligned entry kept via ALIGN_TAKE; XMM numbering left (not a convention issue)
0x00100F00  | 0x172 | NONMATCHING  | 1 | FindAndPrune: ring=EBX direct now; left: block layout of the not-found return / loop
0x00103660  | 0x1fc | NONMATCHING  | 2 | CPoseMatrix::Unpack: out1=EBX direct, ret 8 now; left: bounds vector maths order (5 variants, no change)
0x00102730  | 0x8c  | NONMATCHING  | 2 | AllPeersReady: p on the stack now (called from the aligned helper); left: body allocation (EBP vs EBX, numPlayers load first)
0x000F9320  | 0xf0  | NONMATCHING  | 3 | SetupVehicleIcon: id=EBX direct, ret 0x14 now (~50 diff lines -> 7); left: pos.x / draw store scheduling (draw moved before colour = best of 6 variants)
0x00100BB0  | 0x120 | NONMATCHING  | 0 | ESI/EDI swap (K2), not alignment; not worked
0x00159060  | 0x1ca | NONMATCHING  | 1 | not alignment: tried an aligned caller helper, no change (reverted); body issue (EBX zero register)
0x000365D0  | 0x1e6 | NONMATCHING  | 1 | not alignment: aligned helper changes nothing (reverted); note in src is stale (this on the stack in the game, big=AL)
0x00121C00  | -     | NONMATCHING  | 1 | MakeBasis return slot EBX: unaligned helper still re-homes it (CMatrix temp is itself aligned?); reverted; open
0x000722C0  | 0x187 | not-attempted| 0 | screens_002: canRestart AL->BL copy vs direct EBX: the R3 "copy" form, not the alignment one; follow-up
0x000E8B70  | 0x4e  | not-attempted| 0 | stand-in 0xE8A70 this=EBX: K3, follow-up (try the R7d recipe on the stand-in's caller context)
0x000FF160, 0x102610, 0x000FFDD0 | - | not-attempted | 0 | scheduling / EBP allocation, not convention

TU counts after (progress.py per TU, no DRIFT lines): net/C_vt_003AC6E8 25->27/35, vehicle/vehiclemodel 12->13/15,
camera/cameratuning 6->7/9, net/net_001 0/2, frontend/render/render_007 2/5, traffic/C_vt_003B1188 10/14 (reverted),
render/render_007 7/13 (reverted), camera/camera_007 0/1 (reverted). No match lost. No shared header changed.

== Triage of `nmclusters.py --show convention` (79 notes; script build/agent_esc10/triage.py, full lines in build/agent_esc10/triage.txt)
K1 callee-saved param vs stack: 14   (the R7d kind when drvAlign=A; the drvAlign=n ones were body/inlining causes)
K2 callee-saved home rotation (ESI/EDI/EBX swapped): 10
K3 follows a callee/stand-in convention: 21
K4 scratch register choice (EAX/ECX/EDX): 9
K5 other / misfiled (scheduling, allocation): 25
drvAlign = A when HarnessEntry holds CVec2/CVec4/__m128/ALIGN_PROVIDER (crude grep; aligned contexts can also come from helpers)
va|tu|kind|drvAlign
0x00179c90|ai/ai_018|K1 callee-saved param vs stack|drvAlign=n
0x00159060|camera/camera_007|K1 callee-saved param vs stack|drvAlign=n
0x001ce3b0|cg1/audio/audiostream|K1 callee-saved param vs stack|drvAlign=n
0x001b2c60|cg1/string/unicode|K1 callee-saved param vs stack|drvAlign=n
0x000f9320|frontend/render/render_007|K1 callee-saved param vs stack|drvAlign=A
0x000c3260|frontend/widgets/C_vt_003AB4B8|K1 callee-saved param vs stack|drvAlign=n
0x00019a10|game/game_009|K1 callee-saved param vs stack|drvAlign=n
0x0004fa10|hud/hud_002|K1 callee-saved param vs stack|drvAlign=n
0x00101080|net/C_vt_003AC6E8|K1 callee-saved param vs stack|drvAlign=A
0x00103660|net/C_vt_003AC6E8|K1 callee-saved param vs stack|drvAlign=A
0x000fa4e0|net/net_001|K1 callee-saved param vs stack|drvAlign=A
0x000365d0|render/render_007|K1 callee-saved param vs stack|drvAlign=A
0x0018e2a0|vehicle/vehiclemodel|K1 callee-saved param vs stack|drvAlign=n
0x0019d100|world/worldstream|K1 callee-saved param vs stack|drvAlign=A
0x00174fe0|ai/ai_016|K2 callee-saved home rotation|drvAlign=A
0x00158080|assets/assets_011|K2 callee-saved home rotation|drvAlign=n
0x001c8e20|cg1/movie/movie_004|K2 callee-saved home rotation|drvAlign=n
0x000f2140|frontend/render/render_001|K2 callee-saved home rotation|drvAlign=A
0x00085700|frontend/screens/screens_024|K2 callee-saved home rotation|drvAlign=n
0x000278b0|gamemodes/gamemodes_007|K2 callee-saved home rotation|drvAlign=n
0x0004e1b0|hud/hudsigns|K2 callee-saved home rotation|drvAlign=n
0x00102730|net/C_vt_003AC6E8|K2 callee-saved home rotation|drvAlign=A
0x00100bb0|net/C_vt_003AC6E8|K2 callee-saved home rotation|drvAlign=A
0x0003a740|render/render_009|K2 callee-saved home rotation|drvAlign=n
0x00156d50|assets/assets_004|K3 callee/stand-in conv|drvAlign=n
0x00152290|audio/audio_018|K3 callee/stand-in conv|drvAlign=n
0x001c9200|cg1/movie/moviectl|K3 callee/stand-in conv|drvAlign=n
0x001c8da0|cg1/movie/movie_003|K3 callee/stand-in conv|drvAlign=n
0x0006dd70|frontend/flow/flow_019|K3 callee/stand-in conv|drvAlign=n
0x000e6c40|frontend/widgets/C_vt_003AB500|K3 callee/stand-in conv|drvAlign=n
0x000e5b10|frontend/widgets/C_vt_003AB500|K3 callee/stand-in conv|drvAlign=n
0x000b8690|frontend/widgets/widgets_002|K3 callee/stand-in conv|drvAlign=n
0x000e2880|frontend/widgets/widgets_006|K3 callee/stand-in conv|drvAlign=A
0x000e2a60|frontend/widgets/widgets_006|K3 callee/stand-in conv|drvAlign=A
0x00023cf0|gamemodes/gamemodes_003|K3 callee/stand-in conv|drvAlign=n
0x0004e100|hud/hudsigns|K3 callee/stand-in conv|drvAlign=n
0x000503e0|hud/hud_004|K3 callee/stand-in conv|drvAlign=n
0x000fac70|net/net_002|K3 callee/stand-in conv|drvAlign=A
0x0004d8b0|render/C_vt_003AB368|K3 callee/stand-in conv|drvAlign=n
0x0004d940|render/C_vt_003AB368|K3 callee/stand-in conv|drvAlign=n
0x0002d510|track/gamedata|K3 callee/stand-in conv|drvAlign=n
0x0018bf70|vehicle/vehicle_009|K3 callee/stand-in conv|drvAlign=n
0x001a3970|world/trafficmodels|K3 callee/stand-in conv|drvAlign=n
0x0019d360|world/worldstream|K3 callee/stand-in conv|drvAlign=A
0x0019c3b0|world/world_008|K3 callee/stand-in conv|drvAlign=n
0x001af280|cg1/math/geometry|K4 scratch reg choice|drvAlign=A
0x001b2ef0|cg1/string/string_001|K4 scratch reg choice|drvAlign=n
0x001b5a80|cg1/timer/timer_001|K4 scratch reg choice|drvAlign=n
0x00011030|core/loadqueue|K4 scratch reg choice|drvAlign=n
0x00097e30|frontend/online/C_vt_003ABE04|K4 scratch reg choice|drvAlign=n
0x000a3420|frontend/online/C_vt_003ABF34|K4 scratch reg choice|drvAlign=n
0x00017ec0|game/game_004|K4 scratch reg choice|drvAlign=n
0x0004ed40|hud/C_vt_003AB32C|K4 scratch reg choice|drvAlign=n
0x00035c00|render/render_007|K4 scratch reg choice|drvAlign=A
0x00179fd0|ai/ai_018|K5 other|drvAlign=n
0x00152330|audio/audio_018|K5 other|drvAlign=n
0x00137d90|audio/vehicleaudio|K5 other|drvAlign=n
0x00136c50|audio/vehicleaudio|K5 other|drvAlign=n
0x00159330|camera/camera_009|K5 other|drvAlign=n
0x001ce050|cg1/audio/audiostream|K5 other|drvAlign=n
0x001b3ca0|cg1/fs/filedevice|K5 other|drvAlign=n
0x001b3cd0|cg1/fs/filedevice|K5 other|drvAlign=n
0x001c92c0|cg1/movie/moviectl|K5 other|drvAlign=n
0x001b8960|cg1/online/online_002|K5 other|drvAlign=n
0x001bf0b0|cg1/online/online_010|K5 other|drvAlign=n
0x001c6660|cg1/render2d/render2d_006|K5 other|drvAlign=A
0x00094f90|frontend/online/C_vt_003ABF94|K5 other|drvAlign=n
0x000f9240|frontend/render/render_007|K5 other|drvAlign=A
0x00084dd0|frontend/screens/C_vt_003ABED4|K5 other|drvAlign=n
0x000739f0|frontend/screens/C_vt_003AC0A4|K5 other|drvAlign=A
0x000776d0|frontend/screens/headdu|K5 other|drvAlign=n
0x00050f60|hud/C_vt_003AB374|K5 other|drvAlign=n
0x00053d20|hud/hud_010|K5 other|drvAlign=n
0x00059850|hud/hud_014|K5 other|drvAlign=n
0x000fd400|net/netsession|K5 other|drvAlign=n
0x00164830|race/race_001|K5 other|drvAlign=A
0x0019cd10|world/worldstream|K5 other|drvAlign=A
0x0019c250|world/world_008|K5 other|drvAlign=n
0x0019e430|world/world_013|K5 other|drvAlign=n

== New rule (written to docs/research/ltcg-conventions.md "R7d" and one line in docs/RULES.md)
R7d: whether a callee-saved (EBX) parameter arrives directly or is re-homed on the stack (`push ebx; mov ebx,[esp+N]`,
ret grows by 4) follows the alignment context of the harness function that calls it, with the src body unchanged.
Read the form off the original callee's prologue (not its caller: the game's callers of the direct-EBX callees are
aligned too). Direct EBX -> call it from a driver function with no CVec2/CVec4 locals or temporaries and no
ALIGN_PROVIDER (globals for vector args, CVec4 calls in their own noinline helper, ALIGN_TAKE for a callback that
needs an aligned entry). Re-homed -> call it from a noinline helper holding an escaping CVec4 local (+ALIGN_PROVIDER,
ALIGN_NEED in 8-aligned callees' stand-ins if it pads). Both can coexist in one driver. Evidence: 0x18E2A0, 0x101080,
0x100B00, 0x1633F0, 0x18E050 (matches); 0xFA4E0, 0xF9320, 0x100F00, 0x103660, 0x102730 (convention fixed).
Open: the exact condition (0x121C00 MakeBasis stays re-homed even from an unaligned helper; 0xFA4E0 must be aligned for
R7c yet takes EBX directly in the game).

== Split corrections
none new (p28_net's 0x103660 extent 0x1FC confirmed by the harness window).

== Merge items for header owners
none (no shared header touched). Driver changes: harness/net/net_001.drv.cpp (globals instead of CVec2 locals,
ALIGN_TAKE(&DrawFeMeter)), harness/net/C_vt_003AC6E8.drv.cpp (AlignedCalls helper: AbsVec/AngleBetween/ClampedDot/
SetVelocity/AllPeersReady), harness/vehicle/vehiclemodel.drv.cpp (Slot5Calls helper incl. Retire),
harness/camera/cameratuning.drv.cpp (CallKeyUpdate helper, ALIGN_NEED in Score), harness/frontend/render/render_007.drv.cpp
(g_iconArgs globals, ALIGN_TAKE(&DrawFeIconSprite)). src: net_001 SetupMeter declares `size` before the byte stores;
frontend/render_007 SetupVehicleIcon stores draw before colour; annotations updated for the 4 matches and 4 improved.

== Follow-ups (not mine to edit / out of budget)
- gamemodes 0x278B0 (K2), 0x23CF0 (K3): another agent owns src/gamemodes.
- Apply R7d to the remaining drvAlign=A entries: 0x19D100 worldstream, 0xF2140 render_001, 0x174FE0 ai_016, 0xE2880/0xE2A60 widgets_006,
  0xFAC70 net_002, 0x19D360 worldstream, 0x35C00 render_007, 0x1AF280 geometry (check the callee prologue form first).
- 0x75DB0 screens_008 (messageId stack vs EBX), 0x1B58E0 timer (minFrames EBX vs stack): R7d candidates not tried.
- tools: alignscan.py --hint could print the R7d form (direct EBX / re-homed) of the callee; tryfn.py prints other functions'
  diffs (used build/agent_esc10/blk.sh to cut one block); variants.py crashes when a _variant_ file is removed by a
  concurrent run (os.remove FileNotFoundError at line 51).

== Proposed config/symbols.csv rows
(none new; p28_net already proposed rows for these addresses)
