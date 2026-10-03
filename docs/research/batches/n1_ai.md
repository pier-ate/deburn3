Report n1_ai: 10 of 12 MATCH (harness evidence only), 2 NONMATCHING.

va | size | status | attempts | note
0x00170990 | 0x1b | MATCH | 2 | C_vt_003B1204::Slot2 (vtable slot 2); callee 0x18DD20 stand-in needs `this` used twice after the call to stay in ECX
0x001709b0 | 0x3c | MATCH | 2 | Slot4; 0x1709F0 is __stdcall(d, bool) (bool param gives the `xor eax,eax; mov al` push); tail jmp to CAIPlanner::Reset (ai_017 included in the driver)
0x001714c0 | 0x2c | MATCH | 2 | C_vt_003B1204::Update1714C0, calls vslot 8 with 0
0x00173c40 | 0x1d | MATCH | 3 | RoadRangeClear(uchar slot=AL, ushort count=EDX, int start stack); start needs CONV_STACK + int type
0x00178190 | 0x28 | MATCH | 3 | CAIPlanner::UpdateRoadDistance (this=EBX); needs 0x175930 stand-in with node=ESI, seg=EDI
0x00175360 | 0x2c | MATCH | 4 | CRoadSeg::Step (this=EAX, node ptr=ECX, link stack, ret 4)
0x00178aa0 | 0x2d | NONMATCHING | 7 | CAIPathState::GetDirection, returns a 16-byte plain struct through a hidden slot (EAX), this=ECX: regs and 4 dword copies right; `push esi` / `mov edx,eax` sit after the branch in ours, before it in the original
0x00172780 | 0x32 | MATCH | 1 | qsort comparator CompareSortEntries (cdecl, PIN_FUNC in driver)
0x00174a50 | 0x32 | MATCH | 2 | CRoadSeg::IsBefore(ushort a stack, ushort b ESI), this=EAX; needs `if (c) return true; return false;` shape
0x00174fe0 | 0x38 | NONMATCHING | 6 | RoadNextOnLink (link=EAX, seg=ECX, node=EDI): code identical but ESI/EDI swapped (link->ESI, node->EDI in original); tried member, free fn with parameter orders (link,seg,node),(node,seg,link),(node,link,seg),(link,node,seg), local copies
0x001709b0 listed above
0x00173c60 | 0x43 | MATCH | 1 | CRoadTrack::ClearAhead(from=ECX, count=EDX), this=EDI (not in the task list's first column but included as a callee in the pack; counted as extra)
0x001746f0 | 0x4c | MATCH | 3 | CRoadSeg::Func1746F0(node, out) this=ECX ret 8; needs CONV_STACK(node) and Vec4Cross(g_vecUp, v)

(0x001709b0 appears once above; the count of assigned functions is 12: 0x170990 0x173c40 0x178190 0x1714c0 0x175360 0x178aa0 0x172780 0x174a50 0x174fe0 0x1709b0 0x173c60 0x1746f0.)
Matched 10/12.

NEW MATCHING RULES
- A callee-pop (ret N) stand-in with register params must be a member (this = first register) -- a free __stdcall function keeps everything on the stack. For free-function register stand-ins use a member of the data class.
- Stand-in register params: the first use must be a register use (store `(int)this` / `(int)node` to a global), not a memory operand (`this->m_x`), or the param goes to the stack.
- With ECX made busy at entry (`g_x <<= g_sh`), the remaining two scratch params get EAX/EDX in REVERSE declaration order (last declared = EAX): declare (node, seg) to get seg=EAX, node=EDX.
- A param used once after an opaque call goes to the stack even in a stand-in; interleave two g_fp() calls so ESI/EDI params are used >= 2 times after a call (Distance stand-in: this=EDI, node=ESI).
- An `unsigned short` argument that the original loads as a full dword from the stack and passes on in CX: declare it `int` and CONV_STACK it (RoadRangeClear).
- A class with a vptr and any 16-byte-aligned member (CVec4/CAIPlanner) puts its first non-vptr member at +0x10, not +4: pad accordingly.
- `bool` param pushed from a byte global gives `xor eax,eax; mov al,[x]; push eax`; an unsigned char param gives movzx.
- A 16-byte plain-float struct returned by value gives a hidden return slot in EAX with this in ECX and four dword copies (not movaps).

SPLIT CORRECTIONS
- 0x173C60 (0x43 bytes, ClearAhead) and 0x178190.. are inside ai_016 as listed; no corrections. 0x170990-0x1709B0 and 0x1714C0 fit tu 470 (C_vt_003B1204).

MERGE ITEMS (header owners)
- include/ai/aiplanner.h: ADDED `void UpdateRoadDistance();` to CAIPlanner (0x178190). Fields +0x1D4 (CRoadSeg *road seg) and +0x1DC (float) are read through raw offsets in src/ai/ai_016.cpp; fold them into CAIPlanner (m_pad1D4 hides +0x1D4, m_pad1DA hides +0x1DC).
- New headers: include/ai/aidriver.h (C_vt_003B1204, vtable 0x3B1204, slots 0..8) and include/ai/airoad.h (CRoadNode, CRoadTrack, CRoadSeg, CAIPathState, CAISortEntry, CVec4Raw). The CAIPathState is the CAIPlannerPath (planner+0x10) of aiplanner.h: merge. CRoadSeg table g_roadSegs is at 0x60EA2C inside g_entityMgr (racetask.h declares only methods).
- include/game/racers.h: byte at 0x73A19A (g_raceState+0x16, passed to 0x1709F0 as a bool) sits in pad15; src/ai/C_vt_003B1204.cpp reads it via a cast.
- g_vecUp (0.0, 1.0, 0.0, 0.0) at 0x0040A8C0 is declared extern in airoad.h; its owner TU is unknown (inside g_skidTypes+0x22CF8 per the pack).
- Harness-only stand-ins (undecompiled neighbours): 0x1752A0 RoadFind, 0x174740 CRoadSeg::Point, 0x175930 CRoadSeg::Distance, 0x1709F0, 0x18DD20, vslots 0,1,3,5,6,7,8.

PROPOSED symbols.csv ROWS (verify no existing)
0x00170990,C_vt_003B1204::Slot2,function,thiscall,medium,n1_ai,resets +0x2410=0xFF and +0x2464=0x18 after 0x18DD20
0x001709B0,C_vt_003B1204::Slot4,function,thiscall,medium,n1_ai,restart: 0x1709F0 then CAIPlanner::Reset at +0x1A00
0x001714C0,C_vt_003B1204::Update1714C0,function,custom(ecx),medium,n1_ai,calls vslot 8(0) when +0x19A8 set
0x00172780,CompareSortEntries,function,cdecl,medium,n1_ai,qsort comparator (flag then +4 then +0)
0x001746F0,CRoadSeg::Func1746F0,function,thiscall,medium,n1_ai,cross(up, 0x174740 vector) ret 8
0x00173C40,RoadRangeClear,function,custom(al edx stack),medium,n1_ai,no node of kind 5 in count nodes of track slot
0x00173C60,CRoadTrack::ClearAhead,function,custom(edi ecx edx),medium,n1_ai,loops over nodes flags&7==5
0x00174A50,CRoadSeg::IsBefore,function,custom(eax esi stack),medium,n1_ai,node a ahead of b on track (half length when looped)
0x00174FE0,RoadNextOnLink,function,custom(eax ecx edi),medium,n1_ai,follows link to next segment/node
0x00175360,CRoadSeg::Step,function,custom(eax ecx stack),medium,n1_ai,wraps 0x1752A0
0x00178190,CAIPlanner::UpdateRoadDistance,function,custom(ebx),medium,n1_ai,+0x1DC = 0x175930(seg +0x1D4, node +0x210, &+0x200)
0x00178AA0,CAIPathState::GetDirection,function,custom(ecx eax),medium,n1_ai,returns +0x70 or +0x10 by +0x151
0x0060EA2C,g_roadSegs,data,,medium,n1_ai,8-byte CRoadSeg table (id, track ptr) inside g_entityMgr
0x0040A8C0,g_vecUp,data,,medium,n1_ai,(0,1,0,0)

PACK CORRECTIONS / MISSING
- The pack called 0x178190's struct CAIBehaviour (aibehaviour.h); it is CAIPlanner (m_200, m_node210 match).
- Pack named 0x173c60 callers' `this` EDI as a track object; the pack had no type info for it (CFeIconCtx/CTexAnimSet matches are false).
- 0x1709f0/0x174740/0x175930/0x1752a0 conventions were in the pack; roles of args (node, seg pointer, out) had to be read from the disassembly.
- Pack gave the hidden-return pattern no hint for 0x178aa0 (out in EAX, this ECX, 4 dword moves).
