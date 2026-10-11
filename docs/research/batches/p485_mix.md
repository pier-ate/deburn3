Batch p485_mix report

va | size | status | attempts | note
0x001AA100 | 0x5A8 (batch said 0x618) | NONMATCHING | 1 | CB3World::Prepare = EntityMgr_LoadStep. Promoted from the B3_MVP draft to harness-visible source (closed #endif before it in src/debug/entitymgr.cpp, draft otherwise unchanged); driver HarnessEntry5 added; callee stand-ins in new harness/debug/entitymgr.prepare.cpp. Op stream agrees; differs: game keeps constant 2 in ESI from the switch head and a zero register only in the finish block (push 0 / mov [..],0 immediates before it), ours hoists zero into EBX at entry and leaves 2 immediate; case-8 entry pointer base is 1 byte lower. Left for the permuter.
0x001A20F0 | 0x675 | NONMATCHING (kept as B3_MVP draft) | 1 | CB3TrafficSystem::Update. Enabled in the harness it compiled and was close (traffic arrives EDI, game EBX; 90 of 465 lines differ) but it cost 4 matches in the TU (ReleaseCar 0x1A3970 and StepLinks 0x1A5FE0 went DRIFT; 29 -> 25): its aligned CTrafficRacer view[] / and-esp frame changes callees' alignment mode. Reverted to #ifdef B3_MVP with a NONMATCHING note; TU back to 29/65.
0x00171E30 | 0x6C0 | NONMATCHING | 3 | CB3AIDriver::CalculateSteerAngle. Promoted from the B3_MVP draft; ai_016 driver's stand-in deleted (Update 0x171A10 and the TU's 43 matches unchanged). Helpers now the maths.h inlines (Dot, LengthSq, ClampF, Sqrt, ATan2): op stream agrees. Differs: register homes (game tests racer->m_car in ECX and pushes EBX/EDI only afterwards, re-reads racer/car/matrix chains per use; ours holds racer=EBX car=EDI and pushes at entry), so every block shifts.

TU counts (progress.py): entitymgr 23/36 -> 23/36, trafficmodels 29/65 -> 29/65, ai_016 43/82 -> 43/82. Matched / attempted / assigned: 0 / 3 / 3.

Files changed
- src/debug/entitymgr.cpp: #endif moved before the 0x1AA100 draft (EntityMgr_LoadStep now outside B3_MVP), FUNCTION line + notes; the old #endif after it removed (EntityMgr_ComputeBounds etc. stay inside the next B3_MVP block).
- harness/debug/entitymgr.drv.cpp: HarnessEntry5 (EntityMgr_LoadStep).
- harness/debug/entitymgr.prepare.cpp: NEW. 26 stand-ins/globals for LoadStep's callees (CRaceClock::Init, CWorldEnv::Prepare, CAudioGame::Func_13EA20, CRaceResults::Init, CEnvironment::LoadStep, UpdateTrackBloom, Func_10C5F0, EntityMgr_LoadTraffic/LoadRaceFlow, CStreamPool::Open, CWorldStream::Start, Func_18CBC0, ResetEntityTable, CHud::Setup, UpdateTrafficSections, FxInit17EE00, EntityMgr_ResetPlayerFlow, EntityMgr_ComputeBounds, Utf8ToUnicode, globals g_feFlag_55927C g_mode4D4290 g_name57C398 g_name3B1268 g_raceSetup4D532C g_racerNames4CFAD4 g_raceMode4D5370). Conventions were set from recipes, not verified one by one with convprobe match (unverified).
- src/world/trafficmodels.cpp: Update draft annotated NONMATCHING MVP draft; its driver call now `((CTrafficDriver *)list[i])->Update(view, count)` with an MVP-only forwarder CTrafficDriver::Update -> Mvp_TrafficDriverUpdate_1A6B40 (replaces the free-function declaration).
- include/traffic/trafficcar.h: ADDED `void Update(CTrafficRacer *racers, int count);   // 0x1A6B40` to CTrafficDriver.
- harness/world/trafficmodels.drv.cpp: unchanged in the end (entry added then removed).
- harness/world/trafficmodels.update.cpp: NEW, intentionally empty (comment only). Stand-ins I wrote for Update (for a later retry): CTrafficCar::Advance this=EAX flags pushed (CONV_STACK); CTrafficDriver::Update this=EAX racers,count pushed; CTrafficDriver::UpdateTrailerPosition this=EDI (two calls, two uses); CTrafficJunction::Update this=EDI flag,now pushed; CTrafficLight::Update this=ESI now pushed; ToMatrix via #include "../../src/app/app_001.cpp"; globals g_worldTime g_hudCarCount g_trafficFrozenView g_entitySlots[8] and g_entityMgr via /alternatename to g_entityMgrStorage; driver entry `TrafficUpdate_1A20F0(&g_trafficWorld)` from a function with no vector locals.
- src/ai/ai_016.cpp: B3_MVP gate removed from CalculateSteerAngle and its CAISteer* views; helpers rewritten (AISteerDot/LenSq/Acos now __forceinline over CVec4::Dot, LengthSq, ClampF, Sqrt, ATan2); fwd/h/cross re-read the racer chain; FUNCTION line + notes.
- harness/ai/ai_016.drv.cpp: deleted the CalculateSteerAngle stand-in (real body now).

New matching rules
- Enabling a function with an aligned local array (CTrafficRacer view[]) and an `and esp,-16` frame in a TU whose callees were tuned without it costs sibling matches through alignment mode (ReleaseCar, StepLinks), the same mechanism as the RunLink note: guard it with B3_MVP and say so.
- A hand-inlined SSE draft of Dot/length/clamp/acos (m128_f32 sums, sqrtf, atan2) emits out-of-line or CRT calls and different ops; the game's streams are exactly the maths.h/vec4.h inlines (Dot, LengthSq, ClampF, Sqrt, ATan2): rewriting the draft helpers on them took CalculateSteerAngle from 100% differing to an agreeing op stream.

Split corrections
- 0x1AA100 is 0x5A8 bytes (ends 0x1AA6A8, then its jump tables), not 0x618.

Merge items for header owners
- include/traffic/trafficcar.h: added CTrafficDriver::Update(CTrafficRacer *, int) declaration (0x1A6B40; this=EAX, ret 8). Its definition exists only as the MVP forwarder in trafficmodels.cpp; whoever promotes traffic_003's Mvp_TrafficDriverUpdate_1A6B40 should define the member there and drop the forwarder.

Proposed config/symbols.csv rows (all addresses already named in the pack; none new)

Pack gaps / corrections
- The pack's EntityMgr_LoadTraffic 0x1A13F0 listing says regs[eax ecx] with "first reads ecx@1a13f6": that is a push ecx in the prologue, not an input (this=EAX only).
- The pack lists CWorldStream::Start as "all on the stack, ret 0xC" but its declaration is thiscall; the stand-in needs CONV_STACK_THIS plus CONV_STACK on both args.
- The pack did not say that entitymgr.cpp's B3_MVP block (EntityMgr_LoadStep, ComputeBounds, SEntityMgrInit) and trafficmodels.cpp's Advance+Update share one #ifdef; promoting one function needs the #endif moved, and 26 callees need stand-ins that tools/ctxpack could list by declaration in the draft.
- tryfn prints a function's diff BEFORE its status line (the lines above "0x... : differs"), easy to misread as the next function's diff.
