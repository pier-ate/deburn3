esc9 - inlining cluster (Opus escalation). ~110 tool calls.

RESULT: 2 new harness MATCHes (0x158920, 0xF3000), 5 of the cluster now reproduce the game's inline/call split
(+ residual non-inlining diffs), mechanism found and tooled. progress.py before/after (build/esc9_before.json,
build/esc9_after.json): +2 (camera_004 0x158920, fe3d 0xF3000), no match lost by this work. Other diffs in the
after-run come from concurrent agents (screens_027 -> C_vt_003AC0C8 move, C_vt_003AB4C0 0xCAD90 gone from results,
vehiclemodel 0x18E2A0 newly matching, cameratuning 0x1633F0 DRIFT = annotation change). I did not touch those files.

== MECHANISM (new rule) ==
VC7.1 LTCG inliner has a GLOBAL (program-wide) budget. Inline call sites are ranked (inside loops first, then by
callee size) and expanded until the budget runs out. The game program runs out, so mid-size header inlines are
expanded at high-priority sites and called out of line (COMDAT copy) at the rest; a per-TU harness never runs out
and expands everything.
Evidence: c2.dll switches -inlT# -inlS# -inlcrmax# -inlld# -inlnold# -inlocsa1..4# etc. (near the string
"Inlining %s (%d instrs) into"), reachable with link /d2:-inlT<n>. On 0x2C140: T<=44 no TransformPoint expanded,
T47-65 only the 4 loop sites (the game's split), T68 five, T>=71 all eight (= default). Same 5/8 split at default T
when an extra file adds 1500 functions each with a loop call site (300 is not enough) -> budget is program-wide.
Pinning the callee address / adding non-loop callers changes nothing.
Recipe: `// HARNESS-LINK: /d2:-inlT<n>` in the driver (tools/harness.py now reads it from any case file; env
HARNESS_LINKFLAGS for experiments). Choose n with `python tools/inlsweep.py 0x<va>` (new tool): highest n that
out-lines the game's calls without losing a TU match. src stays natural; the final link needs no flag.
Kind (a) (expanded across TUs): /Ob1 only expands `inline` functions, so a helper expanded in one TU and called
from others was a header inline cut by the budget elsewhere. Harness form: `inline` copy + address pin in a harness
file (camera_004.tables.cpp), not #include of the plain definition.

== TOOLING ==
- tools/harness.py: link_flags(): `// HARNESS-LINK: <flags>` lines + $HARNESS_LINKFLAGS passed to link
  (link_dll(..., extra=())). permuter.py calls link_dll directly and does NOT pick up HARNESS-LINK yet (follow-up).
- tools/inlsweep.py: per-T TU status for one function.
- Drivers given a budget: render/render_007 (T60), audio/audio_015 (T70), audio/vehicleaudioai (T60),
  track/track_001 (T55), frontend/render/fe3d (T60). Each keeps its previous match set (checked per T).

== TABLE (worked functions) ==
va | size | status | attempts | note
0x158920 | 0x140 | MATCH | 3 | harness inline copies of FindTrackIndex/GetTrackRegion (+pin); src fixes: unlockables test name[6] (game cmp [esp+0x12]); E/A arms `if (==) break; continue;`
0x0F3000 | 0xE1 | MATCH | 4 | budget T60 out-lines Rotation/TransformPoint; `CMatrix m; m = Rotation()`, `CVec4 r; r = TransformPoint(); return r;`; __stdcall (slot=EDI, lon=XMM0, lat stacked, ret 4); include/frontend/fe3d.h decl updated
0x02C140 | 0x500 | NONMATCHING | 2 | budget T55 reproduces call-outside/inline-in-loop exactly; left: frame 0x114 vs 0xE4, colour store order
0x135DC0 | | NONMATCHING | 2 | T60 out-lines StopIdle; left: ClampF operand scheduling
0x14C880 | | NONMATCHING | 3 | T70 out-lines CQuat::ToMatrix; `t = q.ToMatrix()` reads via EAX like the game; left: row-copy scheduling, a voice reg
0x035A80 | | NONMATCHING | 4 | T60 out-lines Normalise and puts this on the stack (both former blockers); `CVec4 d; d = dir;` gives movaps; left: max/limit slot swap, d.y reload
0x152400 | | NONMATCHING | sweep | 218->210 diff lines at T<=55; not resolved
0x1A9600 | | NONMATCHING | sweep | no change T45-90 (Dot small = high priority); try lower T or another cause
0x0C2ED0 | | NONMATCHING | sweep | no change T45-90
0x0A2640 (+A2AE0,A2C20,A16E0) | | NONMATCHING | sweep | CVec4::operator= partial inlining; T65 cuts TU diff 604->534 with no loss, T<=60 loses 0xA19B0,0xA1450,0xA1870: needs a joint fix, not applied

== TRIAGE OF THE WHOLE CLUSTER (67 notes; kind a = cross-TU expansion, b = game calls out of line / budget, c = keyword only, real cause elsewhere) ==
va | file | kind | status | note
0x0016a360 | src/ai/ai_003.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x0016a3e0 | src/ai/ai_003.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x0016fb50 | src/ai/ai_014.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x00014fb0 | src/app/feloadtask.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x0001a000 | src/app/worldtime.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x00157680 | src/assets/assets_008.cpp | a? | not-attempted | inlined FindVehicleIndex is unrolled x5 here; the game keeps a pointer loop: helper shape, not budget
0x00157b40 | src/assets/assets_010.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x00157ce0 | src/assets/assets_011.cpp | a | not-attempted | inlines GetEventTrack (other TU): give the harness an inline copy (recipe a)
0x001509f0 | src/audio/audio_015.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x0014c880 | src/audio/audio_015.cpp | b | NONMATCHING | budget T70 out-lines CQuat::ToMatrix; row-copy scheduling left
0x00152400 | src/audio/audio_018.cpp | b | NONMATCHING | sweep: diff 218->210 at T<=55, ctor still not out-lined in a way that matches; try lower T / check ctor size
0x00152b50 | src/audio/audio_019.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x00135740 | src/audio/C_vt_003AD174.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x0013fa60 | src/audio/C_vt_003AD188.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x00135f40 | src/audio/vehicleaudio.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x00135dc0 | src/audio/vehicleaudioai.cpp | b | NONMATCHING | budget T60 out-lines StopIdle; ClampF scheduling left
0x00163d60 | src/camera/cameratuning.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x00158920 | src/camera/camera_004.cpp | a | MATCH | header inline FindTrackIndex/GetTrackRegion: harness inline copies + name[6] + switch arms
0x0015b100 | src/camera/C_vt_003A93D0.cpp | b? | not-attempted | GetQuat out of line? try inlsweep
0x001c9de0 | src/cg1/audio/audioengine.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x001ce9f0 | src/cg1/audio/audiostream.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x001b0ea0 | src/cg1/math/math_001.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x001bc310 | src/cg1/online/C_vt_003AC6F8.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x001c8a60 | src/cg1/render2d/movieplayer.cpp | c | not-attempted | ToMatrix already out of line (esc1); this/matrix register swap
0x001c0790 | src/cg1/render2d/render2d_004.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x001b58e0 | src/cg1/timer/timer.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x000a1560 | src/frontend/online/C_vt_003ABF34.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x000a2ae0 | src/frontend/online/C_vt_003ABF34.cpp | b | NONMATCHING | same operator= budget case as 0xA2640
0x000a2640 | src/frontend/online/C_vt_003ABF34.cpp | b | NONMATCHING | operator= partially inlined: T65 cuts diff 604->534 with no loss; T<=60 loses 3 TU matches
0x000a16e0 | src/frontend/online/C_vt_003ABF34.cpp | b | NONMATCHING | same operator= budget case as 0xA2640
0x000a2c20 | src/frontend/online/C_vt_003ABF34.cpp | b | NONMATCHING | same operator= budget case as 0xA2640
0x000a8ea0 | src/frontend/online/online_004.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x000f3000 | src/frontend/render/fe3d.cpp | b | MATCH | budget T60 + __stdcall + assigned results
0x000848a0 | src/frontend/screens/C_vt_003ABED4.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x0008b180 | src/frontend/screens/C_vt_003ABF04.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x00070b40 | src/frontend/screens/screens_001.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x000c2ed0 | src/frontend/widgets/C_vt_003AB4B8.cpp | b | NONMATCHING | sweep 45..90: no change; Free out-of-line needs lower T or is a different function
0x000d76d0 | src/frontend/widgets/C_vt_003AB4D0.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x000d84d0 | src/frontend/widgets/C_vt_003AB4D0.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x000c3620 | src/frontend/widgets/C_vt_003AB518.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x000eefd0 | src/frontend/widgets/C_vt_003AB528.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x000ee490 | src/frontend/widgets/C_vt_003AB548.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x000bf860 | src/frontend/widgets/C_vt_003AB578.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x000ed090 | src/frontend/widgets/widgets_007.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x0017df50 | src/fx/C_vt_003B122C.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x00022520 | src/gamemodes/C_vt_003AADEC.cpp | b? | follow-up (gamemodes, other agent) | Notify inlined in one arm only: budget candidate
0x000273f0 | src/gamemodes/gamemodes_007.cpp | c | follow-up (other agent) | keyword match only; cause is registers/scheduling/layout
0x00028310 | src/gamemodes/gamemodes_009.cpp | c | follow-up (other agent) | keyword match only; cause is registers/scheduling/layout
0x000287f0 | src/gamemodes/gamemodes_011.cpp | c | follow-up (other agent) | keyword match only; cause is registers/scheduling/layout
0x00029080 | src/gamemodes/gamemodes_013.cpp | c | follow-up (other agent) | keyword match only; cause is registers/scheduling/layout
0x00029d30 | src/gamemodes/gamemodes_013.cpp | c | follow-up (other agent) | keyword match only; cause is registers/scheduling/layout
0x0002aea0 | src/gamemodes/gamemodes_013.cpp | c | follow-up (other agent) | keyword match only; cause is registers/scheduling/layout
0x0004e3b0 | src/hud/C_vt_003AB32C.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x00051230 | src/hud/hud_006.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x00052620 | src/hud/hud_008.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x00100f00 | src/net/C_vt_003AC6E8.cpp | c | follow-up (other agent) | keyword match only; cause is registers/scheduling/layout
0x000ffdd0 | src/net/C_vt_003AC6E8.cpp | c | follow-up (net, other agent) | scheduling only
0x000fdb40 | src/net/net_013.cpp | c | follow-up (other agent) | keyword match only; cause is registers/scheduling/layout
0x000fe170 | src/net/net_013.cpp | c | follow-up (other agent) | keyword match only; cause is registers/scheduling/layout
0x00166c90 | src/race/race_001.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x00035a80 | src/render/render_007.cpp | b | NONMATCHING | budget T60 out-lines Normalise, this on stack; slots left
0x0003b430 | src/render/skids.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x0002c140 | src/track/track_001.cpp | b | NONMATCHING | budget T55 reproduces call-outside/inline-in-loop; frame size left
0x00121c00 | src/traffic/C_vt_003B1188.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x00125cf0 | src/traffic/C_vt_003B1188.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout
0x001a9600 | src/traffic/traffic_005.cpp | b | NONMATCHING | sweep 45..90: Dot stays inlined (small callee = high priority); needs T<45 or another cause
0x0010bcc0 | src/vehicle/vehicle_004.cpp | c | not-attempted | keyword match only; cause is registers/scheduling/layout

== SPLIT CORRECTIONS ==
- 0x1585A0-0x1586F0 (tu 430, src/camera/camera_001.cpp) looks like a run of COMDAT copies of track-table header
  inlines (IsBonusEvent ... GetTrackRegion) placed at the head of the next module, not a TU (FindTrackIndex and
  GetTrackRegion are provably header inlines: expanded in 0x158920, called elsewhere). Unverified for the others.

== MERGE ITEMS (header owners) ==
- include/camera/tracktables.h: FindTrackIndex/GetTrackRegion should become header `inline` definitions (bodies
  from camera_001.cpp) with HEADER_INLINE markers in camera_001.cpp; then camera_004.tables.cpp can drop its
  copies. Not done here: every caller harness (camera_002, profile_001/002, audio_020, C_vt_003AB568) would see the
  body and must be re-checked (budget: they need HARNESS-LINK or stand-ins).
- include/frontend/fe3d.h: GlobeDirection is now __stdcall (done).
- tools/permuter.py: pass harness.link_flags(cases) to link_dll so permuted TUs keep their budget.

== FOLLOW-UPS (other agents' areas, not touched) ==
- 0x22520 src/gamemodes/C_vt_003AADEC.cpp: Notify inlined in one arm only -> run tools/inlsweep.py.
- 0x0FFDD0 src/net: scheduling, not inlining.
- Kind (b) candidates for a cheap batch: 0x15B100 (GetQuat), 0x1A9600 (sweep lower T), 0xC2ED0, 0x152400, the
  four C_vt_003ABF34 operator= functions (needs a T that keeps 0xA19B0/0xA1450/0xA1870).
- Kind (a): 0x157CE0 (inline copy of GetEventTrack in the harness), 0x157680.

== symbols.csv rows ==
(none new: 0x158640, 0x1586A0, 0xF3000 already present; 0xF3000's convention column is right, status can
become matched: 0x000F3000,GlobeDirection,func,__stdcall slot=edi lon=xmm0 lat stack ret 4,matched,src/frontend/render/fe3d.cpp,)
