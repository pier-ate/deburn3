Batch n2_world report

va | size | status | attempts | note
0x0019C1F0 | 0x53 | NONMATCHING | 7 | CTrafficJunction::LaneClear; game loads maxParam (+0x28) first into EDX, mine loads it late (ESI/EBX)
0x0019C250 | 0x72 | NONMATCHING | 3 | FirstCar; cascades from LaneClear (this EDI/lane ESI vs mine ESI/ECX), loads minParam first in game
0x0019C2D0 | 0xd7 | NONMATCHING | 4 | NextCar; game loads minParam first and keeps it on the stack; flag test shape differs
0x0019C3B0 | 0xe6 | NONMATCHING | 2 | UpdateLane; register assignment (this EBP/car ESI/path EDI in game)
0x00188CF0 | 0x7e | NONMATCHING | 5 | CEnvironment::ResetLighting; only push-esi / 1.0 constant load placement differs (inline_depth(0) gives the out-of-line Normalise call)
0x00189940 | 0x8c | NONMATCHING | 3 | UpdateRacerTint; 0x189C40 stand-in lacks XMM3 convention; ID word load order
0x00188D70 | 0x96 | NONMATCHING | 3 | CEnvironment::Update(float); 2-line diff: mov eax,esi / mov edx,ebx order at the call
0x00188EE0 | 0xa0 | NONMATCHING | 7 | SpawnFlareA; int-move colour copy changes local layout (pos +0x10, colour +0x20 in game)
0x001899D0 | 0xb2 | NONMATCHING | 2 | EnvTintUS; compare tree matches, tail differs because t goes in XMM3 in game
0x00188F80 | 0xbb | NONMATCHING | 7 | SpawnFlareB; same ops, scheduling only (entry base computed once before sunDir y/z)
0x00188E10 | 0xc2 | MATCH | 1 | CEnvironment::DrawEffect
0x00188C00 | 0xed | MATCH | 2 | CEnvHeader::operator= (compiler-generated memberwise copy: explicit memberwise operator=, CVec4 members movaps, floats int moves)
Counts: 2 MATCH / 12 attempted / 12 assigned. world_008.cpp 0/4 and environment.cpp 3/10 (FixupPointers still MATCH, SpawnSunFlare was NONMATCHING before).

New matching rules
- 0x188C00-style "copy whose CVec4 members use movaps and floats use integer moves" is a compiler-generated operator= of a struct with CVec4 members; write an explicit memberwise CStruct::operator= and annotate with the mangled ??4 symbol.
- To get an out-of-line CVec4::Normalise call (callee 0x11640, this=EAX) in a src function: wrap that function in #pragma inline_depth(0) and use raw `.v = .v` copies/casts (no helper calls, since operator= and templates would be outlined too). A driver-side inline_depth(0) caller does NOT outline it in the src TU.
- A stand-in param meant for EBX must never be written (`mode + 1` makes the compiler copy it from EAX); only load/store through it, 3 uses after calls, and xor esi/edi to clobber them.
- A memberwise CVec4 copy-construct (`CVec4 c = e->m_color;`) gives 4 integer moves and moves the local to the lower stack slot compared with an assigned local; `c = x` gives movaps.
- Distinct from SpawnSunFlare (0x189150): both SpawnFlareA/B share its shape; A needs colour at +0x20 with int moves (not reproduced).
- A float parameter that the callee receives in XMM3 (0x189C40) could not be produced by any stand-in shape tried (float first used before a call -> stack; leaf -> XMM0).

Split corrections
- none found. (0x19B890 start of world_008 is CTrafficJunction::Update-like, not in this batch.)

Merge items (additions only)
- include/world/environment.h: added declarations ResetLighting, Update(float), SpawnFlareA, SpawnFlareB, DrawEffect to class CEnvironment (after SpawnSunFlare). Fields +0x80, +0xB0.. (entries[1]), +0xD0, +0x134, +0x138, +0x140 are still reached through casts in src/world/environment.cpp (EnvField<T>): header owner should name m_80 (CVec4), m_134, m_138, m_140 and make m_entries[] larger than 1.
- New headers: include/world/trafficjunction.h (CTrafficJunction, CJunctionLaneSet; name differs from roadnet.h's CJunction), include/world/envlight.h (CEnvHeader, g_envSunKeys[9][3] defined in src/world/environment.cpp, g_3FA5E4/g_3FA66C/g_3FA65C, g_flareGreenLift (0x41A55C float), g_localOwnerId extern, decls of 0x189C40/0x189A90/0x33130/0x33F20/0x34F840/0x32580 helpers, BeginEffectPass/EndEffectPass).
- CRacer has a CVec4 position at +0x40 (0x73A210 = racerPool[i]+0x40), reached by cast in UpdateRacerTint; CRaceState has a second bool at +0x15 (pad15[0] used).
- g_trailDefs+0x16BC (0x41A55C) is a float global 0.3, not a trail def field; g_awardRows+0x28xxx addresses in the pack are pooled .rdata literals (1.0, 0.5, 2.0, 0.25, 0.75, thresholds 1350/1700/3410/3575/..., 0x3B16C0 = -1.0).
- 0x3A3F80 .rdata: nine float triples (g_envSunKeys) used by 0x189C40/0x1899D0/0x189940.

Proposed config/symbols.csv rows
0x00188C00,CEnvHeader::operator=,func,"this=EAX o=ECX",matched,src/world/environment.cpp,
0x00188CF0,CEnvironment::ResetLighting,func,this=EDI,likely,src/world/environment.cpp,NONMATCHING
0x00188D70,CEnvironment::Update,func,"this=EBX dt stack ret 4",likely,src/world/environment.cpp,NONMATCHING
0x00188E10,CEnvironment::DrawEffect,func,this=EAX,matched,src/world/environment.cpp,
0x00188EE0,CEnvironment::SpawnFlareA,func,this=EAX,likely,src/world/environment.cpp,NONMATCHING
0x00188F80,CEnvironment::SpawnFlareB,func,this=EAX,likely,src/world/environment.cpp,NONMATCHING
0x00189940,UpdateRacerTint,func,"racer=EAX env=EDX (entry ESI to callees)",likely,src/world/environment.cpp,NONMATCHING
0x001899D0,EnvTintUS,func,"pos=EAX entry=ESI",likely,src/world/environment.cpp,NONMATCHING
0x0019C1F0,CTrafficJunction::LaneClear,func,"this=EAX lane=ECX",likely,src/world/world_008.cpp,NONMATCHING
0x0019C250,CTrafficJunction::FirstCar,func,"this=EAX lane=ESI",likely,src/world/world_008.cpp,NONMATCHING
0x0019C2D0,CTrafficJunction::NextCar,func,"this=EAX lane+flag stack ret 8",likely,src/world/world_008.cpp,NONMATCHING
0x0019C3B0,CTrafficJunction::UpdateLane,func,"this stack lane=EBX flag=ECX ret 4",likely,src/world/world_008.cpp,NONMATCHING
0x003A3F80,g_envSunKeys,data,,likely,src/world/environment.cpp,9 float triples
0x0041A55C,g_flareGreenLift,data,,likely,src/world/environment.cpp,float 0.3
0x003FA5E4,g_3FA5E4,data,,guess,src/world/environment.cpp,set to 2 when owner 0
0x003FA66C,g_3FA66C,data,,guess,src/world/environment.cpp,set to 2 when owner 2
0x003FA65C,g_3FA65C,data,,guess,src/world/environment.cpp,set to 2 for other owners
0x00189A90,EnvTintEU,func,"pos=EAX entry=ESI",guess,src/world/environment.cpp,not decompiled
0x00189C40,BlendEnvSun,func,"a=EAX b=ECX entry=ESI t=XMM3",guess,src/world/environment.cpp,not decompiled

Pack problems
- 0x19C1F0..0x19C3B0 callers: pack gave no struct for the this object (not CTrafficLight: arrays at +0x18/+0x28, byte +0x1C beyond 0x18); field-offset lists were useful but struct matches (CLightLanes) were wrong.
- Pack lists convprobe "regs[ebx]" for 0x157630 (CIdList::GetRegion) and 0x189940 although ebx is unused; this is the ghidra/convprobe false positive on unused this.
- "g_numLocalRacers" had no decl: it is g_raceState.numLocal (0x73A1C0). g_pickupState+0xac is really racerPool[i]+0x40.
- Stand-in gaps: no existing stand-ins for 0x189C40/0x189A90 (xmm3 convention) or 0x32580/0x34F840 (written in harness/world/environment.drv.cpp).
- HarnessEntry output prints the diff block BEFORE the label line of the function it belongs to (easy to misread).
