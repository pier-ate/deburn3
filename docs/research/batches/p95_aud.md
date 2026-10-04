p95_aud report

va         | size | status        | attempts | note
0x001C9900 | 0xc1 | MATCH         | 2        | CSoundBank::Func_1C9900: bubble sort of entries[] by 64-bit id; index form entries[i]/entries[i+1] matches, pointer-walk form does not
0x001537C0 | 0xcd | MATCH         | 3        | CMusicPlayerImpl::Func_1537C0: needs `if (m_useStream) {...} else OpenSong` order and `song <= 0x15` first arm
0x0014A200 | 0xcf | MATCH         | 1        | CVehicleSoundSlot::Update (virtual slot 2): Release() virtual call, then clears voices (flags = 0, not &= 1)
0x00152E00 | 0xcf | MATCH         | 2        | CMusicPlayerImpl::Func_152E00 (this on stack, ret 4); m_550 must be written as int
0x00153B00 | 0xd1 | MATCH         | 1        | CMusicPlayer::Init (this=ESI)
0x001CBF30 | 0xd4 | NONMATCHING   | 8        | CFeVoicePool::Acquire(bool all): only the list-link block differs (game caches p->head in edx, ebx=0 pinned at entry (cmp eax,ebx); ours reloads [ecx+0x18] and uses test); untried: cache head in a local. Permuter candidate.

Counts: 5 matched / 6 attempted / 6 assigned. TU progress: audioengine 44/52, audio_020 27/31, audio_014 11/13 (no regressions; feloadtask 4/5 as before, LoadMovie already NONMATCHING).

New rules
- A bool param read as a byte at [esp+N] (mov al,[esp+0x14]; test al,al) in a callee-pop member: declare it bool (Acquire's old `int index` was wrong; callers pass 0/1 flag).
- Bubble sort over 16-byte entries compared as unsigned __int64: use index form entries[i] > entries[i+1] and swap via CBankEntry temp; pointer-walk form changes registers.
- A helper that "returns node or 0" feeding `lea ebp,[eax+8]` (voice = node+8 even for node==0) = a forced-inline PopFree returning 0; shared tail.
- Pool slot find loops: "found -> jump to a block that sets used and reloads slots[j].id; fail falls through to `xor edx,edx`" = `goto done` form with `id = 0` after the loop (plain break form with id preset 0 does not match).
- Two arms of `if (x > K) {A} else {B}` with ESI-free code: write the `<=` arm first when the original tests `jg` to the second block.

Split corrections: none.

Merge items (include/ additions only)
- include/audio/musicplayerdata.h: CMusicPlayerImpl::Func_152E00(); externs g_sfxScaleC (0x3EC930), g_sfxScaleD (0x3EC934), g_sfxScaleDefaults[] (0x3EC938), g_eaTraxDir (0x3EC438), g_eaTraxSuffix (0x3EC43C), g_eaTraxLow (0x3EC444), g_eaTraxHigh (0x3EC448), g_eaTraxExt (0x3EC44C).
- include/app/feloadtask.h: CFeVoicePool::Acquire parameter changed int -> bool (comment names it `all`); updated harness/app/feloadtask.drv.cpp stand-in and src call Acquire(0) still compiles.
- src/cg1/audio/audioengine.cpp: SPoolRaw fields pad20/pad28 renamed to m_20/m_28 (local struct).
- Harness stand-ins removed because the function is now in src: CSoundBank::Func_1C9900 (audioengine.drv.cpp), CMusicPlayerImpl::Func_1537C0 (audio_020.standins.cpp), CVehicleSoundSlot::Update (audio_014.drv.cpp). Added: CMusicStream::OpenSong, CMusicStream::Init, Utf8ToUnicode, sfx/EATrax globals in audio_020.standins.cpp; driver cases 46/47 in audioengine.drv.cpp; calls to Init/Func_1537C0 in audio_020.drv.cpp.

Proposed symbols.csv rows
0x001C9900,CSoundBank::Func_1C9900,function,thiscall-stack-this,medium,p95_aud,bubble-sorts entries[] by id
0x001CBF30,CFeVoicePool::Acquire,function,thiscall,medium,p95_aud,pops a voice node from the free list; bool all reserves every slot
0x001537C0,CMusicPlayerImpl::Func_1537C0,function,register(this=EDI song=EAX),medium,p95_aud,starts a song (EATrax path via sprintf or OpenSong)
0x00152E00,CMusicPlayerImpl::Func_152E00,function,thiscall-stack-this,medium,p95_aud,resets player state (called by CMusicPlayer::Init)
0x003EC438,g_eaTraxDir,data,,medium,p95_aud,"tracks\"
0x003EC43C,g_eaTraxSuffix,data,,medium,p95_aud,"_EATrax"
0x003EC444,g_eaTraxLow,data,,medium,p95_aud,"0"
0x003EC448,g_eaTraxHigh,data,,medium,p95_aud,"1"
0x003EC44C,g_eaTraxExt,data,,medium,p95_aud,".xwb"
0x003EC930,g_sfxScaleC,data,,medium,p95_aud,float 0.455
0x003EC934,g_sfxScaleD,data,,medium,p95_aud,float 0.6
0x003EC938,g_sfxScaleDefaults,data,,medium,p95_aud,float[10] defaults copied by CMusicPlayer::Init (entries 0 2 4 6)

Context pack errors/gaps
- 0x14A200 pack labelled 0x40B7F4 as kMenuSound; it is CSoundMgr::m_banks (this of CSoundBankList::Unload, EBX).
- 0x152E00 pack said "free function"; it is a member with this on the stack (CONV_STACK_THIS); Init's `push esi` before the call is the argument.
- Pack listed globals 0x3EC438..0x3EC44C as g_sfxGainCScale+N; they are string pointers (EATrax path pieces).
- tryfn.py prints the diff of a function BEFORE its status line, and prints every function of the TU.
- Pack truncated 0x1CBF30's disassembly; needed xbedis for the tail.
