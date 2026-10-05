Batch p206_world report

va | size | status | attempts | note
0x00189A90 | 0x1ae | MATCH | 3 | EnvTintEU (src/world/environment.cpp). TU 7/13 (was 6/13).
0x001A0750 | 0x1e7 | NONMATCHING | 4 | CTrafficRoute::FindLink: same shape (walking pointer p--, separate points[idx] test) but register homes/spills differ (orig count=EBX, points=EBP, p=ESI, side=EDI, isLast in AL, push-ecx frame; mine sub esp,8, spills).
0x001A03F0 | 0x20f | NONMATCHING | 8 | CTrafficRoute::Place: body shape right (Min out of line, ClampF inlined into dead arg slots); register homes differ (orig laneCars=EBX, path=EBP, idx=EDI; mine idx=EBX, laneCars=EBP, path=EDI + a 0xFF constant in DL + laneCars spill). Place returns bool (mov al,1 on every exit); header decl changed void->bool.
0x001A28B0 | 0x267 | NONMATCHING | 2 | UpdateTrafficSections (named by me, __stdcall(world, a, b)); all branches present; frame 0x10 vs 0x14, racer pointer / section iterator homes differ; RefreshTimes (0x1A5790) is still compiled with the wrong convention which adds noise.
TU trafficmodels 26 matching before and after (26/48 now with the new function).

New matching rules
- Struct-field compares with the constant on the left in the asm (comiss xmm2(const),xmm1; jbe) = source `x < c` with the fall-through arm being the "true" arm (EnvTintEU). Read branch senses off jbe/jb pairs before choosing > vs <.
- BlendEnvSun-style (from=ECX,to=EAX) callers: the register pair read in the caller is (eax=to, ecx=from); the key table offset is a constant base added by the caller (EU keys = g_envSunKeys[3 + i]).
- Two adjacent function-local statics each with its own guard bit (flags dword, value dwords) = `static float a = Id(33.0f); static float b = Id(-35.0f);` with a trivial static inline Id(); a plain constant initialiser would be static data (EnvTintEU MATCH).
- A header-inline helper (Min 0x114E0) that the game calls out of line while a sibling inline (ClampF) is expanded: do NOT use inline_depth(0) (it also blocks ClampF, and hand-asm clamp puts locals in new slots); with no pragma the TU already out-lines Min and expands ClampF into the dead argument slots as the game does (Place 0x1A03F0). The inlsweep showed no change.
- ClampF expanded in the game stores lo/hi into the already-dead stack-argument slots of the function (path/param slots), so a clamp in a __stdcall-like function with stack args shows no frame growth.

Split corrections
- none.

Merge items (header owners)
- include/traffic/trafficcar.h: CTrafficRoute::Place declaration changed from `void` to `bool` (every exit returns al=1). Stand-ins updated: harness/traffic/traffic_004.drv.cpp (return true), harness/world/trafficmodels.route.cpp (Place stand-in removed, now defined in src/world/trafficmodels.cpp).
- harness/world/trafficmodels.drv.cpp extended (FindLink call from TryLink 0x1A8EB8, UpdateTrafficSections call, g_racers/g_numLocalRacers/g_find* definitions). harness/world/environment.drv.cpp: removed the EnvTintEU stand-in (now in src). New stand-in files: harness/world/trafficmodels.ftol2.nogl.cpp (_ftol2 for FindLink), harness/world/trafficmodels.span.cpp (0x1A3470 StepLaneSpan).
- src/world/trafficmodels.cpp defines local view types CLanePoint (0x12 bytes, CDistanceTable::m_08 entries), CTrafficSection(s), CLaneSpan, CTrafficWorldView and extern char g_racers[] / int g_numLocalRacers. CTrafficWorld (world/trafficnet.h) fields at 0x363A7, 0x363A9, 0x363AD, 0x363B7, 0x363B8, 0x363BB (see CTrafficWorldView) could be merged into it; CTrafficData (trafficnet.h) lacks +0xA4 (section array), +0xA8 (int count).
- UpdateTrafficSections has no header declaration (caller CB3World::Prepare 0x1AA5C1 is in another TU); the type CTrafficWorldView is src-local.

Proposed symbols.csv rows
0x001A28B0,UpdateTrafficSections,func,__stdcall ret 0xC,nonmatching,world/trafficmodels,placeholder name; per frame: flush/step all nodes or refresh the sections around each local racer (caller CB3World::Prepare)
0x001A3470,StepLaneSpan,func,eax=span ret 0x10,likely,world/trafficmodels,placeholder name; not decompiled; marks edge bits for a lane span (reads g_edgeBits 0x498D80)
0x00754810,g_envEuDirZ,data,,likely,world/environment,function-local static float -35 inside EnvTintEU (guard bit 2 at 0x754818)
0x00754814,g_envEuDirX,data,,likely,world/environment,function-local static float 33 inside EnvTintEU (guard bit 1 at 0x754818)
0x00754818,g_envEuStaticFlags,data,,likely,world/environment,guard flags of the two EnvTintEU statics

(0x754810/14/18 were labelled g_sparkFlags+... in the ctxpack; src/world/world_002.cpp's g_sparkFlags is 0x7547E0 char[3], so these are separate.)

Context pack issues
- ctxpack labelled 0x754810-0x754818 "g_sparkFlags+0x30.." (wrong: statics of EnvTintEU).
- Pack said "no stand-in" for Min but the TU needs none (Min is out-lined by itself); said "Place: void" in the declaration, it actually returns bool.
- Pack's FindLink "callers" showed only 4 of the 5 pushes (truncated); the 5th (keep) comes from bit 2 of m_flags.
- variants.py breaks (FileNotFoundError on removing its temp file / "symbol not found") when the replaced block is followed by a struct before the next // FUNCTION: marker; blocks must include everything up to that marker. First run also sometimes crashes: rerun.
- tryfn prints a function's diff BEFORE its status line (the status line closes the block above it); easy to misread.
- For 0x1A28B0 the pack lacked the world-object field layout; it is reconstructed in CTrafficWorldView.
