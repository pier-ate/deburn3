# Typed data definitions for the whole-program link (esc14)

The final byte-identical link needs every game global defined once, in the TU that owns it, with its real type,
initialiser and (for `.bss`) a name that reproduces the hash order of [`bss-order.md`](bss-order.md). Until then,
`tools/ltcgfull.py` links with `/FORCE:UNRESOLVED`, and [`ltcgfull-gap.md`](ltcgfull-gap.md) (d) showed that an
undefined global changes code: LTCG schedules stores to it as if its address never escapes. This note covers
`tools/datadefs.py`, the ltcgfull changes, and what was measured.

## 1. Tool: `tools/datadefs.py`

```sh
python tools/ltcgfull.py                                  # writes build/ltcgfull/link1.log (first link, no stand-ins)
python tools/datadefs.py                                  # dry run over every TU: blocks + refusal summary
python tools/datadefs.py --subsystem camera [--apply]     # one subsystem; --apply writes the blocks
python tools/datadefs.py --tu src/hud/hudmanager.cpp --apply
python tools/datadefs.py --report build/x.csv --verbose   # full table: identifier, addr, tu, placed/refused, reason
```

1. **Collect.** Every C++ data symbol (`?name@...@@3...`, plus `@@2` static members) in the LNK2001 list of the
   first ltcgfull link (`build/ltcgfull/link1.log`). Its declaration is the single-line `extern` statement in
   `include/` or `src/`. Its address is the declaration's `// 0x00XXXXXX` comment, else `config/symbols.csv`, else a
   6-digit hex address in the name (`g_752D80`).
2. **Own.** By address:
   - inside the XCU hull `0x4A71A0`-`0x754798`: the XCU segment whose destination block contains it
     ([`file-split.md`](file-split.md) 1.1), mapped to its TU by `config/tu_split.csv`'s `xcu_segment`;
   - otherwise the TU of the functions that reference `[addr, next known global)` in the original
     (`build/map/datarefs.csv`, function to TU by `tu_split.csv` ranges). One TU wins, unless the 0x10 bytes on
     either side are used by other TUs (then it is probably a member of a larger object, e.g. the lock tables
     around `0x3FA604`);
   - several user TUs: the user TU that lies between the TUs of both address neighbours in link order (data
     streams rise with link order, `file-split.md` 1.2).
3. **Emit.** Per TU, one block: initialised data first in address order (`.data` keeps definition order), then
   `.bss` in the predicted `bss_order` (cosmetic: zero-initialised order depends only on names). Initialisers are
   read from the XBE for builtin scalars and arrays (`float g_blendFrom1 = 0.25f;`); a non-builtin initialised
   object gets a `TODO` comment. If the owner TU doesn't include the declaring header but can see every name the
   definition uses, an `extern` redeclaration is emitted first.
4. **Check.** For each TU with at least two `.bss` items, the predicted order is compared with the original
   addresses (count of inverted pairs).
5. **Apply.** `--apply` writes or replaces the block between `// ==== datadefs: ...` and `// ==== end datadefs ====`
   at the end of the TU, and removes the same globals' file-scope definitions from the TU's own harness files
   (`harness/<tu>.*.cpp`; the harness links without `/FORCE`). A shared `*.standins.h` is not touched: if one
   defines a global the TU now owns, the build fails with LNK2005 and the definition must be guarded by hand.

Refusals, with the reason printed (current tree, 803 unresolved symbols: 200 placed in 51 TUs, 603 refused):

| count | reason | what to do |
|---|---|---|
| 211 | users in several TUs, neighbours don't decide | mostly the plain `.bss` area `0x41A7AC`-`0x4A71A0` and shared `.data` tables; needs the data-stream analysis of `file-split.md` 1.2 per range |
| 112 | `T x[]` with unknown bound | give the declaration its bound |
| 81 | two or more names for one address | header owners merge them (list in the esc14 report) |
| 80 | inside `g_game` | not a global: make it `g_game.member` |
| 58 | sole user, but the neighbours belong to other TUs | probably a member of a larger object; check the object |
| 20 | no address | add the `// 0x00XXXXXX` comment |
| 14 | conflicting declarations (`g_carMgr`, `g_hudBarTexture`, `g_laneKeys`, ...) | merge the declarations |
| ~25 | owner TU not in `src/` yet, or can't see the type | wait for the owner, or include the header |

The `.bss` order check: 20 TUs have at least two `.bss` items; 4 are consistent, and 783 of 1,543 pairs are
inverted. That is chance level, as expected: placeholder names (`g_hudWhite`, `g_752D30`) are not the original
identifiers. Before the final link each TU's `.bss` names must be chosen so that `bucket(name)` reproduces the
address order (`bss-order.md` 5: brute-force a readable variant into the needed bucket range).

## 2. ltcgfull: data stand-ins and the escape policy

`tools/ltcgfull.py` now:
- saves the first link's unresolved list as `build/ltcgfull/link1.log`;
- **data stand-ins** (default on; `--no-data-standins`): `datadefs.standin()` writes one TU per declaring header
  under `build/ltcgfull/standins/` that defines every still-unresolved data symbol with a header declaration and a
  fixed bound (const objects are skipped: their initialiser would matter). Headers that redefine each other's
  structs can't share a TU, hence one per header; headers that don't compile alone (5 today: `app/racetask.h`,
  `assets/hulldebug.h`, `frontend/eventcars.h`, `fx/fxtypes.h`, `hud/playercars.h`) are skipped and listed;
- **escape**: stand-ins whose address escapes get `#pragma comment(linker, "/EXPORT:<mangled>,DATA")`, and every
  data symbol already defined in `src/` with a known address is `/EXPORT`ed the same way (`export_data`).
  `__declspec(dllexport)` can't be used: it clashes with the header's plain `extern` (C2370);
- `--extra f.cpp` links extra experiment sources.

The stand-ins are scaffolding like `/FORCE:UNRESOLVED`: they are not in `src/` and stand for data TUs not yet
written. The final link gets the escape from the real address-taking code.

### Experiments (`build/agent_esc14/`, tree at 2,249 annotated functions)

| run | ltcgfull | notes |
|---|---|---|
| baseline (function exports only) | 1255 | |
| + `/EXPORT` of defined data the original takes the address of (imm32 of push/mov, data dword) | 1255 | 34-41 symbols; no change |
| `g_race2E1F0`, `g_752D80`, `g_playerFlows` defined, not escaping | 1255 | definitions alone change nothing |
| same, with `void *volatile esc[] = {&...}` | 1259 | `0x27D50`, `0x28450`, `0x28950`, `0x29920` MATCH (esc12's result, reproduced) |
| same, with `__declspec(dllexport)` instead | 1259 | identical gains: **export = escape** |
| same, only `g_race2E1F0`, `g_752D80` exported | 1259 | `g_playerFlows` doesn't matter |
| all 483 stand-ins, none escaping | 1255 | no change at all |
| stand-ins, only imm/data-dword address-taken ones escaping | 1255 | the "address taken" scan predicts nothing |
| stand-ins, members of container objects escaping (correct extents) | 1266 | +11, 0 lost |
| stand-ins, **every** one escaping | 1264 | +28, -19 |
| every one escaping except `config/data_noescape.csv` (20 addresses from the 19 losses) | **1282** | +28, -1 |
| + `0x3F7278` (defined in `crashcamera.cpp`) in the deny list; camera + hud blocks applied | **1283** | +28, 0 lost |

Findings:
- **R-ltcgfull-3: a defined global that doesn't escape behaves exactly like an undefined one.** Escape is what
  matters, and `/EXPORT` (or `dllexport`) is an escape for LTCG, like `/EXPORT` of a function keeps its standard
  convention (R-ltcgfull-1).
- **Most game globals escape; the instruction stream doesn't show which.** Scanning the original for the address as
  an imm32 or a data dword selects almost nothing that matters. Escaping everything gains 28. The 19 functions it
  loses each reference one of a few globals, which go into `config/data_noescape.csv` with the evidence. Many of
  those sit in `0x4A1B98`-`0x4A1F70`, the stream of "one or two scalars per TU" (`file-split.md` 1.2). That fits
  explicitly zero-initialised or function-local statics, which no other code can reach (`ltcg-data-layout.md` 3).
  `0x45B9B8`-`0x45B9C0`, `0x49F548`, `0x49C120`, `0x3EC424` are the other non-escaping ones found.
- `g_race2E1F0` is `g_game+0x2E1F0` and `g_752D80` lies in the 0x60EA00 object's segment. They escape because
  the object does: its constructor gets its address. That was the real cause of the `0x27D50` case.
- The xcu_segments `obj=0x40E120` (`g_audioGame`) is in `.data`, not inside its segment's hull. Treating it as
  extending to that hull's end (`0x5A839C`) escaped half of `.bss` and lost 17 functions; containers are now limited
  to objects inside their own hull.
- Open: `0x165460` CFlowPartState::Init loses its match when `g_3F7278` (defined in `crashcamera.cpp`, `.data`, `= -1`)
  is exported. In the original the load of `g_3F7278` comes before the two `this->` stores, and exporting it moves
  the load below them. It is denied for now. The likely cause is the points-to set of the caller's `this` (a
  global): it's a new defined stand-in whose relation to `g_3F7278` LTCG now knows.

## 3. Applied: camera and hud

`gamemodes` was the first candidate. Once the member guard was added, its 5 sole-user `.data` items were refused
as neighbours of other TUs' data (`g_3C84A8` sits among rumble and profile tuning tables; `g_3F9DD4`... are
fields of the lock tables, aliasing `g_scratchLock`). Applied instead:
- `src/camera/camerashake.cpp`: `g_blendFrom1 = 0.25f`, `g_blendFrom3 = 1.0f` (`.data` tuning stream
  `0x3F7174`/`0x3F71D4`);
- `src/camera/cameratuning.cpp`: `g_fovMin = 25.0f` (`0x3F7220`);
- `src/hud/hudmanager.cpp`: `g_hudManager` and the 8 colour/safe-area globals at `0x54F900`-`0x54FA98` (XCU hull,
  segment 77-ish). These are probably dynamically initialised in the original (`CVec4` colours): the initialisers
  are still to be decompiled from the segment's `.CRT$XCU` entries.

The definitions were removed from `harness/camera/camerashake.drv.cpp`, `harness/camera/cameratuning.drv.cpp`
and `harness/hud/hudmanager.drv.cpp`. `progress.py camera` and `progress.py hud`: identical per-function results
(no DRIFT, ERROR or lost match).

## 4. esc199: datacheck operand errors (2026-10-18)

`datacheck.py --all` listed 8 MATCHes with FLOAT/STR/WRONG operands. Real source errors, fixed (all still MATCH):
- 0x106290 (vehicle/aicarphysics) and 0x18C820 (vehiclemodel): the AI call argument is the byte at 0x73A19A (CRaceState +0x16,
  same as `RaceState16()` in ai/b3aicar.cpp), not `pointToPoint` (+0x14). Now `*((bool *)&g_raceState + 0x16)`.
  TODO(merge): name the +0x16 field in game/racers.h (pad15).
- 0x153660 (audio/musicplayer): `f0c | f10` -> `f10 | f0c` (the game loads 0x73A194 first; the esc62 operand-order cause).
- 0x5A3F0 (hud/timer): the bar's u was `38 / d / size.x * size.y`; the game folds 27/174 = 0.155172408 (0x3B2094) and
  divides 38 (0x399654): `38.0f / d * (27.0f / 174.0f)`.
The other rows (0x16AFD0, 0xA1250, 0xAC9A0, 0x1F7C0) were stale harness builds: a fresh build no longer reports them.
WRONG? rows checked against the disassembly, all false positives (the harness map lists no function-local or file
statics, so the address resolves to the preceding global): 0xFEE80/0xFEEA0 `s_flaggedPlayers/s_players` (file statics,
0x47892C/30), 0x189A90 `static float dx/dz` (0x754810..18), 0xC40C0 `static float half` (0x7547FC/0x754800), 0x95430/0x921A0
`s_scrollHeight` (0x56E4C0), 0xD0440/0xD0560 `s_lineHeight/s_border` statics (0x570F24), 0xBDF90/0xBE140
`g_widgetMgr.m_w60C0.m_slotB` (0x555FF0 + 0xAE = 0x55609E, correct; g_widgetMgr is unlisted in the harness map).
