p87_ai report (src/ai/ai_016.cpp; progress ai_016: 9 -> 13/21 matching)

va         | size | status       | attempts | note
0x00174E70 | 0x61 | MATCH        | 2 | CRoadSeg::DistanceAtNode(float): (ushort)(unsigned)t via _ftol2, `int im1=i-1; lo=(im1>=0)?d[im1]:0`
0x00174610 | 0x64 | MATCH        | 6 | __stdcall AILaneRight0(ushort i, CAILaneView *v, CVec4 *out) CONV_STACK(out); `l = v->m_links->m_links + idx` then Vec4Sub of two inline g_pickupState[4] reads
0x00174680 | 0x65 | MATCH        | 2 | same, b halves, operands swapped (l[1]-l[0])
0x001785C0 | 0x66 | NONMATCHING  | 8 | all ops/regs equal; only the return-4 block position differs (orig: fail block right after test, success after)
0x00174F70 | 0x68 | NONMATCHING  | 6 | orig has seg=ESI, node=EDI, delta=DL arriving directly (no push esi/edi); ours EAX/EDX/CL + pushes
0x00178830 | 0x70 | MATCH        | 1 | CAIPathReset(path, v): this=EAX, v=ECX, stores in order, loop for 12 CVec4

New rules
- Free __stdcall (ushort i, T *v, out) with CONV_STACK(out) gives v=ECX,i=EAX only when written `unsigned idx=i; l = v->m_links->m_links + idx;` (base pointer + idx first); loading link indices into locals first flipped them to v=EAX,i=EDX.
- Two reads of a global pointer inside one expression (not a hoisted local) reproduces the original's late `mov ecx,[g_pickupState+16]` and avoids a spilled esi.
- tryfn.py output: the diff body is printed BEFORE its function's header line when it differs (after for MATCH none), easy to misread.

Split corrections: none.

Merge items (include/ai/airoad.h additions only)
- CRoadSeg gained members: DistanceAtNode(float) 0x174E70, StepLink(int,ushort*) 0x175020 (stand-in only), LanesAreSideBySide(ushort,int,ushort) 0x178310 (stand-in only).
- New: CAILaneLink/CAILaneLinks/CAILaneView, AILaneRight0/1, RoadLaneCheck (__stdcall), RoadAdvanceNode, CAIPathReset.
- Pack mislabelled 0x178830 as touching CAITuning: it is CAIPathState (planner+0x10) reset; offsets 0x154 int, 0x150/0x151 bytes, 0..0x150 zeroed.
- g_pickupState[4] is a CVec4* (point table), declared int[10] in worldenv.h.

Proposed symbols.csv rows
0x00174E70,CRoadSeg::DistanceAtNode,func,thiscall-eax,medium,p87_ai,distance at fractional node t; this=EAX t on stack ret 4
0x00174610,AILaneRight0,func,stdcall-reg,medium,p87_ai,lane edge cross up from link a halves; v=ECX i=EAX out stack
0x00174680,AILaneRight1,func,stdcall-reg,medium,p87_ai,same for b halves
0x001785C0,RoadLaneCheck,func,stdcall-reg,low,p87_ai,slot=AL; ClearAhead then LanesAreSideBySide else 4
0x00174F70,RoadAdvanceNode,func,custom,low,p87_ai,seg=ESI node=EDI delta=DL; wrap or step to neighbour seg
0x00178830,CAIPathReset,func,custom,medium,p87_ai,this=EAX v=ECX zeroes path state returns true
0x00175020,CRoadSeg::StepLink,func,custom,low,p87_ai,this=ECX link=EAX node stack ret 4 (undecompiled)

Pack gaps: 0x1785C0 pack showed callee ClearAhead as "regs[ecx edx edi]" correct; no search needed. Pack's "this" for 0x174610/0x174680 was ECX (ok). Nothing missing otherwise.
