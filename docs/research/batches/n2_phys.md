Report n2_phys (Sonnet). 8 of 12 MATCH (harness evidence only), 12 attempted.

va | size | status | attempts | note
0x00188720 | 0x23 | MATCH | 1 | ArmTimer(SFxTimer*) in EAX; 0.8f literal
0x00128830 | 0x30 | MATCH | 2 | CPartFx::MarkPart(id): this=ESI, id=EDI (FindPartId inline returning -1; compare written id == ids[i])
0x0017f730 | 0x38 | MATCH | 4 | CCoronaFx::Func_17F730(SFxCar*): CONV_STACK(car); needs stand-in 0x187C70 with an int-used byte param (see rules)
0x0012ac70 | 0x42 | NONMATCHING | 4 | only the 0x14ECB0 call differs (stand-in cannot get pos in EBX; call pushes it)
0x0012ad10 | 0x42 | NONMATCHING | 4 | same cause
0x0017f6e0 | 0x46 | NONMATCHING | 8 | ClearLists: walk based on list+0x10 instead of +0x12 and movzx of count placed after the +0xc add; tried index for, ptr walk, ushort/unsigned counters, list-pointer walk, float* walk
0x0012acc0 | 0x48 | NONMATCHING | 4 | same cause as 12AC70 (also reloads t into xmm0 before the call; that part matches)
0x00128fe0 | 0x5f | MATCH | 1 | PosePart(fx, part): this=EDI, part=ESI; uses real CMatrix::operator* (asm inline, out-of-line copy)
0x001289b0 | 0x63 | MATCH | 1 | CPartFx::PartPos(part): CONV_STACK_THIS, switch 2/3/default
0x0012ac00 | 0x63 | MATCH | 1 | uses audio_015.callees.cpp stand-ins for 14D5F0/14EB00
0x0017f670 | 0x66 | MATCH | 3 | CCoronaFx::ResetAnchor; needs stand-in 0x17E490 written as the real body (quaternion axis) so it takes out=EAX, in=EDX
0x0017f770 | 0x67 | MATCH | 4 | CCoronaFx::Render(view), this=ESI; stand-ins for pool Draw (pool in EDI needs one extra local), CScrapeMgr::Render (this EBX needs two locals)

New rules
- A stand-in that returns a CVec4 (hidden slot in EAX) with the input pointer in EDX: write the callee's real body if it is a short leaf; a synthetic body picks ESI for the return slot.
- Stand-in with a byte param that must arrive in EBX (unsigned char): use it as a store value at least 3 times across two calls (b used once after a call goes on the stack).
- Pool-Draw style stand-in (ptr in EDI, one stack arg): add one extra local used twice after a call so the pointer takes EDI not ESI; convprobe then shows stack[+8] because of the push esi, which is not a real mismatch.
- UNSOLVED: a stand-in free function/member (ta=EAX, pos=EBX, float t=XMM0, caller-pop) always loads pos from [esp+8] (pushes ebx) in this TU, even with the audio_015.callees.cpp Func_14FC80 body that does get EBX there. Ideas not tried: calling the stand-in from a caller with pos live in EBX; the real 0x14ECB0 body.

Split corrections: none.

Merge items (header owners)
- NEW include/physics/corona.h and include/physics/partfx.h (placeholder classes CCoronaFx at 0x5A9A00, CPartFx). CPartFx is the same object as CPartEffects (gamemodes/carparts.h) and CPhysicsDebug (physics/physicsdebug.h): +0x10 car matrix, +0x14 pose block, +0x18 part model. Fold into one class.
- include/render/graphicsmgr.h: name the byte at CGraphicsManager+0x64 (0x4D61D4, 3D scene flag); corona.cpp reads it via a cast.
- include/app/racetask.h g_hudHidden is the first byte of a 0x27E0-stride per-view array (0x73BACA); corona.cpp indexes it as (&g_hudHidden)[view*0x27E0].
- partfx.h declares extern int g_partSlotTable[] (0x3EBFAC; part type -> slot); the pack tagged it g_promptButtons+0x314 wrongly.
- partfx.h declares TrackAudioPlayAt (0x14ECB0, ta=EAX pos=EBX t=XMM0) as a free function; could become CTrackAudio::Func_14ECB0 once the stand-in issue is solved.

Proposed symbols.csv rows
0x00188720,ArmTimer,func,"t=eax",likely,src/physics/corona.cpp,matched
0x0017F6E0,CCoronaFx::ClearLists,func,"this=eax",likely,src/physics/corona.cpp,nonmatching
0x0017F670,CCoronaFx::ResetAnchor,func,"this=edi",likely,src/physics/corona.cpp,matched
0x0017F730,CCoronaFx::Func_17F730,func,"this=eax car=stack ret 4",likely,src/physics/corona.cpp,matched
0x0017F770,CCoronaFx::Render,func,"this=esi view=stack ret 4",likely,src/physics/corona.cpp,matched
0x0017E490,PlacementDirection,func,"out=eax q=edx",likely,disasm,quaternion axis (0xB8 bytes) not decompiled
0x00128830,CPartFx::MarkPart,func,"this=esi id=edi",likely,src/physics/physics_002.cpp,matched
0x001289B0,CPartFx::PartPos,func,"out=eax part=edx this=stack ret 4",likely,src/physics/physics_002.cpp,matched
0x00128FE0,PosePart,func,"fx=edi part=esi",likely,src/physics/physics_002.cpp,matched
0x0012AC00,CPartFx::Func_12AC00,func,"this=eax part=ecx a,t=stack ret 8",likely,src/physics/physics_002.cpp,matched
0x0012AC70,CPartFx::Func_12AC70,func,"this=eax part=ecx a,t=stack ret 8",likely,src/physics/physics_002.cpp,nonmatching
0x0012ACC0,CPartFx::Func_12ACC0,func,"this=eax part=ecx a,t=stack ret 8",likely,src/physics/physics_002.cpp,nonmatching
0x0012AD10,CPartFx::Func_12AD10,func,"this=eax part=ecx a,t=stack ret 8",likely,src/physics/physics_002.cpp,nonmatching
0x0014ECB0,TrackAudioPlayAt,func,"ta=eax pos=ebx t=xmm0",likely,disasm,audio_015 range; reads ebx without saving

Context pack issues
- 0x3EBFAC was labelled g_promptButtons+0x314 (it is a part-type table); 0x4D61D4 / 0x73BACA lacked a field/array note.
- The pack did not say that 0x12AC00.. callers' this is the CPartEffects/CPhysicsDebug object (carparts.h/physicsdebug.h): found by grep.
- Callee 0x17E490 (0xB8 bytes) had no body; I read the disassembly to write a stand-in.
- 0x17F6E0 / 0x17F670 callers pass the object at 0x5A9A00 (labelled g_scrapeTypes+0x5a860); no name for it.
