r4_cg1 report: src/cg1/online/C_vt_003AC6F8.cpp (EA lobby client, vtable 0x3AC6F8)
Harness: python tools/harness.py src/cg1/online/C_vt_003AC6F8.cpp harness/cg1/online/C_vt_003AC6F8.drv.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"
TU result: 57/69 before, 64/80 after (all 57 earlier MATCH lines still MATCH; the 12 targets are now counted, 7 of them match).
Neighbouring TUs that include lobbyclient.h (cg1/online, frontend/online, net, gameobj, gamemodes_013, render_007, assets_001) still compile and run under tools/progress.py.

TABLE  (va | size | status | attempts | note)
0x001B98A0 | 0xc7 | NONMATCHING | 6 | PlayersChanged. 3 differing lines. Original: lea eax,[ecx+ebx] then [eax+0x1c0] and lea edi,[eax+0x200] (player base materialised once); ours folds 0x1c0 into the addressing. Tried players[i], raw char* offsets, int* view, SLobbyGame* cast, typedef char[100] rec, three condition shapes. Source is the real function now (the stand-in is gone from the driver; the original takes this on the stack, which comes out naturally).
0x001B9790 | 0xfa | not a function | 0 | Ghidra fragment inside CLobbyClient::Vfn05 (0x1B9740-0x1B9890, already matched). Disassembly starts mid-instruction ("add eax, 0xcc48300"). Remove it from the split/function list.
0x001B9EE0 | 0xfc | MATCH | 1 | CheckJoined (this=ESI): after 'join', waits up to 600 polls for our game in m_request's list and our name in its players.
0x001BA110 | 0x119 | MATCH | 2 | UpdateState = vtable slot 2, the per-frame poll. Needed the "if (>0) {..clear} else if (<0) {..clear}" shape (no early return) to get the original's jle/jge layout.
0x001BA230 | 0xd9 | MATCH | 2 | LobbyOptsCallback: reply to 'accc'; on 'dupl' parses OPTS (comma list) into m_rooms[5]. The original has two separate tails (translate + failed flags); the dupl branch must end in its own copy, with `client` loaded late.
0x001BA970 | 0xcb | MATCH | 1 | OpenSession = slot 8 (this=ECX, ret 8): name, port.
0x001BB5B0 | 0xda | MATCH | 3 | ListPlayers = slot 18 (ret 0x10): first, last, cb, ctx. Uses Min() from core/maths.h. The callback's 3rd and 8th parameters must be declared bool (a bool-typed sete result is pushed without xor edx,edx; an int parameter adds the xor).
0x001BB9F0 | 0xee | NONMATCHING | 8 | SendBytesChat = slot 28 (ret 8). 2 differing lines: the original pushes the text pointer before storing the record's NUL, ours stores first. Everything else matches (frame 0x318, inline strcat, rep movs, loop). Needed `const char *src = bytes;` copy and `for (int left = count; left > 0; left--, src++)`.
0x001BC150 | 0xfd | NONMATCHING | 6 | SelectRoom = slot 38 (ret 4, returns 1 on unknown id with error 'urom'). Only the scheduling of the 'move' send arguments in the found branch differs (the original loads m_lobby into ECX and pushes args before the 0x164/flag stores). Same family as RequestNews 0x1BC250 and SetGameParams.
0x001BC3A0 | 0xd7 | NONMATCHING | 8 | SetGameParams = slot 42 (ret 4). 7 differing lines, scheduling of the 'gset' args (the original loads leaveCb before g_lobbyRecord, m_lobby after the 0x3dc store). The zero-init of the int[3] is reproduced only by memset(values,0,12) (plain init gets dead-store-eliminated).
0x001BC640 | 0xcd | MATCH | 1 | GetGameParams = slot 44 (ret 4): own player entry +0x40 string -> LobbyParseInts3, plus the callbacks; fills SLobbyGameParams.
0x001BC900 | 0xef | MATCH | 3 | CLobbyClient::Func_1BC900 = slot 50 (ret 8): owner kick ('mesg' PRIV/TEXT/ATTR when mode==3, then 'gset' KICK). Needs `char *buf = g_lobbyRecord` declared inside each branch (a load hoisted before the compare breaks it).

Counts: 12 assigned; 7 MATCH (0x1B9EE0, 0x1BA110, 0x1BA230, 0x1BA970, 0x1BB5B0, 0x1BC640, 0x1BC900); 4 NONMATCHING (0x1B98A0, 0x1BB9F0, 0x1BC150, 0x1BC3A0); 1 not a function (0x1B9790); 0 not started.
Not attempted but called by UpdateState: 0x1B9C80 (this=ESI, bool in AL, 0x24a bytes, jump table on m_error 0..4), kept as a harness stand-in ProcessLoginState().

NEW MATCHING RULES
1. A bool-typed callback argument built from a compare (sete dl) is pushed without clearing EDX; an int-typed argument adds `xor edx,edx`. When the original has `sete dl; push edx`, the callback parameter is bool.
2. MSVC 7.1 dead-store-eliminates `int v[3] = {0,0,0}; v[0]=..;` but keeps the zero stores of `memset(v, 0, sizeof v)` (inlined as three `mov [esp+x],eax`). Use memset when the original has stores of 0 that precede stores of the real value.
3. An early `char *buf = g_lobbyRecord;` at the top of a function loads the global before a compare; declare it inside the branch that uses it (Func_1BC900).
4. Copying a pointer parameter to a local before a loop (`const char *src = bytes;`) moved the parameter's register load to function entry and matched the original prologue (SendBytesChat).
5. "if (a > 0) {A; clear} else if (a < 0) {B; clear}" with the flag clear inside both arms gives the jle/jge fall-through layout; an early `return` for the a==0 case does not (UpdateState).
6. `Min(LobbyListCount(l), last + 1)` from core/maths.h matches the MMX min with the list count first (movd mm0 = count).
7. When a call's arguments are interleaved with preceding stores in the original (pushes between stores to this->fields), plain statement-order changes did not reproduce it in 3 functions (0x1BC150, 0x1BC250, 0x1BC3A0); `record = g_lobbyRecord` placed mid-store sequence got closest (SetGameParams, 7 lines).

SPLIT CORRECTIONS
- 0x001B9790 (size 0xfa) is not a function: it is the middle of CLobbyClient::Vfn05 (0x001B9740..0x001B9890). Drop it from the function list / symbols.
- 0x1B98A0 is listed as 0xc7 here but Ghidra says 0xc1; the disassembly runs to 0x1B9964 (ret 4), so the real code is 0xc5 bytes plus int3 padding.

MERGE ITEMS (header owners)
include/cg1/lobbyclient.h (I added only; nothing existing changed):
 - Added before the class: typedef LobbyListenerT, typedef LobbyPlayerListCb (note `bool self` and `bool last`), struct SLobbyGameParams (10 ints, used by slots 42 and 44).
 - Added members: CheckJoined, ProcessLoginState (stand-in only), UpdateState, OpenSession, ListPlayers, SendBytesChat, SelectRoom, SetGameParams, GetGameParams. They are non-virtual placeholders for slots 2, 8, 18, 28, 38, 42, 44. When the header owner converts the slots, replace Vfn02/Vfn08/Vfn18/Vfn28/Vfn38/Vfn42/Vfn44 with virtual versions of these signatures: slot 2 `int UpdateState()`, slot 8 `int OpenSession(const char*, int)` (ret 8), slot 18 `int ListPlayers(int,int,LobbyPlayerListCb,void*)` (ret 0x10), slot 28 `void SendBytesChat(const char*, int)` (ret 8), slot 38 `int SelectRoom(int)` (ret 4), slot 42 `void SetGameParams(const SLobbyGameParams*)` (ret 4), slot 44 `int GetGameParams(SLobbyGameParams*)` (ret 4). Slot 50 is already Func_1BC900(const void*, int). The harness pins them with PIN_METHOD because the vtable takes their address.
 - Added decl: LobbyOptsCallback (0x1BA230).
 - Added extern "C" decls: LobbyApiUpdate 0x217360, LobbySessionCreate 0x21B560, LobbySessionGetState 0x21B0D0, LobbySessionSetHandler 0x21B7D0, LobbyPollOp 0x21BE10 (all placeholder names).
 - The `#if 0` Vfn17 body in the source still carries a "// FUNCTION: 0x001bb4b0" line that the harness reports as "?PlayerListCb)@@: symbol not found". Pre-existing; the fix is to apply the Vfn17 header change (its callback type is now LobbyPlayerListCb; its 8th argument there is the constant 1, so check whether it must also be bool).
Harness (own files): harness/cg1/online/C_vt_003AC6F8.drv.cpp now has stand-ins for strncpy and the five new library calls, a ProcessLoginState stand-in, pins for the new methods, and the calls in HarnessEntry. The stand-in for PlayersChanged was removed (real code now).
src/ (own file): added `#include "core/maths.h"`.
Field notes for the lobby client (still hidden in padding, accessed via the LOBBY_AT macros): +0x0C status code (1 = session state 3, 2 = state 4), +0x3C player-count cache, +0x40..0x160 eight 0x24-byte name slots (PlayersChanged), +0x164 room id, +0x4B0 pending op handle, +0x4B4 op-pending flag. List entries: id at +0, name at +8. Game player entry: id +0, name +4, alias/extra string +0x40.

PROPOSED config/symbols.csv ROWS (only addresses not already present; 0x001BC900 already exists)
0x001B98A0,CLobbyClient::PlayersChanged,func,"this=stack ret 4",likely,r4_cg1,mirrors player names into 8x0x24 slots at +0x40; NONMATCHING 3 lines
0x001B9C80,CLobbyClient::ProcessLoginState,func,"this=esi",likely,r4_cg1,login/state poll with jump table on m_error (not decompiled)
0x001B9EE0,CLobbyClient::CheckJoined,func,"this=esi",likely,r4_cg1,waits for own game and name after join (600 polls)
0x001BA110,CLobbyClient::UpdateState,func,"this=ecx",likely,r4_cg1,vtable slot 2 per-frame poll; returns request status
0x001BA230,LobbyOptsCallback,func,cdecl,likely,r4_cg1,reply to 'accc'; OPTS room names into m_rooms
0x001BA970,CLobbyClient::OpenSession,func,"this=ecx ret 8",likely,r4_cg1,vtable slot 8; creates lobby session (name port)
0x001BB5B0,CLobbyClient::ListPlayers,func,"this=ecx ret 0x10",likely,r4_cg1,vtable slot 18; reports player list entries to callback
0x001BB9F0,CLobbyClient::SendBytesChat,func,"this=ecx ret 8",likely,r4_cg1,vtable slot 28; mesg with "n,b0,b1,..." text; NONMATCHING 2 lines
0x001BC150,CLobbyClient::SelectRoom,func,"this=ecx ret 4",likely,r4_cg1,vtable slot 38; 'move' to room id; NONMATCHING scheduling
0x001BC3A0,CLobbyClient::SetGameParams,func,"this=ecx ret 4",likely,r4_cg1,vtable slot 42; gset USERPARAMS + callbacks; NONMATCHING scheduling
0x001BC640,CLobbyClient::GetGameParams,func,"this=ecx ret 4",likely,r4_cg1,vtable slot 44; fills SLobbyGameParams
0x00217360,LobbyApiUpdate,func,cdecl,guess,r4_cg1,EA library (non-LTCG) lobby poll; one arg
0x0021B0D0,LobbySessionGetState,func,cdecl,guess,r4_cg1,session id compare; 0 = ok else 3
0x0021B560,LobbySessionCreate,func,cdecl,guess,r4_cg1,allocates 0x8F8 session via DirtyMemAlloc
0x0021B7D0,LobbySessionSetHandler,func,cdecl,guess,r4_cg1,4 args (session kind flags user)
0x0021BE10,LobbyPollOp,func,cdecl,guess,r4_cg1,returns op result or slot value; -5 if index out of range
