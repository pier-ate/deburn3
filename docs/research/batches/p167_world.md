Batch p167_world

va | size | status | attempts | note
0x00188750 | 0x12e | MATCH | 4 | CScreenFade::Update (placeholder class, include/world/environment.h). Needed g_audio4D53AC/g_audio4AE1FC address-escaped in the driver, colour xyz stored before the a-computation, DrawScreenQuad stand-in (this=EAX, ret 8, ALIGN_NEED, uses this first).
0x001a5680 | 0x10f | NONMATCHING | 1 | CRoadNode::Init(const CNodeLinks*). Body same shape; this/links land in ECX/ESI because RefreshTimes (0x1a5790, NONMATCHING, this on the stack ret 0xC) has the wrong convention in this build (orig: this=EDI, ret 8).
0x001a68d0 | 0x15b | NONMATCHING | 8 | AssignLinkCars(CRoadNode*,int) (node=EDI, link=ESI). Convention, loop, ftol part match. Only the cursor update differs (orig stores cursor+1 in DL, reloads table for idiv, reloads table again for m_38 after null test, indexes [esi+edi]).
0x001a4540 | 0x16d | NONMATCHING | 7 | AxisAlignedRotation(const CVec4&, float) returns CMatrix: R = diag + skew with no cross term (axis must be axis-aligned). Same instructions; orig loads 1.0 into XMM1 first and computes t=1-cos before the negation, schedule/XMM homes differ.
0x0019f030 | 0x184 | NONMATCHING | 6 | BuildRouteFrame(w, a, b, out, ref): convention matches (w=EAX,a=EDX,b=ECX,out=ESI, ref stack), Normalise out of line via inline_depth(0); open-coded operator*(float) terms schedule differently.

Counts: 1 matched / 5 attempted / 5 assigned. trafficmodels stays 26/42 (no regression), environment 6/12 (was 5/11).

New matching rules
- A CMatrix/CVec4 temporary in HarnessEntry (e.g. `*(CMatrix*)c = F()`) puts the whole driver in aligned mode and regresses 5 unrelated matched callees (0x1a3970,0x1a0b00,0x1a5fe0,0x1a5880,0x1a5c70). Put it in a static __declspec(noinline) helper called from HarnessEntry.
- A stand-in whose `this` is first used late gets this on the stack (push 0x...): use `g_sink = (int)this;` as the first statement (DrawScreenQuad stand-in).
- A hoisted-constant load/order difference at function entry (mulss mem operand vs mov ecx) is fixed by address-escaping the global in the driver (g_audio4AE1FC); same for g_laneCars (orig loads it first and spills it; unescaped it is rematerialised from the global).
- A `if (c <= 0) {fail} else {...}` layout where the fail block comes first with `xor eax,eax` and a `test eax; jne` null check afterwards = a forceinline helper returning the pointer (0 on fail); gives the right block order (AssignLinkCars TakeTable).
- A function that out-lines CVec4::Normalise (0x11640) but inlines operator*(float) cannot be written with inline_depth(0) without changing the multiply schedule; inlsweep.py finds no T for 0x19f030. Needs the permuter or another trick.

Split corrections: none.

Merge items (include/ additions only)
- include/world/environment.h: added struct CScreenFade {m_time, m_duration, m_mode; Update()} (0x188750, placeholder name; caller 0x17F7E0 passes a screen-effect object).
- include/world/roadnet.h: added `bool CRoadNode::Init(const CNodeLinks *links);` (0x1A5680).
- Non-static functions defined in src/world/trafficmodels.cpp with no header declaration yet (declared in harness/world/trafficmodels.drv.cpp only): AssignLinkCars(CRoadNode*,int) 0x1A68D0; CMatrix AxisAlignedRotation(const CVec4&,float) 0x1A4540; void BuildRouteFrame(const CVec4*,const CMatrix*,const CMatrix*,CMatrix*,const CVec4*) 0x19F030. Owner of world/trafficnode.h should declare them. CNodeLinks::m_pad0C is really a flags byte (test al,3 at +0xC): rename to m_flags0C.
- CRoadNode m_pad44 region: +0x48..0x98 is four 0x14-byte records (dwords +0, +8, +0xC zeroed by Init); +0x94/+0x98 zeroed too.

Proposed symbols.csv rows
0x00188750,CScreenFade::Update,function,custom(eax=this),medium,p167_world,per-frame screen fade pulse (modes 1,2); calls CGraphicsManager::DrawScreenQuad
0x001A5680,CRoadNode::Init,function,custom(eax=this edx=links),medium,p167_world,zeroes schedule/cursor state then RefreshTimes(0,false)
0x001A68D0,AssignLinkCars,function,custom(edi=node esi=link),medium,p167_world,assigns node link+distance table to queued cars up to the node position
0x001A4540,AxisAlignedRotation,function,cdecl(eax=ret slot; stack axis*,radians),medium,p167_world,axis-angle matrix without cross terms
0x0019F030,BuildRouteFrame,function,custom(eax=w edx=a ecx=b esi=out; stack ref),medium,p167_world,weighted position row + normalised forward/up/right rows

Context pack gaps
- ctxpack lists 0x1a5680's callee RefreshTimes as "can be included as the real callee" although it is NONMATCHING with the wrong convention, which blocks Init; flag that.
- Pack gave no hint that the 0x19f030 operands are CMatrix pointers (needed to search matrix.h/vec4.h by hand); a "CMatrix/CVec4 helpers" line from the movaps+shufps pattern would help.
- inlsweep.py needs the function to exist in src; the pack could say so.
- tryfn.py/harness --only prints all functions' diffs; I used a local filter script (build/agent_p167_world/run.sh).
