Report p109_aud (matched 4 of 6 attempted/assigned; harness MATCH is per-function evidence only)

va        | size  | status       | attempts | note
0x1CB5B0  | 0x108 | NONMATCHING  | 5 | CStreamVoice::Func_1CB5B0(path, b) this=ESI ret 8. Only the order of loads/stores of +0x130/+0x134/+0x138 into +0x118/+0x114/+0x11C differs (game: loads 138,134,130; stores 11c first, 114 after the self store, 118 late). Tried ascending/descending/game order/temporaries. Permuter candidate.
0x1CAD10  | 0x113 | MATCH        | 3 | CPlayerChannel::Update. Needed unsigned char group index (movzx) and `g = gain * g_audio4A1EF0` (not `g *= x`) for the mulss operand order.
0x1CB7E0  | 0x0F4 | MATCH        | 1 | CStreamVoice::Func_1CB7E0 (real size 0xF4 + jump table). switch case order 1, 8, 6(falls into)5.
0x1CC2C0  | 0x118 | NONMATCHING  | 4 | InitPoolVoice(voice=EAX, cfg=EDI). Convention and all code match; only XMM homes of pooled floats differ (game: 1.0 -> XMM1 and zero -> XMM0 loaded first, 22000 -> XMM1 later; ours 1.0 XMM0, 22000 XMM1, zero last). Tried store orders, zero local, 22000 first. Permuter candidate.
0x1CB6C0  | 0x119 | MATCH        | 1 | CFeStreamVoice::Open. The params a and b are address-taken: the game passes &a, &b as the out-pointers of Func_1CBB50 (float *level, int *value), so Open(path, a, b, c) is written `Func_1CBB50((float *)&a, &b)`; `a` is also Func_1CBBC0's `remaining` and `b` is Func_1CB5B0's 2nd arg.
0x1550B0  | 0x12A | MATCH        | 2 | LoadTrackBank; kind and flag are bool (byte test). Builds "tracks\" + id[0..1] + "\" + id[3..4] + "_" + id[6] + '1' + "\" into a local via inlined strcpy/strcat and strncat(.,.,2), then sprintf(path,"%s%s%s%s",buf,g_bankLanguage[g_language],g_bankDjRace,g_bankExt).

TU progress (progress.py): audioengine 46/56 -> 49/61; audio_020 29/34 -> 30/35. No regression.

New rules
- A stack param whose address is passed to a callee while the function never otherwise needs it as a local (here Open's `a`,`b` passed as &a/&b out-pointers) shows in the game as `lea ecx,[esp+N]` into the incoming-argument area: write the call with &param (cast as needed).
- MSVC inlines strcpy(buf,"literal") as dword stores and strcat(buf,"\\") as inline strlen-scan + 2-byte store (no CRT call), strncat stays a call.
- float `g *= x` vs `g = gain * x`: for `if (!f) g = gain * x; g = g * v;` MSVC keeps gain in XMM0 and emits `mulss xmm0,[x]`; `g *= x` after `float g = gain` emitted `movss xmm1,[x]; mulss xmm1,xmm0; movaps` (0x1CAD10).
- A char index into a table (movzx) = `unsigned char` local copy of a plain char member.

Split corrections: none. (0x1CB7E0 true size is 0xF4 plus the 8-entry jump table at 0x1CB8D4; the pack's 0x114 included the table and padding.)

Merge items (header owners)
- include/audio/trackaudio.h: added CStreamVoice::Func_1CB5B0(const char *path, int b) // 0x1CB5B0 (this=ESI, ret 8).
- include/cg1/audioengine.h: added CPlayerChannel::Update() 0x1CAD10; extern "C" RwSoundSetFrequency(int,float) 0x20BC80; RwDspSetValueF(int,float) 0x20BCB0 (same function as RwDspSetValue(int,int) declared in camera/enginedsp.h; the game passes a float by stack); Rw1FAFA0(5 ints), Rw1F6370(2), Rw1F63B0(3), Rw1F5AA0(1), Rw1FB1A0(2); struct SVoiceInitCfg; InitPoolVoice(CPoolVoice *, const SVoiceInitCfg *) 0x1CC2C0.
- include/audio/musicplayerdata.h: added extern const char *g_bankDjRace (0x3EC8E4 "djrace"); CHANGED LoadTrackBank's last two params from int to bool (all callers pass constants; only src/audio/audio_020.cpp calls it).
- RwDspSetValue vs RwDspSetValueF: same address, two declarations; unify when the RW externs are given their final names.
Harness: removed stand-ins CStreamVoice::Func_1CB7E0 and SPlayerChan::Update (drv), LoadTrackBank (audio_020.standins); added audio_020.cgsid.cpp (includes valuedb_001.cpp) and audio_020.crt.cpp (crtstr.h: strncat, _aulldvrm) in harness/audio/.

Proposed symbols.csv rows
0x001CB5B0,CStreamVoice::Func_1CB5B0,func,this=esi;ret 8,guess,p109_aud,starts the stream file; stack path then b
0x001CAD10,CPlayerChannel::Update,func,this=eax,guess,p109_aud,per-frame levels of one player channel then PoolStreamUpdate
0x001CB6C0,CFeStreamVoice::Open,func,this=eax;path=ecx;c=edi;ret 8,guess,p109_aud,opens/advances the soundtrack voice state machine
0x001CC2C0,InitPoolVoice,func,voice=eax;cfg=edi,guess,p109_aud,initialises one 0x40-byte pool voice
0x0020BC80,RwSoundSetFrequency,func,cdecl,guess,p109_aud,(handle; float hz)
0x001FAFA0,Rw1FAFA0,func,cdecl,guess,p109_aud,5 int args; returns handle stored at voice+0xC
0x001F6370,Rw1F6370,func,cdecl,guess,p109_aud,(1,7) returns handle stored at voice+4
0x001F63B0,Rw1F63B0,func,cdecl,guess,p109_aud,(obj,0,value) returns a byte
0x001F5AA0,Rw1F5AA0,func,cdecl,guess,p109_aud,(obj) returns handle stored at voice+8
0x001FB1A0,Rw1FB1A0,func,cdecl,guess,p109_aud,(a,b)
0x003EC8E4,g_bankDjRace,data,const char *,guess,p109_aud,"djrace" bank name

Pack corrections / gaps
- Pack said 0x1CB7E0 is 0x114 bytes (note says disasm ends 0x1CB8D4): the jump table follows; fine.
- Pack's "Open" decl comment lists a and b as plain stack args; it did not say they are address-taken (found from the lea of the incoming-arg slots).
- Callees 0x20BC80/0x1FAFA0/0x1F6370/0x1F63B0/0x1F5AA0/0x1FB1A0 had no decl; 0x20BCB0 decl takes int but is called with a float.
- No pointer to an existing CRT strncat/_aulldvrm stand-in file for audio_020 (had to find harness/assets/crtstr.h).
- The pack gave the 0x3EC8E4 data as unknown; it is a const char * "djrace".
