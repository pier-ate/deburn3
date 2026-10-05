Batch p317_worl

va | size | status | attempts | note
0x0018B250 | 0x9dc (batch said 0xa3c; disassembly ends 0x18bc2c, pseudo-C says 0x9c6) | NONMATCHING | 9 | CWorldEnv::Prepare written (24-state load machine, fallthrough switch). Same instructions/blocks mostly; remaining: frame sub esp,0xc vs ours 8 (game keeps flag bytes + loop counters on stack); case 5 table search: game hoists idLo/idHi and reloads m_560 each iteration, keeps offset in a stack slot; case 9 e0/e4 relocation add order; original uses `dec eax; jne` after Poll (we emit it via `Poll()-1 != 0`). Compiles; other 4 TU functions still MATCH (4/5).
0x001A4710 | 0xebe | not-attempted | 0 | ~900 instructions, 0xe74-byte aligned frame with ~12 SSE/aligned callees (many without decls: 0x314f0, 0x303d0, 0x19d710 ForEachB cb), five qsort calls, unknown struct layouts (CTrafficDriver +0x176/+0x17a/+0xca/+0xcb, CFlowCar +0x204/+0x13ba/+0x2402, CTrafficWorld batch layout). Judged not reachable inside the 70-call budget; a good candidate for its own batch with a type pass first.

New matching rules
- A virtual Seek(__int64 off, int whence) gives `cdq; push 0; push edx; push eax` exactly like the game (the offset is a 64-bit file position); passing `(off, off>>31, 0)` does not.
- Fall-through state machines (`switch (state) { case 1: ...; mode=2; case 2: ... }`) compile to the game's jump table directly; put the terminal state (0x17) last in source: the game lays it out after the failing return.
- Too many literal `0` uses (extra `offset = 0` assignments etc.) make the compiler hoist a zero into EBX at entry (esc17); delete redundant zero assignments.

Split corrections
- none. Size note: 0x18B250 ends at 0x18BC2C (jump table follows at 0x18bc2c); batch size 0xa3c is wrong.

Merge items (include/world/worldenv.h, only additions)
- CEnvChannel::Setup(const char *rec)  // 0x17CE70 this=EAX, rec=ECX, realigns the stack (and esp,-16)
- CWorldEnv::Prepare()                 // 0x18B250 this=EDI, returns bool
- src/world/pickups.cpp defines local overlays (CEnvRaw, CEnvReader, CSessionPads) and externs g_lockA/g_lockB/g_pickupNames/g_pickupSplineCount; TODO fold CEnvRaw into CWorldEnv (needs the pad regions at +0x428..+0x560 split with size checks).
- New harness stand-ins: harness/world/pickups.prepare.cpp (globals g_lockA/B, g_fileDevice, g_hudTextures, g_session, g_trafficWorld, g_trafficPaths, g_roadSegs, OpenFile, TryAcquire, Find, Setup, shortened Relocate bodies). g_localOwnerId etc. defined there. Harness driver calls Prepare().
- Aliases: g_pickupState[3..9] are 0x73A170..0x73A188; 0x73A160 is a separate dword (g_pickupSplineCount).

symbols.csv rows (proposed)
0x0017CE70,CEnvChannel::Setup,function,custom(this=EAX rec=ECX),medium,p317_worl,channel init from rec; and esp -16
0x0073A160,g_pickupSplineCount,data,,medium,p317_worl,count of g_trafficPaths set by CWorldEnv::Prepare state 13
0x003FA4C4,g_lockA,data,,medium,p317_worl,CLock taken when g_localOwnerId==2
0x003FA004,g_lockB,data,,medium,p317_worl,CLock taken otherwise
0x003F7344,g_pickupNames,data,,high,p317_worl,9 pickup texture names pickup_boost..pickup_stealer

Context pack issues
- Pack listed 0xa3c bytes for 0x18B250; real end 0x18bc2c.
- 0x158B70/0x158CC0 args (base) were not shown; case 11 passes this=base=[g_trafficWorld], case 13 this=base=m_570.
- 0x17CE70 listed with no name/decl; it is a CEnvChannel method (this=EAX channel, ECX = record).
- Pack included camera_005/006.cpp as "includable callees" but they drag undefined externals (g_carClass etc.); stand-ins were needed.
