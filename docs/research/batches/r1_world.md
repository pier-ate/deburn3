r1_world report (src/world/trafficmodels.cpp, 12 assigned functions)

RESULT: 7 MATCH / 5 NONMATCHING / 0 not-compiling / 0 not-attempted. (Harness MATCH is per-function evidence only.)
TU progress: world\trafficmodels.cpp 14/25. The 7 functions that matched before are unchanged; the 4 earlier NONMATCHING ones were not touched.

TABLE
va         | size | status        | attempts | note
0x001A2860 | 0x46 | MATCH         | 7 | CTrafficWorld::SetLaneByKey(keyA,keyB,slot): this on the stack (CONV_STACK_THIS), ret 0x10. A __stdcall free function with the same body loaded slot before world; the member form matched.
0x001A5F40 | 0x47 | MATCH         | 2 | CTrafficNode::GetTypeInfo(): returns unsigned __int64 (EDX:EAX), an entry of g_trafficWorld.m_data selected by the first set bit of m_links->m_flags. Load g_trafficWorld.m_data BEFORE m_links->m_flags (fixes ECX/EDX).
0x001A5F90 | 0x4a | NONMATCHING   | 8 | CSpawnWeights::Pick (weighted pick over 8 byte weights at +8, r = rand % 100). Loop matches; only the inline RNG step differs (R-RNG).
0x001A5D70 | 0x4e | MATCH         | 1 | CTrafficNode::Clear(): zero four arrays, 4x7 dword blocks, m_links.
0x001A4420 | 0x62 | NONMATCHING   | 8 | AddDriverToBatch(driver,id,batch), cdecl. 3 lines differ: original stores row 0 through the folded [ecx+eax+0x7D0] address BEFORE the dst lea; mine does the lea first. A dead CVec4 temp gives the ebp / and esp,-16 frame and the repeated count reloads.
0x001A6610 | 0x64 | MATCH         | 3 | CTrafficNode::CanUse(link,side,point): this=EDX, point=ECX, ret 8. m_links->path is an INT table (R-INTTABLE); tail must be `if (TestEdgeBit()) return false; return true;`.
0x001A6860 | 0x67 | MATCH         | 2 | CTrafficNode::NextTable(base,off,minus,out*): early `if (count <= 0) { *out = 0xFF; return 0; }` first, then the body.
0x001A0B00 | 0x6c | MATCH         | 2 | UpdateLaneLink(path=EAX, off=EDX, car=ESI). Needs the 0x1A1000 stand-in declared (car, int v, uchar *p4c, uchar *p48, entry): the declaration order decides which lea comes first (R-ARGORDER).
0x001A5DC0 | 0x6c | NONMATCHING   | 8 | CTrafficNode::RandomTime(group,slot,add). The x87 tail matches (R-FOLD). Differs only through the RNG step: original uses only EAX/ECX so `this` stays in EDX (ret 0xC); mine uses EDX, so `this` goes on the stack (ret 0x10).
0x001A6590 | 0x79 | NONMATCHING   | 8 | CTrafficNode::PickSlot(group, scale). Same RNG-step difference; the sum loop (i==0xB skip, 6 entries, return 1) matches.
0x001A5FE0 | 0x86 | MATCH         | 2 | CTrafficNode::StepLinks(a,b): this on the stack, ret 0xC. Needs a 0x1A6070 stand-in declared RunLink(link=EBX, node=EDI, pos=EAX, point=EDX, 4 stack); node declared BEFORE pos so the caller sets eax before edi.
0x001A5880 | 0x90 | NONMATCHING   | 8 | CTrafficNode::UpdateLinks(all=AL, a, b, float c, flag). 3 lines differ: original emits `push esi` (node for the 0x1A5C70 call) before the frozen-flag `jne`; mine pushes after the join. UNTRIED idea (budget spent): declare the AdvanceLink stand-in as (link, t, node) so the node argument is evaluated first (see R-ARGORDER).

NEW MATCHING RULES / FINDINGS
R-RNG (open; hits 0x1A5F90, 0x1A5DC0, 0x1A6590, and earlier 0x1A9040 / 0x8D630): the game's inline CRandom step on the global g_trafficRandom (0x649B28) is scheduled movsx ecx,[a+2]; mov eax,[a]; shl eax,16; add eax,ecx; mov ecx,[b]; add eax,ecx; add ecx,eax, i.e. high half first and only EAX/ECX. Rejected: CRandom::Int(); the explicit `a=(a<<16)+(a>>16)+b; b=a+b` in both operand orders; (short)((unsigned)a>>16) forms; a hi local; ((short*)&a)[1]; a CRandom* local; moving the other arithmetic before it. All give `mov edx,[a]; mov ecx,[b]; movsx eax,[a+2]` (three scratch registers). Consequence: a function with the step loses EDX, so a `this`/parameter the original keeps in EDX is stack-homed in ours.
R-STACKTHIS: a member with CONV_STACK_THIS + CONV_STACK params loads its stack args in a different order than a free __stdcall function with CONV_STACK params (0x1A2860: member matched after 6 stdcall variants failed).
R-FOLD: VC7.1 /O2 factors `(x*base)*0.3f + base` into `(x*0.3+1)*base`; a separate statement `float j=(r+r)*base; return j*0.3f+base+add;` stops it.
R-INTTABLE: an index read from an int table and compared with 0xFF gives `cmp eax,0xFF` and `imul eax,eax,0x4C` with no movzx; going through GetTrafficPath(unsigned char) gives `mov al,[..]; cmp al,0xFF; movzx`. Write `int idx = ...; p = idx==0xFF ? 0 : &g_trafficPaths[idx];`.
R-ARGORDER: the DECLARATION order of a stand-in's register parameters decides the order of the caller's argument setup (`lea`/`mov`). RunLink(link,node,pos,point) vs (link,pos,point,node) flipped `mov eax,esi`/`mov edi,ebp`; CarCheckLane (.., p4c, p48, ..) vs (.., p48, p4c, ..) flipped two leas.
R-STANDIN-RECIPE: to keep ECX out of a stand-in's parameters (original reads only EAX/EDX/EBX/EDI) start with a variable shift `g_s2 = g_sh1 << g_sh2;` then use both scratch params arithmetically (`g_s3 = pos - point; g_s2 += point;`); a param used only in a plain copy to a global is stack-homed. Long-lived params need >=2 uses after EACH opaque call, and the loop must not be strength-reducible (pass them to a volatile function pointer). A byte-typed stand-in param goes to the stack (CarCheckLane v must be int).
The 0x1A1000 stand-in was written from the Ghidra body (random draw, three-way pick scaling car+0x24); its convention is SAME as the original.

SPLIT CORRECTIONS
None. All 12 functions are inside tu 513 (0x19EBA0-0x1A6B40).

NEW FILES / EDITS
include/world/trafficnode.h (new): CTrafficNode (0x118-byte road node), CNodeLinks, CSpawnWeights, CMatrix3, CDriverBatch, CLaneInfo/CLaneEntry/CPathLanes, declarations of AddDriverToBatch, UpdateLaneLink, CarCheckLane, RunLink, AdvanceLink.
harness/world/trafficmodels.standins.cpp (new): StepLink 0x1A5910, AdvanceLink 0x1A5C70, RunLink 0x1A6070, CarCheckLane 0x1A1000 (all convprobe SAME), plus a copy of CRoadNetwork::FindLinkAfter 0x19E640.
harness/world/trafficmodels.drv.cpp: calls for every new target appended to HarnessEntry, plus the tables they use.
src/world/trafficmodels.cpp: 12 functions added.
Run: python tools/harness.py src/world/trafficmodels.cpp harness/world/trafficmodels.drv.cpp harness/world/trafficmodels.standins.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --show

MERGE ITEMS (header owners)
1. include/world/trafficnet.h (ADDED only): `void SetLaneByKey(int keyA, int keyB, int slot);` in CTrafficWorld. The field it writes (world+0x34420, int[] by slot) is reached by pointer arithmetic and sits inside m_pad117E4; the owner should add a named field.
2. CTrafficNode (new) is the same object as world/roadnet.h's CRoadNode (0x6137E4, 0x118 bytes). Its +0x40 pointer is really CNodeLinks (int path[], int point[], numLinks +8, flags byte +0x0D). Merge the two views.
3. CTrafficPath (trafficlight.h) records also carry numLanes (+0x49) and lane ids (+0x36...), declared here as CPathLanes. FindLinkAfter's "CJunction" (+0x48 numLinks) is also this 0x4C-byte record.
4. CTrafficData (trafficnet.h) starts with 5 eight-byte entries selected by CNodeLinks::m_flags bits 0-4 (GetTypeInfo).
5. core/random.h owner: R-RNG above.
6. 0x1A6070, 0x1A5C70, 0x1A5910 and 0x1A1000 remain undecompiled (stand-ins only).

PROPOSED symbols.csv ROWS
0x001A2860,CTrafficWorld::SetLaneByKey,func,"this on stack ret 0x10",matched,src/world/trafficmodels.cpp,"g_laneKeys (0x4D2408 pairs) -> g_laneValues (0x4D2A08) into world+0x34420[slot]"
0x001A5F40,CTrafficNode::GetTypeInfo,func,"this=eax ret edx:eax",matched,src/world/trafficmodels.cpp,"8-byte entry of g_trafficWorld.m_data chosen by links flags"
0x001A5F90,CSpawnWeights::Pick,func,"this=esi ret al",likely,src/world/trafficmodels.cpp,"NONMATCHING RNG step; weighted pick of 8 byte weights"
0x001A5D70,CTrafficNode::Clear,func,"this=esi",matched,src/world/trafficmodels.cpp,
0x001A4420,AddDriverToBatch,func,"cdecl 3 stack",likely,src/world/trafficmodels.cpp,"NONMATCHING 3 lines; appends driver matrix rows 0-2 and an id to a batch (count at +0x9B0)"
0x001A6610,CTrafficNode::CanUse,func,"this=edx point=ecx stack link,side ret 8",matched,src/world/trafficmodels.cpp,
0x001A6860,CTrafficNode::NextTable,func,"this=esi eax=base ecx=offset edi=out stack minus ret 4",matched,src/world/trafficmodels.cpp,
0x001A0B00,UpdateLaneLink,func,"eax=path edx=offset esi=car",matched,src/world/trafficmodels.cpp,
0x001A5DC0,CTrafficNode::RandomTime,func,"this=edx stack group,slot,add ret 0xC ret st0",likely,src/world/trafficmodels.cpp,"NONMATCHING RNG step"
0x001A6590,CTrafficNode::PickSlot,func,"this=esi edx=group stack scale ret 4",likely,src/world/trafficmodels.cpp,"NONMATCHING RNG step"
0x001A5FE0,CTrafficNode::StepLinks,func,"this on stack ret 0xC",matched,src/world/trafficmodels.cpp,
0x001A5880,CTrafficNode::UpdateLinks,func,"this=esi al=all stack a,b,c,flag ret 0x10",likely,src/world/trafficmodels.cpp,"NONMATCHING push esi placement"
0x001A1000,CarCheckLane,func,"ecx=car edx=v ebx=p4c edi=p48 stack entry ret 4",likely,harness/world/trafficmodels.standins.cpp,"not decompiled; random pick over lane-entry percentages"
0x001A5C70,CTrafficNode::AdvanceLink,func,"stack node ret 4 ebx=link xmm0=t",likely,harness/world/trafficmodels.standins.cpp,"not decompiled"
0x001A5910,CTrafficNode::StepLink,func,"this=eax stack link,a,b,c ret 0x10",likely,harness/world/trafficmodels.standins.cpp,"not decompiled"
0x001A6070,RunLink,func,"ebx=link edi=node eax=pos edx=point 4 stack ret 0x10",likely,harness/world/trafficmodels.standins.cpp,"not decompiled (0x51D bytes)"
0x004D2408,g_laneKeys,data,,likely,src/world/trafficmodels.cpp,"128 pairs of ints"
0x004D2A08,g_laneValues,data,,likely,src/world/trafficmodels.cpp,"128 ints"
0x00625BAC,g_laneEntries,data,,likely,src/world/trafficmodels.cpp,"8-byte lane entries {int; CLaneInfo*}"
0x00752D80,g_trafficFrozenFlag,data,,guess,src/world/trafficmodels.cpp,"byte; selects the fixed step in UpdateLinks"
