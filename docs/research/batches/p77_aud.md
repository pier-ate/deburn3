Report p77_aud
va | size | status | attempts | note
0x001526A0 | 0x71 | MATCH | 5 | CEngineDsp::Init (audio_019); needed stand-in SDspFilterSlot::Create (0x152800) in harness/audio/audio_019.drv.cpp
0x00142910 | 0x78 | MATCH | 1 | CAmbientLoop::StopVoices (this=EDI), audio_014
0x001CB250 | 0x66 | MATCH | 1 | PoolStreamSetPaused (real def replaces driver stand-in)
0x001CCE50 | 0x66 | MATCH | 1 | PoolVoiceSetPaused
0x001CD180 | 0x79 | MATCH | 1 | CSoundParams ctor out-of-line COMDAT copy: HEADER_INLINE(CSoundParams::CSoundParams()) marker; matched via existing harness case 32
0x001CD800 | 0x67 | NONMATCHING | 8 | CVoiceSlotPool::AllocStream; game keeps setne/test al for case-0 busy and tests case-2 flag with test [esi],8 jumping into the shared jne (case block last); ours lacks setne and puts case-2 first. Permuter candidate (continue-form, closest).
Sizes: the pack listed 0x78 for the 3 pause/0x1CD800 fns; real extents 0x66/0x66/0x67 (as pack notes).

New rules
- A stand-in whose EBX/EDI are params with a callee-saved local taking ESI: add a local used 4+ times after the opaque call (declare params (index, effects, id, stackarg)): local takes ESI, last-declared param EDI, earlier EBX (0x152800 stand-in).
- thiscall stand-in's `this` in ECX without the callee using it: use it as a shift count (`g_si = index << (int)this`), else the caller omits the mov ecx.
- Out-of-line copy of a header-inline ctor (0x1CD180): HEADER_INLINE(Class::Class()) marker + FUNCTION line is enough when the driver builds the object; matched.

Split corrections: none.

Merge items (include/ additions only)
- include/audio/audio014.h: CAmbientLoop::StopVoices() declared.
- include/camera/enginedsp.h: SDspFilterSlot::Create(int,void*,int,int) declared (0x152800, this=ECX index=EAX effects=EBX id=EDI idArg stack, ret 4; stand-in only, not decompiled).
- include/cg1/audioengine.h: PoolVoiceUpdate (0x1CCED0, ESI), PoolStreamUpdate (0x1CB2D0, ESI) declared (stand-ins in driver), CVoiceSlotPool::AllocStream().

symbols.csv rows
0x00152800,SDspFilterSlot::Create,function,thiscall-custom(ecx;eax;ebx;edi;stack ret 4),low,p77_aud,creates a DSP effect for filter slot (not decompiled)
0x001526A0,CEngineDsp::Init,function,custom(esi=this;eax=effects),high,p77_aud,
0x00142910,CAmbientLoop::StopVoices,function,custom(edi=this),high,p77_aud,
0x001CCED0,PoolVoiceUpdate,function,custom(esi),low,p77_aud,not decompiled
0x001CB2D0,PoolStreamUpdate,function,custom(esi),low,p77_aud,not decompiled
0x001CD800,CVoiceSlotPool::AllocStream,function,custom(ebx=this),medium,p77_aud,NONMATCHING

Pack issues: the 0x1526A0 pack did not say what edi/ebx mean at callee 0x152800 (had to read its prologue); pack lacked a note that stand-ins for 0x1CB250/0x1CCE50 already existed in the driver (replaced); tryfn prints diffs of all TU functions, not only the requested ones.
