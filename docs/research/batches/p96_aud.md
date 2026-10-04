p96_aud report
va | size | status | attempts | note
0x00152720 | 0xd6 | MATCH | 3 | CEngineDsp::Func_152720 (this=ESI); CVec4 copy of car->matrix(+0x204)->+0x30, two RwDspSetPosition/RwDspSetValue pairs. Typed locals (SCar/SCarMatrix views) fixed the EAX/ECX choice; casts through char* gave swapped registers.
0x001CA270 | 0xd6 | NONMATCHING | 8 | FindListener(pos, set) as a __fastcall free function PINNED in the driver (PIN_FUNC): then the convention matches (pos=ECX, set=EDX) and PlayVoice 0x1CD8D0 keeps matching. Body differs: pos copy lives in XMM4-6 (game XMM3-5), set->m_count compared in memory (game loads it into ECX first). Unpinned, LTCG gives EAX/ECX and PlayVoice regresses in the harness.
0x001CBBC0 | 0xdc | MATCH | 4 | CStreamVoice::Func_1CBBC0(remaining=EAX, value on stack, ret 4)
0x00154270 | 0xdf | MATCH | 4 | CMusicPlayerImpl::Func_154270; CSoundParams local, store order m_sound, m_volume, m_looped=false (explicit), m_priority, m_46
0x001CBA60 | 0xed | MATCH | 2 | CStreamVoice::Func_1CBA60 (was a harness stand-in; stand-in removed from audioengine.drv.cpp)
0x001554A0 | 0xee | NONMATCHING | 6 | CMusicPlayerImpl::Func_1554A0(a=EAX, path=ECX, b=EDX, this on stack): only the order of loads vs *b=0/*a=0 stores differs in the two sprintf arms (game: load ext, mid, push, load language, stores, then table); tried locals, *a=*b=0, forceinline helper, ext-only local

Counts: matched 4 / attempted 6 / assigned 6. TU status after: audio_019 3/5 (was 2/4), audioengine 46/55 (was 44/52), audio_020 28/33 (was 27/31); camera_008 stays 0/1 (UpdateEngineDsp differed before, not a regression).

New matching rules
- A free leaf with two register params that the game receives as ECX/EDX (pos=ECX, set=EDX) is probably a function LTCG saw as a __fastcall with something keeping it from custom assignment; to keep PlayVoice (its caller in the same TU) matching, declare it __fastcall and PIN_FUNC it in the driver. A plain definition gets EAX/ECX and flips the caller's set-up.
- CSoundParams locals: the game's stores after the ctor include an explicit `m_looped = false` (byte +0x45) between m_volume and m_priority; writing it reproduces the ctor-store/volume-store order (0x154270).
- Stack-local blocks that LTCG overlaps (different scopes) are separate in the game: declare all of them at function scope in the order highest-address first (0x1CBBC0: q, r, vq, req).
- Request blocks that follow a query call (0x1CBBC0): store order is query ptr, `one`, mode, value, flag, count (not field order).

Split corrections: none.

Merge items (header owners; all additions)
- include/cg1/audioengine.h: added at end "p96_aud additions" (SRwVoiceLevel, SRwStreamRequest, RwStreamSetVoiceLevel 0x1F9410, RwStreamSetVolume 0x1F9460, RwStreamRequest 0x1F9170, Rw20C280, Rw1FA7D0, SStreamGroupLevel g_streamGroupLevels[] 0x4A1BE8, g_streamBaseVolume 0x4A1EEC). CHANGED an existing declaration: FindListener now `CListenerRef * __fastcall FindListener(const float*, int)` (only audioengine.cpp calls it; the audio_022.engine.cpp stand-in has its own differently-typed declaration).
- include/audio/trackaudio.h: CStreamVoice::Func_1CBBC0.
- include/audio/musicplayerdata.h: g_bankDjWww (0x3EC8DC), g_bankDjGen (0x3EC8E0), CMusicPlayerImpl::Func_154270 / Func_1554A0.
- include/camera/enginedsp.h: CEngineDsp::Func_152720, RwDspSetPosition (0x20BC00), RwDspSetValue (0x20BCB0).
- TODO: g_streamGroupLevels (0x4A1BE8, stride 8) and g_streamGroupVolumes (0x4A1BEC) are the same table; merge into one struct {master, volume}.
- Harness: removed FindListener and CStreamVoice::Func_1CBA60 stand-ins from harness/cg1/audio/audioengine.drv.cpp; added stand-ins there, in audio_020.standins.cpp (CSoundPlayer::PlayLooped, g_bankDj*), audio_019.drv.cpp and camera_008.dsp.cpp (Rw dsp calls, g_slotCars).

Proposed symbols.csv rows
0x00152720,CEngineDsp::Func_152720,func,thiscall-esi,high,p96_aud,sets both filter handles' position/value from the slot car
0x001CBA60,CStreamVoice::Func_1CBA60,func,thiscall-esi,high,p96_aud,applies group volume and per-voice levels to the stream
0x001CBBC0,CStreamVoice::Func_1CBBC0,func,thiscall-esi remaining=eax value stack ret4,high,p96_aud,queries and requests stream data
0x00154270,CMusicPlayerImpl::Func_154270,func,thiscall-esi,high,p96_aud,starts looped cue voice
0x001554A0,CMusicPlayerImpl::Func_1554A0,func,this stack a=eax path=ecx b=edx ret4,medium,p96_aud,random bank path pick (NONMATCHING)
0x0020BC00,RwDspSetPosition,func,cdecl,guess,p96_aud,RW dsp handle position (handle; CVec3f*)
0x0020BCB0,RwDspSetValue,func,cdecl,guess,p96_aud,RW dsp handle value (handle; int)
0x0020C280,Rw20C280,func,cdecl,guess,p96_aud,voice -> buffer (+0x10 used as destination)
0x001FA7D0,Rw1FA7D0,func,cdecl,guess,p96_aud,copy/consume (dst; size) returns bytes
0x001F9170,RwStreamRequest,func,cdecl,guess,p96_aud,request block (handle; {SRwStreamQuery*,1})
0x001F9410,RwStreamSetVoiceLevel,func,cdecl,guess,p96_aud,per-voice level {index,level}
0x001F9460,RwStreamSetVolume,func,cdecl,guess,p96_aud,stream master volume (handle; float)
0x004A1EEC,g_streamBaseVolume,data,float,low,p96_aud,used when CStreamVoice flags18D bit 4 is clear
0x004A1BE8,g_streamGroupLevels,data,SStreamGroupLevel[],low,p96_aud,overlaps g_streamGroupVolumes (+4)
0x003EC8DC,g_bankDjWww,data,const char *,low,p96_aud,"djwww"
0x003EC8E0,g_bankDjGen,data,const char *,low,p96_aud,"djgen"

Context pack issues
- FindListener's second argument is a CListenerSet* (the pack/headers had `int id`).
- Pack did not show that RwStreamQuery's SRwStreamQuery has a result at +8 (pad08) as well as count at +0x10.
- 0x1554A0: pack listed no stand-in for CSoundPlayer::PlayLooped in audio_020's link set (soundcore.standins.h is not linked there); had to add one.
