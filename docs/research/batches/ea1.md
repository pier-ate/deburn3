# ea1: the EA online SDK track (groundwork + pilot), 2026-11-28

Scope: EA's DirtySock-family online SDK, `.text` 0x210710-0x2276E9 (433 functions, 86,405 bytes of function code),
today carried into the final link as the code blob `b3ea.lib`. ea1 set up the tooling, split the region into
provisional modules, settled the compiler setup and matched a pilot. Nothing committed.

## Result

| va | size | status | note |
|---|---|---|---|
| 0x2134B0 | 200 | NONMATCHING (2) | TagFieldFind: two movzx table indices in edx/ebx swapped |
| 0x213580 | 102 | MATCH | TagFieldDelete |
| 0x2135F0 | 50 | MATCH | TagFieldCopyStr (placeholder name) |
| 0x213DA0 | 75 | MATCH | TagFieldGetNumber |
| 0x213DF0 | 59 | MATCH | TagFieldGetFlags (letter -> bit table 0x36FE70) |
| 0x213E30 | 69 | MATCH | TagFieldGetAddress |
| 0x213E80 | 57 | MATCH | TagFieldGetToken |
| 0x21C180 | 14 | MATCH | LobbyListFn_21C180 (placeholder) |
| 0x21C230 | 8 | MATCH | LobbyListCount |
| 0x21C240 | 33 | MATCH | LobbyListGet |
| 0x21C270 | 40 | MATCH | LobbyListSetSort |
| 0x21C2A0 | 40 | MATCH | LobbyListSetFilter |
| 0x21C2D0 | 28 | MATCH | LobbyListAdvance |
| 0x21C2F0 | 28 | MATCH | LobbyListSetMode |
| 0x210C40 | 18 | MATCH | XlUserFn_210C40 (entry index) |
| 0x210C60 | 29 | MATCH | XlUserGetError |
| 0x210C80 | 35 | MATCH | XlUserSetState |
| 0x210CB0 | 11 | MATCH | XlUserGetState |

17 MATCH / 18 attempted (`progress.py eaonline`: "EA online SDK: 17 matched / 18 attempted / 433 functions, bytes
696 / 86405"). Game totals unchanged (3574 matched).

Files: src/eaonline/{tagfield,lobbylist,xluserxbox}.cpp, include/eaonline/{tagfield,lobbylist,xluserxbox}.h,
harness/eaonline/{tagfield,lobbylist,xluserxbox}.drv.cpp, config/tu_split_eaonline.csv, tools/srcsets.py.

## Compiler setup

Non-/GL `cl /O2 /Ob1 /G6` (/GF and /arch:SSE irrelevant to this integer code): with the game's /GL flags 0 of 8
pilot functions match (LTCG gives internal helpers register parameters), without /GL 8 of 8 first time; /G7, /Oy-
and /O1 each give 0 / 8. Evidence and matching notes: ltcg-matching.md "ea1: the EA online SDK is non-/GL code"
(RULES.md line ea1). The SDK is C; the sources are C inside `extern "C" { }` in `.cpp` files so the tools that glob
`src/**/*.cpp` see them (a `.c` build was not tried).

## Tool changes

- **tools/srcsets.py (new):** NOGL_DIRS = {"eaonline": (0x210710, 0x2276E9), "EA online SDK"}; `is_nogl_src`,
  `whole_program`, `regions`.
- **tools/harness.py:** a src file under src/eaonline/ is compiled without /GL (like `*.nogl.cpp`); drivers stay /GL.
  No other harness change: function ends outside the LTCG regions already come from Ghidra's start list.
- **tools/progress.py:** game totals count game-range VAs only (`summary` intersects with the game set: a no-op today,
  progress.json had 0 results outside 0x11000-0x1CF05E, and progressmap.py asserts these totals); a new line per
  library region ("EA online SDK: m matched / a attempted / 433 functions, bytes"); tools/srcsets.py is a cache input.
- **tools/ltcgfull.py, finallink.py, mvplink.py:** leave src/eaonline/ out of the whole-program link (the region stays
  the b3ea blob, so blobrelink/delink/finallink are unchanged). **tools/portbuild.py:** leaves src/eaonline/ out of the
  PC port (port/online/offline.cpp defines the same extern "C" names).
- **tools/ctxpack.py:** also reads config/tu_split_eaonline.csv (TU of an EA function in context packs).
- Checked, no change needed: gate.py (no findings on the new files; path fence works per src/ dir), symbols.csv
  (any VA), progressmap.py (EA stays a region-coloured block; per-function EA colouring is a follow-up), lowprio list
  (explicit TU list, EA not in it).
- Tests: test_progress, test_ltcgfull, test_gate pass; symstarts.py clean.

**config/tu_split_eaonline.csv** instead of rows in tu_split.csv: datadefs.py assigns globals to the TUs of
tu_split.csv and finallink.py maps functions through it; EA rows there would move EA globals into src TUs that no
whole-program link compiles.

## Final link (not done; what replacing blob pieces needs)

finallink.BLOB_LIBS packs 0x210710-0x2276E9 into one `b3ea.lib` member set inserted before xvoice.lib. To take
decompiled EA functions from src instead:
1. split the EA region into per-function COMDAT blobs (finallink's FinalBlobs does it for game functions, `g_<va>`),
   minus the src-defined ones;
2. compile src/eaonline/ without /GL (srcsets.is_nogl_src) and pack the objects into the b3ea.lib position (a non-/GL
   object on the command line would be placed after all LTCG code anyway, but its library sweep order decides
   xvoice/XHV placement: final-link.md esc63);
3. order the EA functions in the original's order (/ORDER over `_Name` and `_f_<va>` names), and keep each module's
   .data/.bss at its address (the EA globals 0x3C5DA0-0x3C5EB0, 0x41CD30-0x41D15C are inside the data blobs today).
The port keeps offline.cpp until pc-port-online.md's plan switches to the real client.

## Module map

docs/research/game-architecture.md "EA online SDK" (24 provisional modules with evidence and confidence);
config/tu_split_eaonline.csv carries the same rows.

## Merge items

- **ea1-1 (game headers):** include/cg1/{netconn,buddyclient,lobbyclient,peerjoin}.h declare EA functions with the
  game's own types (`void *list`, opaque XlUserRefT, `int` for entry pointers). Once include/eaonline/ covers a module,
  the cg1 headers can include it instead (all game includers re-scored with tuscore.py --save/--cmp; C linkage means
  the types never affected the link). Two conflicts to settle then: TagFieldFind returns `const char *` in both (kept),
  XlUserFn_210C40 takes `XlUserEntryT *` in include/eaonline vs `int` in netconn.h.
- **ea1-2 (names):** 0x2136E0 is TagFieldSetFlags (bits -> "@ABC...0123" letters; lobbyclient.h calls it
  TagFieldSetHex) and 0x213C50 is TagFieldSetDate ("%d.%d.%d %d:%02d:%02d"; lobbyclient.h / symbols.csv call it
  TagFieldSetFlags). Renaming touches port/online/offline.cpp and game callers; left for the header owner.
- **ea1-3 (progress map):** progressmap.py colours EA as one region block; colouring its functions by status needs
  progressmap to take srcsets.regions() functions into its per-function set with their own totals.

## Wave plan (decomp-worker batches, small to large per TU)

Every batch: TU path from config/tu_split_eaonline.csv, header in include/eaonline/<module>.h, driver
harness/eaonline/<module>.drv.cpp that only calls each function (non-/GL: call shapes do not matter), C style inside
`extern "C"`. Functions over 600 bytes are listed apart for the escalation tier.

- ea-w01 xluserxbox (9): 0x2109b0 0x210d80 0x210940 0x210bb0 0x2109f0 0x210710 0x210cc0 0x210a80 0x2107b0
- ea-w02 buddyapi#1 (15, 257 b): 0x211310 0x211380 0x211680 0x211460 0x211270 0x2114a0 0x2116d0 0x211320 0x211340 0x211360 0x2113d0 0x211440 0x2113b0 0x2115f0 + 1 (waves.py)
- ea-w03..w06 buddyapi#2-#5 (57); large: 0x2120c0/604
- ea-w07 tagfield#1 (15): 0x213d00 0x213230 0x213000 0x213d40 0x2136e0 0x2138e0 0x2131a0 0x214710 0x213c50 0x213630 0x213ab0 0x213b70 0x2141d0 0x213970 + 1
- ea-w08 tagfield#2 (5): 0x213770 0x213ec0 0x214040 0x214520 0x213280; large: 0x2142b0/620
- ea-w09/w10 dirtynetxbox (16)
- ea-w11 netconnxbox (11): 0x215a10 0x215960 0x215910 0x215790 0x2159b0 0x215530 0x2151d0 0x2152a0 0x2157e0 0x2153b0 0x2155a0
- ea-w12/w13 lobbyapi (23); large: 0x217070/738 0x216500/777 0x216810/1141 0x217360/7347
- ea-w14 protohttp (5); large: 0x219570/957 0x2190e0/1168
- ea-w15 rankquery (15); large: 0x21a8b0/823 0x219f10/868
- ea-w16 eaonline_21ae50 (2); ea-w17 lobbysession (11); ea-w18 lobbytracker (10)
- ea-w19 lobbylist (9): 0x21c200 0x21bff0 0x21c030 0x21c070 0x21c130 0x21c0c0 0x21c190 0x21c310 0x21bec0
- ea-w20 eaonline_21c3e0 (6); ea-w21 eaonline_21c5c0 (9)
- ea-w22..w26 buddyclient (67); large: 0x21efa0/611 0x21f3a0/654 0x21e8c0/699 0x21ebd0/778 0x21ccf0/1000 0x21f630/3199
- ea-w27 protoaries (11); large: 0x221630/1292
- ea-w28/w29 eaonline_221e80 (18); large: 0x222450/704
- ea-w30 cryptarc4 (4); large: 0x222ae0/886
- ea-w31/w32 protossl (17); large: 0x224400/1713 0x223500/3149 (the root certificates: mostly data)
- ea-w33 cryptmd5 (3); large: 0x224ca0/2210
- ea-w34/w35 buddyxbox (19); large: 0x225fd0/622
- ea-w36 eaonline_2262e0 (9); ea-w37 eaonline_226500 (10); ea-w38 cryptrsa (15); large: 0x2271f0/936

The full lists (every VA) are printed by build/agent_ea1/waves.py (re-run it: it drops what progress.json already has).
Suggested order: tagfield, lobbylist, xluserxbox, buddyapi, netconnxbox first (the game-facing API the port needs),
then the protocol modules, then crypto/SSL.
