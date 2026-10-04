p89_aud report
va | size | status | attempts | note
0x00155590 | 0x97 | MATCH | 4 | CMusicPlayerImpl::Func_155590(int *b, int *a, char *volatile path), this on stack (unused), b=ECX a=EAX; path must be volatile (re-read from stack) or it takes ESI and pushes a/b to the stack
0x001535C0 | 0x98 | MATCH | 4 | CMusicPlayerImpl::Func_1535C0 now returns bool (was void in header); stand-ins for 0x1537C0 (this=EDI) and CMusicStream::Play (this=ECX via shift-count trick)
0x001462B0 | 0xa1 | MATCH | 4 | FxSoundSub: must index through CAmbientSlots::m_loops[i] (a CAmbientSlots* view of snd); a bare CAmbientLoop* (snd+0x13F0) biased the IV differently
0x0014A3E0 | 0xa2 | MATCH | 1 | CVehicleSoundSlot::Release (virtual, vehicleaudiomgr.h class)
0x00147DF0 | 0xa6 | NONMATCHING | 7 | CAmbientSlot::UpdateVoice(float); only the CVec4 copy-construct order differs (game: load [esi+8],[esi+0xC] then store both; ours stores [esp+0x18] before loading [esi+0xC])
0x001CD0D0 | 0xa3 | MATCH | 1 | CVoice::SetMixLevels
Totals: 5 matched / 6 attempted / 6 assigned. progress.py: audio_020 23/27 (was 21), audio_014 10/12 (was 8), audioengine 38/45 (was 37). No regressions.

New matching rules
- A stack parameter that the game re-reads at every use (so a/b get ESI/EBX) = declare it `char *volatile p`; CONV_STACK alone does not stop it taking ESI (0x155590).
- Two same-named types in two headers (audio014.h struct CVehicleSoundSlot overlay vs vehicleaudiomgr.h virtual class): `#define CVehicleSoundSlot CVehicleSoundSlotData` around audio014.h's include in the src and driver.
- A 64-bit CgsID built from two adjacent ints: `*(CgsID *)&g_raceState.f0c` gives two plain loads; shifting/or-ing gives xor/or sequences.
- CVec4 `a` copy-constructed then an if/else assigning `b`: compare with float local first (`float speed = ...; CVec4 a = ...; if (1.0f > speed)`) reproduced the game's comiss placement.

Split corrections: none.

Merge items (header owners)
- include/audio/musicplayerdata.h: CMusicPlayerImpl::Func_1535C0 changed return void -> bool (stand-in in harness/audio/audio_020.standins.cpp updated). Added Func_1537C0(int), Func_155590(int*,int*,char*volatile), free Func_1551E0(char*) __stdcall.
- include/audio/audio014.h: added CAmbientSlot::UpdateVoice(float) and AmbientSlotUpdate (0x146530, stdcall, 7 args) + `struct CVec4;`.
- audio014.h's `struct CVehicleSoundSlot` collides with vehicleaudiomgr.h's `class CVehicleSoundSlot`; rename the overlay (e.g. CVehicleSoundSlotData) in audio014.h and drop the #define workaround in src/audio/audio_014.cpp and harness/audio/audio_014.drv.cpp.
- src/cg1/audio/audioengine.cpp declares extern "C" RwVoiceSetChannelLevel (0x1F5A10) / RwVoiceSetMixFlag (0x1FACB0) locally; move to an audio header.

symbols.csv rows
0x001F5A10,RwVoiceSetChannelLevel,function,cdecl,medium,p89_aud,(voice;channel byte;float level) called 6x by CVoice::SetMixLevels
0x001FACB0,RwVoiceSetMixFlag,function,cdecl,medium,p89_aud,(handle;flag) called by CVoice::SetMixLevels
0x00146530,AmbientSlotUpdate,function,stdcall,medium,p89_aud,7 stack args ret 0x1C; realigns stack; called by CAmbientSlot::UpdateVoice
0x00147DF0,CAmbientSlot::UpdateVoice,function,thiscall-EDX,medium,p89_aud,this=EDX float on stack ret 4
0x001551E0,Func_1551E0,function,stdcall,low,p89_aud,path on stack ret 4
0x001537C0,CMusicPlayerImpl::Func_1537C0,function,custom-EAX-EDI,low,p89_aud,song=EAX this=EDI
0x00155590,CMusicPlayerImpl::Func_155590,function,thiscall-stack,medium,p89_aud,b=ECX a=EAX path/this on stack ret 8
0x001462B0,FxSoundSub,function,custom-EBX-EDI,medium,p89_aud,snd=EBX car=EDI claims an ambient loop slot

Context pack issues
- 0x147DF0 `this` type not identified (CAmbientSlot, 0x130 stride, from caller 0x146FA0); pack gave no struct match.
- 0x14A3E0 pack did not note the CVehicleSoundSlot name collision between audio014.h and vehicleaudiomgr.h.
- 0x155590 pack gave no hint that `this` is the unused stack dword (same shape as PickTrackBank 0x155630).
