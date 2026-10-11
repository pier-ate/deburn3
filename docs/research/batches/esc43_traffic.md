esc43_traffic report

TU src/world/trafficmodels.cpp: before 29/65 matched, after 29/65 matched (progress.py trafficmodels, rebuilt).
Per-function: the 29 MATCH entries are the same set before and after (build/agent_esc43/b0.txt vs after.txt).
Status changes: 0x1A6070 RunLink now compiles its real body (differs); 0x1A20F0 Update was "symbol not found",
now differs; 0x19F1C0 Advance (body still B3_MVP-only) was "symbol not found", now "differs" because the harness
needs a stand-in with its symbol for Update (it compares against that stand-in; harmless, still NONMATCHING).

va | size | status | attempts | note
0x001A6070 | 0x51d | NONMATCHING (harness-visible, was #if 0) | 8 | RunLink. Real body enabled, stand-in deleted; StepLinks 0x1A5FE0 MATCHES against it. Convention now right (link EBX, node EDI, pos EAX->ESI, point EDX, 4 stack, ret 0x10), prologue/zero stores/path ternary identical; rest differs in lo/hi shape (ternaries vs the game's if/else) and frame slots.
0x001A20F0 | 0x675 | NONMATCHING (harness-visible, was #ifdef B3_MVP) | 3 | CB3TrafficSystem::Update (TrafficUpdate_1A20F0). Body unchanged except its 3 TU callees go through forceinline wrappers; ReleaseCar, StepLinks, UpdateLinks, AdvanceLink keep MATCH. traffic still EDI (game EBX).

Cause and fix
1. RunLink (p471_mix): the callee's own body decides its register convention. The draft differed from the game
   in ways that changed register allocation: (a) the two in-loop random steps are inline in the game
   (`(float)(unsigned)g_trafficRandom.Int() * g_breakerRandScale`; ESI holds the seed through the loop) and only
   the route jitter calls CRandom::Float 0x48760; (b) the game has a GetTypeInfo() arm (m_links->m_pad0C & 2) for the
   spawn keys; (c) the rate sum is a non-unrolled countdown pointer walk; (d) mode is a bool (read as a byte);
   (e) the racer distance is a CVec4 subtract / y=0 / Length(); (f) the route field is re-read through d->m_route.
   With those, link and node got EBX/EDI, but pos still went to the stack because the entry zero constant
   (key2/key3/weight2/null path) took ESI. Two ternaries for lo/hi (4 uses of pos) instead of one if/else (3) give
   pos ESI (arrives in EAX), the zero moves to EAX as in the game, and StepLinks MATCHES.
   A probe that removed the null-path zero moved the zero to EAX but left pos on the stack (so the use count of pos
   decides, not the zero alone).
2. Update (p485_mix): the original Update has the same aligned frame (`and esp,-16`, 0x728) and does NOT call
   StepLinks or ReleaseCar directly (xbedis --callers: StepLinks only from UpdateTrafficSections 0x1A295D; ReleaseCar
   from 10 sites, none in Update). Its direct TU callees are StepSectionLoad, UpdateRacerSection, UpdateLinks,
   UpdateSpeed, SettleOnLane. Enabled as-is it cost 4 MATCHes (ReleaseCar 0x1A3970, UpdateLinks 0x1A5880,
   AdvanceLink 0x1A5C70, StepLinks 0x1A5FE0): their EBX params re-homed (ltcg-matching.md esc43 rule 2/4: aligned
   objects in the pre-inlining direct caller put the callee subtree in alignment mode). Calling StepSectionLoad,
   UpdateRacerSection and UpdateLinks through `static __forceinline` wrappers with no aligned object keeps all 29;
   the body keeps its view[] and CVec4 temporary like the game.

New matching rules (written to docs/research/ltcg-matching.md "esc43" items 5 and 6, and 2 lines in docs/RULES.md)
- Aligned caller costing EBX-param MATCHes deep in a subtree: wrap the subtree ROOTS (the aligned body's direct
  same-TU callees) in static __forceinline wrappers holding no aligned object; the leaves need nothing
  (0x1A20F0; 3 wrappers kept 0x1A3970/0x1A5FE0/0x1A5880/0x1A5C70).
- A real body that moves one register param to the stack: compare that param's use count with the entry
  constants competing for the same callee-saved register; `lo = a < b ? a : b; hi = a < b ? b : a;` (4 uses)
  instead of if/else (3) gave pos its register back (0x1A6070 -> StepLinks 0x1A5FE0 MATCH kept). Check
  inline-vs-call of helpers (CRandom Int()*scale vs Float) first: they change which values hold registers.

Split corrections: none.

Merge items for header owners
- include/world/trafficnode.h: RunLink's last parameter is now `bool mode` (was `int s3`; the game reads it as a
  byte). Mangled name ?RunLink@@YGXHPAUCRoadNode@@HHHHH_N@Z. Only callers: StepLinks and StepLaneSpan in
  trafficmodels.cpp (pass 0/1, unchanged).
- src/traffic/traffic_003.cpp: the MVP RunLink draft is under `#if 0` (superseded; the real one links in the MVP).
  It can be deleted.
- CTrafficDriver::Update (0x1A6B40) is still the MVP forwarder in trafficmodels.cpp; the harness stand-in is in
  harness/world/trafficmodels.update.cpp.

Files changed
- src/world/trafficmodels.cpp: RunLink enabled (#if 0/#endif removed) and rewritten per the above, annotation
  updated (new mangled name); `extern float g_breakerRandScale` before it; the B3_MVP block now closes after
  CTrafficCar::Advance; Update outside B3_MVP, three forceinline wrappers before it, annotation updated.
- include/world/trafficnode.h: RunLink declaration (bool mode, comment).
- src/traffic/traffic_003.cpp: MVP RunLink draft under #if 0.
- harness/world/trafficmodels.standins.cpp: RunLink stand-in removed (comment left).
- harness/world/trafficmodels.update.cpp: stand-ins for Advance, CTrafficDriver::Update, UpdateTrailerPosition,
  CTrafficJunction::Update, CTrafficLight::Update, CQuatPos::ToMatrix; globals g_worldTime, g_hudCarCount,
  g_trafficFrozenView, g_entitySlots[8], g_entityMgr.
- harness/world/trafficmodels.drv.cpp: TrafficUpdate_1A20F0 declaration and call (0x1AA83F shape) in HarnessEntry.
- docs/research/ltcg-matching.md (esc43 items 5, 6), docs/RULES.md (2 lines).
Checked: both trafficmodels.cpp and traffic_003.cpp compile with /DB3_MVP (MVP caller entitymgr.cpp calls
TrafficUpdate_1A20F0 by the same name/signature). MVP link and ltcgfull not run.

Proposed config/symbols.csv rows: none (all addresses already present).
