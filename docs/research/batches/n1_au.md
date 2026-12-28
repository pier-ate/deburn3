Batch n1_au report (audio_014, audio_020). Harness flags: /O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL.
A harness MATCH is per-function evidence only.

va | size | status | attempts | note
0x001538D0 | 0x18 | MATCH | 6 | CMusicPlayerImpl::Func_1538D0 (this=EAX); needs `return m_streamState == 2 ? true : false;` inside `if (m_useStream)`; `return !a || b`, early-return and ?: bool forms all gave a longer sete/mov sequence
0x00146280 | 0x30 | MATCH | 1 | CAmbientAudio::ReleaseAll (this=EAX); 16x { slot.Release() (EDI); loop.Release() (EAX) }
0x00153580 | 0x34 | MATCH | 2 | CMusicPlayerImpl::Func_153580; stream branch first in source; float scale is TU-local `static float kSongSizeScale = 46.4399...f` (XCU 0x2BE780 copies pool const 0x3B2344 into 0x5A8A08)
0x00153890 | 0x37 | MATCH | 2 | Func_153890 (this=ECX); the `m_564_0 : 1` bitfield read gives `and al,1` (a `& 1 != 0` gives xor eax,eax first)
0x00154370 | 0x3a | MATCH | 2 | CMusicPlayerImpl::ReleaseHandle (this=EDI); IsActive (0x1CB210, ECX) stand-in must be PIN_METHOD
0x001532D0 | 0x40 | MATCH | 2 | Func_1532D0 (this=EAX); source order `if (m_useStream) { if (state == 6) Func_153230(); } else m_stream.Resume();` gives the game's tail-jump layout
0x00142C80 | 0x41 | MATCH | 1 | CAmbientLoop::StopVoice (this=EDI); inline ReleaseVoice body plus m_1c = 0 inside the if, m_04 = 0 after
0x001552E0 | 0x48 | MATCH | 2 | CMusicPlayer::Func_1552E0 (this on stack, ret 4); reload m_streamObj2 for each call (Stop, Close, pool.Free)
0x001553D0 | 0x4a | NONMATCHING | 8 | everything matches except the inline RNG step order (game: movsx hi, mov a, ... uses EAX/EDX only; ours loads b first and spends ESI). Same known CRandom::Int issue as screens_031 0x8D630 / traffic_004 0x1A9040
0x0014A490 | 0x4e | MATCH | 1 | CVehicleSoundBanks::Init (this=EAX); overlay structs CWaveBank (0xC8) and CVehicleSoundSlot (0xD0 x5)
0x00155060 | 0x4e | MATCH | 2 | BuildTrackBankPath(CgsID, char*) stdcall ret 0xC: sprintf(path, "%s%s%s%s", dir, language[g_language], region[GetTrackRegion(FindTrackIndex(id))], ext); sprintf stand-in must be PIN_FUNC
0x00146480 | 0x50 | NONMATCHING | 8 | the game hoists 0.25f into XMM0 before the loop (comiss level, xmm0); ours keeps a memory operand and pads the loop; tried literal, 0.25f < level, const/float locals, do-while pointer loop, continue chain, level local

Counts: 10 matched / 12 attempted / 12 assigned.

NEW MATCHING RULES
1. A bool return of `m_x == 2` under `if (flag)` needs the ternary form `? true : false` to get `cmp; sete al; ret` (plain `==`, `!a || b` produce a branchy epilogue) (0x1538D0).
2. Reading a 1-bit bitfield as a bool return gives `mov al,[m]; and al,1; ret`; `(f & 1) != 0` adds `xor eax,eax` (0x153890).
3. Stand-in recipe: a callee taking `this`=EDI (callee does not write it) needs a second long-lived value in the stand-in (a local read before the first call, used after both calls) so the stand-in itself gets this=EDI, local=ESI (0x147700, 0x146280).
4. Stand-in for a callee with `this`=EAX: use `this` once, before the first call, and not afterwards; use after the call moves it to ESI.
5. Stand-in params (count=EDI, bytes=ESI) for 0x1556C0: declare (count, bytes) so the last-declared gets ESI.
6. A stand-in's index-in-EAX param must be consumed before the opaque call (`g_sink = index; call; return g_sink`); `index+1` is sunk past the call and puts it on the stack.
7. A variants.py block that starts with a non-function line (e.g. a static) makes the harness lose the symbol (reported as ERR); not a match.

SPLIT CORRECTIONS
none. (0x1552E0 is flagged mid-instruction in wave4's candidate list, but it is a real function start: push ebp ... ret 4, and it matches.)

MERGE ITEMS
- New headers (mine): include/audio/musicplayerdata.h (CMusicPlayerImpl full field layout + methods 0x1538D0, 0x153580, 0x153890, 0x1532D0, 0x154370; CSoundHandle at 0x1CB1C0/0x1CB210; externs g_audioStreamPool 0x40B318, g_soundRandom 0x4A1BE0, ShuffleBytes 0x1556C0, BuildTrackBankPath 0x155060, path tables 0x3EC8D8-0x3EC918, g_language 0x45B9BC) and include/audio/audio014.h (CWaveBank, CVehicleSoundSlot, CAmbientLoop, CAmbientSlot, CAmbientAudio overlay).
- audio/musicplayer.h (not mine): CMusicPlayer should gain the fields in CMusicPlayerImpl and the five new methods; CMusicPlayerImpl overlays the same object. Func_1552E0 and Func_1553D0 are defined as CMusicPlayer members through a cast to the Impl.
- audio/audiogame.h: CAudioGame1A90 / CVehicleSoundBanks are still m_pad blobs; CAmbientAudio (audio014.h) is the +0x1A90 object (slots +0xF0 x16 stride 0x130, loops +0x13F0 x16 stride 0x5C); CVehicleSoundBanks holds a CWaveBank at +8 and five CVehicleSoundSlot at +0xD0.
- 0x40B318 (g_audioStreamPool) = g_soundMgr+8 = CSoundMgr::m_streams (CSoundStreams); declare once in soundmgr.h as CAudioStreamPool.
- ambientaudio.h already has g_audioRandom (0x40F790); 0x4A1BE0 is a different CRandom, named g_soundRandom here.
- 0x1CB210/0x1CB1C0: CSoundHandle (a stream/voice handle object with +0x14 handle, +0x2E type). Identify it.
- Harness stand-ins: harness/audio/audio_014.{drv,standins}.cpp, audio_020.{drv,standins}.cpp (new). harness/audio/C_vt_003AD188.audiogame.cpp has its own CVehicleSoundBanks::Init stand-in; replace it with the real one at ltcgfull time.

PROPOSED config/symbols.csv ROWS (only addresses not already present; 0x0014A490 already exists)
0x001538D0,CMusicPlayer::Func_1538D0,func,this=eax,matched,src/audio/audio_020.cpp,stream absent or state==2
0x00153580,CMusicPlayer::Func_153580,func,this=eax,matched,src/audio/audio_020.cpp,current song size
0x00153890,CMusicPlayer::Func_153890,func,this=ecx,matched,src/audio/audio_020.cpp,stream running
0x001532D0,CMusicPlayer::Func_1532D0,func,this=eax,matched,src/audio/audio_020.cpp,request resume; tail-calls 0x153230/0x155BB0
0x00154370,CMusicPlayer::ReleaseHandle,func,this=edi,matched,src/audio/audio_020.cpp,drops the cue handle at +0x5EC
0x001552E0,CMusicPlayer::Func_1552E0,func,this=stack ret 4,matched,src/audio/audio_020.cpp,stops and frees the stream at +0x5E0
0x001553D0,CMusicPlayer::Func_1553D0,func,this=ecx,nonmatching,src/audio/audio_020.cpp,RNG step order
0x00155060,BuildTrackBankPath,func,"id stack, path stack, ret 0xC",matched,src/audio/audio_020.cpp,tracks\<lang><region>.xwb
0x001556C0,ShuffleBytes,func,"bytes=esi count=edi",guess,src/audio/audio_020.cpp,not decompiled
0x001CB1C0,CSoundHandle::Stop,func,this=esi,guess,disasm,
0x001CB210,CSoundHandle::IsActive,func,this=ecx,guess,disasm,
0x00142C80,CAmbientLoop::StopVoice,func,this=edi,matched,src/audio/audio_014.cpp,
0x00142890,CAmbientLoop::Release,func,this=eax,guess,disasm,not decompiled
0x00147700,CAmbientSlot::Release,func,this=edi,guess,disasm,not decompiled
0x00148C10,CWaveBank::Init,func,this=eax,guess,disasm,not decompiled
0x00146280,CAmbientAudio::ReleaseAll,func,this=eax,matched,src/audio/audio_014.cpp,
0x00146480,CAmbientAudio::IsAnyAudible,func,this=eax,nonmatching,src/audio/audio_014.cpp,
0x0040B318,g_audioStreamPool,data,,likely,src/audio/audio_020.cpp,CSoundMgr+8
0x004A1BE0,g_soundRandom,data,,likely,src/audio/audio_020.cpp,CRandom used by the music shuffle
0x005A8A08,kSongSizeScale,data,,likely,src/audio/audio_020.cpp,46.4399 float copied by XCU 0x2BE780
