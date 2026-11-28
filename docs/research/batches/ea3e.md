# ea3e: EA online SDK register-convention helpers (2026-11-28)

Escalation. Question: ea1 found the SDK to be plain non-/GL `/O2 /Ob1 /G6` C, ea2a/ea2b found internal helpers with
register parameters. Answer: **(a)**. VC 13.10 without /GL gives `static`, not address-taken functions a custom register
convention inside one TU. No /GL anywhere; no per-TU build rule needed. Nothing committed.

## Results (tuscore --cmp against the start, all seven EA TUs outside buddyapi: 6 gained, 0 lost, 0 worse)

| va | size | status | before | note |
|---|---|---|---|---|
| 0x210710 | 145 | MATCH | 64 | XlUserFn_210710 `static` (cfg EDI, ref ESI); body completed (the `== 0` / `< 0` arms, shared tail in a nested else) |
| 0x2107B0 | 387 | MATCH | 68 | XlUserUpdate: 48 once the helper was static; `if (a) x = 1; else if (b) x = 1;` instead of `||` (permuter test run) |
| 0x210A80 | 291 | MATCH | 25 | 8 once the helper was static; `else if (r == 0) { iError = 3; .. } else { iError = 3; .. }` |
| 0x214CD0 | 106 | MATCH | - | NetConnXnetStart, new `static` in netconnxbox.cpp (XNetStartup + WSAStartup); flag in ECX, pRef on the stack |
| 0x2151D0 | 204 | MATCH | 20 | NetConnStartup: helper declared `(pRef, bNoSecure)`, so strstr runs before the pRef push and the pops merge |
| 0x21BEC0 | 244 | MATCH | 60 | LobbyListGrow (static, list in EBX): `iGrowA` clamped to 1 (the threaded `cmp a,1; jl set2`), local in the else arm, `pBlock[iAdded]` loop, `iSpare += iAdded - 1` |

`progress.py eaonline`: EA online SDK 103 matched / 117 attempted / 433 (buddyapi's worker included).
Not attempted (budget): tagfield 0x213000 / 0x213050 / 0x213230 and their callers (0x214520, 0x2131A0, 0x213C50,
0x214710, 0x214040 TagFieldGetString, 0x2141D0), lobbyapi's EBX helpers (0x215A30..0x217010) and 0x214D40..0x214FC0.

## The rule

ltcg-matching.md "ea3e: static helpers in non-/GL code get register conventions" (RULES.md line ea3e). Minimal proof:
build/agent_ea3e/t1.c (`static Grow` gets ESI, `static Split` EDX/EDI/ESI, without /GL). ea1's "no register params
anywhere" was true only for external functions.

## Guidance for later EA waves

- A function whose convprobe line shows register params is a `static` helper: define it `static` in the TU of ALL its
  callers (xbedis `--callers`), above them or below, never in a header, never called from the driver. It needs a
  caller in the TU or it is discarded (write the caller in the same batch).
- If a caller is in another provisional module, move the split: config/tu_split_eaonline.csv is provisional (ea3e moved
  0x214CD0-0x214FC0 from dirtynetxbox to netconnxbox).
- Registers follow the helper's body, not its parameter order; the order still decides the callers' evaluation
  order (right to left): if the game computes a register argument before pushing a stack argument, or merges argument
  pops across several calls, try the other parameter order.
- Callers of such a helper are worth re-trying first: making a helper static moved its callers by 20-60 points at once.
- The permuter, variants.py and stmtsweep.py now work on EA TUs (they used to compile the scratch copy with /GL).

## Tool changes

- tools/harness.py: `--nogl-tu` (compile the first case without /GL), `build(..., nogl_tu=)`.
- tools/permuter.py: the TU copy is compiled without /GL when `srcsets.is_nogl_src(self.src)`.
- tools/variants.py, tools/stmtsweep.py: pass `--nogl-tu` for src/eaonline/ TUs.
- Check: a copy of tagfield.cpp under build/ scores 0 / 9 at zero without the flag, 6 / 9 with it (as src/).
  Permuter on XlUserUpdate: 48 -> 0 in 1 s.

## Merge items

- ea3e-1: include/eaonline/xluserxbox.h drops the XlUserFn_210710 declaration; include/eaonline/netconnxbox.h replaces
  the `__fastcall NetConnXnetStart` declaration with XDK XNetStartup 0x339722 / WSAStartup 0x339739 (`__stdcall`);
  harness/eaonline/netconnxbox.standins.nogl.cpp follows.
- ea3e-2 (split): config/tu_split_eaonline.csv ea3 dirtynetxbox 0x2147A0-0x214CD0 (9 functions), ea4 netconnxbox
  0x214CD0-0x215A30 (18).

## Proposed symbols.csv rows

0x00214CD0,NetConnXnetStart,func,custom,likely,ea3e,"static; ecx = bNoSecure; stack pRef; XNetStartup + WSAStartup(0x202)"
0x00339722,XNetStartup,func,stdcall,likely,ea3e,"XDK (XNetStartupParams *)"
0x00339739,WSAStartup,func,stdcall,likely,ea3e,"XDK (version; WSADATA *)"
