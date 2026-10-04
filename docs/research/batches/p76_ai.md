p76_ai report (TU src/ai/ai_016.cpp; progress.py ai_016: 9/15 matched, was 8/9; no regression)

va | size | status | attempts | note
0x00174880 | 0x4c | MATCH | 2 | AILaneRight = Vec4Cross(v, g_vecUp) (operands reversed vs Func1746F0 0x1746F0 which is Vec4Cross(g_vecUp, v)); cast lane to CRoadSeg* and call Point
0x00175250 | 0x50 | NONMATCHING | 4 | CRoadSeg::StepSeg(node, link), this=ESI, node=EDI, ret 4. Only schedule: original stores id byte first and loads node with xor eax,eax / mov ax,[edi]; ours movzx + later byte store
0x00174A90 | 0x52 | NONMATCHING | 5 | CRoadSeg::Span(a,b) this=ECX a=EDX b=ESI; same ops, original zero in xmm2 with if/else layout (jns), ours hoists zero copy
0x001782B0 | 0x53 | NONMATCHING | 2 | CAIPlanner::DistanceToCarSeg; this=ECX in original, EAX ours; PIN_METHOD gives ECX but float goes ST0
0x001787D0 | 0x56 | NONMATCHING | 4 | CAIPlanner::UpdateDriftFlag; original keeps zero in EDX (cmp ecx,edx; mov [..],dl)
0x00178250 | 0x57 | NONMATCHING | 3 | CAIPlanner::DistanceToCarSegFwd; 4-line schedule diff only (permuter candidate)

New rules
- Check which operand of Vec4Cross is loaded first: movaps xmm0,[local] after the global load means a=local (cross(v, up)); reversed operands give swapped xmm0/xmm1 only.
- A CVec4 local copied from memory via `CVec4 pos = *(CVec4*)p` reproduces the 4 dword moves into a 16-aligned slot (the 0x178250/0x1782B0 locals sit at aligned offsets).

Split corrections: none.

Merge items (header additions only)
- include/ai/aiplanner.h: CAIPlanner::UpdateDriftFlag, DistanceToCarSeg, DistanceToCarSegFwd declared.
- include/ai/airoad.h: CRoadSeg::DistanceTo (0x175860 stand-in, this=EDI node=EAX, ret 4), Span, StepSeg.
- src/ai/ai_016.cpp declares file-local stand-in callee RoadStepFind (0x175190, __stdcall 5 args, ret 0x14); stand-in lives in harness/ai/ai_016.drv.cpp.
- harness/ai/ai_016.drv.cpp now defines g_aiTuning and includes ai/aiavoidance.h.
- AILaneRight is defined here as the declared __stdcall (aiavoidance.h:65); ai_014's stand-in unchanged.

symbols.csv rows
0x00175250,CRoadSeg::StepSeg,function,custom(this=ESI;node=EDI;ret 4),medium,p76_ai,steps seg/node along a link; calls 0x175190
0x00174A90,CRoadSeg::Span,function,custom(this=ECX;a=EDX;b=ESI),medium,p76_ai,track distance between nodes
0x001782B0,CAIPlanner::DistanceToCarSeg,function,custom(this=ECX),medium,p76_ai,CRoadSeg::DistanceTo(node, car+0x204 ptr +0x30)
0x001787D0,CAIPlanner::UpdateDriftFlag,function,custom(this=EAX),medium,p76_ai,sets byte +0x212
0x00178250,CAIPlanner::DistanceToCarSegFwd,function,custom(this=EAX),medium,p76_ai,CRoadSeg::Distance(node,pos,0)
0x00175190,RoadStepFind,function,stdcall(5 args ret 0x14),low,p76_ai,not decompiled
0x00175860,CRoadSeg::DistanceTo,function,custom(this=EDI;node=EAX;ret 4),low,p76_ai,not decompiled

Pack gaps: none significant; ctxpack did not say that the 0x174880 callee order of Vec4Cross operands could be read from the xmm load order.
