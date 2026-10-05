p245_game report (3 functions assigned: 0 MATCH, 2 NONMATCHING near-misses, 1 not-attempted)

va | size | status | attempts | note
0x00015A60 | 0x4a3 | NONMATCHING | 7 | CRaceObj::Init (this on stack, ret 4). Convention, every store/call/vcall sequence and all constants agree; only scheduling differs (see below). Candidate for the permuter.
0x00025050 | 0x48d | NONMATCHING | 5 | C_vt_003A99A8::V02 (slot 2, shared with C_vt_003A9B18 by ICF). Jump table, all calls, loops match; prologue scheduling + two ESI reloads differ. Candidate for the permuter.
0x0005B670 | 0xd07 | not-attempted | 0 | PromptDrawB: real extent is 0x5b670-0x5c377 (not 0x46f); ~3300 bytes of inline vector/trig math (4x fcos, minss/maxss, shufps/mulps, quad loops) with 8 callees. Not feasible in the 70-call budget; no src stub added (no driver stand-in for it yet).

TU progress after: gameobj 43/50 (was 43/49, no regression), gamemodes_007 58/70 (was 58/69, no regression).

0x15A60 differences (left=original):
 - orig hoists `mov eax,0x420be0` (FillInvalidIds arg) above the 0x7040.. stores; ours after them.
 - orig: `lea esi,[ebp+0x2e198]; push ebx; mov [g_frameCount],ebx` after the 4a1eb8/3f7b14 stores; ours stores g_frameCount first.
 - orig pops edi/esi in the middle of the final run of stores ([2e1e8],[2e1f8] before `pop esi`); ours pops later.
 - 0x2AE38 id: orig `push esi` then hi-store, lo-store; ours hi/lo order right only with separate dword stores, then `push esi` is one slot early; __int64/CgsID store gives lo-first.
 - CLoadQueue ctor 0x11030 takes this in EDX; the harness stand-in cannot pin EDX (arrives ESI), so the `lea edx,[ebp+0x7c3c]` set-up differs. (Same unsolved issue as src/core/loadqueue.cpp.)
 - InitSpriteView call: orig `mov ecx,0xf0; mov edx,edi`, ours reversed order (same registers).
0x25050 differences: orig keeps the g_sfxMixFlagsB byte in DL and uses BL=1 (constant register) also as the source of the g_musicFlag_40FBAE store; ours uses BL for the byte and an immediate. Ours reloads ESI=this right after each IsReady() call (orig reloads once at the join 0x251a0). The two racer loops initialise EDI/ESI in swapped order (0x73c9a9/0x4cfb20).

New matching rules / findings
 - Placement `new` of a class with a non-inline ctor (CLoadQueue at this+0x7C3C) emits a null check even with `operator new(size_t, void *, int) throw()` when the pointer is not provably non-null; `char *q = p + off; __assume(q != 0); new (q, 0) T();` removes it (0x15A60). __assume is not asm.
 - A hi-then-lo store of a 64-bit constant at a raw offset: `RaceField<CgsID>(this, off) = K` and `<unsigned __int64>` both store lo first; two separate dword stores (hi first) give the game's order.
 - The music-player "switch (old) { case 4: ...; case 1,2,3,5: ... }" at 0x25050 matches the header's SetMode/StopTrack logic (jump table 1..5, mode 4 entry 0x250d0 clears two flags when state != 13). m_mode is volatile; state==1 skips the later `m_mode == 4` re-read (compiler folds it after the m_mode=5 store).
 - 0x25050 case order: `case 2:` block is laid out before `case 1:` (write case 2 first).
 - A `bool rest = true; bool stop = true;` pair where the game has bl=rest, cl=copy(stop): declaration order sets which gets BL.
 - CRaceObj::Init: virtual slot-0 resets of 24 embedded objects (struct CSlotZero { virtual void Reset(); } + RESET_AT(off)) give the game's alternating edx/eax, mov+lea+call sequence.

Split corrections
 - config/function_starts_vtable_agent.csv: 0x5bae0 is a false start inside PromptDrawB (0x5b670-0x5c377). Real size 0xd07, not 0x46f. (PromptDrawC at 0x5c380 follows directly.)
 - 0x25050: batch says 0x4a4 bytes; the code ends at 0x254dd (0x48d), then a 0x14-byte jump table at 0x254e0 (5 dwords: 250d9,250d9,250d9,250d0,250d9).

Merge items (header additions only; nothing existing changed)
 - include/game/raceobj.h: CRaceObj::Init() (0x15A60, this on the stack, ret 4).
 - include/render/graphicsmgr.h: CGraphicsManager::Construct() (0x3C8A0, this=EAX, tail-jmp).
 - include/net/netsession_min.h: CNetSession::Func_FC420() (0xFC420, this=EAX; the session constructor).
 - include/app/racetask.h: CEntityMgr::Func_1A9C50() (0x1A9C50, this on the stack, ret 4, aligned frame; the entity manager constructor).
 - include/frontend/screenmgr.h: CFeFade::Func_63050() (0x63050, this=ESI).
 - include/gamemodes/modes007.h: C_vt_003A99A8::V02() override (0x25050).
 - src/game/gameobj.cpp declares file-local externs for globals nobody owns yet (names are placeholders; defined in harness/game/gameobj.init.cpp): g_threads[4] (0x49FA54, {HANDLE,id}), g_statusTable (0x3F9CC0, really C_vt_003AAE48; V00() = 0x22F60 called directly), g_idBlock (0x420BE0, FillInvalidIds block), g_frameCountNext (0x4A1EB8), g_flag3F7B14 (0x3F7B14), g_frameInterval (0x49C11C: 20/16), g_499E48, g_profileResets (0x44CFC0, also declared in src/profile/profile_001.cpp), g_saveSpaceFree (0x44CB20), g_eaTraxMem (0x45B9E0), g_menuStateTable (0x38A8F0), g_stateClock (0x4AE1E0, also in src/game/savegame.cpp). ltcgfull will need these defined (data owners).
 - Harness files added: harness/game/gameobj.init.cpp, harness/game/gameobj.init.nogl.cpp, harness/gamemodes/gamemodes_007.v02.cpp (includes ../frontend/flow/flow_013.music.cpp for the music-player stand-ins). Driver edit: harness/game/gameobj.drv.cpp calls g_race.Init().
 - Not done: the ConstructRaceObj/ShutdownRace etc. stay as they were.

Proposed config/symbols.csv rows (only addresses not already present; check before applying)
0x00015A60,CRaceObj::Init,function,stack-this ret 4,likely,p245_game,initialises the game object (flags, singletons, 24 slot-0 resets, both player flows)
0x00025050,C_vt_003A99A8::V02,function,thiscall,likely,p245_game,slot 2 of 0x3A99A8/0x3A9B18: music mode 5 + race end / front-end return state machine
0x00049FA54,g_threads,data,SThreadHandle[4],guess,p245_game,{DuplicateHandle'd main-thread pseudo handle; thread id}
0x00420BE0,g_idBlock,data,int[32],guess,p245_game,FillInvalidIds (0x13B20) block; 11 entries zeroed again by CRaceObj::Init
0x0049C11C,g_frameInterval,data,int,guess,p245_game,20 on PAL 50 Hz else 16 (written by CRaceObj::Init)
0x004A1EB8,g_frameCountNext,data,int,guess,p245_game,g_frameCount+4; zeroed in CRaceObj::Init
0x0003F7B14,g_flag3F7B14,data,bool,guess,p245_game,set to 1 in CRaceObj::Init
0x00499E48,g_499E48,data,int,guess,p245_game,zeroed in CRaceObj::Init
0x0044CB20,g_saveSpaceFree,data,char[],guess,p245_game,g_profile points here after CRaceObj::Init

Context pack misses / errors (for tools/ctxpack.py)
 - 0x15A60: convprobe's "regs[ecx ebx]" for 0x22F60 is a false positive (`or ebx,-1` is a write, not a read); only this=ECX.
 - Pack listed 0x1C6660 InitSpriteView as `?` for the 0x15A60 caller but it is declared __fastcall in cg1/twod.h; the stand-in must be PIN_FUNC'd or LTCG re-picks registers.
 - The pack did not say that musicplayer.h already has the inline SetMode/StopTrack that 0x25050 expands, nor that flow_013.music.cpp holds ready stand-ins for every CMusicPlayer callee (include it).
 - Several callees (0x3C8A0, 0xFC420, 0x1A9C50, 0x63050, 0x11030) show "no decl / no stand-in"; the pack could point at the nearest class header (graphicsmgr.h, netsession_min.h, racetask.h CEntityMgr, screenmgr.h CFeFade, loadqueue.h).
 - Jump-table size/targets were not printed for 0x25050 (had to xbedata 0x254e0).
 - tryfn.py prints the diff of every differing function in the TU, not only the requested one; the requested function's diff is the block immediately before its "differs" line.
