Batch p135_race report

va         | size  | status         | attempts | note
0x00163E70 | 0xf4  | NONMATCHING    | 8        | CFlowRecord::Setup (this=ECX). Only scheduling: orig has lea eax,[ecx+0x60] before the 0x2c store and loads 10.0 after it; three pair-store lea/mov interleaves differ. Permuter candidate.
0x00166DA0 | 0x101 | NONMATCHING    | 4        | CFlowPartState::Func_166DA0(bool a, CFlowSnapshot *snap, bool b), returns float. Part arrives EDX (copied) not ESI-direct; planes address kept in ESI where orig re-leas it per use.
0x00164FB0 | 0x113 | NONMATCHING    | 4        | CFlowRecord::Func_164FB0(float dt). Same code; zero register is EBX (hoisted at entry, cmp al,bl) vs orig ESI created before the loop only (imm stores, test al,al early), car in ESI vs EBX.
0x00164480 | 0x11c | MATCH          | 3        | FlowSegDist (stdcall free fn; a=EAX b=ECX c,d stack, outT=EDI, outDist=ESI)
0x00164C80 | 0x129 | NONMATCHING    | 5        | CFlowRecord::Func_164C80(query, b). Frame 0x54 vs 0x44: ctx struct not sharing the negation temp slot; Query stand-in takes ctx on the stack (orig EDX).
0x00167AA0 | 0x138 | not-attempted  | 0        | batch tool-call budget exhausted (CPlayerFlow leave-states loop; needs __allshl stand-in)

New matching rules
- A callee in another module that the original caller treats as clobbering all XMM (NormaliseLength 0x2C0D0 inlined-like spill of a live CVec4 across the call, e not kept in xmm4): the real body in the harness lets the caller allocate xmm4 and skip the spill. Use a stand-in that calls g_fp() (clobbers everything) with ALIGN_NEED(); harness/race/race_001.vec.cpp. This is what made FlowSegDist (0x164480) match. The real body is NOT a faithful stand-in when the original spills.
- New HarnessEntry cases that call aligned (and esp,-16) targets must go through ALIGN_UNTRUSTED_CALL with static globals for the arguments; calling them directly from HarnessEntry drifted two matched functions in the TU (0x165940 Update, 0x163F70 Begin: epilogue pop order and ecx/edx swaps). A direct call is fine for FlowSegDist (an inlined ALIGN_UNTRUSTED_CALL helper dropped the symbol).
- Stand-in for a leaf whose `this` the caller keeps in ECX across the call: do not call g_fp() (it clobbers ECX); only `g_sink <<= (int)this`. But this breaks nothing only if no already-matching caller relies on the clobber: Begin (0x163F70) needs the g_fpd() clobber in the CSphereTree::Init stand-in (restored).
- Declaring `this`-pinned params: a member whose `this` lands in EDX/EDI instead of the original ECX/ESI cannot be fixed by swapping which class owns the method when the problem is the callee-saved count (part used once per branch after the call).

Split corrections: none.

Merge items (include/): added only
- include/race/flowrecord.h: CFlowRecord::Setup(), Func_164FB0(float), Func_1645A0(), Func_164C80(const CVec4*, const void*); CFlowPartState::Func_166DA0(bool, CFlowSnapshot*, bool); free decl FlowSegDist(...) __stdcall.
- New harness file: harness/race/race_001.vec.cpp (NormaliseLength stand-in; ALL other TUs that already use NormaliseLength stand-ins are unaffected).
- Stand-ins added to harness/race/race_001.standins.cpp: FlowQueryCb (0x164AD0), CFlowRay::Reach (0x164DB0), SphereTest/Visit/Query copies, CFlowRecord::Func_1645A0, CSphereTree::Update (this=EBX), BuildFrustumPlanes (cam=ECX, window=EDX, out/off/near/far stack).
- src/race/race_001.cpp now includes cg1/frustum.h.

Proposed symbols.csv rows (only addresses not already in the file; verify)
0x00163E70,CFlowRecord::Setup,function,thiscall(ecx),medium,p135_race,sphere-tree level radii + 10 node leaf slots; called from CB3World::Construct for each record
0x00164480,FlowSegDist,function,stdcall(a=eax;b=ecx;c,d stack;outT=edi;outDist=esi),medium,p135_race,squared distance to the line through a->b and param along it; matches in harness
0x00164C80,CFlowRecord::Func_164C80,function,member(this=eax;ret 8),low,p135_race,frustum/query best weight; replay path tries reversed near plane first
0x00164FB0,CFlowRecord::Func_164FB0,function,member(this=eax;ret 4),medium,p135_race,per-frame record update: drop/score/reseat entries then Update + FlowResetWeights
0x00166DA0,CFlowPartState::Func_166DA0,function,member(this=esi;a=eax;snap=ecx;ret 4),low,p135_race,builds frustum from snapshot fov and queries weights
0x001645A0,FlowRecord_Func_1645A0,function,member(this=eax),low,p135_race,called by 0x164FB0; calls 0x164480; big (0x7a4 frame); not decompiled
0x00164AD0,FlowQueryCb,function,cdecl(node;result;box;ctx),low,p135_race,query callback used by 0x164C80
0x00164DB0,CFlowRay_Reach,function,member(this=esi;ret 8),low,p135_race,reads dir via [esi]; compares against g_slotCars-like table at 0x734fc0; not decompiled

Context pack gaps
- 0x164480 ctxpack gave no signature for outputs: ESI/EDI are float* outputs (callee-saved params read only through [esi]/[edi] stores); pack should flag stores through ESI/EDI at entry as out-pointers.
- Pack listed BuildFrustumPlanes as having a convention cam=ECX window=EDX but the header draft decl puts out first; stack arg order had to be reconstructed by hand (out=stack+4, offset=stack+8, near, far).
- Callee 0x164DB0/0x164AD0/0x1645A0 had no stand-ins and no decls; pack should say callbacks passed in ECX to Query are SphereQueryFn.
- "Callers push ecx/edx" style hints did not tell that the Query callee's ctx should be EDX; original Query in this TU's stand-in came out stack-ctx despite being an identical copy of the matched body (caller-alignment context unexplained).
