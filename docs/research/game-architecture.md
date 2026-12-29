# Burnout 3: Takedown, code architecture notes

What is known about how the game's code is organised. Addresses are virtual addresses in the USA
`default.xbe` (SHA1 `2b25b18c…5d5c`). Identified symbols go in `config/symbols.csv`, which is the
machine-readable source of truth. This page explains the bigger picture.

## From power-on to a race

`main()` 0x156400 (src/assets/main.cpp) does everything with one object, the game, `CB3Game g_game` at 0x4A71A0 (include/game/b3game.h, src/game/gameobj.cpp):

1. Before `main`, the C runtime runs 13,959 start-up functions ("Dynamic initialisers" below). They compute constants and construct the big global objects;
   the first one constructs `g_game` (`ConstructRaceObj` 0x15790), which holds the stages and the game modes.
2. `CB3Game::Init` 0x15A60 sets up memory, options, graphics (`CGraphicsManager::Construct` 0x3C8A0 opens RenderWare), the application flags
   (`CAppState::Init` 0x13EB0), sound, network and the menus.
3. `CB3Game::LoadStep` 0x15F10 is called until it returns true. It loads what stays in memory: the global textures, the text banks, the lists of cars and
   tracks, the progress data; then it makes the front end the next stage.
4. `CB3Game::Update` 0x165F0 is one frame. Its `mode` says what the program is doing (loading a world, running, changing the stage). While it runs, a frame is as
   many simulation steps as the frame timer asks for (`UpdatePreSimulation`, `UpdateCurrent`), then one picture (`RenderCurrent`).
5. `CB3Game::ShutdownRace` 0x16D00 takes everything down when `quit` is set. One place sets it: accepting certain network errors in the online sign-in
   (src/frontend/flow/signin.cpp), probably to leave for the Xbox dashboard.

**Stage, mode, task.** `g_game.current` points at the running *stage* (CStageBase, include/app/stagebase.h): the front end (CB3FrontEnd), the race for one
player (src/app/oneplayerstage.cpp), split screen (splitscreenstage.cpp), online (onlinestage.cpp) or the developers' car viewer (app/carviewer.cpp). A race stage has a
*mode*, the rules (CB3StageLogic, include/gamemodes/gamemode.h; 16 classes in src/gamemodes), and may have an *owner*, a task that runs a series of races
(CChallenge; CB3ChampionshipChallenge in src/track, CB3TurnBasedCrashChallenge).

**The world** (cars, traffic, road, streaming, replay, effects) is one object, `CB3World g_world` at 0x60EA00 (src/world/b3world.cpp loads and updates it,
entitymgr.cpp draws it). **The menus** are a state machine, `CB3MenuFlowFSM g_menuFlow` (src/frontend/flow, a state per step), over pages (`g_screenMgr`,
src/frontend/screens) that share widgets (`g_widgetMgr`, src/frontend/widgets).

The first films and sounds: `ovid\englis30.xmv`, `cri_rw30.xmv`, `Titles30.xmv`, then `tracks\_femain.rws` with `_FEMain.xmv` behind "Press START".

## Build

- **Project:** `C:\work\B3\CG1Code\GameProjects\VisualStudio.NET\Burnout3\XboxExternal\Burnout3_External.exe`.
  "CG1Code" is presumably Criterion's shared codebase; "External" is presumably the retail
  configuration, as opposed to an internal or debug one.
- **Built** 2004-07-29 19:24 UTC; certified 2004-08-06.
- **Compiler:** VC 7.1 with `/GL` + `/LTCG` over the game code; see `ltcg-matching.md`. RenderWare and the EA SDK are ordinary
  objects *without* `/GL` (proven: they match that way).
- **RenderWare:** 3.6, built from Criterion's own Perforce branch `//RenderWare/RW36Active/rwsdk/...`
  (67 file version strings survive).
- **Symbols:** none, and no RTTI. Code is C++ (methods with `this`) without exceptions.

## Memory map (`.text`)

`config/text_regions.csv` accounts for every byte; `text-regions.md` explains it. In short:

| Range | Contents | Source |
|---|---|---|
| `0x011000`–`0x1CF05E` | **Criterion's game code**, about 1.7 MB | `src/`, all folders but the two below |
| `0x1CF05E`–`0x1CF537` | a piece of `xgraphicsltcg.lib` | the XDK's library |
| to `0x1D702A` | **XAPI** (`xapilib.lib`), the Xbox's system library, with the program's entry `0x1D2807` | the XDK's library |
| `0x1D7030`–`0x1F5670` | **RenderWare**, the graphics half; `RwEngineInit` at `0x1DB200` | `src/renderware/` |
| `0x1F5670`–`0x20F9AE` | **RenderWare Audio** | `src/renderware/` |
| `0x210710`–`0x2276E9` | **EA's online SDK** (below) | `src/eaonline/` |
| to `0x2574CD` | voice (`xvoice.lib`, and a wrapper `0x241FE0`–`0x243215`) and the C runtime (`libcmt`; `memcpy` `0x2442A0`, `atexit` `0x24334D`); in between `0x24D5E0`–`0x24DAD2` of RenderWare | the XDK's libraries |
| `0x257580`–`0x2CC1F0` | **C++ dynamic initialisers**: 13,959 tiny functions, see below | made by the compiler |

The library code in its own sections (XMV, DSOUND, WMADEC, XONLINE, XNET, D3D, XGRPH, XPP) is covered in
`xbox-platform.md`.

## C++ object model (see `classes.md`)

- **298 vtables, all in `.rdata` `0x3A9044`–`0x3B1268`.** There are none in RenderWare (it's C).
- **No virtual destructors, no `_purecall`, no heap-allocated polymorphic objects.** Every polymorphic
  object is a member of 7 global containers, built by constructors `0x15790` (the game object
  `0x4A71A0`), `0x603A0`, `0x63B80`, `0x64230`, `0xFC3D0`, `0x134F80` and `0x1A9930`; or it's one of 37
  constant-initialised `.data` objects.
- **`this` is always in ECX at virtual call sites** (1,874 vtable-shaped `call [reg+N]` sites). Only
  non-virtual calls get LTCG's custom conventions.
- **LTCG removed most base-vtable stores**, so inheritance is mostly inferred from shared slot functions.
- **Small inline virtuals are emitted next to the constructor that installs their vtable**, and vtable
  order in `.rdata` follows the order of the installing functions. Both are useful for file splitting.

## Subsystems

See `subsystems.md`: 57 ranges cover all game code.
- **Front end:** about a third of it (`0x60000`–`0x105000`).
- **Engine services sit at the end of the game block:** ValueDB tuning, file I/O, input, online
  client, 2D, movie and audio.
- **Game modes:** the game object's constructor (`0x15790`) installs 16 vtables of 62–68 slots,
  the game modes (src/gamemodes; `CB3StageLogic` is their base).

## LTCG vs library code: the alignment tell

How the borders between game and libraries were found, in October 2026. The memory map above has the result; where the two differ, the map is right
(RenderWare and the EA SDK are not LTCG code, and `0x1F5670`–`0x20F9AE` is RenderWare Audio).

> **Caveat (from `ltcg-data-layout.md`):** 16-byte `int3` alignment is produced by `/O2` with *or without* `/GL`
> (and `/O1` is packed either way), so alignment alone doesn't prove LTCG. Link experiments show every LTCG
> function is placed before *all* non-LTCG code in `.text`, and LTCG data after all non-LTCG data. So code after
> XAPI (RenderWare, the EA SDK, the voice wrapper) is most likely `/O2` without `/GL`, which also explains the
> RenderWare data puzzle below.

LTCG-generated functions (and RenderWare's) are **16-byte aligned** with `int3` padding. Functions from
prebuilt non-LTCG libraries (XAPI, CRT, DSOUND, Xbox Live) are **packed with no alignment**. Mapping runs
of aligned vs packed functions over `.text`:

| Range | Kind | Contents |
|---|---|---|
| `0x011000`–`0x1CEFC0` | aligned | **game** (about 1.69 MB). The apparent packed "island" at `0x6CDA8`–`0x6D41E` turned out to be Ghidra fragments of one game function (`0x6CC60`, a front-end message handler); see `text-regions.md`. |
| `0x1CF05E`–`0x1D702A` | packed | XAPI (171 `xapilib` matches) plus a little DSOUND |
| `0x1D7030`–`0x20F9A0` | aligned | **RenderWare** (883 functions, about 178 KB) |
| `0x20F9AE`–`0x2574CD` | mixed | Xbox Live, voice (many voice functions are aligned too, so the tell is weaker here), CRT |

**Superseded by `text-regions.md`**, which accounts for every byte of `.text` (`config/text_regions.csv`,
393 rows). Corrections to the table above:
- `0x1CF05E`–`0x1CF537` is `xgmath.obj` from **`xgraphicsltcg.lib`**: LTCG, but size-optimised and packed.
- **`0x210710`–`0x2276E9` (94 KB) is EA's online SDK** (the DirtySock family: "BuddyApi", EA root
  certificates, lobby): a static library without `/GL`, from neither the XDK nor the game. It is `src/eaonline/` now.
- `0x241FE0`–`0x243215` is an Xbox voice (XHV) wrapper (game or EA).
- `0x24D5A0`–`0x24DAD2` is RenderWare placed *after* the CRT (plugin-stream registration).
- Inside the RenderWare block, `0x1F5670`–`0x20F9AE` is RenderWare Audio, which calls DirectSound directly.
- Library alignment isn't a perfect tell: MASM objects (libcmt, xapilib) and xvoice's codec, Fonix and
  IPP objects ask for 16-byte alignment, and about 1 in 16 packed functions is aligned by chance.

LTCG code forms two blocks separated by XAPI, which suggests a link line like: game `.obj` files,
`xapilib.lib`, RenderWare, then the Xbox Live, voice and CRT libraries.

**Correction (2026-10-01):** RenderWare is **not** LTCG. All LTCG code is placed before every non-LTCG input
(`ltcg-data-layout.md`), and RenderWare sits after XAPI. Its internal register-argument calls (`0x1DC700` takes
EBX) don't contradict this: **VC 7.1 passes arguments in registers to `static` functions even without `/GL`**
(verified: a `static` callee takes its pointer in ECX under plain `/O2`). Only `xgraphicsltcg` (`0x1CF05E`…)
follows the game code as LTCG.

## Game ↔ RenderWare boundary (can RenderWare stay a blob?)

Measured from the Ghidra call graph, with game = `0x11000`–`0x1CF05E` and RenderWare = `0x1D7030`–`0x20F9AE`:
- **598 direct call sites from game code into 99 RenderWare functions; none of the callees takes register
  arguments.** The RenderWare API boundary uses standard conventions.
- 8 direct calls go from RenderWare into game code, all to ICF-folded duplicates:
  - `0x20CD0` is a lone `ret` (every empty function folded into one copy);
  - `0x175A00` is a cdecl `float` wrapper (`fld [esp+4]; call 0x2574B0`).

  Both use standard conventions.
- With `/Ob1`, only functions declared `inline` get inlined across files. RenderWare's inline helpers live
  in headers that game files compile themselves.

**Conclusion:** the game sees ordinary external calls, so RenderWare could stay a piece copied from the XBE until its own source was there
(`src/renderware/`, since 2026-12-27). A game function that the original folded with a RenderWare one (ICF, "identical code folding") has to fold the same way
in our link.

## Dynamic initialisers (`.CRT$XCU`) — 478 KB of compiler-generated code

The C runtime's initialiser table (`.CRT$XCU`, merged into `.data`) is at `0x3B2390`–`0x3BFDAC` and holds
13,959 entries. Its targets fill the end of `.text` (`0x257580`–`0x2CC1F0`), padded to 16 bytes each.

| Kind | Count | Shape |
|---|---|---|
| float = constant | 8,378 | `movss xmm0,[k]; movss [g],xmm0; ret` |
| float = expression | 5,521 | for example `movss xmm0,[a]; subss xmm0,[b]; movss [g],xmm0` |
| constructor + `atexit` | a few | for example entry 0: `mov esi,0x4A71A0; call 0x15790` (constructs the global at `0x4A71A0`), then `atexit(0x2CC1F0)` |
| other | about 55 | |

Interpretation: headers define `const float` values from other constants or expressions. VC 7.1
initialises those at runtime, and **each including source file gets its own copy**. The same fingerprint
recurs up to 823 times (the constant at `0x3B1CA8`).

What it means for the project:
- This code comes for free from correct global and header definitions; nobody decompiles it by hand.
  It is still a big part of the byte-identical target: `.data`/`.bss` layout and the order of the table.
- The table is in link order, so it encodes the **order of source files and their header include
  sets**. **Done:** `xcu-segmentation.md` splits it into about 527 source files (a lower bound on the
  game's `.cpp` count), using 7 shared header blocks (H1 = 1/2³²; H3 = 22.352 m/s, i.e. 50 mph; H5 =
  640×480 screen layout; H6/H7 = HUD/front-end layout). Constructor targets and referenced globals
  confirm that table order matches `.text` order.
- The order of destination globals is *not* monotonic in table order (6,918 increasing vs 7,003
  decreasing steps), so `.bss` layout under LTCG doesn't simply follow file order.
- Constructors run with `this` in ESI (custom convention again), and destructors are registered
  through `atexit`.

## RenderWare source files present

There are 67 RenderWare `rcsid` strings (`@@(#)$Id: //RenderWare/RW36Active/rwsdk/<path>.c#<rev> $`) in
`.rdata`:
- 63 are contiguous at `0x36C397`–`0x36DB47`, near the start of `.rdata` and right after the kernel
  thunk table at `0x36B7C0`. They come in roughly link order: Xbox driver and core files first, then
  `src/pipe/p2`, then `world/` and the Xbox world pipelines.
- 4 binary-stream files (`batkbin`, `babinfrm`, `babincam`, `babintex`) are separate, at `0x374CE5`.

Covered: core (`src/`, `src/plcore`), the p2 pipeline, `world/`, and the Xbox driver
(`driver/xbox/*`, `os/xbox/osintf.c`, `world/pipe/p2/xbox/*`). No plugin (`rp*`) or toolkit (`rt*`)
files carry an rcsid string. Whether plugins like RpSkin and RpHAnim are linked has to be established
from code.

Puzzle (answered in `ltcg-data-layout.md`: non-`/GL` data is placed before all LTCG data): RenderWare's *code* starts late in `.text` (`RwEngineInit` at `0x1DB200`), but its *data* comes
first in `.rdata`. The order of LTCG data output may not follow code order; to be checked with
function→data cross-references from Ghidra.

## Global objects

Many systems are single global objects whose methods get `this` as a constant in a register
(`mov eax, 0x4A71A0 / call`).

| Address | Object | Notes |
|---|---|---|
| `0x3F9CC0` | `g_memoryManager` (CB3MemoryManagerXBox) | the big memory blocks and who owns them: 16-byte records from `0x3FA604` (`CMemoryBlock::TryAcquire` `0x18BB0`) |
| `0x40B310` | `g_soundMgr` (CSoundMgr) | all sound: voices, music, the cars' sounds |
| `0x463AF0` | `g_eventRequest` (CEventRequest) | which event with which cars is to be started |
| `0x464018` | `g_carSlots` (CCarSlots) | textures of the menus and car pictures |
| `0x4A4B90` | `g_app` (CAppState) | run and display flags, debug display. Its `paused` flag is true while the game **runs** |
| `0x4A71A0` | `g_game` (CB3Game, over `0x2E220` bytes) | the game: input, clock, start-up loading, stages, modes, the series |
| `0x4D6170` | `g_graphicsManager` (CGraphicsManager) | screen size, render targets, shaders; opens RenderWare |
| `0x54FF30`, `0x559390` | `g_widgetMgr`, `g_screenMgr` | the menus' widgets and pages |
| `0x572980` | `g_netSession` (CNetSession) | an online game: 8 player records, the link, the lobby client |
| `0x60EA00` | `g_world` (CB3World) | everything of a race |

Smaller "globals" in the source are often places inside these: see `IN_OBJECT` in `include/core/inobject.h`.

## Save data

`CSaveGame`, src/game/savegame.cpp.

- **Layout:** the save object holds slots of `0xEA00` bytes starting at `+0x1C`. Each slot is:
  - `+0x0000`: version word, which must be `0x10`;
  - `+0x0000`–`+0xE80F`: `0x3A04` ints, summed by `0x185C0` (4 at a time);
  - `+0xE810`: the stored checksum;
  - `+0xE9EC`: a 20-byte XAPI signature over the first `0xE9EC` bytes.
- **Validator** `CSaveGame::Validate` `0x18510`: returns 2 when the version, checksum or signature is bad, and 1 or 0
  depending on a comparison with the object's first field.
- **Signature check** `CSaveGame::VerifySignature` `0x185F0`: `XCalculateSignatureBegin` / `Update` / `End` (`0x1CF843`, `0x1CF857`,
  `0x1CF8A5`), then a 20-byte compare.

## Maths library

- **SSE vector type** (16-byte, `__m128`): `operator*(const CVec4&, float)` at `0x11610` (float in XMM0,
  result through EAX). There are also 64-byte matrix copies (`0x11AF0`, four `movaps`) and a vector
  copy (`0x116A0`).
- **MMX integer min/max helpers** (`Min`, `Max` in src/core/vec4.cpp) at `0x114E0` and `0x11510`, built from `pcmpgtd`/`pand`/`pandn`/`por`
  and called 26 and 80 times.
- Lots of SSE overall (about 79k `movss`).

## Tuning data

`.rdata` holds a large set of readable tuning-parameter names, for example "Crash Escape Radius",
"Aftertouch Takedown BP" and "Burnout Lap Boost value (Boost units)". It also references
`../export/ValueDB/Sound/Crash.cfg`, which suggests a ValueDB parameter system. Useful for naming
the code that reads these values.

### vdb.xml (the compiled ValueDB image)

`/Data/vdb.xml` on the disc is not XML but a binary image (our own finding, verified byte-for-byte on the Xbox
file; extract with `MSYS_NO_PATHCONV=1 python tools/xdvdfs.py extract /Data/vdb.xml build/ext_b3pc/vdb.xml`):

- 20-byte header: version 2, then the counts 7525 (values) / 452 (16-byte vector records) / 348 (cfg-file
  records) and the offset of the file table (`0x10918`).
- 7525 x (32-bit value, int32 key) sorted by signed key (`CValueRegistry::FindValue` 0x1AEFE0 bisects it). The
  value is a float/int/bool, or for vector entries a byte offset into the image.
- 452 x (f32, f32, f32, 0xCDCDCDCD) vector records (`CValueRegistry::Apply` 0x1AF040 copies them), 412 bytes not
  yet decoded, then 348 x (int32 tag = 1, int32 key) at `0x10918` (`IsFileEnabled` 0x1AF180: the key is the CRC of
  a cfg path, "present" = tag).
- Key = `ValueDBCrc(name + group [+ "/"] + cfg path)` (`ValueDBMakeKey` 0x1AEEB0, src/cg1/valuedb/valuedb.cpp; the
  "/" is appended unless the group already ends with one). `ValueDBCrc` 0x1AF250 is the standard CRC-32 table with a
  signed accumulator starting at -1, arithmetic right shift, signed-char table index and no final xor. A cfg
  template such as `../Export/ValueDB/VehicleAudio/%s.cfg` is hashed unexpanded.

`tools/vdbnames.py` names keys by brute force over the string literals in the XBE data sections (names x groups x
cfgs, solved backwards through the CRC so it does not form the product) plus the literals at Register* call sites in
`src/`. On the retail Xbox file it gives a name to 1,046 of 7,525 main keys and to 29 of the 348 cfg-file keys (most of those
paths are built at run time from directory prefixes such as `../export/ValueDB/TrackBloom/` and per-vehicle names, not
literals). **Do not trust a single name:** 6,282 names x 1,030 groups x 40 paths against 7,525 keys of 32 bits give about 450
hits by chance (names like `P?`). Sure are the 404 of the 411 registrations with a fixed path in
config/subsystems/vdb_entries.csv whose key stands in the file; of those that the tool names, 391 get the same name and 10
another. Until 2026-12-29 the tool shifted the CRC without its sign and read each key with the next record's value: its 265
names of then were all chance hits. The rest of the keys belong to
registrations whose names are not literal strings in the XBE. Output: `build/reports/vdbnames.tsv` (untracked, it
contains game data).

    python tools/vdbnames.py

## World streaming and respawn

The track is not all in memory. CWorldStream::Follow 0x19CF20 (src/world/worldstream.cpp) keeps a ring of loaded
blocks around the player car's stream section:
- the section is RacerSection 0x18CAF0, the slot car's byte at +0x216;
- the ring's place is m_curB 0x7397CC;
- the ring advances only when the section is ahead of m_curB by at most 8;
- when no loaded block contains the car (section -1 / 0xFF), Follow keeps m_curB, so the ring never moves back.

The road surface the car collides with comes from these blocks. A respawn (ResetCarInAILanes 0x18C940, FindFreeRoadNode
0x18E2F0 with IsRoadPlaceFree 0x18E2A0) starts from the racer's road tracker (for racer 0: the segment
pointer at 0x73BA94, the node at 0x73BA98), which follows the car's x/z.

Consequence, proven against the original in xemu: drive far the wrong way and the car leaves the ring, falls
through the world, and respawns forever over the same unloaded road. On Silver Lake (US C3_V1) it is seg 5,
nodes 0x312-0x322, by the lake, with "FLY BOY BONUS" on every fall. See port/README.md "Quirks of the original game"
and pc-port.md "Silver Lake soft-lock against the original (agent 44)".

## EA online SDK

(ea1, 2026-11-28.) `.text` 0x210710-0x2276E9 (94 KB, 433 functions) is EA's DirtySock-family online SDK, linked as a
**non-/GL** static library between xonlines and xvoice (ltcg-matching.md "ea1: the EA online SDK is non-/GL code";
the "LTCG" in text-regions.md's table is wrong). It is C, plain cdecl throughout, and allocates through the
title-supplied hooks DirtyMemAlloc 0x1B9070 / DirtyMemFree 0x1B9050; its tick source is the 5-byte
`jmp GetTickCount` at 0x243210. The game calls it from 681 sites (include/cg1/netconn.h, buddyclient.h,
lobbyclient.h, networkheadset.h).

**Module map** (provisional object files, `config/tu_split_eaonline.csv`, kept apart from tu_split.csv, which
datadefs.py and finallink.py read as the game's objects). Boundaries come from the call graph (cuts no short call
edge or shared global crosses, after setting aside the TagField/LobbyList utilities everyone calls), the order of
each module's .data/.bss (objects keep link order: XlUser 0x41CD30 < lookup 0x41CD38 < inet text 0x41CD40 < NetConn
0x41CD54 < remap 0x41CE00 < 0x41CE70 table module < buddy client 0x41CFD4 < transport 0x41CFF4 < RC4 0x41D000 <
SSL 0x41D150), the strings, and the names game callers already gave. Three files hold parts of their neighbours' range (dirtynet.cpp, netconnidle.cpp,
cryptstrcmp.cpp); the csv has the exact limits:

| Range | File | Module | Funcs | Confidence |
|---|---|---|---|---|
| 0x210710-0x210DE0 | xluserxbox.cpp | XlUser: Xbox Live user list (NUMUSR/USRPTR/GAMERTAG records) | 13 | medium |
| 0x210DE0-0x213000 | buddyapi.cpp | BuddyApi public layer (roster, send text, block) | 73 | medium |
| 0x213000-0x2147A0 | tagfield.cpp | TagField: "NAME=value" record parser | 28 | high |
| 0x2147A0-0x2151D0 | dirtynetxbox.cpp | sockets: name lookup, SocketInAddrGetText / SocketInTextGetAddr | 16 | low |
| 0x2151D0-0x215A30 | netconnxbox.cpp | NetConn connection manager (-coop, -nosecure, machine id) | 11 | medium |
| 0x215A30-0x219020 | lobbyapi.cpp | LobbyApi core: Create, Send, Update (7.3 KB), handlers | 27 | medium |
| 0x219020-0x219F10 | protohttp.cpp | ProtoHttp (HTTP/1.0 client) | 7 | medium |
| 0x219F10-0x21AE50 | rankquery.cpp | RankQuery leaderboards (views, columns, ranges) | 17 | medium |
| 0x21AE50-0x21AFE0 | lobbysession.cpp | XBOX_REMAP address remap with EA's IP mask list | 2 | low |
| 0x21AFE0-0x21B830 | lobbysession.cpp | LobbySession (XUID, PURCHBAN, GTAG) | 11 | low |
| 0x21B830-0x21BEC0 | lobbytracker.cpp | LobbyTracker stats views | 10 | low |
| 0x21BEC0-0x21C3E0 | lobbylist.cpp | LobbyList room / user lists | 16 | high |
| 0x21C3E0-0x21C5C0 | netutil.cpp | NetTimeZoneOffset and a hash user | 6 | low |
| 0x21C5C0-0x21C930 | netthread.cpp | the network lock and the thread that runs the idle callbacks (0x41CE70-0x41CFC4) | 9 | medium |
| 0x21C930-0x221320 | buddyclient.cpp | buddy protocol client ("BuddyApi: Doing %s Action", presence) | 73 | low |
| 0x221320-0x221E80 | protoaries.cpp | message transport shared by lobby and buddy | 12 | low |
| 0x221E80-0x222820 | hashtable.cpp | small containers / allocators | 19 | low |
| 0x222820-0x222EB0 | cryptarc4.cpp | RC4 ("hello world" / "ru paranoid?" self-test) | 5 | medium |
| 0x222EB0-0x224CA0 | protossl.cpp | ProtoSSL with the EA root certificates (OTG3 Certificate Authority) | 19 | medium |
| 0x224CA0-0x2256C0 | cryptmd5.cpp | MD5 transform + hex digest | 4 | low |
| 0x2256C0-0x2262E0 | buddyxbox.cpp | Xbox Live friends wrapper (XOnlineFriendsStartup, EA::CrossGame) | 20 | low |
| 0x2262E0-0x226500 | packetsecurity.cpp | single-caller helpers of the transport / SSL | 9 | low |
| 0x226500-0x226970 | protoping.cpp | XDK socket wrappers | 10 | low |
| 0x226970-0x2276E9 | cryptrsa.cpp | big-number / RSA for the certificate checks | 16 | low |

The buddy code is two layers: buddyapi.cpp (what the game calls) calls down into buddyclient.cpp at 0x21C930+
(12 long call edges, e.g. 0x211090 -> 0x21EFA0). Names already in symbols.csv that ea1 found wrong (merge item
ea1-2): 0x2136E0 is TagFieldSetFlags (bits -> the letters "@ABC...0123", the inverse of TagFieldGetFlags 0x213DF0),
not "TagFieldSetHex"; 0x213C50 formats "%d.%d.%d %d:%02d:%02d" and is TagFieldSetDate, not TagFieldSetFlags.
First structures (include/eaonline/): LobbyListT (+0x14 count, +0x18 entries, +0x2C/+0x28/+0x30 sort keys and
callback, +0x40 entry table) and XlUserRefT (+0x17A0 user table of 16-byte entries, +0x17A8 state, +0x17AC error).

### BuddyClient: the buddy connection and its message pump (ea14e)

src/eaonline/buddyclient.cpp; the pump is BuddyClientUpdate 0x21F630. `BuddyClientT` (include/eaonline/buddyclient.h, 0xD6C bytes) sits under BuddyApi (`BuddyApiFlush` 0x212910
calls the pump once per frame and keeps the returned clock).

**Connecting.** BuddyClientConnect 0x21EBD0 (host, port, timeout s, user, resource, event callback + user) disconnects,
stores host / port / timeout, builds the login record at +0x5B0 (PROD = product title, VERS, PRES = product name,
then either USER = resource + LKEY = user when the user has no ':', or USER = "name" + resource and PASS = password /
LKEY = the text after '$'), copies the resource (cut at '/') to +0x6B0, starts a host-name lookup (EaLookupCreate ->
HostLookupCreate 0x221050; a leading '*' on the host means "secure"), enters state 1 and arms the connect deadline
+0x14. States (+0x10): 0 idle, 1 looking up, 2 lookup failed, 3 timed out, 5 online, 6 dropped, 7 waiting to
reconnect; each change fires a 'conn' event (BuddyClientSetState 0x21D230; 7 fires none).

**The pump, per call.** (1) clock = NetConnElapsed; ProtoAriesUpdate. (2) The lookup's poll (+8): resolved ->
ProtoAriesConnect(host, address, port), ProtoAriesSecure(1) for a '*' host, send 'AUTH' with the login record;
failed -> state 2 (and the event callback dropped unless +0x1A8 keeps it); either way the lookup is closed. (3) The
deadline +0x14 passed: state 7 -> BuddyClientReconnect(1), else state 3. (4) Online: the presence refresh
(BuddyClientSendPresence 0x21D0E0 'PSET' when +0x4DC is due), BuddyXboxUpdate, and the 'addu' request time-out
(slot 0 deadline passed -> disconnect, state 3). (5) In state 6 or 3 every pending request of the nine slots (+0x904,
0x14 each: tag, id, deadline, argument, reply) is answered with code -4; state 3 reconnects. (6) Then each queued
packet (ProtoAriesPeek: kind, code, record; ProtoAriesRecv drops it at the end), into one BuddyEventT `ev` whose iB
is the kind and iC the code:

| kind | handling |
|---|---|
| RECV | chat: BuddyClientRecvChat 0x21CB70 splits USER "user@domain/res" into USER / DOMN / RSRC, ev = 'chat' with TIME in iD, to the message callback +0x8D0 |
| SEND / BRDC | answer request slot 2 / 4 ('send' / 'brdc') |
| -1 (code -1) | link up: state 5 |
| PING | echoed with the same code and record |
| -1 (code 0xFEFEFEFE) | link lost: state 6, reconnect if it was online |
| AUTH | code != 0: 'auth' event; 'netw' / 'bsod' -> disconnect + reconnect. code 0: TIID -> +0xD60, BuddyXbox notify (0x21DB40) and friends callback (BuddyClientXboxFriends 0x21E8C0) installed, gamertag -> +0xCFC, 'auth' event |
| ADMN | TYPE "DUPL" (logged in elsewhere) -> state 6; 'admn' to the message callback |
| RGET | ID 2: SIZE = roster records to come (+0x8DC); 0 -> roster complete (+0xCF8) |
| ROST | one roster record (BuddyClientRosterItem 0x21D2F0; ID 1 buddy list flag 4, ID 2 invite list 0x200); the last ID-2 record completes the roster |
| RNOT | roster change (BuddyClientOnRoster 0x21E6E0: CHNG "D" drops, "X"/"A" re-pend a user that left blocked / invited) |
| PGET | presence (BuddyClientOnPresence 0x21D550 -> BuddyClientParsePresence 0x21CCF0: SHOW, CHNG, TITL, PROD/EXTR, STAT EX and language text, ATTR); change callback +0x8E8 'pget' with the old SHOW index, 'ginv' for a pending game invite to that user (+0x8F0) |
| RADD / RADM | answer of an add / block (slot 0 'addu'): the record whose pending id (+0xFC, flag 0x10000) matches ID; code 'blck' -> 0, 'full' -> -5, else -2, the record dropped; success: FUSR renames the record, the flag cleared |
| PADD / PDEL | clear the slot 0 / slot 1 deadline on an empty record |
| RDEL / RDEM, RRSP, GRSP / GRVK, GINV, EPST | BuddyClientReply 0x21D700 with ev.iA 'delu' / 'invt' / 'ginv' / 'ginv' / 'epst' for slot 1 / 6 / 7 / 8 / 5 |
| GNOT | roster dirty (LobbyListDirty 1) |
| EPGT | ID 4, code 0: ADDR -> +0x6C0, ENAB "T" -> flag bit 0 of +0x8C0 (bit 8 cleared) |
| USCH / USER | user search (slot 3 'user'): ID 3 SIZE = results to come (+0x9C0); each USER result goes to BuddyClientUserFoundReply 0x21DBD0; when none is left the request is answered |

(7) After the packets: the roster callback +0x8D8 gets 'rost' with the list when LobbyListUpdate reports changes,
and the list is marked dirty once the roster completed this call. The return value is the clock.

**Records.** BuddyRecT (include/eaonline/buddyapi.h, 0x108 bytes, 8-aligned): name +0x00 (0x21), language name
+0x21, status text +0x35 (PROD), title +0x85 (TITL), EXTR +0xAE, STAT EX +0xF0, language code +0xF4, SHOW index
+0xF7, flags +0xF8 (4 buddy, 0x200 invite list, 0x1000 ATTR 0x400, 0x2000 has PROD, 0x8000 game invite, 0x10000
add pending (id at +0xFC), 0x40000 / 0x80000 invited / blocked, 0x100000 ATTR bit 20 -> 24), roster entry +0x100.

### LobbyApi: the lobby connection and its message pump (ea8e)

src/eaonline/lobbyapi.cpp; the pump is LobbyApiUpdate 0x217360. `LobbyApiT` (include/eaonline/lobbyapi.h, 0x15F8 bytes, LobbyApiCreate 0x216E10) owns a
ProtoAries transport (+0), the shared ping cache (PingManager, +4), a 4cc state (+8), sixteen list slots
(+0xF60: an EaTable keyed by IDENT or name + a LobbyList + an optional change callback), 32 event handlers (+0x1108,
LobbyApiSetHandler: kind, callback, user; id | 0x1000) and a list of pending requests (+0x1288, 0x5C-byte records).

**Events.** Everything reaches the title as `callback(api, LobbyApiEventT *, user)` with {request id, kind, 4cc,
argument, data}. Handlers register for a *kind*: 0 = a reply to a request (the 4cc is the packet kind, the
argument its type/error code, data the tag record), 1 = chat ('chat' / 'cast' if F bit 2 / 'priv' if F bit 16),
2 = a list slot changed (sent by LobbyApiListPoll 0x215C60 to the slot's own callback, not to the handlers),
3 = connection ('conn' after the 'news' reply, 'disc' with the logout reason or 'down' + the redirector's DOWN text),
4 = lobby notifications ('move' room changed, 'user' our record, 'play' +ses, 'game' +mgm, 'uset', 'stat', 'budd',
and any '$...' packet kind passed through as is), 5 = idle (once per LobbyApiUpdate, at its end).
LobbyApiOnce 0x216D50 registers a handler that fires once and unregisters (LobbyApiConnect uses it for kind 3).
LobbyApiRequest 0x216500 (states 'idle'/'auth'/'acct'/'skey' only) queues a request record (in front of any 'ping'),
sends the packet and returns the request id; the reply is matched to the OLDEST pending request of the same kind
(LobbyApiReqPop 0x215AC0, 'DQUE' matches any), whose callback gets the kind-0 event after the handlers.
LobbyApiCancel 0x217010 drops a request's callback (-1 = all). 'auth'/'acct'/'pass' requests get the VERS fields and
the password: ciphered with CryptArc4Text and the key from the 'skey' reply (`~` prefix), else TagFieldSetCrypt with
the redirector's MASK and SESS as MASK. 'snap' clears channel slot CHAN (6..9) first; 'move' by NAME looks the room
up in slot 0 and adds its IDENT.

**State machine** (LobbyApiUpdate). 'init' (LobbyApiConnect 0x216F50: host name, a leading '*' = secure, port + 1 when
the transport has no 'cryp' yet) -> connect to the redirector, 'rdir'. In 'rdir': on connect (kind -1, type -1)
send '@tic' "RC4+MD5-V2" and '@dir' with the VERS record; '@tic' installs the key of the packet cipher; '@dir' gives ADDR/PORT of
the lobby server (or DIRECT), SESS, MASK, and the local address ('ladr'): with an address -> disconnect, start the
server ping (PingManagerPingServer, LobbyApiPingDone 0x215EB0 keeps the result in +0x18, retries 3 times, re-pings every 30 s),
connect to the server, state 'conn' and leave the pump for this frame; without one -> kind-3 'disc' 'down'. A failed
secure connect (type 0xFEFEFEFE with 'cryp') drops the key and goes back to 'init'. In 'conn', on connect:
send 'addr' (ADDR + PORT 'lprt'), 'skey' (SKEY = "Public Key"), state 'skey', and a 'news' request ("NAME=7") whose
reply handler LobbyApiConfigCb 0x216120 keeps 'new7' text in the 'conf' record and raises kind-3 'conn'. The 'skey'
or 'sele' reply (type 0) moves 'skey' -> 'idle' (SKEY = the 16-byte password key). A server disconnect (type
0xFEFEFEFE outside 'conn') logs out with 'serv'; any reply typed 'auth' logs out with 'auth'; 'auth' (type 0) ->
state 'auth' + our name (+0xD44) + our address as the server sees it; 'acct' -> 'acct'. LobbyApiDisconnect 0x216190
(state 'offl', kind-3 'disc' with the reason, drops the transport, all list rows and requests); 'term' at destroy.

**Timeouts and clock.** Every packet moves the deadline (+0xC) to now + 60 s (+0x28); a pending request older than
30 s (+0x2C) or a passed deadline logs out with 'time'; a gap of more than 5 s between updates (paused title)
pushes the deadline by the gap. The server clock (+0x129C, seconds) is set from '~png' REF and advanced by the tick
(+0x12A0/+0x12A4); '~png' is echoed with TIME = our last ping result. LobbyApiUpdatePing 0x215CD0 (every update) times out
'ping' requests (kind-0 'ping' event, argument -1) and asks the ping cache for one user of slot 1 per update,
writing its ping ("%d") into the user row.

**Lobby records** (by packet kind; rows are added, updated in place with LobbyListNotify, or removed when the
name field is missing): '+who' our user record (LobbyApiUserDecode 0x217070 -> 'self' +0xD58; RI/RT/RM/RF = our
room: LobbyApiMoved 0x215F10, kind-4 'move', clears slots 1 and 5); '+rom' room list (slot 0, LobbyApiRoomInfoT
0x10C bytes: I N H D F A T L C P; a measured ping is kept), '+pop' room populations (Z = "room,count,..."), '+usr'
users of our room (slot 1, LobbyApiUserT; F bit 21 = ourselves, copied to 'self'; T = room count), '+uss' (slot 10,
LobbyApiUserSetT by N), '+ust' our four user sets at +0x12A8 by I (kind-4 'uset'), '+usm' member rows of slots 11..14
(S = slot - 11; I N F G, 0x1C bytes), '+rnk' ranks (slot 2, by N; D = -2 clears, A < 1 removes), '+snp' snapshot rows
of channel slot CHAN from the last 'snap' reply (LobbyApiRankT; flag 1 = ourselves, 4 = O), '+agm' / '+gam' games
(slots 5 / 4, LobbyApiGameT 0x4E0 bytes from LobbyApiGameDecode 0x216810: IDENT NAME HOST PARAMS ROOM flags sizes
SEED WHEN AUTH, OPIDn.. per opponent, PARTSIZEn.., SESS or "<opp0>-<opp1>-<when>"), '+sst' server statistics
(UIL UIR UIG GIP GCR GCM, kind-4 'stat'), 'sele' (MORE, SLOTS, STATS), 'pers' (PERS name; 'perd' record), 'move' /
'room' replies (LIDENT/LCOUNT = the room left, IDENT/COUNT/NAME/FLAGS = the room entered), '+bud' (kind-4 'budd').
After the packets: LobbyApiListPoll (slot callbacks), the 30-s server ping, the kind-5 idle event.
