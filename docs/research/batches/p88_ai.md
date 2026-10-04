p88_ai report

va         | size | status        | attempts | note
0x00171650 | 0x76 | MATCH         | 3 | C_vt_003B1204::Slot8; param is bool (passes the raw dword to 0x18E6B0); SetMasterMatrix stand-in via address-taken __fastcall sink (src=ECX, h=EDX)
0x001744F0 | 0x82 | NONMATCHING   | 8 | ours gets and-esp,-16 frame, out on stack, v=ECX; original frameless leaf v=ESI out=EDI
0x00174580 | 0x82 | NONMATCHING   | (shared with 4F0) | same as 0x1744F0, negated
0x001748D0 | 0x85 | MATCH         | 1 | CAILaneView::SegLength(unsigned short) this=ECX i=EAX; d.y=0; inline CVec4::Length
0x001781C0 | 0x89 | MATCH         | 5 | CAIPlanner::PointAlong(node, dist, out); this=EDI node=ESI
0x00178100 | 0x8d | MATCH         | 3 | CAIPlanner::SetAheadPoint(node, out); this=EAX node=ESI(fwd)

New matching rules
- A callee called out of line though it is a header inline (CVec4::Normalise 0x11640) can be forced with `#pragma inline_depth(0)` around the caller, but then ALL inline helpers (Vec4Sub, operator=, operator*) go out of line too: write the rest as raw intrinsics (.v) instead.
- Reload of a member the compiler CSE'd (original reloads [this+0x1D4] after an opaque call): `*(T *volatile *)` on the second use; but keep the FIRST load non-volatile or the register choice changes.
- Storing -1 into a signed char and a short slot shares one `or eax,-1`; original `mov byte,0xFF / mov word,0xFFFF` = unsigned stores (cast the destination to unsigned char / unsigned short).
- Operator order: `CVec4 t; t.v = _mm_mul_ps(d.v, _mm_load1_ps(&s)); out->v = _mm_add_ps(t.v, a.v);` reproduces the original scheduling; direct nested intrinsics or a separate __m128 splat local load d early.
- Any named __m128/CVec4 local assigned in two branches gives an `and esp,-16` frame in ours (0x1744F0): unsolved.

Split corrections: none.

Merge items
- include/ai/aidriver.h: C_vt_003B1204::Slot8(int a) changed to Slot8(bool restart) (needed: original passes the raw bool dword). Stand-ins updated: harness/ai/ai_014.drv.cpp, harness/vehicle/vehiclemodel.drv.cpp, harness/ai/C_vt_003B1204.drv.cpp (removed old one).
- include/ai/airoad.h: added CAILaneView::SegLength, AILaneRight2, AILaneRight3.
- include/ai/aiplanner.h: added CAIPlanner::PointAlong, SetAheadPoint.
- src/ai/C_vt_003B1204.cpp now includes vehicle/vehiclemodel.h and vehicle/playercar.h.

symbols.csv rows
0x00171650,C_vt_003B1204::Slot8,function,thiscall,high,p88_ai,virtual slot 8; ret 4 bool restart
0x001744F0,AILaneRight2,function,custom(eax=i;esi=view;edi=out),medium,p88_ai,right vector of lane link; returns true if link ends distinct
0x00174580,AILaneRight3,function,custom(eax=i;esi=view;edi=out),medium,p88_ai,negated AILaneRight2
0x001748D0,CAILaneView::SegLength,function,custom(ecx=this;eax=i),high,p88_ai,flat (y=0) length of lane link i
0x001781C0,CAIPlanner::PointAlong,function,custom(edi=this;esi=node)+ret 8,high,p88_ai,point dist*len along current link
0x00178100,CAIPlanner::SetAheadPoint,function,custom(eax=this;esi=node)+ret 4,high,p88_ai,clamp 0.4..0.6 of DistanceToCarSegFwd then PointAlong into +0x200

Pack corrections
- 0x178100 pack said arg1 is a plain stack param; it is the out CVec4* (callers pass &planner->m_200); ESI is the node forwarded to 0x1781C0.
- 0x1781C0 this is CAIPlanner (EDI), field +0x1D4 is a CAILaneView*.
- Pack did not list that 0x171650's callee 0x18E6B0 is reached with this=a different class (C_vt_003B11C8) via cast.
