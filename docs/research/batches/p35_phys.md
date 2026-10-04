Batch p35_phys report
=====================
va | size | status | attempts | note
0x00186BB0 | 0x6a | MATCH | 4 | SFxHitCar::HitSound (corona.cpp). this=EDI, type=ESI, arg stack, ret 4
0x0012E450 | 0x7f | NONMATCHING | 8 | CPartDyn::Func_12E450: e8/1a8 load order swapped in both mixes, true block placed before false return
0x0012C5F0 | 0x80 | MATCH | 3 | CPartDyn::Func_12C5F0
0x0012D280 | 0x83 | NONMATCHING | 8 | EdgeDots: 3rd reg param (c, EDX) arrives on stack ([ebp+8], ret 0xc) in harness build; body otherwise same
0x001292B0 | 0x84 | MATCH | 5 | ClampToBounds (inline asm, see rules)
0x0012F9B0 | 0x86 | NONMATCHING | 8 | AddHit: only scheduling of idx*0x30 vs (idx*3+9)*16 differs; registers/loop match

Counts: 2 hit by new MATCH in physics_002 (9/12 TU), corona 5/6 (ClearLists 0x17F6E0 pre-existing NONMATCHING).
Run: progress.py physics_002 -> 9/12, progress.py corona -> 5/6; no regressions.

New matching rules
- A hand-written SSE inline-asm vector helper with `mov esi, p` / `mov edi, q` (like core/vec4.h Lerp): write the asm directly in the function (not in a static inline helper with pointer/reference params): pointer locals computed from expressions are spilled to ONE shared stack slot, parameters named in the asm stay at their stack homes ([ebp+8]), exactly as 0x1292B0. Helper functions with ptr/ref params make the inliner copy the args into spill slots (extra mov edx,[ebp+8]; mov [esp],edx).
- Stand-in callee with XMM live-across: the caller's hoisted loop constant lands in xmm5 only if the callee stand-in uses xmm0..xmm4 and no g_fp() call (0x12C5F0 vs 0x12C3F0): a leaf SSE-math stand-in, not a clobber-everything one (R8 confirmed).
- Ghidra shows `fVar = 0.0` for the register after a call to a float-returning callee; check xmm0 after `call NormaliseLength`: it is the returned LENGTH (0x12D280: *out2 = len - d, not 0 - d).
- Free function params: to get obj=ESI and ptr=EDI (0x12F9B0) declare the ptr BEFORE the obj (reverse-declaration rule); making it a member gave this=EDI.
- `x >= k -> return false` style (comiss x,k; jae) needs `if (x >= k) return false`; `x < k` emits comiss k,x; ja.
- A float written through a CVec4 struct's w (e.g. hit slot {pos, dirTime(xyz dir, w time), kind}) matches the (idx*3+9)*16 addressing partially.

Split corrections: none.

Merge items
- include/physics/partfx.h: appended CPartDyn (+SPartHitSlot, SPartModelDyn, SPartPoseDyn, SPartSrc, SPartOwner), free fns EdgeDots/AddHit/ClampToBounds. CPartDyn is another view of CPartFx (same +0x10/+0x14/+0x18 layout; +0x10 there is a CMatrix* and here an owner with +0x40): fold. 0x12E450/0x12C5F0's this is probably the CVehicle (vehiclesim.h) family: callers 0x123FD0 CVehicle::Func_123FD0.
- include/physics/corona.h: appended SFxCarVec30, SFxHitCar (HitSound, Func_187E40), g_fxTable60DFD0. NOTE two different `SFxCar` structs exist (corona.h and fx/fxtypes.h): cannot be included together.
- include/audio/trackaudio.h: added CTrackAudio::Func_14E510(int idx, const CVec4 *pos, int one, float f) (pos=EAX? see below).
- Harness: harness/physics/physics_002.vec.cpp (new, includes real NormaliseLength), standins added to harness/physics/physics_002.standins.cpp and harness/physics/corona.drv.cpp (Func_14E510, Func_187E40, g_trackAudio, g_fxTable60DFD0).

Proposed symbols.csv rows
0x00186BB0,SFxHitCar::HitSound,func,"this=EDI,type=ESI,arg stack ret 4",likely,p35_phys,plays track-audio hit sound via 0x14E510; types 3,5,6 also call 0x187E40
0x0014E510,CTrackAudio::Func_14E510,func,"pos=EAX,idx=ECX,this+2 stack ret 0xC",likely,p35_phys,hit sound player (per-index table at this+0x190+idx*0x18)
0x00187E40,SFxHitCar::Func_187E40,func,"this=EAX,2 stack ret 8",likely,p35_phys,not decompiled; realigns stack
0x0012E450,CPartDyn::Func_12E450,func,"this=ESI bool",likely,p35_phys,band check on m_148 against model +0xE8/+0x1A8 mixes
0x0012C5F0,CPartDyn::Func_12C5F0,func,"this=ESI",likely,p35_phys,latches pose flag bits (+0x1016) from 0x12C3F0 lookups > 0.3
0x0012C3F0,CPartDyn::Func_12C3F0,func,"this=EAX,1 stack ret 4",likely,p35_phys,not decompiled; returns index byte
0x00129770,CPartDyn::Func_129770,func,"this=ECX bool",likely,p35_phys,not decompiled
0x0012D280,EdgeDots,func,"a=EAX,b=ECX,c=EDX,2 stack ret 8",likely,p35_phys,out=dot(b-a,norm(c-a)) yz; outNeg=len-out
0x001292B0,ClampToBounds,func,"result slot=EAX,2 stack caller-pop",likely,p35_phys,min(bounds[0],max(bounds[1],v)) SSE asm
0x0012F9B0,AddHit,func,"dir=EDI,hits=ESI,2 stack ret 8",likely,p35_phys,writes impact into first free (time<=0) or smallest-time slot of 4 at +0x80 stride 0x30

Context pack corrections / additions
- 0x12E450/0x12C5F0 "this" types were not guessed by the pack (no class match); CPartFx fields did not fit (+0x10 differs).
- Pack shows "0x14e510 ... no decl, no stand-in" and its stack order (this first) had to be inferred from the pushes.
- 0x12d280 pseudo-C had `fVar6 = 0.0` for what is the returned length (Ghidra misread of XMM0 across the call).
- Pack's AddHit "alignment: EBP frame without and esp" contradicts the asm (and esp,-16 is present).
