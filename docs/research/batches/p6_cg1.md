REPORT p6_cg1 (Sonnet 5.5)

va | size | status | attempts | note
0x001C0790 | 0x5b | NONMATCHING | 8 | UpdateUiList (src/cg1/render2d/render2d_004.cpp, new). Original pushes ECX + EBX/EBP/ESI/EDI at entry; ours pushes EBP/EDI only inside the loop guard. Body otherwise same. Tried: while/do-while/index, dead CVec2 local, dead asm-addressed int, aligned frames in HarnessEntry/2 noinline callers/Update/DrawUiItem stand-ins, real CRaceClock::Update/ApplyRate as callee.
0x001C9600 | 0x5b | MATCH | 4 | CFeStreamBuffer::Release; the loads-first order of the 16-byte hook copy needs g_defaultMemHooks NOT escaped in the driver (see rules)
0x001C9840 | 0x5c | MATCH | 3 | CSoundBank::Func_1C9840 (CONV_STACK_THIS), `if (0 < count) { do {...; i++; e++; } while (i < count); }`
0x001CA620 | 0x5d | MATCH | 3 | CSoundMgr::Func_1CA620 (CONV_STACK_THIS); Shutdown stand-in needs this=EBX
0x001B7100 | 0x5e | MATCH | 2 | DispatchMsgSlot(msg, player): msg=EBX, player=ESI
0x001C98A0 | 0x5e | MATCH | 2 | CSoundBank::Func_1C98A0
0x001CB970 | 0x63 | MATCH | 1 | CStreamVoice::Func_1CB970 (this=EDI)
0x001B6A20 | 0x64 | MATCH | 1 | SPeerLink::Attach(owner=EAX, arg, unused) this=ECX, ret 8 (unused trailing stack param pinned with CONV_STACK)
0x001B6CD0 | 0x67 | MATCH | 1 | SPeerLink::Open(owner=EAX, arg) this=ESI, ret 4
0x001CBB50 | 0x67 | MATCH | 1 | CStreamVoice::Func_1CBB50(float *level, int *value), this=ESI, ret 8
0x001B6A90 | 0x69 | MATCH | 1 | SPeerLink::Close, this=ESI
0x001B7380 | 0x69 | MATCH | 4 | CNetPlayer::Func_1B7380 (this=EDI)
Bonus: 0x001B6DB0 CNetPlayer::Reset (was NONMATCHING) now MATCH with the same pointer-walk trick; annotation updated.
Counts: 11/12 matched of 12 assigned (plus 1 bonus). progress.py: online_001 14/14 (cg1) , audioengine 24/25 (the 25th is the older FindSound NONMATCHING), render2d_004 0/1.

NEW RULES
- Loop whose induction pointer must be based on a middle field (orig `lea eax,[edi+0x34]` with stores at [eax-8],[eax-4],[eax],[eax+0x238]..): write `int *p = (int *)&m_inSlots[0].msg;` then `p[-2]=-1; p[-1]=-1; p[0]=0; p[0x8e]..p[0x90]; ...`, wrapped as `int i = 0; if (0 < count) { do { ...; i++; p += 6; } while (i < count); }`. i++ BEFORE the pointer step gives `inc esi; add eax,0x18`. Matches 0x1B7380 and 0x1B6DB0 (struct-index loops always based at +0x30).
- A pointer returned by a call is only proven not to alias a global that is never address-taken. To reproduce the loads-first copy (ecx=[g+0]; edx=[g+4]; [eax]=ecx; ecx=[g+8]; [eax+4]=edx; ...) do NOT put the source global in harness_escape; then plain `*GetHooks() = g_default;` matches.
- `cmp esi,eax` vs `cmp eax,esi` follows operand order: `this == g_owner` gives `cmp esi,eax`.
- `jbe` after `test r,r` on an unsigned count = `if (0 < count)` (`if (count)` gives je).
- Stand-in with this=EBX: give two locals 3 uses each across g_fp() calls, plus `this` used twice after. Inline `__asm xor esi/edi` alone moved `this` to ECX.
- if/else with two calls differing in a constant arg (handler(1,..)/handler(0,..)) on `test byte [x],2; je` reproduces the diamond; `(x & 2) != 0` as an argument gives shr/and/push.
- Unused trailing stack param on a member that still has `ret 8`: CONV_STACK(unused) kept it (0x1B6A20).

SPLIT CORRECTIONS
- none. 0x1C07F0 (callee of 0x1C0790, recursive, 0x93 bytes) is still undecompiled in tu 546; 0x1C9900 (CSoundBank::Func_1C9900, this on stack, ret 4) undecompiled in tu 559.

MERGE ITEMS FOR HEADER OWNERS (additions only)
- include/cg1/netpeers.h: added SPeerOwner (vtable, slot 7 Detach, address[16] at +0x1C) and SPeerLink (table + fields 0x524..0xAC2; Attach/Close/Open).
- include/cg1/audioengine.h: added CBankEntry, CSoundBank (+Func_1C9840/1C9900/1C98A0), RwList*/RwHandleRelease/RwStreamGetState/RwStreamGetInfo externs, SRwStreamInfo, SOnlineMemHooks, GetOnlineMemHooks, g_defaultMemHooks.
- include/audio/trackaudio.h: CStreamVoice::Func_1CB970(), Func_1CBB50(float*, int*).
- include/audio/soundmgr.h: CSoundMgr::Func_1CA620().
- include/cg1/uilist.h: NEW file (SUiItem/SUiItemList/SUiState/SUiView, g_uiClock, DrawUiItem, UpdateUiList).
- New harness files: harness/cg1/online/online_001.ip.cpp (includes real src/net/net_009.cpp + CRT stubs), harness/cg1/audio/audioengine.cgsid.cpp (includes real CgsIDFromString), harness/cg1/render2d/render2d_004.drv.cpp.
- SNetMsgSlot.pad[1]/pad[2] are really {handler fn ptr (+0x10), handler arg (+0x14)} of the out slots; could be named.
- g_onlineFree is redeclared in src/cg1/audio/audioengine.cpp (same type as cg1/lobbyclient.h).

PROPOSED symbols.csv ROWS
0x001C0790,UpdateUiList,function,cdecl,low,p6_cg1,"calls g_uiClock.Update then DrawUiItem per 0x28-byte item; NONMATCHING prologue"
0x001C07F0,DrawUiItem,function,cdecl,med,p6_cg1,"recursive; 7 stack args; not decompiled"
0x0049FA98,g_uiClock,data,,likely,p6_cg1,"CRaceClock instance used by the 2D UI"
0x001C9600,CFeStreamBuffer::Release,function,custom(esi=this),high,p6_cg1,"restores default online alloc hooks if owner; frees buffer"
0x001C9840,CSoundBank::Func_1C9840,function,"this on stack, ret 4",high,p6_cg1,"fills entry ids from RW list"
0x001C9900,CSoundBank::Func_1C9900,function,"this on stack, ret 4",med,p6_cg1,"not decompiled"
0x001C98A0,CSoundBank::Func_1C98A0,function,custom(esi=this),high,p6_cg1,"clears entries, frees list"
0x001CA620,CSoundMgr::Func_1CA620,function,"this on stack, ret 4",high,p6_cg1,"releases listeners, voice list, stream pool"
0x001CB970,CStreamVoice::Func_1CB970,function,custom(edi=this),high,p6_cg1,"frees stream handles"
0x001CBB50,CStreamVoice::Func_1CBB50,function,"custom(esi=this) ret 8",high,p6_cg1,"reads level/value of a playing stream"
0x001B6A20,SPeerLink::Attach,function,"custom(ecx=this,eax=owner) ret 8",high,p6_cg1,"session+0x4E0 link"
0x001B6A90,SPeerLink::Close,function,custom(esi=this),high,p6_cg1,
0x001B6CD0,SPeerLink::Open,function,"custom(esi=this,eax=owner) ret 4",high,p6_cg1,
0x001B7100,DispatchMsgSlot,function,"custom(ebx=msg,esi=player)",high,p6_cg1,"calls the handler registered for msg->type"
0x001B7380,CNetPlayer::Func_1B7380,function,custom(edi=this),high,p6_cg1,"clears message slot tables"
0x001E0E00,GetOnlineMemHooks,function,cdecl,med,p6_cg1,"returns 0x7593D4 (hook table; slot 1 = g_onlineFree)"
0x004A1BC0,g_defaultMemHooks,data,,likely,p6_cg1,"16-byte default copy of the online hook table"
0x004A1ED8,g_memHookOwner,data,,likely,p6_cg1,"CFeStreamBuffer* that installed custom hooks"
0x001F65A0,RwListCount,function,cdecl,low,p6_cg1,"thunk to 0x1FE1C0 with arg+0xC"
0x001F6590,RwListGet,function,cdecl,low,p6_cg1,"thunk to 0x1FE140 with arg+0xC"
0x001F68D0,RwListDestroy,function,cdecl,low,p6_cg1,
0x001F6720,RwListFree,function,cdecl,low,p6_cg1,
0x001F5A30,RwHandleRelease,function,cdecl,low,p6_cg1,
0x001F9400,RwStreamGetState,function,cdecl,low,p6_cg1,
0x001F9220,RwStreamGetInfo,function,cdecl,low,p6_cg1,"fills {value,mode=3,level,flag=1}"

CONTEXT PACK GAPS
- Pack did not say that 0x1B6A20/6A90/6CD0 `this` is session+0x4E0 (SPeerLink) nor that the owner at +0x524 has its name text at +0x1C; found via call-site asm.
- 0x1C9600's callee 0x1E0E00 is a 1-instruction function returning 0x7593D4 (pack showed only "?"); print tiny callees' disassembly.
- Struct guesses (CSfxPlayer/CSoundFormat/CMusicPlayerImpl) for 0x1C9600/0x1C9840 are wrong (real: CFeStreamBuffer / CSoundBank); heuristic by offsets only.
- harness/app/feloadtask.drv.cpp already stands in for CFeStreamBuffer::Release; the real one now lives in audioengine.cpp (separate TUs, no conflict; feloadtask still 4/5).
- progress.py counts `// FUNCTION: 0x...` comments inside harness files as targets (copying src bodies into a driver must strip those comments).
