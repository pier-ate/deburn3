Batch p246_world (src/world/trafficmodels.cpp). 0 matched / 4 attempted / 4 assigned. TU progress 26/54 matching (the 26 that matched before still match).

va        | size  | status      | attempts | note
0x001A10E0 | 0x302 | NONMATCHING | 2 | CTrafficWorld::ResetAll (this=ESI). Structure right (memsets, 254x CTrafficDriver::Reset, 2x-unrolled inline car reset with hoisted 0xE2/0xFFFF/5/-5/-1, 255-node ring init, 12-entry key tables, 8x3 weight table). Differs: push order/frame, inline-reset store order, node ring store order
0x001A5910 | 0x353 | NONMATCHING | 8 | CRoadNode::StepLink. Near-miss: frame 4 bytes smaller, ring-push load order (tail,data / count,tail). UpdateLinks 0x1A5880 still MATCHES with the real callee
0x001A3AE0 | 0x396 | NONMATCHING | 3 | StepSectionLoad(CLoadWorld*, float) stdcall. Near-miss: section/stage bytes in DL/CL swapped, StepLaneSpan arg lea order; stages 3/4/6 differ only because RefreshTimes/AssignLinkCars/FlushLink are NONMATCHING callees (this=EDI vs stack). Size is 0x396 (0x1A3AE0-0x1A3E76), not 0x3B8
0x001A0B70 | 0x3d1 | NONMATCHING | 4 | TrafficCarLaneOffset(CTrafficCar*) (car=ESI). Branches, callees and x87 helpers all right; orig hoists 0.0f into XMM6 and puts result at S+8 / Abs temp at S+4 (ours reversed)

New matching rules / observations
- A callee that was a stand-in but is now real can be inlined into its caller and un-match it (UpdateLinks 0x1A5880 lost its call when StepLink was defined): the original calls it out of line, so `__declspec(noinline) void CRoadNode::StepLink(...)` on the definition line (FUNCTION comment must stay directly above, with no comment line between) restores it; UpdateLinks matches again.
- Node-relative array-of-struct with fields at +0x44.. and stride 0x14 that the game accesses as `lea eax,[this+link*5*4]; [eax+0x48]` (base not folded into the lea): write a view struct with a leading pad (`struct { char pad[0x44]; ...fields }`) and cast `(View*)((int*)this + link*5)`; `&m_ring[link]` folds the +0x44 into the lea and stops matching (StepLink).
- CONV_STACK on all 4 stack params of a member function moved `this` to the stack as well (ret 0x14) in StepLink; without it this=EAX copied to EDI and link stays on the stack naturally once NextTable's body is open-coded (inline NextTable call put this in EBP / link in EBX instead).
- Inlined TestEdgeBit in StepLink (0x1A5910) is the open-coded `if (m_hasEdgeBits) { bits = g_edgeBits[i>>2]; hit = bits & (1 << ((i%4)*2 + (side==0))) }` inside `!(pos==0 && m_scripted)`; the out-of-line 0x1A4150 call is what 0x1A6610 CanUse uses. The same inlined shape is where CanUse's tail would be.
- CTrafficCar::Reset has an inline copy in 0x1A10E0 with different store order and RMW flags (`and byte [eax+0x13],cl`) from the out-of-line copy 0x1A0940 (loaded/anded/stored separately in BL): the two may come from different source (or the scheduler differs under the 2x unroll). Added `static __forceinline ResetCarFields(CTrafficCar*)` used by Reset() and ResetAll.
- A stand-in with `this=EDX` caller-pop (CTrafficDriver::Reset): `static void __fastcall Sink(int a,int b)` called as `Sink(0,(int)this)` as the first statement, plus an address-taken pin; harness/world/trafficmodels.reset.cpp (not yet verified with --dump but the call site in ResetAll shows `mov edx,edi; call` matching the original).

Split corrections
- 0x1A3AE0: tu_split size note: function ends at 0x1A3E76 (0x396), jump table at 0x1A3E78-0x1A3E97 (8 entries); the batch's 0x3B8 includes the table and padding.

Merge items for header owners (all additions or padding replacement)
- include/world/roadnet.h: added `struct CLinkRing {unsigned char *data; int count, capacity, head, tail;}` before CRoadNode; CRoadNode `m_pad44[0x9C-0x44]` replaced by `CLinkRing m_ring[4]` (+0x44, 0x50 bytes) + `unsigned char m_pad94[8]` (+0x94; the four 2-byte ring buffers). Size check CheckSize_CRoadNode (0x118) still holds.
- include/world/trafficnet.h: `CTrafficWorld::SpawnOnLink` return type changed void -> CTrafficDriver* (it returns the driver in EAX; ret 0x38). Stand-in in harness/world/trafficmodels.standins.cpp updated; no other definers. Added `void ResetAll();  // 0x1A10E0 (this=ESI)` to CTrafficWorld.
- include/world/trafficnode.h: added `float TrafficCarLaneOffset(CTrafficCar *car);  // 0x1A0B70`.
- harness/world/trafficmodels.standins.cpp: removed the CRoadNode::StepLink stand-in (now real in src).
- harness/world/trafficmodels.drv.cpp: added g_752D80 definition, StepSectionLoad / ResetAll / TrafficCarLaneOffset calls.
- new harness files: harness/world/trafficmodels.lane.cpp (NearestNeighbour 0x19E430, CarNear 0x19E2A0, DistanceBetween 0x19E210 stand-ins; XmmBusy2 for the XMM2 param), harness/world/trafficmodels.reset.cpp (CTrafficDriver::Reset 0x1A8C90 stand-in).
- src/world/trafficmodels.cpp: CLaneSpan struct definition moved earlier (before CLoadSection); local view types CLoadSection/CLoadSectionTable/CLoadWorld/CLinkRingView/CLaneLimits added. TODO(merge): CLoadWorld duplicates parts of CTrafficWorld/CTrafficWorldView; the section record (0x58 bytes: spans, nodeValues, times, tables, laneInfos, lightTimings, events + counts) belongs in a header.

Proposed config/symbols.csv rows (only addresses not already present; check before adding)
0x001A10E0,CTrafficWorld::ResetAll,function,thiscall-esi,medium,p246_world,clears drivers/cars/nodes (ring buffers) and lane tables; called from CB3World::Construct 0x1A9CF9
0x001A3AE0,StepSectionLoad,function,stdcall,medium,p246_world,staged (8 stages) per-section loader: lights/spans/node values/times/tables/lane infos/events; callers 0x1A1B43 0x1A22BC
0x001A0B70,TrafficCarLaneOffset,function,custom-esi,medium,p246_world,steering offset toward closest slower car on lane/neighbour lanes; caller 0x19FE03
(0x1A5910 CRoadNode::StepLink already known)

Context pack corrections / gaps
- 0x1A3AE0 pack says size 0x3b8 but extent 0x396 (noted in the pack itself); the first stand-in list lacked CDistancePath::DistanceBetween/CarNear/NearestNeighbour stand-ins for the TU (none exist in harness/world/trafficmodels.*).
- Pack shows the 0x1A5910 callee list but SpawnOnLink's return value (EAX = driver) was not mentioned; callee list shows `regs[-]` and the decl is void, only the caller disassembly shows `mov esi,eax` after the call.
- tools/tryfn.py prints each failing function's diff BEFORE its "differs" header line and dumps every function in the TU; a helper that filters one function's block would save tool calls (I used a 10-line script build/agent_p246_world/blk.py).
- The "NONMATCHING" callees RefreshTimes 0x1A5790 (this=EDI), AssignLinkCars 0x1A68D0 (esi,edi), FlushLink 0x1A6A30 poison their callers' diffs (0x1A3AE0 stages 3/4/6); fixing them first would likely reveal 0x1A3AE0 as a 2-line register fix.
