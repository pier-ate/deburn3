Report p6_au (audio): 12 assigned, 8 MATCH, 4 NONMATCHING, 0 not-compiling.

va | size | status | attempts | note
0x00154460 | 0x52 | MATCH | 2 | CMusicPlayerImpl::Func_154460 (this=ESI); flags reloaded into a local after Unload, stored last
0x001556c0 | 0x53 | NONMATCHING | 6 | ShuffleBytes: only the RNG step differs (see rules)
0x00145f00 | 0x55 | MATCH | 1 | CAmbientAudio::Reset (this pushed, ret 4)
0x00153aa0 | 0x57 | NONMATCHING | 4 | ShuffleShorts: only the RNG step differs
0x00152ed0 | 0x58 | NONMATCHING | 9 | CMusicPlayerImpl::Func_152ED0: entry loop now matches (unsigned i), tail compares m_stream.m_state via EBX then ESI(this+8) with shared sete; ours reloads via EBX
0x001464d0 | 0x5b | MATCH | 1 | CAmbientVoice::Reset(int,int) (this=EDI, ret 8), this = CAmbientSlot+0x10
0x00135bc0 | 0x5c | MATCH | 2 | CVehicleAudioAI::Release (same shape as CVehicleAudio::Release 0x136460)
0x00153a40 | 0x5c | MATCH | 5 | CMusicPlayer::IsReady
0x001538f0 | 0x5e | MATCH | 2 | CSoundtrackInfo::GetSong(index=ECX, out=ESI, name, nameChars; this=EAX, ret 8)
0x00153950 | 0x5f | NONMATCHING | 2 | CMusicPlayerImpl::BuildOrder(count=EAX, this=EBX): only the RNG step differs
0x001539b0 | 0x64 | MATCH | 1 | CMusicPlayerImpl::Func_1539B0(song=ESI, this=EAX)
0x001490e0 | 0x67 | MATCH | 3 | GetVehicleModelPath(CgsID, bool, char*) cdecl

New matching rules
- RNG step (0x4A1BE0, shared by 0x1553D0, 0x1556C0, 0x153AA0, 0x153950): the game loads movsx [a+2] first, then a, then b, using only EAX/EDX; ours loads a and b first and spends EBX. Tried: CRandom::Int(), split statements, hi-first, locals a/b, short-pointer read, operand reorder, b-first. Unsolved; one fix would fix four functions (and the earlier 0x1553D0). Idea not tried: CRandom declared with a union/short members in the original, or the step in a non-inline helper.
- `return (byteflags & mask) ? true : false;` gives `test byte [mem],cl; setne al`; `!= 0`, `!!`, `char` mask give and/neg/sbb. Cast the dword flags to unsigned char for the test.
- Loop `for (unsigned i = 0; i < 44; i++) tbl[i].f = bytes[i]` gets the byte-offset IV compare `cmp eax,0x420; jb`; signed int gives pointer-end `jl`.
- Two stores to bytes in a swap: load t=a[i], u=a[j], then store a[j]=t, a[i]=u matches the original load/store order.
- A stand-in for a callee-pop thiscall with this=ECX (CIdList::IndexOf) needs PIN_METHOD, else LTCG picks EAX for this. A this-less member whose out ptr is EAX: use the pointer before any call.
- CgsID by value (unsigned __int64) as first params keeps cdecl two-dword stack args; fine for 0x1490E0.

Split corrections: none. 0x146DD0 (CAmbientSlot::Reset, this=ESI, 0x146dd0-?) and 0x142550 (CAmbientLoop::Init, this=EAX) are the callees of 0x145F00; convprobe's "EAX read at 146dd8" is `or eax,-1` (a write), so 146DD0 does not take EAX.

Merge items (headers; all additive except where noted)
- include/audio/musicplayerdata.h: replaced m_d0[] with m_d0/m_d2[]/m_4bc/m_4c0/m_4e8, m_548 (was char[4]), m_5e4 (void*)/m_5e8 (was char[]); added ShuffleShorts, g_musicEntries[44] (0x003EC450), methods Func_154460/Func_152ED0/BuildOrder/Func_1539B0; includes audio/musicpreset.h and game/savegame.h. This header was provisional (TODO merge into CMusicPlayer); the field layout changes are only used by audio_020.
- include/audio/musicstream.h: added CSoundtrackInfo::GetSong (0x1538F0).
- include/audio/audio014.h: CAmbientAudio m_00[0xF0] split into m_d0/m_d1/m_d2; added CAmbientAudio::Reset, CAmbientLoop::Init (0x142550), CAmbientSlot::Reset (0x146DD0), struct CAmbientVoice, GetVehicleModelPath, g_modelSuffixLow/High; includes assets/idlist.h.
- Globals needing a home: g_musicEntries (0x3EC450, CMusicEntry[44]), g_modelSuffixLow 0x3EC2D4 (".l"), g_modelSuffixHigh 0x3EC2D8 (".h").
- Harness: audio_020.drv.cpp now defines g_musicEntries, g_options, g_raceState, g_race and g_soundMgr (raw storage + alternatename); vehicleaudioai.drv.cpp defines g_valueDB, g_numVehicleCfgs and a CValueRegistry::Find stand-in and no longer stands in CVehicleAudioAI::Release.

symbols.csv rows
0x00154460,CMusicPlayer_ReleaseCueBank,function,custom(this=ESI),guess,src/audio/audio_020.cpp,Func_154460
0x001556C0,ShuffleBytes,function,custom(bytes=ESI count=EDI),guess,src/audio/audio_020.cpp,
0x00153AA0,ShuffleShorts,function,custom(items=ESI count=EDI),guess,src/audio/audio_020.cpp,
0x00152ED0,CMusicPlayer_StopAll,function,custom(this=EAX),guess,src/audio/audio_020.cpp,
0x001538F0,CSoundtrackInfo::GetSong,function,custom(this=EAX index=ECX out=ESI ret 8),guess,src/audio/audio_020.cpp,
0x00153950,CMusicPlayer_BuildOrder,function,custom(this=EBX count=EAX),guess,src/audio/audio_020.cpp,
0x001539B0,CMusicPlayer_SelectSong,function,custom(this=EAX song=ESI),guess,src/audio/audio_020.cpp,
0x00145F00,CAmbientAudio::Reset,function,thiscall(this on stack ret 4),guess,src/audio/audio_014.cpp,
0x001464D0,CAmbientVoice::Reset,function,custom(this=EDI ret 8),guess,src/audio/audio_014.cpp,
0x001490E0,GetVehicleModelPath,function,cdecl,guess,src/audio/audio_014.cpp,
0x00146DD0,CAmbientSlot::Reset,function,custom(this=ESI),guess,src/audio/audio_014.cpp,callee of 0x145F00
0x00142550,CAmbientLoop::Init,function,custom(this=EAX),guess,src/audio/audio_014.cpp,callee of 0x145F00
0x003EC450,g_musicEntries,data,,guess,src/audio/audio_020.cpp,CMusicEntry[44]
0x003EC2D4,g_modelSuffixLow,data,,guess,src/audio/audio_014.cpp,".l" pointer
0x003EC2D8,g_modelSuffixHigh,data,,guess,src/audio/audio_014.cpp,".h" pointer

Context pack gaps
- 0x153a40 IsReady's real flag access is byte-width (test byte [mem],cl); pack had no hint.
- The pack's "this" of 0x1538F0 was unnamed: eax = a CSoundtrackInfo (m_54 / m_4c entries), found by field offsets in musicstream.h.
- 0x1490E0: 0x4D2408 = g_vehicleList.ids (0x4D2000+0x408), not g_laneKeys; 0x4D240C is just the high dword.
- 0x3EC2D4/0x3EC2D8 are pointers to ".l"/".h"; 0x3EC464 = g_musicEntries[0].flags (array at 0x3EC450).
- convprobe: "first reads eax" misreported for 0x146DD0 (or eax,-1 is a write).
- Pack listed no stand-ins for CIdList::IndexOf/GetVehiclePath/XGetSoundtrackSongInfo/CSoundBankList::Unload for these TUs; I added them to harness/audio/audio_014.standins.cpp and audio_020.standins.cpp.
