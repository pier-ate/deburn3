Batch p495_mix report

va | size | status | attempts | note
0x001A6B40 | 0x6c9 | NONMATCHING (harness-visible, replaces the MVP draft) | 4 | CTrafficDriver::Update. Real source in src/traffic/traffic_003.cpp; Mvp_TrafficDriverUpdate_1A6B40 deleted, the MVP forwarder in src/world/trafficmodels.cpp deleted (the MVP link now calls the real Update). Layout, both racer loops, the near lists, the inlined Remove (removal path as else-arm last), brake/blink/horn timers follow the game. Differs: the driver arrives in EDI directly (no push edi/mov edi,eax) where the game takes it in EAX and copies it, so every following line is offset by that; not understood (a driver loop with a live index in the harness did not change the callee's choice). Timers now use local copies (game loads the timer once).
0x00065BF0 | 0x6fc | NONMATCHING (harness-visible) | 3 | FlowStepC. Real source in src/frontend/flow/flow_003.cpp (driver stand-in removed). Prologue, stdcall stack arg, jump table, every case and call agree. Differs in registers: NextList6 result kept in EDI (game ESI); the case-0 setup flag on the stack (game BL); FindCarOfClass stand-in gets req=EDI/cls=ECX (game req=EBX, cls=EDI). Same causes as FlowStepB case 0.

TU counts (python tools/progress.py <tu>): traffic_003 3/6 -> 3/7 (Update added, NONMATCHING), flow_003 2/6 -> 2/7 (FlowStepC added), trafficmodels 29/65 before and after. No regression.

New findings / rules
- A global passed by value into an inlined helper is loaded before the helper's calls (g_feMovieFadeA hoisted above Func_154A0/StopMovie); reading it inside the helper puts the load where the game has it (FlowBBegin() has no parameter now; also changes FlowStepB).
- NextList2/3/4/6 stand-ins: req=ESI/cur=EDI needs req used more often than cur after the opaque calls (3 vs 2). Fixed in harness/frontend/flow/flow_003.stepb.cpp (macro NEXTLIST_BODY); NextList4 added.
- Update's tail (state==0 removal) is Remove() with CTrafficWorld::FreeRoute expanded (ResetRouteFields = CTrafficCar::Reset body), laid out last: `if (route->mode) { ... if (nearAny) {...} else {...} } else { removal }`.
- `m_hornStep % 2 == 0` on an unsigned char gives the game's and eax,0x80000001 / dec / or / inc sequence.
- Open question for Update: this=EAX copied to EDI. Hypothesis (unproven): the original's sole caller (0x1A2610) keeps its loop counter in EDI. The harness caller was changed to a loop (HarnessEntryUpdate(drivers, n, racers, count)) but the callee still arrived in EDI.

Split corrections: none. (0x65BF0 is 0x6fc bytes, ends at 0x662EC where the jump table starts; the batch said 0x720.)

Merge items
- include/traffic/trafficcar.h: added `void Drive();   // 0x1A7910 (this=EDI)` to CTrafficDriver (member form of the MVP draft Mvp_TrafficDrive_1A7910; defined under B3_MVP in traffic_003.cpp; harness stand-in in traffic_003.callees.cpp).
- Func_1E180 is declared locally in flow_003.cpp (`int __stdcall Func_1E180(int unused)`, defined in profile_001.cpp); a header declaration would be welcome.

Files changed
- src/traffic/traffic_003.cpp (Update + ResetRouteFields; draft deleted; Drive member under B3_MVP; g_frameTime / g_trafficHornTimes externs moved above)
- src/world/trafficmodels.cpp (removed the MVP forwarder for Update)
- include/traffic/trafficcar.h (Drive declaration)
- harness/traffic/traffic_003.drv.cpp (HarnessEntryUpdate)
- harness/traffic/traffic_003.callees.cpp (new: UpdateLink, ReactToRacers, Drive stand-ins; g_frameTime, g_trafficHornTimes, g_trafficPaths)
- src/frontend/flow/flow_003.cpp (FlowStepC, FlowCTitle, FindCar wrapper, FlowBBegin() without parameter, Func_1E180 declaration; FlowStepB/MVP FlowStepA draft call sites use FindCar)
- harness/frontend/flow/flow_003.drv.cpp (removed the FlowStepC stand-in)
- harness/frontend/flow/flow_003.stepb.cpp (NextList stand-ins rewritten, NextList4 and Func_1E180 added, FindCarOfClass use counts)
Checked: traffic_003.cpp and flow_003.cpp compile with /DB3_MVP. MVP link not run; trafficmodels harness still uses its Update stand-in (harness/world/trafficmodels.update.cpp).

Proposed symbols.csv rows: none (all addresses already present).

Pack gaps: no jump-table dump (needed xbedata 0x662ec); the pack did not say the inlined FreeRoute/Reset sits in Update's removal path; no NextList4/Func_1E180 stand-in listed (none existed); FlowStepB's helpers (FlowBBegin/FlowBFader/FlowBTitle) were the template for FlowStepC but not listed.
