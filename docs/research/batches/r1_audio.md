# r1_audio (Opus small batch): audio_015 6/12 new matches (TU now 9/15)
NONMATCHING: 0x14FC30 and 0x14E780 (block layout of a compare chain), 0x1518F0 (lea order, 2 lines), 0x1509F0 (store order of an inlined CSoundParams init), 0x150D40 (64-bit id compare via registers), 0x14C880 (CQuat::ToMatrix inlined here but out of line in the game).
Rules:
- A char parameter passed to a bool callee parameter changes which scratch register an int parameter gets.
- `p->S::S()` initialises in place with straight stores; placement new adds a null check and `*p = S()` a temporary plus rep movsd.
- A pinned (CONV_STACK) pointer passed through to a custom-convention callee reproduces stack-homed parameters.
- A stand-in leaf with a real body gets a=EAX b=ECX; a stub that only stores the pointers swaps them.
- Hoist a global load (CStageBase *cur = g_race.current;) to get the early mov plus the reload.
- Return CMatrix by value to get the two 0x40-byte copies.
- `#pragma inline_depth(0)` stops all inlining; there is no per-header-inline control.
Split: 0x14C880 is about 0x570 bytes; 0x14C930 is a false start (removed).
Merge items:
- vec4.h: CVec4::NormaliseFast (0xFF030) should be header inline.
- trackaudio.h: replace the At<> raw accessors with members.
- CModeSlot36 is duplicated in gameobj.cpp and audio_015.cpp; gamemode.h slot 36 should return int.
- g_raceState.f0c/f10 (0x73A190) is the 64-bit track CgsID.
0x0014C880,CTrackAudio::Update,func,"this=ebx",likely,src/audio/audio_015.cpp,real size ~0x570
0x0014CDF0,CTrackAudio::Func_14CDF0,func,"this=edi",matched,src/audio/audio_015.cpp,releases the two crash streams
0x0014D580,CTrackAudio::Func_14D580,func,"this=ecx car=esi",matched,src/audio/audio_015.cpp,random crash variant
0x0014E780,CTrackAudio::Func_14E780,func,"this=stack flag=ecx type=edx ret 0xC",nonmatching,src/audio/audio_015.cpp,
0x0014EAC0,CTrackAudio::Func_14EAC0,func,"this=esi pos=edi ret 4",matched,src/audio/audio_015.cpp,
0x0014FC30,CTrackAudio::Func_14FC30,func,"this=eax type=ecx ret 8",nonmatching,src/audio/audio_015.cpp,
0x001509F0,CTrackAudio::Func_1509F0,func,"pos=eax sound=ecx this=stack ret 0x14",nonmatching,src/audio/audio_015.cpp,starts a looped voice
0x00150AF0,CSoundParams::UpdateFade,func,"this=ecx pos=eax slot=stack ret 0x10",matched,src/audio/audio_015.cpp,
0x00150D40,CTrackAudio::Func_150D40,func,"this=ebx pos=eax",nonmatching,src/audio/audio_015.cpp,
0x001512C0,CTrackAudio::Func_1512C0,func,"this=stack ret 4",matched,src/audio/audio_015.cpp,
0x001513E0,CTrackAudio::Func_1513E0,func,"buf=eax",matched,src/audio/audio_015.cpp,builds the track sound directory path
0x001518F0,CTrackAudio::Func_1518F0,func,"idx=eax this=ecx ret 8",nonmatching,src/audio/audio_015.cpp,listener cone test
0x000FF0E0,ClampedDot,func,"a=eax b=ecx ret xmm0",guess,src/audio/audio_015.cpp,dot clamped to [-1 1]
0x001CC010,CVoicePool::Release,func,"this=eax voice=stack ret 4",guess,src/audio/audio_015.cpp,
0x001F9310,RwStreamCmd_1F9310,func,"cdecl",guess,src/audio/audio_015.cpp,
0x001F93C0,RwStreamSetState,func,"cdecl",guess,src/audio/audio_015.cpp,
