p185_world report (5 assigned; 0 MATCH; 4 attempted NONMATCHING; 1 not attempted)

va        | size  | status        | attempts | note
0x0019C4A0| 0x19d | NONMATCHING   | 6        | JunctionAllClear(int lane, CTrafficJunction *j) (free fn, lane=EAX, j=ECX in game). Structure/instruction stream the same, but our build gives lane=ECX, j=EDX (EAX never used for a param), reloads m_lanes per section, and keeps m_1C in a register where the game spills it to [esp+0x13] and keeps g_laneCars in EBP. tried: member vs free fn, cached l vs per-helper reload, self copy, n/path-first loop forms.
0x0019F3B0| 0x1a2 | NONMATCHING   | 8        | CTrafficCar::SettleOnLane (recursive, this=ECX). Near-miss: only (a) Clear call is ECX in ours (0x1A0600 src is itself NONMATCHING, orig this=EAX), (b) index operand order (laneBase+i)+lane vs orig (lane+laneBase)+i, (c) i computed after the path lookup, (d) Place arg push scheduling.
0x001A4260| 0x18a | NONMATCHING   | 8        | CTrafficWorld::UpdateModelLoad (this on stack, ret 4; jump table + byte table matched, cmovne reproduced from a ternary). 6 lines differ: orig stores w->done=false before the g_localOwnerId cmp/cmov; ours schedules cmp/cmov first. Best near-miss: permuter candidate. (Table: cases 1 and 0x18 share a label, 2, 3; 4..0x17 = exit/true.)
0x001A6680| 0x1dd | NONMATCHING   | 5        | CRoadNode::PickOffset. this arrives in EAX (copied to EDI) instead of EDI direct; orig lays out the spread loop after the `*pos = t` fall-through, ours puts `*pos = t` last; stack slots differ. Ops and x87 compares otherwise same.
0x0019F1C0| 0x1e5 | not-attempted | 0        | out of budget. Notes: CTrafficCar-style Update step (this=EAX, ret 4, `and esp,-16` frame with aligned CVec4 temporaries, ucomiss/lahf float compare, min/max SSE helpers via stack temporaries, calls GetFrame 0x19FFA0, UpdateLaneLink 0x1A0B00, Attach 0x1A09F0).

Note: 0x1A4260's pack size 0x1b4 includes its jump/byte table; the code is 0x18a (0x1A4260-0x1A43EA); table at 0x1A43EC (4 dwords) and 0x1A43FC (0x18 bytes).

Files touched
- src/world/world_008.cpp (+JunctionAllClear, CJunctionLaneSetFull view, LaneIsClear helper)
- src/world/trafficmodels.cpp (+SettleOnLane, +UpdateModelLoad with CTrafficLoadView, +PickOffset; includes assets/idlist.h, frontend/screenload.h, app/racetask.h, <string.h> before the new block)
- harness/world/world_008.drv.cpp (call at 0x19BAEB), harness/world/trafficmodels.drv.cpp (calls), NEW harness/world/trafficmodels.route.cpp (CTrafficRoute::Place stand-in), NEW harness/world/trafficmodels.btv.cpp (IndexOf/GetVehiclePath/Load/FixupLoadedModel stand-ins + globals g_vehicleList, g_loadQueue, g_localOwnerId, g_btvLoadMark, g_btvSizeA/B), harness/world/trafficmodels.standins.cpp (REMOVED the CRoadNode::PickOffset stand-in because src now defines it)
- progress.py: trafficmodels 26/45 (the 26 earlier matches unchanged), world_008 0/5.

New matching rules
- A recursive member (SettleOnLane) keeps this=ECX: R1 recursion rule explains why a custom convention is not used.
- `(a == k) ? mem1 : mem2` with two global ints reproduces `cmp; mov ecx,[A]; cmovne ecx,[B]` under /G6 (VC 7.1 does emit cmov for ternaries of memory operands; the esc18 "never cmov" applies to inline-asm helpers only).
- Jump/byte-index table: cases 1 and 0x18 sharing one label + 2 + 3, with 4..0x17 omitted, gave exactly byte table {0,1,2,3 x20,0}.
- Strength reduction of g_laneCars[laneBase + i] gives (laneBase+i)+lane in our build; the game has (lane+laneBase)+i. A named `row = lane + laneBase` local re-homes p and is worse.
- Do-while ancestor walk (`if (k != NONE) do {...} while (k != NONE)`) beat a plain while by ~60 diff lines in SettleOnLane.

Split corrections: none.

Merge items (header owners)
- include/world/trafficjunction.h: added `bool JunctionAllClear(int lane, CTrafficJunction *j);` free function decl at the end (0x19C4A0).
- include/world/trafficlight.h: added `bool CTrafficCar::SettleOnLane();` (0x19F3B0).
- include/world/trafficnet.h: added `bool CTrafficWorld::UpdateModelLoad();` (0x1A4260).
- CJunctionLaneSet (trafficjunction.h) is incomplete: real layout path[6]@0, minParam[4]@0x18, maxParam[4]@0x28, limit[6]@0x38, count@0x54; I used a local view CJunctionLaneSetFull in world_008.cpp rather than changing the header.
- g_btvLoadMark (0x3F7644), g_btvSizeA (0x3FA4EC), g_btvSizeB (0x3FA02C) are extern in src/world/trafficmodels.cpp and defined only in the harness; ltcgfull needs real definitions.
- PickOffset stand-in removed from harness/world/trafficmodels.standins.cpp: any other harness file that defined CRoadNode::PickOffset (none found by grep) would now clash.

Proposed symbols.csv rows
0x0019C4A0,JunctionAllClear,func,"lane=EAX j=ECX",likely,p185_world,"CTrafficJunction all lanes clear test; lane -1 = every lane; NONMATCHING"
0x0019F3B0,CTrafficCar::SettleOnLane,func,"this=ECX recursive",likely,p185_world,"claims g_laneCars slots; evicts or yields to occupant; NONMATCHING near-miss"
0x001A4260,CTrafficWorld::UpdateModelLoad,func,"this on stack ret 4",likely,p185_world,"state machine loading <vehicle>.btv via g_loadQueue; true when done; NONMATCHING 6 lines"
0x000310F0,FixupLoadedModel,func,"buffer=ESI",guess,p185_world,"called on a loaded .btv buffer by UpdateModelLoad (src/render/radialblur.cpp range)"
0x003F7644,g_btvLoadMark,data,,guess,p185_world,"int init -1; set to 0 at first UpdateModelLoad step"
0x003FA4EC,g_btvSizeA,data,,guess,p185_world,"load buffer size used when g_localOwnerId==2"
0x003FA02C,g_btvSizeB,data,,guess,p185_world,"load buffer size otherwise"

Context pack gaps
- 0x19C4A0: pack gave this/lane roles only by registers; the lane set is bigger than CJunctionLaneSet (+0x38 array, +0x54 count) - no field match for offsets beyond 0x38.
- 0x1A4260: struct of the `this` (g_trafficWorld tail +0x34390..+0x374FC) not matched; offsets had to be derived by hand. 0x310F0, 0x3F7644, 0x3FA4EC, 0x3FA02C had no names; pack listed size 0x1b4 including the table.
- 0x1A6680: pack printed locals offsets only after shifting for pushes; stack-arg mapping had to be derived by hand (dir/v/point/pos = arg1..4).
- ctxpack could say "recursive (calls itself)" for 0x19F3B0 (explains this=ECX) and flag that a stand-in for PickOffset already existed in trafficmodels.standins.cpp and must be removed once src defines it.
