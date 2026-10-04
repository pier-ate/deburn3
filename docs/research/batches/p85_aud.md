p85_aud report

va | size | status | attempts | note
0x00142890 | 0x7c | MATCH | 1 | CAmbientLoop::Release; Unload via g_soundMgr.m_banks (raw-storage g_soundMgr + alternatename added to audio_014 driver; Unload stand-in added to audio_014.standins.cpp, old CAmbientLoop::Release stand-in removed)
0x00153500 | 0x7d | NONMATCHING | 6 | CMusicPlayerImpl::Func_153500 (resume). Game keeps ESI as a third register for (~bits>>4)&2 and pushes it in the prologue; ours reuses EBX. tried: or-copies per arm, shared tail, bitfield vs byte ops, locals
0x001ca680 | 0x89 | MATCH | 1 | CSoundMgr::PauseVoices (mirror of ResumeVoices; PIN_METHOD added in driver)
0x00155630 | 0x8c | MATCH | 5 | CMusicPlayerImpl::PickTrackBank(int *a, char *path, int *b): this unused on stack (CONV_STACK_THIS), a=EAX, b=EDI. Declaration order (a, path, b) is what puts b in EDI/path on stack (order (a,b,path) gave path=EDI, b=stack)
0x001ca790 | 0x8e | NONMATCHING | 7 | CPlayerChannel::Init(int p, const uchar *obj, int mode): 4-line diff, second LoadChannelLayer call arg set-up (game: &m24 in ECX, obj+8 in EAX before last push; ours swaps)
0x001ca4a0 | 0x65 | MATCH | 2 | CSoundMgr::OpenEngine: switch (m_2e00) cases 1/0x18 shared, 2, 0x17 fall-through; CONV_STACK(c) keeps unused 3rd arg (ret 0x10)

Counts: 3 MATCH / 6 attempted / 6 assigned.

New rules
- Unused first stack param of a member (this on the stack, unused) plus register params: CONV_STACK_THIS() keeps ret N; which of two scratch/saved register params ends in EDI vs the stack follows declaration order (0x155630).
- An unused middle stack param of a member (c in OpenEngine) is dropped unless CONV_STACK(c); the later param then reads the wrong slot.
- A stand-in whose callee-saved params must be (EBX, ESI) with EDI free: give it an extra local with intermediate use count (a used most -> ESI, local -> EDI, b least -> EBX) (0x1550B0 stand-in in audio_020.standins.cpp).
- Table-driven switch with a byte index table whose entries repeat a label (1 and 0x18 both -> first block) = `case 1: case 0x18:` shared labels (0x1CA4A0).

Split corrections
- 0x1CA4A0 size: pack says 0x65 (disassembly ends at 0x1CA505, then 0x1CA508 jump table + 0x1CA518 index bytes to 0x1CA530); the task's 0x90 includes the table.

Merge items (include/ additions only)
- include/audio/musicplayerdata.h: CMusicPlayerImpl::Func_153500(), CMusicPlayerImpl::PickTrackBank(int*, char*, int*); free decl LoadTrackBank(int*b,int*a,CgsID,char*,int,int) (0x1550B0 stdcall); forward decl class CMusicPlayerImpl.
- include/cg1/audioengine.h: struct CPlayerChannel (moved from src/cg1/audio/audioengine.cpp, now fully laid out, with Init) and LoadChannelLayer decl (0x1CA820).
- src/audio/audio_020.cpp now includes frontend/widgetmgr.h; harness drivers for audio_020 define g_widgetMgr as raw storage + alternatename.
- Stand-ins added: audio_014.standins.cpp (CSoundBankList::Unload), audio_020.standins.cpp (LoadTrackBank 0x1550B0, C_vt_003AB4D0::CurrentTrack), audioengine.drv.cpp (LoadChannelLayer 0x1CA820; PIN_METHOD PauseVoices).

Proposed symbols.csv rows
0x00153500,CMusicPlayerImpl::Func_153500,func,thiscall_eax,medium,p85_aud,resume playback (sets resume request; stream state 4 handling; un-pauses DS stream)
0x00155630,CMusicPlayerImpl::PickTrackBank,func,custom,medium,p85_aud,a=EAX b=EDI path+unused this on stack ret 8; picks bank for event/vehicle track
0x001ca790,CPlayerChannel::Init,func,custom,medium,p85_aud,this=EAX obj=EDI ret 8; resets a one-shot channel and loads layers
0x001ca820,LoadChannelLayer,func,custom,low,p85_aud,obj=EAX five stack args caller-pop; not decompiled
0x001550b0,LoadTrackBank,func,custom,low,p85_aud,b=EBX a=ESI five stack dwords ret 0x14; not decompiled

Pack gaps
- 0x155630: pack showed both stack args as used; arg1 (this) is unused (only visible by reading asm).
- 0x1ca4a0 pack size 0x65 vs task 0x90 (jump table).
- CAmbientLoop::m_08/m_44 not in the struct (used a local Raw view).
- g_soundMgr/g_widgetMgr raw-storage recipe not mentioned for these TUs.
