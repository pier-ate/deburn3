p323_phys report

va        | size  | status                  | attempts | note
0x001314D0| 0x2ad | not-attempted           | 0        | decoded only (see notes); needs stand-ins for 0x127340/0x127cc0/0x128180 and a 16-buffer frame
0x00130700| 0x2e9 | NONMATCHING (TriProject)| 7        | convention (n=EAX v2=EDX v1=ESI out=EDI, p/v0/maxSq stack via CONV_STACK) and all maths match; only scheduling/regs differ (see annotation).
0x00129D00| 0x2ed | NONMATCHING             | 6        | calls/constants/flow/convention match; spill slots swapped, pose pointer hoisted before 0x129640 calls
0x001868A0| 0x308 | not-attempted           | 0        | decoded only (see notes)

Counts: 0 matched / 2 attempted / 4 assigned. Progress.py physics_002: 13/37 (no regression; 2 new annotated NONMATCHING functions).

Changes
- src/physics/physics_002.cpp: TriProject (0x130700) defined (hand-expanded macros TRI_DOT/TRI_CROSS/TRI_SCALE under inline_depth(0), Normalise and operator-= left out of line); CPartFx::Func_129D00 defined (hand-asm ClampF expansion, marked HAND-ASM; per-row PF_ROWS copies); extern g_partAngleAxis2 (0x40AF80).
- harness/physics/physics_002.standins.cpp: REMOVED the TriProject stand-in (+ FSinkTri helper) and the Func_129D00 stand-in (now real); ADDED stand-ins CTrackAudio::Func_14D8A0 (this=EAX, 3 stack dwords, ret 0xC) and Func_129640 (m=EAX, angle=XMM0, slot/axis/flag stack, ret 0xC, ALIGN_NEED). Removed text saved in build/agent_p323_phys_standin_removed.txt.
- harness/physics/physics_002.drv.cpp: defines g_partAngleAxis2.
- include/physics/partfx.h: ADDED `CMatrix __stdcall Func_129640(const CMatrix *m, float angle, const CVec4 *axis, int flag);`

New matching rules / findings
- Under #pragma inline_depth(0) a `static __forceinline` helper is NOT inlined (DotX/CrossX/ScaleX stayed out of line, as did a static inline FindPartId and header inline ClampF/At<>()). Expand by hand with macros (locals declared in the macro block keep the `lea reg,[esp+0xc]; movss [reg],x` store/reload of the game's Dot/operator* helpers) or hand-asm (allowed there, mark HAND-ASM).
- Under inline_depth(0) CMatrix::operator= is a call: copy rows through `.v` (PF_ROWS macro); reading the rows from `Func_X(...).row` makes the compiler read through the returned EAX like the game, but it also hoists the destination pointer before the call (the game reloads m_pose after the call).
- Three-value min/max clamp from inline asm: locals order x, hi, lo gives slots x=0x1c, lo/hi swapped vs `lo, hi` declaration.
- TriProject structure (0x130700): c=(v0+v1+v2)*0.3333f; dist=(p-c).n; if dist^2>maxSq return false; q=p-n*dist; *out=q; picks edge (a,b) by three signed tests cross(vi-c,n).(q-c) (>0 tests: v0 -> v1 -> ...), then if (q-a).e<=0 *out=a; else if (q-b).e>=0 *out=b; else m=normalise(n x e); d=(q-a).m; if d>0 *out -= m*d. The game's two vertex returns share ONE `movaps [edi],xmm3` tail (picked vertex kept in xmm3); every attempt to share it (pt variable, goto) shifted all xmm numbers by one.

Notes for the not-attempted functions
- 0x1314D0 (this=ESI hull {tris,+4 planes,+8 verts,+0x18 numVerts,+0x19 numTris}, stack: [ebp+8]=obj, [ebp+0xc]=source verts, ret 8, frame 0x2f8 with and esp,-16): (1) copies numVerts CVec4 from [ebp+0xc] into hull->verts; (2) per triangle: n=cross(v1-v0,v2-v0) normalised (fallback (0,0,1) when |n|^2 < 2.3283064e-10 at 0x3B191C; uses rsqrt-free divss via 0x3832AC=1.0), stores n.xyz into planes[tri] and w = 0 - n.v0; (3) calls 0x130c80 with edx=obj and 18 stack args (source verts, hull, then 16 pointers to 0x1c-byte-stride stack records at esp+0x84.. step 0x1c), then 0x127340(eax=&local+0x244? ecx=0x478A48, stack obj+0x28), 0x127cc0(eax,edx=0x478A48), 0x128180(eax=result,edx=0x478A48); stores &local to 0x478A48 and hull to 0x478A4C (g_random478A38+0x10/+0x14 per pack, probably a different object). Called only from 0x12E4D0 (site 0x12EB75: esi=[edi+0x1c]+0x220 hull, push 0x5A8120, push edi).
- 0x1868A0 (this=EBX=CCoronaFx*, stack [ebp+8]=SFxHitCar*, ret 4; car at +0x160 (24 dwords copied, rep movsd), +0x204 m_vecs->+0x30 position, +0x194 intensity): copies car state to a local; computes dot((0,1,0)*scale..., car+0x170)>0.866 (0x3A360C) -> spawn path: draws a random number from fx+0x64558/+0x6455C (additive generator `a=(a<<16)+(a>>16)... ; b+=a` stepped once, converted via fild with the +4.29497e9 unsigned fix-up, scaled by g_breakerRandScale 0x54F46C and g_fxSparkKinds+0xC 0x41A520 (0.15) and 0.5), adds a vector to the spark position and calls CScrapeEmitter::AddPoint (0x44EF0: edx=fx+0x5B9B0 scrape mgr, edi=car+0x290 emitter, 4 stack args). Then VelocityAt (0x1066A0) twice: speed = |v|; if car+0x2BA==2: n = -(v2) (inline-asm CVec4 operator-, sign mask 0x80000000), if dot(v1,-v2)<0.707 (0x3B1A20) and speed>1750 (0x3B1D18): *(float*)(+0x28)=0.75 (0x3A55F8); FxPoints180650(eax=car->+0x2B0->+0xCC0 +0x5C, ecx=&pts); FxSpawn 0x183140 twice (ecx=3 and ecx=1; args fx, ..., 75.0f(0x42960000), 0) and FxSpawnSteam 0x1820D0 (eax=2; ..., 8.0f(0x41000000), ..., 1.0f(0x3F800000), 0,0); finally always SFxHitCar::Func_187E40(this=EAX=car, arg=fx, tbl=&g_fxTable60DFD0). Callers: 0x1839E0 only (site 0x183B4C: push ebx; mov ebx,[esp+0x1c]).

Split corrections: none found.

Merge items (header owners)
- include/physics/partfx.h: added Func_129640 declaration (end of file, before #endif).
- src/physics/physics_002.cpp defines `CVec4 g_partAngleAxis2` as extern only: the final link / ltcgfull needs a definition of g_partAngleAxis2 at 0x0040AF80 (the second vector after g_partAngleAxis 0x40AF70; its value is unknown, the harness uses (0,0,1,0)... actually (0,1,0,0)-style placeholder).
- Func_129D00 passes `duration` bits as `void *x` to CTrackAudio::Func_14D8A0 (existing declaration); a float parameter would be cleaner.

Proposed config/symbols.csv rows (check existing first)
0x00130700,TriProject,function,stdcall-custom(n=EAX;v2=EDX;v1=ESI;out=EDI),medium,p323_phys,project point onto triangle plane and clamp inside; nonmatching
0x00129640,Func_129640,function,stdcall-custom(m=EAX;angle=XMM0),medium,p323_phys,matrix rotated by angle about axis; ret 0xC; not decompiled
0x0040AF80,g_partAngleAxis2,data,,low,p323_phys,second axis vector after g_partAngleAxis (0x40AF70)

Pack gaps (for tools/ctxpack.py)
- Pack lists 0x129640's callee data but not that it needs a new stand-in/decl (no stand-in; pack said "no decl"): fine, but the pack could print "needs a stand-in" for undecompiled callees that are not in the harness.
- tryfn.py output starts with the whole TU's diff; the target's block is the one printed just BEFORE its heading line (heading follows the body); an index of line numbers per target would save searching.
- The pack did not say that 0x40AF80 (push 0x40af80) is a separate data object from g_partAngleAxis.
- Pack's 0x1868A0 lists no stand-in for 0x183140; 0x127340/0x127cc0/0x128180 (0x1314D0's callees) have no stand-ins either.
