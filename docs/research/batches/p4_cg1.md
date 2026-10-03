Report p4_cg1: 12/12 assigned functions MATCH in harness (per-function evidence only).

va | size | status | attempts | note
0x001CD880 | 0x43 | MATCH | 2 | CVoiceSlotPool::Alloc (this=EAX); positive `if (count > 0)` form + local v for the flag store, then re-index for the return
0x001CDB70 | 0x45 | MATCH | 1 | CVoiceSlotPool::SetPaused(bool), CONV_STACK_THIS, paused=EBX; callee stand-ins obj=EAX, paused=CL via `g <<= (int)paused`
0x001C17A0 | 0x47 | MATCH | 4 | CFeNodeOwner::SaveRect (this=EDI); pos+size copied as four plain int dwords through a local node ptr, colour = CVec4 assign (movaps)
0x001C9C30 | 0x47 | MATCH | 1 | CBankSlots::Layout(int base) this=ECX, CONV_STACK(base)
0x001CE000 | 0x48 | MATCH | 2 | CSoundFormatHolder::FormatTime; (int)((float)f.m_size * (8.0f / f.m_bits)) with 28-byte struct copy. (double) gave a double constant, (float) matches
0x001CBA10 | 0x49 | MATCH | 5 | FadeOutStream(CStreamVoice*, int unused, bool flag): flag in EDX needs an unused ECX param before it and a bool (int gives test edx,edx); early-return form
0x001CC0C0 | 0x4a | MATCH | 1 | CVoicePool::StopAll
0x001CA220 | 0x4d | MATCH | 1 | CListenerSet::Release (this=EBX); RwAudioFree(handle,0,0) cdecl
0x001C1610 | 0x54 | MATCH | 1 | FeFreeRootSprite, body from widget_standins.h FE_REAL_FREEROOT; FreeChildren out of line
0x001C4A00 | 0x54 | MATCH | 2 | FeDrawIconTextAt(CVec2 *out, int, CFeIconData*); needs PIN_FUNC in driver (else out goes to ESI); CFeSprite local + SetImage stand-in (fe_setimage.h)
0x001CC260 | 0x55 | MATCH | 3 | MakeSoundPath(name=ESI, dir, ext, out, p4->EAX of callee); the two language bytes are separate unsigned char globals (0x3F7BD4/5) and BuildLangDir takes unsigned char params (gives xor eax,eax; mov al,[x])
0x001C1740 | 0x56 | MATCH | 1 | CFeNode::FreeChildren (this=ECX, recursive)

New rules
- A byte/bool param delivered in EDX (caller `xor dl,dl`) with EAX=this: declare an unused `int` param before it (takes ECX) and make it `bool`; an `int` param gives `test edx,edx`, an unused-ECX-less form puts it on the stack.
- Two loads `xor eax,eax; mov al,[g]` of adjacent .data bytes = two separate unsigned char globals; a byte[2] array merges into one word load. Passing them to a callee: make the callee params unsigned char.
- Copying 4 floats as dword moves followed by a movaps (CVec4 assign) in one function: cast the 16-byte pos/size block to int[4] and copy four ints; CVec2 assigns / struct copy give different schedules (loads batched, reload of the base pointer).
- unsigned->float (fild + `test; jge; fadd 2^32` with a float constant) = `(float)unsigned`, not (double); `(int)(float*float)` through x87 then _ftol2.

Split corrections: none. 0x1C1740 is recursive; its harness window is fine.

Merge items (header owners)
- include/cg1/audioengine.h: renamed the struct CListener (placeholder with Slot0/Init) to CAudioListener because it collided with audio/trackaudio.h's CListener (needed to include trackaudio.h). Added: CPoolVoice, CPoolStream, CVoiceSlotPool, CSoundFormat(+Holder), CBankSlots::Layout, CListenerSet::Release, RwAudioFree, MakeSoundPath, BuildLangDir, FadeOutStream, g_audioLangA/B, PoolVoiceSetPaused, PoolStreamSetPaused.
- NEW include/cg1/fenode.h (CFeNode, CFeNodeOwner, CFeIconData, FeDrawIconTextAt, FeFreeRootSprite redeclared). 
- FeDrawIconText 0x1C4A00 is declared as `void FeDrawIconText()` in include/frontend/online/screens_C_vt_003ABE7C.h:30 and `(void*,void*)` in screens_C_vt_003ABF34.h:23 (that one is 0xED6A0, a different function). Real signature: (CVec2 *out, int unused, CFeIconData *data), out/third on the stack, plain cdecl-like ret. Header 003ABE7C's decl is a placeholder; src names it FeDrawIconTextAt to avoid clashing.
- include/cg1/fenode.h CFeNode overlaps harness/frontend/widgets/widget_standins.h's CFeNodeView (+0x40 {pool, kids}, +0x48 parent): same layout.

Proposed symbols.csv rows
0x001C1610,FeFreeRootSprite,function,custom(eax=node),high,p4_cg1,frees children then node into parent's pool
0x001C1740,CFeNode::FreeChildren,function,thiscall-custom(ecx),high,p4_cg1,recursive; moves child list to pool free list
0x001C17A0,CFeNodeOwner::SaveRect,function,custom(edi=this),high,p4_cg1,copies root rect+colour to +0x20 and applies to children via 0x1C1670
0x001C4A00,FeDrawIconTextAt,function,cdecl,high,p4_cg1,online cell text draw callback; SetImage on local sprite and returns size
0x001C9C30,CBankSlots::Layout,function,thiscall(ecx; ret 4),high,p4_cg1,assigns consecutive offsets to slots (offset=sum of sizes)
0x001CA220,CListenerSet::Release,function,custom(ebx=this),high,p4_cg1,frees listener handles via 0x1F5F30
0x001CBA10,FadeOutStream,function,custom(eax=voice;dl=flag),high,p4_cg1,stream state 6 (faded out)
0x001CC0C0,CVoicePool::StopAll,function,custom(eax=this),high,p4_cg1,already named in code
0x001CC260,MakeSoundPath,function,custom(esi=name;stack dir ext out p4),med,p4_cg1,sprintf("%s%s%s",dir,langdir,ext)
0x001CD880,CVoiceSlotPool::Alloc,function,custom(eax=this),high,p4_cg1,pops a free voice index and sets in-use bit
0x001CDB70,CVoiceSlotPool::SetPaused,function,thiscall-stack(this; bl=paused; ret 4),high,p4_cg1,pauses/resumes 0x8C voices and 16 streams
0x001CE000,CSoundFormatHolder::FormatTime,function,custom(eax=this),med,p4_cg1,(8/bits)*size converted to int
0x001CCE50,PoolVoiceSetPaused,function,custom(eax=voice;cl=paused),med,p4_cg1,callee of SetPaused (not decompiled)
0x001CB250,PoolStreamSetPaused,function,custom(eax=stream;cl=paused),med,p4_cg1,callee of SetPaused (not decompiled)
0x001CC130,BuildLangDir,function,cdecl+eax+esi,med,p4_cg1,callee of MakeSoundPath (not decompiled)
0x001C1670,CFeNode::ApplyClip,function,thiscall(ecx; ret 4),med,p4_cg1,callee of SaveRect (not decompiled)
0x001F5F30,RwAudioFree,function,cdecl,med,p4_cg1,3 args (handle,0,0)
0x003F7BD4,g_audioLangA,data,,med,p4_cg1,byte
0x003F7BD5,g_audioLangB,data,,med,p4_cg1,byte

Context pack gaps
- Pack did not say CListener collides with trackaudio.h's CListener when including it (found by compile error).
- For 0x1CBA10 the pack should flag "param in EDX with ECX unused".
- Pack did not link the existing real bodies in harness/frontend/widgets/widget_standins.h (FE_REAL_FREEROOT) for 0x1C1610/0x1C1740 in the "callees" listing of FeFreeRootSprite (only mentioned stand-ins for 1C1740).
- Existing audioengine.cpp FindSound (0x1C9E50) is still NONMATCHING (pre-existing, unchanged).
