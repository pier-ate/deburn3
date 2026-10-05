p240_world report
================
va | size | status | attempts | note
0x0019AE10 | 0x2c5 (batch said 0x2f8) | NONMATCHING | 6 | UpdateTrackBloom state machine in src/world/trackbloom.cpp; body, switch table, strings, calls match; game pushes ESI lazily (frame 0x114, ESI only around the inlined strcat) vs mine at entry (0x110); owner chain for TryAcquire is cmp/jne/mov/jmp per arm in the game, cmov-like in mine
0x0019D400 | 0x309 | NONMATCHING | 5 | CWorldStream::SampleLight (new, header decl added): prologue/ReadyB/QueryB/UnpackLight calls all line up; only the SSE schedule of the 9-element blend differs (game loads A,B,C into xmm3,xmm1,xmm2, subtracts C-A first)
0x001888F0 | 0x2e2 (batch said 0x310) | NONMATCHING | 7 | CEnvironment::LoadStep (new, header decl added): structure equal; ESI/EDI homes swapped in state 3 (EDI=0 const, ESI=&this+0x80 in game) and path[] stack slot 0x10 higher than the game's (game overlays the operator- temp)
0x001891F0 | 0x46f | not-attempted | 0 | out of tool budget (needed the 170-instruction disassembly plus ~12 callee stand-ins)
TU status after: trackbloom 1/2, worldstream 19/24, environment 8/15 (no regressions; ResetTrackBloom still MATCH).

New matching rules
- Two arms that end in the same call with different arguments (default CgsID constant vs ids[Find()]): write the call in each arm; one call with a selected id loads the constant into registers instead of pushing immediates (0x19AE10, 0x1888F0).
- (f0c | f10) == 0 loads f10 first; write (f10 | f0c) == 0 to get f0c in EAX (0x1888F0).
- `#pragma inline_depth(0)` around a function also stops static-inline helper templates (EnvField): the helper becomes a call. Use cast expressions inside such a region.
- A lock slot "this" for TryAcquire in these per-owner globals: g_3FA5F4/g_3FA154/g_3F9E34 are CLock objects (busy, owner, size at +8, value/buffer at +0xC); lock+8 is the size handed to CLoadQueue::Load.
- CgsID in raceState: *(CgsID *)&g_raceState.f0c pushes the two dwords directly (shifts/ors give xor/or garbage).

Split corrections
- 0x19AE10 ends at 0x19B0D5 (jump table + byte map at 0x19B0D8/0x19B0F0 follow), not 0x19B0F? : batch size 0x2f8 includes the table data.
- 0x1888F0 ends at 0x188BD2 (tables at 0x188BD4/0x188BE8 follow), batch size 0x310 includes table data.

Merge items (headers, additions only)
- include/world/trackbloom.h: added `bool __stdcall UpdateTrackBloom(CTrackBloom *bloom);` (0x19AE10).
- include/world/worldstream.h: added CWorldStream::SampleLight(int slot, const CVec4 *pos, SLight *out, float depth) (0x19D400).
- include/world/environment.h: added CEnvironment::LoadStep() (0x1888F0).
- New harness files: harness/world/trackbloom.lists.cpp (real CgsIDToTrimmedString, CIdList::GetTrackPath/Find via vehiclelist.cpp + assets_007.cpp); drivers extended: trackbloom, worldstream (g_worldStreams alternatename onto g_streams), environment (stand-ins for TryLock/GetValue/Load/Find/GetTrackPath/CTexDict::Find/SetFlareTextures).
- src/world/trackbloom.cpp declares externs g_cfgPathPrefix (0x3F762C, const char *) and g_cfgPath[100] (0x4A1E30); src/world/environment.cpp declares g_statusTable, g_hudTextures, g_sunTexA/B/C (0x45BC10/0x45D118/0x45D11C) locally. These need owners/definitions in ltcgfull.

Proposed symbols.csv rows
0x0019AE10,UpdateTrackBloom,func,__stdcall,guess,p240_world,per-frame state machine of the track bloom (states 1/2/3/0x16/0x17/0x18)
0x0019D400,CWorldStream::SampleLight,func,thiscall(ecx) slot=eax,guess,p240_world,lighting sampled by a ray down through a B block
0x001888F0,CEnvironment::LoadStep,func,this=ebx,guess,p240_world,streams and installs enviro.dat (state machine at +0x140)
0x003F762C,g_cfgPathPrefix,data,,guess,p240_world,char * prefix of the bloom config path
0x004A1E30,g_cfgPath,data,,guess,p240_world,config path buffer (100 bytes) for the bloom values
0x0045BC10,g_sunTexA,data,,guess,p240_world,copy of CEnvironment+0x98 (sun texture block)
0x0045D118,g_sunTexC,data,,guess,p240_world,copy of CEnvironment+0xA0
0x0045D11C,g_sunTexB,data,,guess,p240_world,copy of CEnvironment+0x9C

Context pack issues
- Pack names 0x4A1E30 "g_nextFlashPattern+0xc?" and 0x3F762C "?": they are the bloom config buffer/prefix.
- 0x18BB0 CLock::TryAcquire's `this` here is g_3FA5F4 etc.: the pack's globals list did not say they are CLock objects.
- Pack did not list that g_worldStreams has no definition in the worldstream driver (g_streams needs an alternatename).
- C_vt_003AAE48 has no header; src callers must go through CStatusTable (devirtualised direct call to the base slot).
