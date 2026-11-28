# ea2a: EA online SDK, xluserxbox + netconnxbox + tagfield (2026-11-28)

Waves ea-w01, ea-w11, parts of ea-w07/w08. About 70 tool calls, so most of tagfield and 0x2152A0/0x2153B0/0x2157E0 were not reached.
Nothing committed. `python tools/progress.py eaonline`: "EA online SDK: 45 matched / 56 attempted / 433" (was 17 / 18; the lobby
worker's modules are included in that total).

## Results

| va | size | status | note |
|---|---|---|---|
| 0x215910 | 74 | MATCH | NetConnIdleAdd |
| 0x215960 | 80 | MATCH | NetConnIdleDel |
| 0x2159B0 | 86 | MATCH | NetConnIdle (the idle table in a struct with the MAC buffer after it: the compare against the table end `0x41CDD8` must not share an address with the next global) |
| 0x215A10 | 27 | MATCH | NetConnIdleReset |
| 0x215530 | 105 | MATCH | NetConnClose (XDK callees are __stdcall: no `add esp`) |
| 0x2155A0 | 483 | MATCH | NetConnStatus (multi-char tags; struct copies `*(Xuid*)pBuf = pRef->xuid` give the game's `add ecx,0x74c`; `type` as `iType = -1; if (..)`) |
| 0x215790 | 80 | MATCH | NetConnShutdown (was misplaced: it is 0x215790, not 0x2157E0) |
| 0x2151D0 | 204 | NONMATCHING 20 | NetConnStartup: callee 0x214CD0 takes ECX = flag + stack pRef, game defers every arg pop to after it |
| 0x210940 | 104 | MATCH | XlUserCreate |
| 0x2109B0 | 50 | NONMATCHING 8 | XlUserDestroy: game loads both fields, pushes, then stores |
| 0x2109F0 | 142 | NONMATCHING 8 | XlUserStatus: compare before the lea/NUL store (2 moved rows) |
| 0x210A80 | 291 | NONMATCHING 24 | calls register-convention helper 0x210710 |
| 0x210BB0 | 134 | NONMATCHING 7 | tag table loop (edx reload) |
| 0x2107B0 | 387 | NONMATCHING 68 | EDI holds flag/2/3 in the game, ours adds EBP; helper call |
| 0x210710 | 67 | NONMATCHING (not scored) | helper with EDI = config, ESI = ref |
| 0x210CC0, 0x210D80 | 190 / 92 | not-attempted | XDK-heavy (0x31B080, 0x1CFF88, 0x31ABF3) |
| 0x213630 | 164 | NONMATCHING 25 | TagFieldSetNumber (name-copy register allocation: game ECX out / EDX name) |
| 0x2136E0 | 143 | NONMATCHING (not scored) | TagFieldSetFlags, same loop |
| 0x2152A0, 0x2153B0, 0x2157E0 | | not-attempted | NetConnQuery / NetConnConnect / machine id |
| rest of tagfield (0x213000, 0x213050, 0x2131A0, 0x213230 ...) | | not-attempted | see finding 1 |

Existing: 0x2134B0 TagFieldFind unchanged (score 2; no short try made).

## Finding 1: the EA SDK is not free of register conventions (corrects ea1)

ea1 says "no register parameters anywhere in the region". The disassembly shows internal helpers with custom conventions,
the signature of LTCG / whole-module `/GL` code: 0x210710 (edi = config, esi = ref; also called with `mov edi, esi`), 0x213000
(eax = string, ecx = count, esi = out), 0x213050 (eax + one stack arg: date split), 0x213230 (eax, ebx + stack arg: base-64
style decoder, called from TagFieldGetString), 0x214CD0 (ecx = flag, pRef on the stack), 0x2131A0 calls 0x213050 with eax.
Exported cdecl functions are plain (the pilot matched 17), but every caller of such a helper cannot match from C
(the game defers all argument pops until after the call too). Either the SDK module was `/GL` for its internal helpers
(then the harness would need `/GL` for those helpers, but the pilot found exported functions only match without it), or the
helpers are hand-written / a different tool. Needs a decision before the rest of the region: probably try /GL on a whole
module with all its functions (tagfield has 20 internal-call chains) before more single-function work.

## Findings (matching rules)

- XDK imports are `__stdcall` (0x31AA8B, 0x339323, 0x31AF83): declare them so, else an extra `add esp`.
- Harness TUs under src/eaonline/ do not link without stand-ins for every external callee (there is no /FORCE:UNRESOLVED there):
  `harness/eaonline/<tu>.standins.nogl.cpp` (plain cdecl bodies with distinct return values). CRT `strstr` has to be declared by
  hand (not `<string.h>`) so the stand-in compiles.
- .bss layout in the harness: a comparison against `table + size` shares an address with the next global (`!! addresses map
  inconsistently`); putting the table and its neighbours into one struct, in the game's order, fixed it (0x2159B0).
- Index loop `for (i = 0; i < N; ++i) a[i]...` gives the game's `jl` pointer-versus-end loop; a pointer loop gives `jb`.
- Constant-size `memset(p, 0, sizeof *p)` becomes the game's `rep stosd` with `#pragma intrinsic(memset)`.

## Merge items

- ea2a-1 (names, with ea1-2): 0x2136E0 is TagFieldSetFlags and 0x213C50 TagFieldSetDate in include/eaonline; game headers
  (include/cg1/*, port/online/offline.cpp, symbols.csv rows used by game code) still use the old names (not changed).
  Also 0x213770 builds "a.b.c.d" (TagFieldSetAddress), 0x213970 is TagFieldSetString, 0x214040 TagFieldGetString.
- ea2a-2 (symbols.csv): existing rows have 0x215530 NetConnDisconnect (here NetConnClose), 0x2109F0 XlUserGetRecord (here
  XlUserStatus: it builds the status record, returns the buffer), 0x210940 XlUserCreate keeps its name. Appended rows for
  0x215910 / 0x215960 / 0x215A10 / 0x2107B0 / 0x210710 and data 0x41CD54 / 0x41CD58 / 0x41CD30 / 0x41CD34.
- ea2a-3: include/eaonline/netconnxbox.h (new) declares game allocator 0x1B9070 as DirtyMemAlloc and 0x1FEDC0 as DirtyMemFree,
  0x243210 as NetConnElapsed: the game's names for these differ (not in game headers).
- New files: src/eaonline/netconnxbox.cpp, include/eaonline/netconnxbox.h, harness/eaonline/{netconnxbox.drv,
  netconnxbox.standins.nogl,xluserxbox.standins.nogl,tagfield.standins.nogl}.cpp. Edited: xluserxbox.{cpp,h,drv.cpp},
  tagfield.{cpp,h,drv.cpp}.

## Not done / suggestions

- `permuter`, `variants`, `stmtsweep` untouched as instructed.
- 0x213630 / 0x2136E0 (25, ?) and 0x210BB0 (7), 0x2109B0 (8), 0x2109F0 (8) are near misses for a later pass.
- The context pack tool does not cover src/eaonline (no ctxpack): disassembly was read with tools/xbedis.py.
