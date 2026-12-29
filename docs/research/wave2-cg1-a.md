# Wave 2: cg1 part 1 (W2A_cg1_part1)

TUs from `config/waves/wave2.json` → `W2A_cg1_part1`. Flags `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`.
The string/wstring convention recipe was also applied.

## Per-TU results

| TU | Result | Notes |
|---|---|---|
| `src/cg1/movie/xmvmovie.cpp` | **1/1** | `CXmvMovie::Close` 0x1C9480. Inlined `D3DResource_Release` (d3d8ltcg) via a force-inline + address-taken stand-in (`harness/cg1/movie/d3drelease.h`) |
| `src/cg1/online/rankrequests.cpp` | **5/5** | `CLobbyClient` rank-query wrappers 0x1BD0E0-0x1BD2D0 |
| `src/cg1/render2d/render2d_003.cpp` | **skipped: not a TU** | 0x1C01C0 is the tail of 0x1BF760 (see split corrections) |
| `src/cg1/render2d/viewfrustum.cpp` | 0/1 | `CLightRig::GetShaderLighting` 0x1C8F70 (not movie code). Scheduling only: the game hoists three loads of each colour before the stores into the temporary |
| `src/cg1/online/rankresults.cpp` | **5/5** | rank fields, own entry, ranking submission, leave game, move to lobby |
| `src/cg1/valuedb/cgsid.cpp` | 2/3 | `CgsIDFromString` and `CgsIDToTrimmedString` match; `CgsIDToString` differs only in which register holds id's high half |
| `src/cg1/timer/raceclock.cpp` | 4/6 | `CRaceClock` Update/ApplyRate, `GetGameLanguage`, `CDateTime::ToLocalTime` match. Init has a constant-register swap; FromSeconds has `imul -c; add` where the game has `imul c; sub` |
| `src/cg1/online/openrankquery.cpp` | **1/1** | `CLobbyClient::OpenRankQuery` 0x1BD0A0 (the CSV start 0x1BCDD0 is the tail of 0x1BCA20) |
| `src/cg1/online/lobbyservices.cpp` | 4/5 | ReportPlayer, FreeWebText, Lock/UnlockGame match. ReceiveWebText: register allocation only |
| `src/cg1/render2d/render2d_002.cpp` | **skipped: not a TU** | 0x1BFD00 starts mid-instruction inside 0x1BF760 |
| `src/cg1/online/networkheadset.cpp` | 6/11 | buddy presence (2), `CPeerJoin` OnIdle/OnJoining/OnRestarting/QueueEvent match; 5 NONMATCHING (allocation or scheduling, noted per function) |
| `src/cg1/math/geometry.cpp` | not started | 0x1AF280 is one 1788-byte SSE frustum/plane builder (this=ECX, EDX, 4 stack args) |
| `src/cg1/input/pad.cpp` | not started | |
| `src/cg1/online/xnetlink.cpp` | not started | |
| `src/cg1/online/buddyclient.cpp` | not started | |
| `src/cg1/fs/filedevice.cpp` | not started | |
| `src/cg1/string/wstring.cpp` (recipe) | **2/7 → 4/7** | `WStrNCpy`/`WStrNCat` now match |

The session hit an API limit part-way, so the last five TUs weren't started.

`python tools/progress.py cg1`: nothing that matched before regressed. string/wstring went from 2 to 4.

### string/wstring recipe port

`research/phase4/conventions/validate.py` adds `CONV_STACK(size)` to `WStrNCpy` and `WStrNCat`.
`tools/ltcgfull.py` doesn't put `harness/` on the include path, so `src/` can't include
`common/conv.h`. The source spells the macro out instead:
`{ const void *sizeAddr = &size; (void)sizeAddr; }`. The conv case's extra pins on `IntToWStr`
(`minDigits`, `separator`) weren't part of the 2→4 gain, so I left them out. **Merge item:** once
`include/core/conv.h` exists, replace the spelled-out pins (string/wstring, timer/raceclock FromSeconds,
online/networkheadset OnPacket) with `CONV_STACK`.

## Names (proposed `config/symbols.csv` rows)

```
0x001C9480,CXmvMovie::Close,func,"this=stack ret 4",matched,src/cg1/movie/xmvmovie.cpp,"XMV close + inlined D3DResource_Release x2"
0x001C92C0,CXmvMovie::Open,func,"this=edi",likely,disasm,"moviectl (part 2)"
0x001C93D0,CXmvMovie::Update,func,"this=esi",likely,disasm,"moviectl (part 2); GetNextFrame loop"
0x004D41D8,g_frontEndMovie,data,,likely,disasm,"CXmvMovie; app's is at app+0x1D0"
0x0034C8A0,D3DResource_Release,func,"stdcall ret 4 (recursive)",likely,disasm,"d3d8ltcg; inlined into game code"
0x0034C750,D3D_DestroyResource,func,"res=edi",likely,disasm,d3d8ltcg
0x001C8F70,CLightRig::GetShaderLighting,func,"this=eax out=ecx",guess,src/cg1/render2d/viewfrustum.cpp,"water constants (caller 0x40660)"
0x001BD0A0,CLobbyClient::OpenRankQuery,func,"this=esi ret 4",matched,src/cg1/online/openrankquery.cpp,"'PS2.en'"
0x001BD0E0,CLobbyClient::CloseRankQuery,func,"this=esi",matched,src/cg1/online/rankrequests.cpp,
0x001BD150,CLobbyClient::RequestRankRange,func,"this=esi ret 0x14",matched,src/cg1/online/rankrequests.cpp,
0x001BD1D0,CLobbyClient::RequestRankTop,func,"this=esi ret 0x10",matched,src/cg1/online/rankrequests.cpp,
0x001BD250,CLobbyClient::RequestRankUsers,func,"this=esi numUsers=edi ret 0x14",matched,src/cg1/online/rankrequests.cpp,
0x001BD2D0,CLobbyClient::RequestRankSelf,func,"this=esi ret 0xc",matched,src/cg1/online/rankrequests.cpp,
0x001BD370,CLobbyClient::GetRankField,func,"this=edi entry=esi ret 0xc",matched,src/cg1/online/rankresults.cpp,
0x001BD3C0,CLobbyClient::FindOwnRankEntry,func,"this=edi",matched,src/cg1/online/rankresults.cpp,
0x001BD420,CLobbyClient::SubmitRanking,func,"this=ebx record=edi ret 8",matched,src/cg1/online/rankresults.cpp,"'rank' record"
0x001BD550,CLobbyClient::LeaveGame,func,"this=esi",matched,src/cg1/online/rankresults.cpp,"gdel/glea"
0x001BD5F0,CLobbyClient::MoveToLobby,func,"this=esi",matched,src/cg1/online/rankresults.cpp,"'move'"
0x001BD630,CLobbyClient::ReportPlayer,func,"feedback=eax this=stack ret 8",matched,src/cg1/online/lobbyservices.cpp,"'rept'"
0x001BD6F0,CLobbyClient::ReceiveWebText,func,"this=esi",guess,src/cg1/online/lobbyservices.cpp,ProtoHttp
0x001BD830,CLobbyClient::FreeWebText,func,"this=esi",matched,src/cg1/online/lobbyservices.cpp,
0x001BD870,CLobbyClient::UnlockGame,func,"this=esi",matched,src/cg1/online/lobbyservices.cpp,"gset SYSFLAGS & ~0x1000"
0x001BD8F0,CLobbyClient::LockGame,func,"this=esi",matched,src/cg1/online/lobbyservices.cpp,"gset SYSFLAGS | 0x1000"
0x001B99D0,CLobbyClient::GetRequestStatus,func,"thiscall",likely,disasm,"vtable 0x3AC6F8 slot 3; 0 pending 1 failed 2 done"
0x001BC7D0,CLobbyClient::IsGameOwner,func,"thiscall",likely,disasm,"slot 41; strcmp(game+0x38, this+0x3A8)"
0x001BACE0,LobbyCallback,func,cdecl,likely,disasm,"generic lobby/rank completion callback"
0x001BAF10,LobbyGameCallback,func,cdecl,likely,disasm,"leave/delete game callback"
0x0049F548,g_lobbyRecord,data,,likely,disasm,"char* 0x400-byte tagfield buffer"
0x0049F674,g_rankWhen,data,,guess,disasm,
0x0049F678,g_rankAuth,data,,guess,disasm,
0x0049F70C,g_rankNumPlayers,data,,guess,disasm,
0x0049F714,g_rankPlayers,data,,guess,disasm,"stride 0x64"
0x007593D4,g_onlineAlloc,data,,likely,disasm,"fn ptr (size, flags)"
0x007593D8,g_onlineFree,data,,likely,disasm,"fn ptr"
0x00213630,TagFieldSetNumber,func,cdecl,likely,disasm,"EA online lib"
0x00213970,TagFieldSetString,func,cdecl,likely,disasm,
0x00213C50,TagFieldSetFlags,func,cdecl,guess,disasm,
0x00216500,LobbyApiSend,func,cdecl,guess,disasm,"(lobby, cmd4cc, record, cb, user)"
0x0021A500,RankQueryCreate,func,cdecl,guess,disasm,
0x0021A5D0,RankQueryOpen,func,cdecl,guess,disasm,
0x0021A6E0,RankQueryStatus,func,cdecl,guess,disasm,"'cate'/'list'"
0x0021A770,RankQuerySetRange,func,cdecl,guess,disasm,
0x0021A860,RankQueryReset,func,cdecl,guess,disasm,
0x0021A8B0,RankQueryRequest,func,cdecl,guess,disasm,
0x0021ABF0,RankQueryGetFlags,func,cdecl,guess,disasm,
0x0021AC60,RankQueryCount,func,cdecl,guess,disasm,
0x0021ACA0,RankQueryGetField,func,cdecl,guess,disasm,
0x0021ADF0,RankQueryDestroy,func,cdecl,guess,disasm,
0x002190B0,ProtoHttpDestroy,func,cdecl,guess,disasm,
0x002190E0,ProtoHttpUpdate,func,cdecl,guess,disasm,
0x00219930,ProtoHttpStatus,func,cdecl,guess,disasm,"'body'"
0x00219A00,ProtoHttpRecv,func,cdecl,guess,disasm,
0x00211580,BuddyApiFind,func,cdecl,guess,disasm,
0x00211380,BuddyGetPresence,func,cdecl,guess,disasm,"record+0x85"
0x002113D0,BuddyIsJoinable,func,cdecl,guess,disasm,"flags bit 13"
0x001AEAA0,CgsIDFromString,func,"name=eax",matched,src/cg1/valuedb/cgsid.cpp,"base 40, 12 chars"
0x001AECC0,CgsIDToString,func,"buf=edi id=stack",guess,src/cg1/valuedb/cgsid.cpp,
0x001AED30,CgsIDToTrimmedString,func,"buf=eax id=stack",matched,src/cg1/valuedb/cgsid.cpp,
0x001B5A80,CRaceClock::Init,func,"this=ecx",guess,src/cg1/timer/raceclock.cpp,
0x001B5AC0,CRaceClock::Update,func,"this=ecx",matched,src/cg1/timer/raceclock.cpp,"race obj +0x7040; 34 callers"
0x001B5B60,CRaceClock::ApplyRate,func,"this=ecx",matched,src/cg1/timer/raceclock.cpp,
0x001B5BC0,CDateTime::FromSeconds,func,"this=esi ret 4",guess,src/cg1/timer/raceclock.cpp,"31-day months since 2000"
0x001B5C60,GetGameLanguage,func,,matched,src/cg1/timer/raceclock.cpp,"XGetLanguage, English=1 only in NA"
0x001B5CE0,CDateTime::ToLocalTime,func,"this=esi",matched,src/cg1/timer/raceclock.cpp,
0x004A1EB4,g_frameCount,data,,likely,disasm,
0x0049C120,g_frameStep,data,,likely,disasm,"float seconds per frame"
0x001BE940,CBuddyList::GetPresence,func,"this=ecx name=eax ret 4",matched,src/cg1/online/networkheadset.cpp,"object 0x57C1CC"
0x001BE970,CBuddyList::IsJoinable,func,"this=ecx name=eax ret 4",matched,src/cg1/online/networkheadset.cpp,
0x001BE9B0,ClearPendingSends,func,"stdcall ret 4",guess,src/cg1/online/networkheadset.cpp,
0x001BEA60,JoinPacketCallback,func,cdecl,guess,src/cg1/online/networkheadset.cpp,"address taken at 0x100CD0"
0x001BEA90,CPeerJoin::OnIdle,func,"this=edx type=ecx from=eax ret 4",matched,src/cg1/online/networkheadset.cpp,
0x001BEAE0,CPeerJoin::OnHosting,func,"this=edx ret 4",guess,src/cg1/online/networkheadset.cpp,
0x001BEC20,CPeerJoin::OnJoining,func,"this=edx ret 4",matched,src/cg1/online/networkheadset.cpp,
0x001BEC90,CPeerJoin::OnRestarting,func,"this=edx type=eax from=ecx ret 4",matched,src/cg1/online/networkheadset.cpp,
0x001BED00,CPeerJoin::OnPacket,func,"this=edx type=ecx from=esi port=eax ret 4",guess,src/cg1/online/networkheadset.cpp,
0x001BED80,CPeerJoin::Restart,func,"this=esi host=eax ret 4",guess,src/cg1/online/networkheadset.cpp,
0x001BEDF0,CPeerJoin::QueueEvent,func,"this=ebx ret 8",matched,src/cg1/online/networkheadset.cpp,"5-entry queue at +0x81DC/+0x81F0"
```

## Split corrections

- **render2d_002 (tu 544) and render2d_003 (tu 545) aren't TUs.** 0x1BFD00 and 0x1C01C0 are false
  function starts inside **0x1BF760**, which runs to 0x1C042D. It is one long render-state reset
  that pushes dirty-state ids into 0x75DE20 and ends in `jmp 0x1D7040`; 0x1BFD00 begins
  mid-instruction. Fold them into tu 543 (math/spherequery, part 2's). Also drop 0x1BFD00/0x1C01C0 from
  `config/function_starts_vtable_agent.csv`.
- **online/openrankquery (tu 535)** starts at 0x1BD0A0. 0x1BCDD0-0x1BD098 is the tail of 0x1BCA20 (a lobby
  error-code switch in C_vt_003AC6F8). Its only function, 0x1BD0A0, probably shares a file with
  tu 536.
- **render2d/viewfrustum (tu 556)** isn't movie code. It is the light-rig → shader-constant packer used by
  the water renderer.
- **timer/raceclock (tu 530)** holds two groups: the race clock (0x1B5A80-0x1B5BB2) and the date/language
  helpers (0x1B5BC0-0x1B5D88). They may be separate files.
- **online/networkheadset (tu 541)** holds two groups: the buddy wrappers (object 0x57C1CC = session+0x984C)
  and the join handshake.

## Merge items

- `include/cg1/lobbyclient.h` defines a fuller `CLobbyClient` (vtable 0x3AC6F8). It overlaps the
  minimal one in `include/net/netsession.h`. The net header should include the cg1 one, and
  part 2's C_vt_003AC6F8 work should extend it rather than define another.
- `include/cg1/xmvmovie.h` (`CXmvMovie`) should be shared with part 2's moviectl.cpp
  (0x1C9200-0x1C9480).
- `include/cg1/networkheadset.h` has minimal session and player views (`SJoinSessionView`,
  `SJoinPlayerView`). They show the player's message slot as `{state, ?, msg*}` starting at +0x2C,
  so **`CNetPlayer::m_inSlots` in netsession.h is 8 bytes off** (the slot begins at +0x2C, not
  +0x34).
- The new headers are `cg1/cgsid.h`, `cg1/raceclock.h`, `cg1/viewfrustum.h`, `cg1/lobbyclient.h`,
  `cg1/networkheadset.h` and `cg1/xmvmovie.h`.

## New rules

1. **A parameter reloaded from its stack slot at every use** reproduces as a `volatile` parameter
   (0x1BD630 `persona`). The game's code behaves as if the parameter's address escaped. A plain
   address-taken pin (`CONV_STACK`) keeps it on the stack, but the compiler still loads it once into
   a register. Top-level `volatile` doesn't change the mangled name.
2. **`x ? 2 : 1`** gives `xor edx,edx; test; setne dl; inc edx`. `(x != 0) + 1` gives
   `neg/sbb/neg/inc` (0x1BD370).
3. **`switch` reproduces "test 1 first, but the type-6 block is laid out first"** (`dec ecx; je;
   sub ecx,5; jne`), with case blocks in source order. An if/else chain inverts it (0x1BEA90,
   0x1BEC90).
4. **The order of constant compares follows `for (i…) { if (found) break; … }`** when the loop
   tests the flag at the top (0x1BEDF0).
5. **Branch layout:** `if (err) return 1; …; if (err) return 1; return Status();` reproduces the
   game's `jne fail` layout. A nested `if (ok) { … }` doesn't (0x1BD150-0x1BD2D0).
6. **LTCG reorders a global load before a `char*` store** when it knows the global's address never
   escapes. The game didn't, so the driver must take those globals' addresses (online/rankresults
   `g_lobbyStateAddr`; 0x1BD420).
7. **Unsigned products give `imul c; sub`** and signed ones give `imul -c; add`, but only when the
   product type is really unsigned. `(unsigned)` casts on the constant weren't enough in
   0x1B5BC0 (still open).
8. **`strlen` of a literal through a `const char *` local** stays a runtime loop. A literal
   argument folds to a constant (0x1BD6F0).
9. **d3d8ltcg's `D3DResource_Release` is recursive**, so its out-of-line copy keeps WINAPI
   (`push; call; ret 4`), but it is still inlined into game code. The force-inline +
   address-taken stand-in reproduces both (movie/xmvmovie).

## Friction

- The harness's `_allmul` stub is `__stdcall` (`__allmul@16`), but the compiler asks for
  `__allmul`. There is also no `_aulldvrm`. valuedb/cgsid's driver carries naked stubs for both.
  `tools/harness.py` should add them as undecorated naked functions.
- `tools/ltcgfull.py` has no `/I harness`, so `src/` can't use `common/conv.h`.
- Writing large heredocs through the Bash tool failed once (an unbalanced-quote parse error from
  four-character literals such as `'rept'`). Use the Write tool for files containing multichar
  literals.
