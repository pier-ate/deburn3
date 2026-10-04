p136_world report (src/world/trafficmodels.cpp; TU score 26/38, was 24 matched; no regression)

va | size | status | attempts | note
0x001A5C70 | 0xf6  | MATCH | 3 | AdvanceLink; mask (type!=4)-1&0xB must be computed BEFORE the node value load (schedule); CLinkEvent needs its 0x1C-0x1F pad so the stride is 0x20 (shl 5)
0x001A5E30 | 0xe0  | MATCH | 4 | PickSpawnEntry(kind in ECX); default case reads an UNINITIALISED `volatile int` three times ([esp+8] after `push ecx`); cases written 1,2,5,3,4,11 (jump-table order)
0x001A2770 | 0xe3  | NONMATCHING | 5 | SetLanesFromData; identical except one dead `add eax,ebx` (+2 bytes) before the first SetLaneByKey call; tried entry ref, key locals, int-indexed, while loop
0x001A5790 | 0xe2  | NONMATCHING | 6 | RefreshTimes(float,bool) this=EDI; ours puts this on the stack (ret 0xC, EBP) and allocates IVs differently; permuter candidate
0x001A6A30 | 0x109 | NONMATCHING | 8 | FlushLink(node,link) stdcall; prologue/loop schedule differs (orig spills mask early, type in EDI); permuter candidate
0x001A09F0 | 0x107 | NONMATCHING | 8 | CTrafficRoute::Attach; everything matches except call set-up after PickOffset (EDX/EAX roles) - likely the PickOffset stand-in (this=EDI not reproducible: takes ESI)

Also added (not in my list, undecompiled callees): 0x1A2B20 CTrafficWorld::SpawnOnLink (stand-in, this + 13 stack args, ret 0x38), 0x1A6680 CRoadNode::PickOffset (stand-in), CDistancePath::ParamAt stand-in (0x19E160, this=EAX, XMM0), CRandom::Float stand-in (0x48760).

New rules
- A default case that reads three registers from [esp+8] right after a prologue `push ecx` = an uninitialised local read: declare `volatile int unset;` (never assigned) and assign list=count=mod=unset in default. A plain int collapses to one load + movs.
- Args of a call that include an inline `ptr ? ... : ...` (g_trafficPaths index 0xFF) evaluated twice in the asm = the helper was inlined twice (static __forceinline LinkPath(int)).
- `xor edx,edx; mov dl,[x]` push = unsigned char/bool param; `movzx edx,[x]` push = an int param fed from a byte field (PickOffset's v).
- A uchar field read by a bool param without setne: declare the field `bool` in the local view (CRouteView::m_4c) so the byte is pushed as-is.
- Found block inside a `for` that returns (instead of break + code after) reproduces the layout "not-found ret first, found code after".
- Reloading `junction->links[..][i]` at each use (no local) reproduces re-reads of a stack-homed pointer across calls.

Split corrections: none. Note 0x1A09F0 true size 0x107 (ghidra said 0xfd), 0x1A5E30 0xe0 (task said 0x10c; the 0x1A5F10 table follows).

Merge items (additions only)
- include/world/roadnet.h: CLinkEvent, CLinkSchedule structs; CRoadNode::PickOffset (0x1A6680), CRoadNode::RefreshTimes (0x1A5790).
- include/world/trafficnode.h: CSpawnEntry, CSpawnTable, CTrafficDataEx, PickSpawnEntry(int) (0x1A5E30), FlushLink (0x1A6A30).
- include/world/trafficnet.h: CTrafficWorld::SetLanesFromData (0x1A2770), CTrafficWorld::SpawnOnLink (0x1A2B20).
- CTrafficRoute::Attach's declared first param (CTrafficPath*) is really a CJunction* (links of nodes/points, numLinks at +0x48); third param is a byte flag. Left as declared; src casts. Callers in src/traffic/traffic_004.cpp (not touched).
- harness stand-in for AdvanceLink removed from harness/world/trafficmodels.standins.cpp (real now in src). Driver defines g_trafficFrozen, g_trafficNoBlink.

symbols.csv rows
0x001A2770,CTrafficWorld::SetLanesFromData,function,thiscall-esi,medium,p136_world,registers the level's lane keys (fixed keys + table 0 entries) with SetLaneByKey
0x001A5790,CRoadNode::RefreshTimes,function,esi-edi-custom,medium,p136_world,rerolls per-link spawn times (RandomTime) unless frozen; this=EDI ret 8
0x001A5C70,AdvanceLink,function,stdcall-ebx-xmm0,high,p136_world,fires the next scheduled link event when the clock passes it
0x001A6A30,FlushLink,function,stdcall,medium,p136_world,fires all remaining events of a node link
0x001A5E30,PickSpawnEntry,function,ecx,high,p136_world,weighted spawn entry for vehicle kind 1-5/11
0x001A09F0,CTrafficRoute::Attach,function,ebx-stack,medium,p136_world,attach route to junction link
0x001A2B20,CTrafficWorld::SpawnOnLink,function,stdcall-this-on-stack,low,p136_world,not decompiled; this + 13 args ret 0x38
0x001A6680,CRoadNode::PickOffset,function,edi-stack,low,p136_world,not decompiled; this=EDI 4 stack args ret 0x10

Pack gaps: 0x1A5E30's size note (0x10c vs 0xe0) fine; pack gave `CTrafficNode::AdvanceLink` as map symbol which tryfn cannot find (symbol not found) - drop the name from the annotation; pack's callee-types for 0x1A2B20/0x1A6680 args were unknown (Ghidra args mislabeled; read pushes); tools/variants.py replaces up to the next `// FUNCTION:` so statics between functions get lost (keep helpers above the annotation).
