# Wave 4: gameplay TUs (W4G_gameplay)

Partial: the session stopped after gamemodes. Flags `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`. Scratch: `build/agent_w4s_gameplay/`.
Harness MATCH is per-function evidence only.

## Results

| va | size | status | attempts | note |
|---|---|---|---|---|
| gamemodes_003 0x23CF0 | 238 | NONMATCHING | 6 | racer on the stack, layout in EBP; game keeps racer in EBX and spills the layout |
| gamemodes_003 0x23DE0 | 959 | NONMATCHING | 7 | structure identical, scratch registers differ (eax/ecx/edx) |
| gamemodes/onlinecompcrash | 11 fns | 9 MATCH, 2 NONMATCHING (0x27D50 store schedule, 0x28310 block layout) | 1-5 | 0x27DE0 (V02 state machine, 988) not attempted: needs gamemodes/onlinemode callees (0x2A060, 0x2A180...) |
| gamemodes/onlinecrash | 7 of 8 | 5 MATCH, 2 NONMATCHING (0x28450 store schedule, 0x287F0 pointer order; 0x288A0 block layout) | 1-4 | 0x284E0 (V02) not attempted |
| gamemodes/onlinemode | 31 of 75 | 31 MATCH | 1-4 | see source; remaining 44 not attempted (V02 bodies, 0x29140 and 0x2B690 deferred as >=0x600) |

Counts after the last full run: gamemodes/onlinecompcrash 10/11, gamemodes/onlinecrash 5/7 (V01 matched after the escape rule below), gamemodes/onlinemode 31/31.

Not started: track/roaddebug (0x2C640, 3118: deferred), render/carshadow, ai/*, traffic/*, score/score.cpp, gamemodes/crashmode.
Deferred (>= 0x600): 0x2C640, 0x29140 (1403), 0x2B690 (1172), 0x2A720 (1105), 0x289D0 not (924, below limit but not attempted).

## New matching rules

1. **Stores to a global the game takes the address of must not commute with `this->` stores.** `g_race2E1F0` (0x4D5390), `g_752D30/31/80` are inside `g_game`, so the compiler cannot move them across stores through `this`. In the harness take their addresses (`void *volatile harness_escape[] = {&g_x,...}`). This fixed 0x27D50, 0x28450 and 0x28950 schedules.
2. **A virtual call on a global polymorphic object is devirtualised** unless made through a base reference: `CStateMachine &flow = g_playerFlows[0]; flow.Notify(..)` matches. A lobby client with no base class needs a view class with the same vtable slots (`CLobbyIface` in include/gamemodes/onlinemodeglobals.h, cast with `LobbyIface()`).
3. **To home `this` in EBX in a stand-in, clobber ESI and EDI with two inline `__asm xor` lines** (CPartEffects::PlayEffect). Locals/extra uses did not work.
4. **`this` in ECX for a non-virtual member (ResetState 0x29B40)**: pin its address in the driver (`&CModeCOnline::ResetState`); the allocator otherwise picks EAX.
5. A stand-in whose `this` must stay in ECX: use it only as `1 << (int)this` before the opaque call.
6. `if/else if` chain with `x > y ? 1 : 0` matched a three-way comparator (0x2B330, 0x2B370 likely); `return a > b` did not.
7. `switch (m_state) {case 3: ...; case 4: ...}` matches the `sub eax,3 / je / dec eax` form; `if/else` does not.
8. Fields read after a call must be re-read from the racer (`racer->progress.opponent` twice), not cached in a local.

## Split corrections / identifications

- 0x27D20 is `CFeObject::CloseScreen` (this=EAX = 0x557880).
- 0x29B40 `CModeCOnline::ResetState`; 0x29BF0 `Func_29BF0`; 0x2A140/0x2A160 (this=EAX) in the shared online base.
- 0x3A9280, 0x3A9EA0, 0x3A9528, 0x3AA240, 0x3A98A0 are the "online group C" modes sharing +0x20..+0x5F (class `CModeCOnline`).
- 0x5729F8 = g_netSession+0x78 (local player id), 0x572A00 = +0x80 (host id), 0x572988 = player array, 0x5729A8 = count.
- 0x60EA00 is a `CRaceClock` (+0x28 running flag); 0x75DE20/0x75DB60/0x75DD7C are `RwXbSetRenderState` (state 0x7F, value 0x80000001).
- 0x29800 is the ICF'd `return true` override (10 slots, 16 vtables).
- 0x125A50 (traffic TU) is called with the car on the stack and the part index in ESI (`DetachPart`).

## Merge items (headers I do not own)

- `include/net/netsession.h`: added `CNetPlayer::Func_1002F0`, `CNetSession::Func_FD660/Func_FE520/Func_FCE80(int)/GetHostId`.
- `include/race/playerflow.h` (another agent) added `CPlayerFlow::Shutdown`; I added a stand-in in `harness/score/score_002.drv.cpp` after it stopped linking (score_002 0x17A5B0 matches again).
- Base `CB3GameMode` slot signatures changed (mine): V01 bool, V08 bool, V09 bool, V10 int, V19(CCarEntity*), V30(CRacer*), V32(int,int), V33(bool,int), V49(int,int), V50(int,uchar), V51, V52 bool, V62 int; `m_04` is now two bools. `moderules.standins.h` updated; drivers of gamemodes_010/012/014 now define `NEED_MODEC` / `NEED_MODE98`.
- `harness/gamemodes/onlinemodeglobals.standins.h`: raw-storage `g_netSession` and `g_playerFlows` (polymorphic members), shared by the group C drivers.
- A PlayEffect/FlashPart stand-in pair (0x12AD60, 0x12B280) lives in `harness/gamemodes/gamemodes_003.drv.cpp`; physics owner should replace with the real functions.

## Proposed config/symbols.csv rows

```
0x00027D20,CFeObject::CloseScreen,func,"this=eax ret=al",matched,src/gamemodes/onlinecompcrash.cpp,"closes the front-end screen"
0x00029B40,CModeCOnline::ResetState,func,"this=ecx",matched,src/gamemodes/onlinemode.cpp,
0x00029BF0,CModeCOnline::Func_29BF0,func,"this=ecx",guess,gamemodes/onlinemode,
0x00029800,ModeReturnTrue,func,,matched,src/gamemodes/onlinemode.cpp,"ICF return true"
0x0002B330,CompareRankEntries,func,cdecl,matched,src/gamemodes/onlinemode.cpp,
0x00029B20,CNetSession::GetHostId,func,"this=eax",matched,src/gamemodes/onlinemode.cpp,
0x0002BFE0,CModeCOnline::OnRacerResult,func,"thiscall ret 8",matched,src/gamemodes/onlinemode.cpp,
```
