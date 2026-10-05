Batch p293_worl report

va | size | status | attempts | note
0x001A2B20 | 0x58f | NONMATCHING (kept under #if 0) | 8 | CTrafficWorld::SpawnOnLink. Structure, branch layout, callee order and operand shapes are identical to the original (loops open-coded, x87 random-offset expression differs only as fild/fmul vs cvtsi2ss, see below). Remaining difference is register homes: ours this=EDI, route=ESI, d=EBX; game this reloaded from [ebp+8] (ESI only transiently), route=EDI, d=EBX, cur/t=ESI in the trailer loop. Because LTCG picks callee conventions from the caller, enabling the body changes ReleaseCar 0x1A3970 to this=EDI/car=ESI (game: this=ESI, car=EAX) and ReleaseCar regresses from MATCH to differs. To keep "no regression", the body is wrapped in #if 0 in src/world/trafficmodels.cpp (annotation line present) and the harness still uses the stand-in (restored in harness/world/trafficmodels.standins.cpp). TU stays 27/58 matched (same 27 as before).

Attempts (8): (1) first body; (2) fix name clash; (3) forceinline BindLaneBody replaced by open-coded loops (forceinline is NOT inlined under #pragma inline_depth(0)) + operand order `numPending+3 > m_363AB`; (4) volatile seed pointer (worse); (5) restore; (6) CONV_STACK_THIS; (7) CONV_STACK on all 13 params; (8) `CTrafficWorld *w = this` copy (folded, no change). Pins/copy do not change anything.

Re-enable by changing `#if 0` -> `#if 1` in src/world/trafficmodels.cpp, deleting the SpawnOnLink stand-in in harness/world/trafficmodels.standins.cpp, and adding harness/world/trafficmodels.spawn.cpp from build/agent_p293_worl/trafficmodels.spawn.cpp.txt (stand-ins for CTrafficDriver::Setup 0x1A7210, CRandomGen::Next 0x15510, CEntityTable::AddCrashedCar 0x111620, and g_carMgr). The driver already calls SpawnOnLink once. Good permuter target (tools/permuter.py world/trafficmodels 0x1A2B20 after re-enabling); the goal is `this` unhomed + route in EDI.

Remaining detail diffs noted in the first full diff: (a) the random offset `(float)(int)(r%1000-500)*0.0001f+0.5f` is x87 in the game (fild; fmul [3b188c]; fadd [3b1684]; fstp; pushed as dword) but SSE (cvtsi2ss/mulss/addss) in ours; the game probably converts an `unsigned`-typed difference or uses a float temp through memory; untested. (b) `mov esi,edi` dead copy after Next at 0x1A2C75 (route copy; likely the `puVar7` store pointer).

New matching rules
- A __forceinline helper is NOT inlined inside a #pragma inline_depth(0) region (BindLaneBody became a call); open-code it.
- Enabling a caller can regress an already matching callee even though R7 says callers don't change conventions: LTCG picks the callee's registers from the caller's homes (ReleaseCar this=ESI/car=EAX became EDI/ESI when SpawnOnLink homed `this` in EDI). Re-run the whole TU after adding callers.
- Game callers that pass (this, 13 stack args) with `this` reloaded from [ebp+8] after every call and ESI used transiently = `this` not given a register home.

Split corrections: none.

Merge items (header owners)
- include/world/trafficnet.h: CTrafficWorld::PopPending now returns CTrafficDriver* (was void); CTrafficWorld::AdvanceRouteCursor returns CTrafficCar* (was void). Definitions in src/world/trafficmodels.cpp updated (return the popped driver / the old route cursor, null if none; AdvanceRouteCursor now resets and frees the OLD cursor c, previously a placeholder). Callers in harness/world/trafficmodels.drv.cpp now consume the return values. No other users found by grep.
- include/traffic/trafficcar.h: added `bool CTrafficDriver::Setup(int type, int a2);` // 0x1A7210 (traffic_003, this=ECX, ret 8). Not defined anywhere in src yet (only needed when SpawnOnLink is enabled; its stand-in is in the scratch file above). Currently an undefined declaration only.
- src/world/trafficmodels.cpp: adds includes game/gameobj.h, hud/racestate.h, vehicle/entitytable.h (before the #if 0 block).
- harness/world/trafficmodels.drv.cpp: added one SpawnOnLink call in HarnessEntry.

Proposed symbols.csv rows
0x001A7210,CTrafficDriver::Setup,func,this=ecx ret 8,likely,p293_worl,initialises a freshly popped traffic driver for a vehicle type (called by SpawnOnLink for the main car and each trailer)

Context pack issues
- Pack lists CTrafficWorld::PopPending/AdvanceRouteCursor as void but the original returns the driver/route in EAX (PopPending: eax=driver, edx kept=this).
- Pack did not say 0x363BE (flag byte), 0x34390/0x343F0/0x34450 (lane key pairs / bodies / count) are not named in CTrafficWorld (m_pad2F430..0x34454 area); used casts.
- Pack's callee 0x1A7210 had no name/decl; it is a CTrafficDriver method. g_trafficFrames lives at CTrafficWorld+0x2F430 (copy of a 0x50-byte frame is read via this, not the g_trafficFrames global).
- ctxpack lists the pending-check as cmp order (np+3 vs 363AB) correctly; no problem.
