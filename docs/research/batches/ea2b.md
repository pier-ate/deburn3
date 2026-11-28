# ea2b: EA online SDK, lobbylist / lobbysession / lobbytracker / lobbyapi (2026-11-28)

Waves ea-w12/w13 (lobbyapi), w17 (lobbysession), w18 (lobbytracker), w19 (lobbylist). Nothing committed.
`progress.py eaonline`: lobbylist 15/17, lobbysession 6/6, lobbytracker 5/5, lobbyapi 6/6 (in 4 TUs; EA total at the end
of the run 50 matched / 61 attempted, shared with ea2a).

## Results

| va | size | status | note |
|---|---|---|---|
| 0x21BEC0 | 244 | NONMATCHING (60) | LobbyListGrow, static, list in EBX (the compiler does give a static helper the register convention inside one TU: the callers 0x21BFF0 / 0x21C0C0 are in the TU). Game threads the `iGrowB < 1` branch (`cmp a,1; jl set2`) and loads iGrowA after the idiv operands; tried no local, local iBase, `else if (iBase < 1) -> 2` |
| 0x21BFC0 | 37 | NONMATCHING (15) | LobbyListCompare (qsort callback); game loads **ppB, **ppA and pushes them before reading pList; tried one expression, locals |
| 0x21BFF0 | 54 | MATCH | LobbyListCreate(initial, growA, growB) |
| 0x21C030 | 60 | MATCH | LobbyListDestroy |
| 0x21C070 | 68 | MATCH | LobbyListClear |
| 0x21C0C0 | 99 | MATCH | LobbyListAdd(list, data) -> node |
| 0x21C130 | 74 | MATCH | LobbyListNotify(list, int *pPrev, iNew) |
| 0x21C190 | 108 | MATCH | LobbyListRemoveAt |
| 0x21C200 | 47 | MATCH | LobbyListRemove(list, node) |
| 0x21C310 | 175 | MATCH | LobbyListUpdate (filter + sort pass) |
| 0x21B0A0 | 40 | MATCH | LobbySessionDestroy |
| 0x21B0D0 | 27 | MATCH | LobbySessionGetResult |
| 0x21B0F0 | 12 | MATCH | LobbySessionGetState |
| 0x21B100 | 54 | MATCH | LobbySessionGetInfo (memset(info,0,20) form) |
| 0x21B140 | 90 | MATCH | LobbySessionPoll (callback has the LobbyApiSend cb shape (a, b, user)) |
| 0x21B1A0 | 128 | MATCH | LobbySessionSetState |
| 0x21BC20 | 12 | MATCH | LobbyTrackerReset |
| 0x21BC30 | 25 | MATCH | LobbyTrackerFree |
| 0x21BE10 | 37 | MATCH | LobbyTrackerGetRowSize |
| 0x21BE40 | 81 | MATCH | LobbyTrackerGetCell (three separate early `return 0` ifs) |
| 0x21BEA0 | 28 | MATCH | LobbyTrackerGetRows |
| 0x216290 | 87 | MATCH | LobbyApiSetHandler (for-loop that returns from inside) |
| 0x2162F0 | 50 | MATCH | LobbyApiFn_2162F0 (drop handler) |
| 0x216330 | 114 | MATCH | LobbyApiOpenList |
| 0x2163B0 | 176 | MATCH | LobbyApiCloseList |
| 0x216460 | 148 | MATCH | LobbyApiGetRecord (if-chain on 4cc, not a switch) |
| 0x216EF0 | 92 | MATCH | LobbyApiDestroy |

Not attempted (budget): lobbysession 0x21AFE0 (register params esi/edi), 0x21B470, 0x21B560, 0x21B5D0, 0x21B7D0;
lobbytracker 0x21B830, 0x21B860, 0x21BBA0, 0x21BC50, 0x21BD40; lobbyapi register-convention helpers (0x215A30/0x215AC0/
0x215B20/0x215BB0/0x215C20/0x215C60/0x215CD0/0x215EF0/0x215F10/0x216000/0x216DB0/0x217010: ebx = api, eax/edx/ecx
params; only matchable together with their callers 0x216500/0x217360, which are the large ones), 0x216190, 0x216C90
(3-bit RGB expand into 4 bytes), 0x216D50, 0x216E10, 0x216F50. Also 0x21B220 / 0x21B2A0 are not in any wave list (the
state callbacks pushed by 0x21B3BB); 0x21BFC0 is not in the wave list either.

## Structures (include/eaonline/)

- `LobbyListT` (lobbylist.h, 0x44 bytes): +0 iGrowA, +4 iGrowB (growth sizing), +8 iSortPass, +0xC iFilterPass, +0x10 iSpare
  (free nodes), +0x14 iCount (visible), +0x18 iEntries, +0x1C/+0x20/+0x24 filter (B, A, fn), +0x28/+0x2C/+0x30 sort (B, A,
  fn), +0x34 user (set by 0x21C3E0), +0x38 free-node chain, +0x3C node-block chain, +0x40 table of node pointers
  (node[0] = data or next free). Entries 0..iCount-1 visible sorted, up to iEntries hidden. Callbacks:
  filter(iFilterA, iFilterB, data) > 0 keeps; sort(iSortA, iSortB, dataA, dataB) through qsort-with-context 0x222AE0
  (comparator LobbyListCompare gets the list first). The old header's field names for these changed (aUnk00/aUnk34/iUnk10
  became real fields; callback typedefs now take (int, int, void *...)).
- `LobbySessionT` (lobbysession.h): +0 pApi, +0x1C aState[16] stack, +0x5C iDepth, +0x60 iStatus (1/2 ok/3 failed),
  +0x64, +0x68/+0x6C/+0x70 request handles, +0x74 iPending, +0x78 pCallback, +0x7C pUser, +0x294/+0x298 info, +0x29C name[0x200].
- `LobbyApiT` (lobbyapi.h): +0 pProto, +4 pIdle, +0xF60 aList[16] of 20-byte {queue, list, arg0, arg1, ?}, +0x1108
  aHandler[32] of {cmd 4cc or -1, callback, user}; record areas by 4cc: 'user'/'acct' +0xD44, 'pers' +0xD60, 'room' +0xF10,
  'conf' +0x540, 'autd' +0x140, 'perd' +0x340, 'self' +0xD58, 'serv' +0x1598.
- `LobbyTrackerT` (lobbytracker.h): +4 flags (bit0 no rows, bit1 row count in +0x24), +8, +0xC row size, +0x10 names
  allocation, +0x14 columns {data (32 bytes per row), width}, +0x24 u16 rows, +0x26 u16 cols.

## New matching rules

- A `static` helper in a non-/GL EA TU gets a register convention from its same-TU callers (0x21BEC0: list in EBX), so
  helpers can only be matched together with their callers; the callers must be defined in the same TU.
- Stand-ins for non-/GL TUs must have distinct bodies (a shared `{}` body is folded by the linker: three `call ext` rows
  become one address and the diff shows `!i`); the harness stand-ins write to a global sink with a distinct constant.
- `memset(p, 0, 20)` of a small struct gives the game's `xor ecx,ecx` + `mov edx,eax` + five stores; field-by-field zeroing
  does not (the compiler drops/reorders them).
- A for loop that `return`s from inside the body (found slot) matches the game's post-test loop; the while/break form
  gets unrolled by 4.
- Early `return 0` in separate ifs matched where `||` / nested-if forms did not (0x21BE40).

## Merge items

- ea2b-1: include/eaonline/lobbylist.h was reshaped (still mine): LobbyListT field names, callback typedefs, and new
  declarations. Nobody outside src/eaonline/ uses it; include/cg1/lobbyclient.h still declares `void *list` versions
  (ea1-1).
- ea2b-2: 0x21C3E0 (list +0x34 setter), 0x21C3F0, 0x221F20, 0x221E80, 0x2222B0, 0x222AE0, 0x243880, 0x1B9050/0x1B9070,
  0x1FEDC0 are declared locally in src/eaonline/*.cpp with stand-ins in harness/eaonline/*.standins.nogl.cpp, until their
  modules have headers. DirtyMemFree appears at 0x1B9050 (here) and 0x1FEDC0 (netconnxbox.h's declaration, session code).
- ea2b-3: lobbyapi.h defines LobbyApiFn_2162F0(api, handler) -> int; the lobbysession TU declares its own void-style copy
  with a `(void *, int)` signature (C linkage, not shared).

## Proposed symbols.csv rows

0x0021BEC0,LobbyListGrow,func,custom,likely,ea2b,"static; list in EBX"
0x0021BFC0,LobbyListCompare,func,cdecl,likely,ea2b,"qsort callback (list; ppA; ppB)"
0x0021BFF0,LobbyListCreate,func,cdecl,likely,ea2b,"(initial; growA; growB)"
0x0021C030,LobbyListDestroy,func,cdecl,likely,ea2b,
0x0021C070,LobbyListClear,func,cdecl,likely,ea2b,
0x0021C0C0,LobbyListAdd,func,cdecl,likely,ea2b,"(list; data) -> node"
0x0021C130,LobbyListNotify,func,cdecl,likely,ea2b,"(list; pPrev; new)"
0x0021C190,LobbyListRemoveAt,func,cdecl,likely,ea2b,
0x0021C200,LobbyListRemove,func,cdecl,likely,ea2b,"(list; node)"
0x0021C310,LobbyListUpdate,func,cdecl,likely,ea2b,"filter + sort pass; returns 0/1/2"
0x0021B0A0,LobbySessionDestroy,func,cdecl,likely,ea2b,
0x0021B0D0,LobbySessionGetResult,func,cdecl,likely,ea2b,
0x0021B0F0,LobbySessionGetState,func,cdecl,likely,ea2b,
0x0021B100,LobbySessionGetInfo,func,cdecl,likely,ea2b,
0x0021B140,LobbySessionPoll,func,cdecl,likely,ea2b,"LobbyApi callback shape (a; b; session)"
0x0021B1A0,LobbySessionSetState,func,cdecl,likely,ea2b,
0x0021BC20,LobbyTrackerReset,func,cdecl,likely,ea2b,
0x0021BC30,LobbyTrackerFree,func,cdecl,likely,ea2b,
0x0021BE10,LobbyTrackerGetRowSize,func,cdecl,likely,ea2b,
0x0021BE40,LobbyTrackerGetCell,func,cdecl,likely,ea2b,
0x0021BEA0,LobbyTrackerGetRows,func,cdecl,likely,ea2b,
0x00216290,LobbyApiSetHandler,func,cdecl,likely,ea2b,"returns slot|0x1000; -1 full"
0x002162F0,LobbyApiFn_2162F0,func,cdecl,likely,ea2b,"drops a handler"
0x00216330,LobbyApiOpenList,func,cdecl,likely,ea2b,
0x002163B0,LobbyApiCloseList,func,cdecl,likely,ea2b,
0x00216460,LobbyApiGetRecord,func,cdecl,likely,ea2b,"4cc -> record area"
0x00216EF0,LobbyApiDestroy,func,cdecl,likely,ea2b,
