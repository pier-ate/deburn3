p164_aud report

va | size | status | attempts | note
0x001C9660 | 0xf8 (batch said 0x1d5) | MATCH (harness) | 7 | BankRead, src/cg1/audio/audioengine.cpp; __stdcall (slot=ECX, owner=EBX, name=EDI, bank=ESI, size stack)
0x001CCED0 | 0x1fd | NONMATCHING | 6 | PoolVoiceUpdate; frame/jump targets/instruction set equal; state-3 fade block load scheduling (step/volume/priority order) and shared RwSoundSetParam tail offset differ
0x00136DA0 | 0x1df | MATCH (harness) | 5 | CVehicleAudio::ResetState (this=ESI), src/audio/vehicleaudio.cpp
0x00142690 | 0x1f6 | not-attempted | 0 | tool-call budget used up on the three functions above
0x00148EE0 | 0x1e4 | not-attempted | 0 | CVehicleSoundSet::Load, tool-call budget used up

TU counts (tryfn whole-TU lines): audioengine 54/69 -> 55/71, vehicleaudio 9/17 -> 10/18. No previously matching function regressed (the lists of "differs" are the pre-existing NONMATCHING ones). audio_014 untouched.

New matching rules
- Two paths returning the same value: an explicit `default: return false;` in a switch plus `break` paths falling to a final `return false;` merges them into the TOP block (BankRead); a bare final return puts the shared block at the end.
- strcpy-style inline loop: `const char *s=name; char *d=bank->name; while ((*d++=*s++)!=0);` gives the single-IV (dst-src offset) form; do/while with ch variable gives two pointers.
- Test-then-identical-stores in both arms of `if (flag) {stores; return;} stores; ...`: the compiler hoists the cmp first and emits the hoisted stores in REVERSE source order (ResetState 0x136DA0): write the stores reversed to get the game's order.
- Registration of N floats via g_valueDB->m_registry.RegisterFloat(...) with NO local for the registry (a local `r` hoists g_valueDB and the +0x10).
- A dead write-only `volatile bool spill = x;` local in one branch reproduces an unread `mov [esp+7],dl` frame slot (PoolVoiceUpdate).
- _ftol2 stand-in must be non-LTCG (clobbers ECX): harness/cg1/audio/audioengine.ftol2.nogl.cpp now exists; the driver's old LTCG naked _ftol2 was removed.

Split corrections
- 0x1C9660 BankRead is 0xf8 bytes (0x1c9660-0x1c9758) followed by its jump table (dword table 0x1c9758, byte index table 0x1c9764, 0xd1 entries); batch size 0x1d5 includes the tables.
- 0x148EE0 is 0x1e4 bytes (ends 0x1490c4 where the jump table starts).

Merge items (headers; additions only)
- include/cg1/audioengine.h: added `extern unsigned char g_audioLangC; // 0x003F7BD6`.
- include/audio/vehicleaudiomgr.h: added CEngineLayers::Clear() (0x13B480, this=EAX), CVehicleAudio::ResetState() (0x136DA0), and externs g_boostVolumesRegistered (0x4A1DC5), g_boostVolume (0x47A024), g_boostReadyVolume (0x47A01C), g_boostInVolume (0x47A030), g_boostOutVolume (0x479EC4), g_boostChainVolume (0x47A028), g_aiBoostInVolume (0x47A02C), g_aiBoostLoopVolume (0x47A018), g_boostCfgPath (0x3EC080), g_boostGroupA (0x3EC084), g_boostGroupB (0x3EC088). The data definitions are only in the harness driver; they need real owners (datadefs.py).
- src/cg1/audio/audioengine.cpp: BankRead is now defined (signature changed from void* owner to SBankOwner*; the declaration was file-local; the driver stand-in was replaced with RwBankOpen/RwBankPoll/RwBankFinish stand-ins). New file-local externs RwBankOpen 0x1F6D40, RwBankPoll 0x1F70C0, RwBankFinish 0x1F6890, RwSoundSetParam 0x1FBB40, RwSoundGetParam 0x1FBBB0 (all cdecl, outside LTCG). PoolVoiceUpdate stand-in removed from driver (now real).
- Harness files touched: harness/cg1/audio/audioengine.drv.cpp, new harness/cg1/audio/audioengine.ftol2.nogl.cpp, harness/audio/vehicleaudio.drv.cpp. Other harnesses that #include src/cg1/audio/audioengine.cpp would now need RwBank*/RwSoundSetParam/GetParam stand-ins (not checked).

symbols.csv rows
0x001C9660,BankRead,function,stdcall(ecx=slot ebx=owner edi=name esi=bank; stack size),high,p164_aud,reads a sound bank file / polls the load; jump table 0x1C9758
0x001CCED0,PoolVoiceUpdate,function,esi=voice,medium,p164_aud,fade in/out step of a pooled voice
0x00136DA0,CVehicleAudio::ResetState,function,thiscall(esi),high,p164_aud,clears fields and registers the boost volumes in the ValueDB once
0x0013B480,CEngineLayers::Clear,function,eax=this,low,p164_aud,called by ResetState; not decompiled
0x001F6D40,RwBankOpen,function,cdecl,low,p164_aud,8 args (name handle size 0 0 0 0x20000 owner)
0x001F70C0,RwBankPoll,function,cdecl,low,p164_aud,returns char-like status (0x30/0x50/0x70/0x100 handled)
0x001F6890,RwBankFinish,function,cdecl,low,p164_aud,owner arg
0x001FBB40,RwSoundSetParam,function,cdecl,low,p164_aud,(handle param flag value)
0x001FBBB0,RwSoundGetParam,function,cdecl,low,p164_aud,(handle param flag arg) returns int
0x003F7BD6,g_audioLangC,data,,low,p164_aud,byte compared with a voice priority (+0x3E)
0x004A1DC5,g_boostVolumesRegistered,data,,medium,p164_aud,
0x0047A024,g_boostVolume,data,,medium,p164_aud,ValueDB "Boost Volume"
0x0047A01C,g_boostReadyVolume,data,,medium,p164_aud,ValueDB "Boost Ready Volume"
0x0047A030,g_boostInVolume,data,,medium,p164_aud,ValueDB "Boost In Volume"
0x00479EC4,g_boostOutVolume,data,,medium,p164_aud,ValueDB "Boost Out Volume"
0x0047A028,g_boostChainVolume,data,,medium,p164_aud,ValueDB "Boost Chain Volume"
0x0047A02C,g_aiBoostInVolume,data,,medium,p164_aud,ValueDB "AI Boost In Volume"
0x0047A018,g_aiBoostLoopVolume,data,,medium,p164_aud,ValueDB "AI Boost Loop Volume"
(g_boostLoopVolume = "Boost Loop Volume", g_aiBoostOutVolume = "AI Boost Out Volume": already named)

Context pack gaps
- BankRead: pack said "no decl" for callees 0x1F6D40/0x1F70C0/0x1F6890; the TU already had a forward declaration and a driver stand-in of BankRead itself that had to be removed (the pack did not list that the driver defines the target).
- Pack listed the same-TU driver stand-in of PoolVoiceUpdate only as "already declared"; the stand-in in the driver had to be removed by hand.
- _ftol2: pack shows stand-in harness/ai/ai_016.ftol2.nogl.cpp but the driver already had an LTCG naked _ftol2 (duplicate symbol); not flagged.
- 0x136DA0's "callee 0x13B480 no ret (noreturn?)" is a false positive (callee-saved push/pop); it is a normal leaf-ish member, this=EAX.
- Disassembly in the pack is truncated (".. N more"): jump-table bytes needed xbedata.py.
