p29_gm report (Sonnet). Result: 3 MATCH / 10 attempted / 10 assigned.
TUs: src/gamemodes/gamemodes_007.cpp (38/44 after), src/gamemodes/gamemodes_013.cpp (58/68 after; was 56). progress.py also run for gamemodes_009 (10/11) and gamemodes_011 (5/7): unchanged.

va | size | status | attempts | note
0x000273F0 | 0x103 | NONMATCHING | 8 | CModeSlots::Func_273F0. Orig tests level<3 twice (cmp/jge x2) and schedules the inlined CBoostBar::Add as xmm0=earn+fill, xmm1=earn+earned; ours folds the double test and loads separately. Everything else (OnRaceEvent call, steps, replay/session scale) matches in shape.
0x00029F30 | 0xEB | NONMATCHING | 9 | CModeCOnline::Func_29F30 (pack said 0x104; real size 0xEB). Only case 1 differs: orig returns `mov al,[esp+0x18]` (low byte of param b), ours `mov al,1`. All six cases, jump table, callee conventions match. Registers a=EDI,b=ESI match with `return true`.
0x0002B3B0 | 0x107 | NONMATCHING | 7 | Func_2B3B0(int key,int id) stdcall ret 8. Loop roles swapped (orig player=ESI, entry ptr=EBX; ours reverse). FindSlot inline layout, slot-58 call, qsort and search tail match.
0x00029BF0 | 0x118 | MATCH | 2 | CModeCOnline::Func_29BF0. Needed a stand-in FD400 whose this lands in EDX (straight-line branchy body, see rules) and a pinned address (g_pFunc29BF0) so this stays ECX.
0x0002AF10 | 0x119 | NONMATCHING | 8 | SyncSnapshotToSession(). volatile bool changed reproduces the stack flag byte; orig keeps numLocal=EDX/numRemote=EAX, indexes the snapshot arrays EAX*8 with only the session pointers walked, builds state via sete/lea; ours strength-reduces both and uses neg/sbb.
0x00024F10 | 0x123 | MATCH | 5 | C_vt_003A9D50::Func_24F10 (this=EAX). Needed #pragma inline_depth(0) around it (CScoreCombo::Post out of line), raw casts instead of RawField (inline_depth(0) also blocks static inline helpers), and NO pin in the driver (this=EAX is the custom convention).
0x00029DF0 | 0x13A | NONMATCHING | 8 | CModeCOnline::Func_29DF0. Frame, calls and tail identical; orig copies the level through EDX/ECX for the rate/multiplier indices and loads the Add argument through EAX, ours EAX index/ECX.
0x0002A440 | 0x13C | NONMATCHING | 7 | Func_2A440(CModeCOnline*) stdcall ret 4. Branch layout of the Reply-vs-Update decision (orig: one shared Reply block and one Update block, clock wrap emitted after the tests); tail from Func_FCE80(1) matches.
0x0002A5D0 | 0x146 | MATCH | 5 | Func_2A5D0() -> bool. `and esp,-8` frame reproduced with CONV_ALIGN_NEED() + ALIGN_NEED() in the stand-ins of the three W callees. v must be `v = stick; if (!b31 || b15) v = 0` (load before the first test).
0x0002BCB0 | 0x15E | NONMATCHING | 8 | C_vt_003A98A0::Slot17Text (slot 17, returns const UTF16*). Two register choices differ (format string loaded into EAX vs ECX in the local-player path; no-player path uses lea instead of advancing ESI). Switch/layout match.

New matching rules
- #pragma inline_depth(0) also stops `static inline` helpers (RawField) and `__forceinline` ones from inlining; write casts directly in such a function. Put the pragma BEFORE the `// FUNCTION:` line (a pragma between the annotation and the definition makes tryfn look up symbol "inline_depth").
- A function with a custom convention (this=EAX etc.) must not get a PIN_METHOD in the driver; a pin gives it this=ECX. Conversely a pointer-to-member pin (volatile ptr = &Cls::Fn) is needed when the original keeps the declared convention (virtual slot) and the harness would otherwise inline / re-convention it (0x29BF0, 0x29F30). Replacing a stand-in by the real definition in the same TU can inline it into callers and regress them (0x28E50 OnV25 regressed until g_pFunc29F30 was added).
- Stand-in with this=EDX (no recipe existed): make it a leaf with the real branchy shape and NO bool temporaries. Simple bodies give EAX, bodies needing bool temps give ESI. Inline asm (`__asm xor`) in a member stand-in forces the declared convention (this=ECX, args on the stack), so do not use it in stand-ins of member functions (it worked in free functions).
- `__asm xor ecx,ecx` is a READ of ECX for convprobe (reports regs[ecx]); use `mov ecx,0` if asm clobbers are needed.
- A stand-in's unused `this` is passed on the stack by LTCG (RecordGoals stand-in with only CONV_STACK args): use `g_x = g_y << (int)this` to pin it to ECX (confirmed for 0x242E0, and for 0x2C080 with the reference-in-ECX).
- Callee-saved param in EDI instead of ESI: give a local more uses than the param (k1, k2 locals used 5x after calls), then the param is EDI. Needed for CNetClockSync::Update (clock=EDI) and Activate (this=EBX with two longer-lived locals).
- `bool` byte read as `*(bool *)((char *)p + off)` gives plain `mov dl,[mem]` without setne (no normalisation).
- `volatile bool changed` reproduces a flag kept in a stack byte ([esp+0xb]/[esp+0x13]) across loops.
- `return *(bool *)&b` / char casts do not give the orig's `mov al,[esp+x]` in 0x29F30 case 1 (still open).
- Realign (`and esp,-8`) target needs four W objects: itself via CONV_ALIGN_NEED() plus three callee stand-ins with ALIGN_NEED() (Activate, ScoreUpdate, SetRumbleEnabled here), and the harness must not be a provider.
- Inlined CBoostBar::Add (0x273F0, 0x29DF0 tail) is hand-written: IsShowingReplay, (m_bonus+m_multiplier)*720, mode->GetBoostEarnScale() via g_race.current->mode, earned/fill/clamp. The 720 is a .data float 0x3F73FC (no symbol), declared extern float g_boostEarnBase.
- Slot 58 of CGameMode returns int (declared void): a view class with 58 dummy virtuals + `virtual int Slot58()` works for the vtable call (VC7.1 rejects `__thiscall` on a function-pointer type).
- Do not add ALIGN_NEED() to a stand-in that matched callers also use (Func_FCE80): it would change them.

Split corrections
- 0x29F30 size: 0xEB (0x29F30-0x2A01B) not 0x104; the 0x2A01C..0x2A033 jump table (six dwords) follows, so the next function starts at 0x2A040.
- No other corrections.

Merge items (shared headers; additions only)
- include/gamemodes/modec.h (end of file, "p29_gm additions"): Func_197EA0(CRacer *a, CRacer *b), Func_197D20(CCarEntity*, CCarEntity*, int d, int flag), Func_197BE0(bool flag, CCarEntity *a, CCarEntity *b, int d), Func_2B3B0(int,int) __stdcall, Func_2A440(CModeCOnline*) __stdcall, PostMsg0A(CNetMsgHeader*), Func_2A5D0(), ScoreUpdate(CRaceProgress*) (0x1935F0), SyncSnapshotToSession().
  Note Func_197EA0's parameters are declared (a, b) so that the build assigns the first to ECX: the original passes (b->racer in EAX, a->racer in ECX).
- include/gamemodes/gamemode.h: class C_vt_003A98A0 gets `const unsigned short *Slot17Text();` (non-virtual stand-in for slot 17 whose base declaration CGameMode::V17 returns void; merge item: V17 should return const unsigned short *).
- Header owners may want: CGameMode::V58 returns int (0x2B3B0 calls it); g_boostEarnBase (0x003F73FC, 720.0f) in score/boostbar.h; CNetPlayer fields +0x4F5 (bool), +0x4F8 (bool), +0xBC0 (CNetMsgHeader), vtable slot 2 returns the player's name (const char*); CSessionSnapView (g_session +0x8/+0xC/+0x10 racers/+0x78 flags/+0xA8..+0xB0) is a local struct in gamemodes_013.cpp.
- Drivers changed: harness/gamemodes/gamemodes_007.drv.cpp (stand-ins for 0x273F0 and 0x24F10 removed; added g_boostEarnBase, g_649B9E, IsShowingReplay stand-in; PIN for 0x273F0), harness/gamemodes/gamemodes_013.drv.cpp (stand-ins for 0x29F30/0x29BF0/0x29DF0 removed; added stand-ins for 0x197EA0/0x197D20/0x197BE0/0xFD400/0x1B8960/0xFE6F0/0x1B8DE0 (real body)/0x1B7E70 (real body)/0x102C70 (real body)/0x1935F0/0x85F70/0x1B57A0/0x2C080/0x242E0/0x199D60; #include of ../../src/score/score_001.cpp for the real CBoostBar::Add; pointer-to-member pins g_pFunc29F30/g_pFunc29BF0/g_pFunc29DF0v/g_pSlot17).
- src includes added: gamemodes_007.cpp gets score/combo.h; gamemodes_013.cpp gets core/conv.h, score/scoreprogress.h, score/combo.h, score/boostbar.h, cg1/netclock.h, core/maths.h, audio/soundmgr.h, frontend/screenmgr.h, frontend/online/screens_C_vt_003ABF34.h, app/racetask.h, core/textbank.h, gamemodes/modetext.h.

Proposed config/symbols.csv rows (addresses not already present)
0x0002B3B0,Func_2B3B0,func,stdcall int key; int id; ret 8,likely,src/gamemodes/gamemodes_013.cpp,rank of (score,player id) among lobby players sorted by CompareRankEntries; 7 if absent; NONMATCHING loop register roles
0x0002AF10,SyncSnapshotToSession,func,,likely,src/gamemodes/gamemodes_013.cpp,mirrors g_snapshot header into g_session then restarts race clock; g_race.state=10/12; NONMATCHING regalloc
0x00029DF0,CModeCOnline::Func_29DF0,func,thiscall ret 8,likely,src/gamemodes/gamemodes_013.cpp,slot 23: RecordGoals then boost level step or full+PostAwardC3 then inlined CBoostBar::Add(720); NONMATCHING regs
0x0002A440,Func_2A440,func,stdcall CModeCOnline* ret 4,likely,src/gamemodes/gamemodes_013.cpp,online clock Reply/Update + host ping; returns g_5A376C; NONMATCHING layout
0x0002A5D0,Func_2A5D0,func,,matched,src/gamemodes/gamemodes_013.cpp,online lobby per-frame: racer timers + ScoreUpdate; pad wake-up; true when all local racers state 3; and esp -8 frame
0x0002BCB0,C_vt_003A98A0::Slot17Text,func,thiscall,likely,src/gamemodes/gamemodes_013.cpp,slot 17 lobby status text (g_textBank strings 0x428/0x429/0x42A/0x546/0x254/0x2EE + FormatWithText); NONMATCHING 2 regs
0x00197EA0,Func_197EA0,func,eax ecx,guess,src/gamemodes/gamemodes_013.cpp,score-side pair event kind 2 (b->racer EAX; a->racer ECX); returns AL; not decompiled
0x00197D20,Func_197D20,func,eax ebx + 2 stack cdecl,guess,src/gamemodes/gamemodes_013.cpp,score-side pair event kinds 3/4 (a=EAX b=EBX; d and flag on stack); returns AL; not decompiled
0x00197BE0,Func_197BE0,func,al ecx edi + 1 stack cdecl,guess,src/gamemodes/gamemodes_013.cpp,score-side pair event kinds 5/6 (flag=AL a=ECX b=EDI d on stack); returns AL; not decompiled
0x003F73FC,g_boostEarnBase,data,float,likely,src/gamemodes/gamemodes_007.cpp,720.0 boost earned per mode event (inlined CBoostBar::Add argument)
0x00649B9E,g_649B9E,data,bool,guess,src/gamemodes/gamemodes_007.cpp,set to 1 by C_vt_003A9D50::Func_24F10 when a human racer finishes (byte +3 of the 0x649B9B task-flag block)
(symbols.csv already has 0x273F0, 0x29F30, 0x29BF0, 0x24F10, 0x1935F0, 0x102C70.)

Context pack errors / gaps (for tools/ctxpack.py)
- 0x29F30 listed as 0x104 bytes; real end 0x2A01B (the pack printed the note but the task header kept 0x104).
- Callees without a declaration (0x197EA0, 0x197D20, 0x197BE0) were printed with register SETS only; the roles (which of EAX/ECX is which parameter, AL = bool) had to be derived from the call sites by hand. A per-register role guess from the first-read order would help.
- The pack lists stand-ins in other TUs' drivers but not that THIS TU's driver already stands in the target (0x273F0, 0x24F10, 0x29F30, 0x29BF0, 0x29DF0); the driver text must be removed when the real body is added, and a pointer-to-member pin may need re-adding.
- Return-type hints are missing for functions whose base declaration is void but the original returns a value (slot 17 returns a text pointer, slot 58 returns int).
- The alignment note on 0x2A5D0 did not say that a `and esp,-8` target needs four W objects in total (itself + callee stand-ins); found by trial.
- The field matcher did not name CBoostBar offsets (0x11cc..0x11ec = progress.boostBar.m_30/m_size/m_fill/m_earned/m_rate/m_minFill/m_multiplier/m_bonus/m_full), which are in include/score/boostbar.h.
- tools/harness.py was briefly unparseable (SyntaxError at line 114, a regex) mid-session while another agent edited it; retrying after a minute worked.
