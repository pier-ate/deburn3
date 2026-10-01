# Burnout 3: Takedown, subsystem map of the game code

This is a map of Criterion's game code (`.text` `0x011000`–`0x1CF05E`) by subsystem. It was built from
strings, data references, vtables, global `this` objects, library calls and the ValueDB tuning registry.
It also documents the **ValueDB tuning-parameter system** in detail and relates the code to the asset
types on the disc.

All addresses are virtual addresses in the USA `default.xbe` (SHA1 `2b25b18c…5d5c`).

Machine-readable outputs:
- `build/map/strings.csv` (`va, encoding, text, referencing_funcs`): 2,027 strings from `.rdata` and `.data`.
- `build/map/subsystem_ranges.csv` (`start_va, end_va, subsystem, confidence, evidence`): 57 contiguous ranges
  covering the whole game block.

The scripts that produce them are in `build/agent_subsys/`, which is untracked scratch:
- `strings.py`: string extraction and references;
- `vdb.py`: emulates ValueDB registrations and writes `vdb_entries.csv`;
- `vdbcheck.py`: verifies registrations against `Data/vdb.xml`;
- `features.py`, `tag.py`, `prop.py`, `detail.py`: clustering;
- `ranges.py`: the range table.

Confidence levels mean:
- **high**: named by strings or by library calls inside the range;
- **medium**: anchored by a few strong functions plus vtables or shared global objects;
- **low**: inferred from call-graph locality only.

Boundaries are function starts. Boundaries between two medium or low ranges can be off by a few functions.

---

## 1. Method and caveats

1. **Strings.** The script finds ASCII runs (at least 4 characters, NUL-terminated) and UTF-16LE runs in
   `.rdata` and `.data`.
   - A run is split wherever a code or data reference lands inside it. This recovers strings that sit
     after float constants. For example the bytes at `0x384B46` read `zDThere is a problem…`, but the
     string really starts at `0x384B48`.
   - Junk is filtered out unless something references it. The filter needs at least 3 letters and at least
     60 % alphanumerics.
   - Result: 2,027 strings (1,998 ASCII, 29 UTF-16), of which 1,954 are in `.rdata`.
2. **Direct references** come from two sources:
   - `datarefs.csv` rows whose target is the string address;
   - a capstone pass over every game function that collects every `imm32` and `disp32` operand (`push imm`,
     `mov reg, imm`, `[disp]`).

   The capstone pass found only one reference that Ghidra had missed, so `datarefs.csv` is nearly complete
   for strings. 1,185 strings have direct references.
3. **Table references.** 579 more strings are only reachable through pointer tables, such as texture-name
   tables, the `.xmv` path table and ValueDB group-name arrays.
   - For each pointer to a string, the script walks back to the first table slot that code references. The
     walk stops after 512 dwords or at 8 zero bytes.
   - These references are written as `0xFUNC@tbl0xTABLE` in `referencing_funcs`.
   - Treat them as hints, not proof: a struct array can attach a string to the function that references the
     start of the array.
4. **Clustering signals.** Each function was assigned to a subsystem using these signals:
   - string keywords;
   - calls into library code. Names come from `libhits.csv` and Ghidra:
     - `D3D*` → render;
     - DirectSound and soundtrack calls → audio;
     - `XMVDecoder_*` → video;
     - `XInput*` → input;
     - file APIs → I/O;
     - `XCreateSaveGame`, `XCalculateSignature*` → save;
     - `ntoh*` and `XOnline*` → online.
   - global objects passed as `this` (`mov reg, imm; call`);
   - readers of ValueDB-backed globals;
   - **vtables**: 262 runs of at least 3 code pointers in `.rdata`, attributed to the function that installs
     each one;
   - call-graph locality.

   The ranges were then set by hand from these signals.
5. **LTCG layout.** Code is laid out in roughly source-file order, and the game's string block in `.rdata`
   follows the same order: strings at `0x3A8300`–`0x3B1660` are almost monotonic in the address of the
   function that uses them. So **the string address of an unknown function's literal is a good hint for
   where it belongs.**

---

## 2. Layout of strings in `.rdata` and `.data`

| VA range | Contents | Users |
|---|---|---|
| `0x36B7C0`–`0x36C390` | XAPI strings: `\Device\Harddisk0\Partition%d\`, `\SaveMeta.xbx`, `TitleName`, `$$XSIMAGE`, `contentmeta.xbx` | XAPI `0x1CF000`–`0x1D7000`, XONLINE |
| `0x36C390`–`0x36DBB0` | RenderWare `rcsid` strings and RW error text | RW `0x1D7030`+ |
| `0x36DF7C`–`0x36EBC0` | streaming and DirectSound debug text (`failed to open stream file [%s]`, `SetMixBinVolumes failed in reverb`); `d:\data\dsstdfx.bin` at `0x36EA38` | `0x20A3F0` (in the RW-labelled region, see §6) |
| `0x36EEE8`–`0x36F7B8` | Xbox Live and EA-online **user-facing error text**, a pointer table at `0x36EEE8`/`0x36F228` ("Cannot Connect", "Locked Account", …) | game `0x1B5EE0`, `0x1BA970` |
| `0x36F7EC`–`0x3704D0` | EA lobby protocol tags (`USER`, `VOCBAN`, `OPPART%d`, `LCOUNT`, `SEED`, `PRES`, `PROD`, …) | **non-LTCG library code `0x210000`–`0x221000`**, which is EA's online/lobby library (see §6) |
| `0x370EDC`–`0x37102C` | XOnline friends, certificate authority | `0x223500` |
| `0x374144`–`0x374D00` | CRT (`(null)`, maths names, `R60xx` runtime errors) | CRT |
| `0x384B46`–`0x384DA0` | the "problem with the disc" message in 8 languages | `0x214B0` |
| `0x38F9D8`… | UTF-16 debug-menu text (`CHEATS`) | `0x769F0` |
| `0x3A15DC` | `../Export/ValueDB/Camera/` | `0x160790`, `0x160B90` |
| `0x3A6598`–`0x3A6670` | `Header`, `Value`, `Array`, `None`, `SignedInteger`, `UnsignedInteger`, `SingleFloat` (unreferenced: probably the field-type names of the ValueDB export format) | none |
| `0x3A6A6E`–`0x3A7850` | UPnP/SOAP port-mapping templates (`AddPortMapping`, `GetSpecificPortMappingEntry`, `User-Agent: PS2`) | online NAT code |
| `0x3A8300`–`0x3A83F4` | an **unreferenced debug menu**: `0 - General` … `7 - Misc`, `Variable Absolute`, `A:Select B:Cancel X:Back Y:Log …` | dead (only `%.03f` is used, by `0x14470`) |
| `0x3A83F8`–`0x3B1660` | **game string block, in code order**: data files, `.xmv` table, HUD textures, ValueDB names, sound names, AI and score tuning, online keys | the whole game |
| `0x3C0300`+ (`.data`) | XAPI and XONLINE path templates | libraries |

There are only 29 UTF-16 strings. The localised frontend text lives in the per-language data files
`Data/Head??.bin` and `Data/Global??.bin`, not in the XBE (see §7).

---

## 3. Subsystem map

This is the condensed form of `build/map/subsystem_ranges.csv`; the CSV has the full evidence strings. The
third column is the number of Ghidra functions in the range.

| Range | Funcs | Subsystem | Conf. | Key evidence |
|---|---|---|---|---|
| `0x011000`–`0x012760` | 39 | core / maths, resource-load helper | med | CVec4 `0x11610`, MMX min/max `0x114E0`/`0x11510`, loader helper `0x11240` (called with `Data/*.bin`, `*.txd`) |
| `0x012760`–`0x015590` | 38 | app tasks: boot and frontend loader, movie glue | med | task vtables `0x3A9154`, `0x3A9E7C`; `0x14860` loads `Data/stagehed.bin` and `Data/Frontend.txd`; `0x14FB0` loads `ovid\movie.xwb`; `0x151D0` indexes `.xmv` table `0x383600` |
| `0x015590`–`0x015790` | 28 | tiny virtuals shared by the game-mode classes | high | 4–24-byte methods used by many of the 16 mode vtables |
| `0x015790`–`0x0172D0` | 12 | **startup + game object `0x4A71A0`** | high | `0x15790` constructor (installs ~40 vtables); `0x15900` sub-objects; `0x15A60` init; `0x15F10` data load and ValueDB registration; `0x173B0` language files |
| `0x0172D0`–`0x018300` | 39 | game-state object methods (`CRaceObj`) | med | `0x172D0`–`0x17390` harness-matched |
| `0x018300`–`0x019FE0` | 24 | save game + lock records | high | `0x18510`/`0x185C0`/`0x185F0`, `0x18BB0` |
| `0x019FE0`–`0x01B5C0` | 23 | app tasks: world time, per-frame | low | vtables `0x3A9ACC`, `0x3A9E5C`, `0x3A939C`; `World Time %.5f` `0x1A590` |
| `0x01B5C0`–`0x01F7C0` | 61 | profile and controller-slot support | low | objects `0x44CFC8`…`0x44D4B8` inside the profile block `0x44CB20` |
| `0x01F7C0`–`0x020860` | 4 | **rumble tuning** (ValueDB `Input/rumble.cfg`) | high | `0x1F7C0` registers 47 variables, `0x201A0` unregisters them |
| `0x020860`–`0x0214B0` | 20 | app tasks (misc) | low | vtable `0x3A939C` |
| `0x0214B0`–`0x0218A0` | 2 | disc-error screen, `dvd:` mount | high | `0x214B0`, `0x21790` |
| `0x0218A0`–`0x022040` | 11 | profiles (`Profile 1..3`), lock-record classes | med | `0x21C20`; vtables `0x3AADEC`/`0x3AAE18` |
| `0x022040`–`0x02C140` | 205 | **game-mode rule classes** (16 event types, §4) | med | 16 vtables with 62–68 slots; readers of the Boost Bar and takedown variables |
| `0x02C140`–`0x02DF00` | 29 | track game data (`Gamedata.bgd`) | med | `0x2D5B0`, `0x2DB60`; EATrax boot `0x2DE40` |
| `0x02DF00`–`0x04B4D0` | 177 | **rendering + effects** | high | graphics manager `0x3C8A0` (`0x4D6170`); fonts `0x2EF90`; glass `0x2F260`; water `0x40820` (`Graphics/%d.bum`); shadows `0x43350`; skids `0x3B240`; sparks `0x44BF0`; radial blur `0x2EBE0` |
| `0x04B4D0`–`0x05C380` | 124 | **in-game HUD** | high | `0x4DD00` (`hud_sign_*`, boost flames), `0x4F020`, timers `0x52620`/`0x5A640`, `0x54D90` Strikeout, `0x5A010` awards |
| `0x05C380`–`0x060120` | 17 | event records and track data | med | `Gamedata.bgd`; record IDs `OffSgRcF`/`OffRRgeF`/`OffBrLpF`/`OnSgRcF`; `0x5F4A0` sets the current-mode pointer |
| `0x060120`–`0x0640B0` | 70 | **frontend framework** | med | widget factory `0x603A0`/`0x60400`; `LoadScrn.bin` `0x62BD0`; screen factory `0x63B80` (~90 screens) |
| `0x0640B0`–`0x06FDA0` | 155 | frontend menu-flow handlers | med | `0x64230` installs ~65 one-slot handler vtables (`0x3AC100`–`0x3AC200`) |
| `0x06FDA0`–`0x08F580` | 296 | frontend screens (offline, options, debug) | med | `0x769F0` CHEATS, `0x7ADF0` award debug, `0x71000` Movie gains |
| `0x08F580`–`0x0B4590` | 282 | frontend screens (EA account, Xbox Live) | med | `msgconn.beta.ea.com` TOS `0x90BC0`/`0xA5800`; `xblburnout05.ea.com` `0x962C0`; password `0x991F0` |
| `0x0B4590`–`0x0B50C0` | 6 | online stat keys | med | `0xB4B10` (`CRASHEXTRA`, `RLAPTIME`, `ONLINECRASHES`, …) |
| `0x0B50C0`–`0x0F2220` | 460 | frontend widgets and presentation | med | widget vtables `0x3AB478`–`0x3AB5C0`; `CarArrow`; `TButton`; `COMPCAR1`; `loading_bars`; `volumebar`; car stats `0xC0080`; object `0x557A20` |
| `0x0F2220`–`0x0FA4E0` | 31 | frontend 3D and render helpers | low | D3D-only functions; `0xF31E0` (10 KB) |
| `0x0FA4E0`–`0x1049A0` | 126 | online game session and networking | med | `%d.%d.%d.%d`; session vtables `0x3AC6E8`/`0x3AC6F8` (53 slots)/`0x3AC7CC` from `0xFC3D0` |
| `0x1049A0`–`0x11C490` | 176 | world entities: player and race cars, crash physics | med | entity vtables `0x3B1108`…`0x3B1240`; `0x10C5F0` `Air Ram *` / `CAD Properties`; `0x115130` `eCS_*` surfaces; `0x117870` player-car rumble |
| `0x11C490`–`0x125A50` | 54 | traffic vehicles | med | `HEVYCARn` IDs `0x11D460`–`0x1203A0`; vtables `0x3B11EC`/`0x3B1188` |
| `0x125A50`–`0x132D10` | 75 | physics and collision world | low | object `0x40F270`; float-heavy integrators |
| `0x132D10`–`0x134F80` | 6 | vehicle physics tuning (ValueDB) | high | `0x132D10`/`0x133EC0`/`0x134AC0`, `VehiclePhysics/%s.cfg` |
| `0x134F80`–`0x156400` | 291 | **audio** | high | sound manager `0x40B310`; `.awd` banks; engine, skid, surface, traffic, doppler, L-train, ESM; crash streams; EATrax music |
| `0x156400`–`0x158120` | 31 | asset lists (vehicles, tracks) | high | `0x157300` vehicle classes; `0x1574F0` `tracks/` |
| `0x158120`–`0x15F5E0` | 83 | players + camera behaviours | med | `Player 1/2` `0x15BFF0`; camera behaviour vtables from `0x15900` (this `0x414AE0`) |
| `0x15F5E0`–`0x162D70` | 16 | **camera tuning + replay keyframes** | high | `Camera.cfg` `0x160790`/`0x160840`/`0x160B90`; `.kfs` `0x161DE0` |
| `0x162D70`–`0x168170` | 74 | race management (game-object methods) | low | mostly this=`0x4A71A0` |
| `0x168170`–`0x17A0F0` | 159 | **AI drivers** | med | `0x16AFD0` registers `AI/defaults.cfg` into AI object `0x47A140`; AI vtables |
| `0x17A0F0`–`0x17AAC0` | 9 | boost bar | high | `0x17A0F0` registers Boost Bar variables; readers `0x17A320`–`0x17A5B0` |
| `0x17AAC0`–`0x180520` | 59 | in-game visual effects | med | corona glow `0x17EE00` |
| `0x180520`–`0x188750` | 37 | **collision response / crash detection** | med | readers of the CarVCar/CarVTraffic/CarVWorld rumble variables `0x183EF0`/`0x184590`/`0x185360` |
| `0x188750`–`0x18BF70` | 27 | world environment + pickups | med | `enviro.dat`/`sunblob` `0x1888F0`; pickups and ramps `0x18B250` |
| `0x18BF70`–`0x190220` | 49 | vehicle models (`.bgv`) + entity classes | med | `0x18D0E0` |
| `0x190220`–`0x19AAC0` | 81 | **scoring: Burnout Points + boost earning** | high | `0x190430` registers 82 variables from `Score.cfg`; per-event handlers |
| `0x19AAC0`–`0x19C740` | 17 | track bloom, `static.dat` | med | `0x19AE10` |
| `0x19C740`–`0x1A4710` | 81 | world streaming + traffic models | med | `streamed.dat` `0x19D870`; `.btv` `0x1A4260` |
| `0x1A4710`–`0x1A98C0` | 35 | traffic / world population | low | objects `0x6137E0`, `0x649B28` |
| `0x1A98C0`–`0x1AABD0` | 10 | entity factory + ghost car | med | `0x1A9930`/`0x1A99F0` install entity vtables; `0x1AA100` `Ghost car` |
| `0x1AABD0`–`0x1AE200` | 24 | debug and tweak overlays | low | object `0x549E50` |
| `0x1AE200`–`0x1AF280` | 20 | **ValueDB registry + CgsID helpers** (§5) | high | `0x1AEDB0`, `0x1AEE20`, `0x1AF200`, `0x1AECC0`/`0x1AEAA0` |
| `0x1AF280`–`0x1B2230` | 22 | maths library 2 (SSE geometry) | low | `0x1AF280` |
| `0x1B2230`–`0x1B3190` | 17 | string and Unicode utilities | med | UTF-8 decode `0x1B2C60` (99 callers), int→wide string `0x1B2EF0` |
| `0x1B3190`–`0x1B50C0` | 55 | **file system, async I/O, saves** | high | device vtable `0x3AAD58`; I/O thread `0x1B3D60`; `XCreateSaveGame` `0x1B47F0` |
| `0x1B50C0`–`0x1B5880` | 10 | **input** (XInput, rumble output) | high | `0x1B57E0`, `0x1B50C0`; pad vtable `0x3A9B04` |
| `0x1B5880`–`0x1B5E70` | 10 | timer | high | `QueryPerformanceCounter` |
| `0x1B5E70`–`0x1BF760` | 204 | **online: Xbox Live + EA lobby client** | high | `GAMERTAG`, `NETCFG`, `BUDDY_URL`, `SYSFLAGS`, `/XBL/BURNOUT-CONSOLE-2005` |
| `0x1BF760`–`0x1C8A60` | 102 | 2D/UI rendering library | med | sprite and text drawing; objects `0x49FAD0`, `0x4A1AE0` |
| `0x1C8A60`–`0x1C9600` | 14 | movie playback (XMV) | high | `0x1C92C0`/`0x1C93D0`/`0x1C9480` |
| `0x1C9600`–`0x1CE1F0` | 84 | audio engine core | med | called by sound objects `0x40B844`/`0x40B7F4`; calls the RW-side audio code (§6) |
| `0x1CE1F0`–`0x1CF05E` | 18 | streamed audio (DirectSound streams, WMA) | high | `DirectSoundCreateStream` `0x1CE3B0`, `WmaCreateInMemoryDecoderEx` `0x1CECE0` |

### Big picture

The game block contains these parts, in address order:
1. a small core and app layer;
2. the game-mode classes;
3. rendering;
4. HUD;
5. a very large **frontend**, from about `0x60000` to `0x105000` (~1,400 functions, a third of the game);
6. vehicles, physics and traffic;
7. audio;
8. camera and replay;
9. AI;
10. scoring;
11. world streaming;
12. engine services: ValueDB, file I/O, input, online client, 2D library, movie and audio back ends.

**The engine services sit at the end of the game block.** That fits these being library-style
`CG1Code` modules linked after the game files.

### Key global objects

Each of these is passed as `this` in a register. Use them to place unknown functions.

| Address | Object | Evidence |
|---|---|---|
| `0x4A71A0` | game object, about 0x2E220 bytes | constructed at `0x15790`. Holds the ValueDB registry at `+0x83E0` and the 16 mode objects at `+0x2D9A0`…`+0x2DF44` |
| `0x4D4788` | current game-mode pointer (`0x4A71A0+0x2D5E8`) | written by `0x5F4A0` |
| `0x4A1E94` | pointer to the ValueDB object (`0x4A71A0+0x83E0`) | written by `0x15A60` |
| `0x4D6170` | graphics manager | `0x3C8A0` |
| `0x4D6730`, `0x4D6200` | render-state / camera objects | many render callers |
| `0x40B310` | sound manager. Sub-objects `0x40B318`, `0x40B7F4`, `0x40B844` | `0x135040`, `0x135240`, `0x135350` |
| `0x47A140` (and `0x47A138`) | AI tuning/state object | `0x16AFD0` (`mov eax, 0x47A140`) |
| `0x40F270` | physics/collision world | `0x125A50`–`0x12C000`, `0x181900`–`0x186030` |
| `0x44CB20` | player profiles (per-profile blocks `0x278` apart: `0x44CFC8`, `0x44D240`, `0x44D4B8`) | `0x21C20` |
| `0x557880`, `0x557A20`, `0x5509AC`, `0x5509C8`, `0x550DA0`, `0x550E70` | frontend managers and widgets | used across `0x64000`–`0xF0000` |
| `0x57BCFC`, `0x572980` | online / session managers | `0x6C000`–`0x104000`; online client callees `0x1B9480`–`0x1BD970` |
| `0x3F9CC0`… | resource/lock slots, 16-byte records | `0x15F10`, `0x18BB0` |

---

## 4. Game-mode classes (`0x022040`–`0x02C140`)

The constructor of the game object, `0x15790`, installs 16 vtables of **62–68 slots** into consecutive
sub-objects of `0x4A71A0`. The vtable addresses and their offsets inside the game object are:

| vtable | `+0x2D9A0` | `+0x2D9EC` | `+0x2DA38` | `+0x2DA88` | `+0x2DAFC` | `+0x2DB54` | `+0x2DBAC` | `+0x2DC04` |
|---|---|---|---|---|---|---|---|---|
| address | `0x3A9770` | `0x3A9048` | `0x3A9D50` | `0x3A99A8` | `0x3A9170` | `0x3A9C40` | `0x3A9650` | `0x3A93E8` |

| vtable | `+0x2DC5C` | `+0x2DCB4` | `+0x2DD00` | `+0x2DD74` | `+0x2DDD8` | `+0x2DE5C` | `+0x2DED0` | `+0x2DF44` |
|---|---|---|---|---|---|---|---|---|
| address | `0x3AA130` | `0x3A9FB8` | `0x3A9B18` | `0x3A9528` | `0x3AA240`* | `0x3A9EA0`* | `0x3A9280` | `0x3A98A0` |

\* **Correction (from `classes.md`):** `0x3AA240` and `0x3A9EA0` are ordinary 65-slot vtables, *not* "2-slot prefix" vtables. The original note came from an incomplete function list.
8 or 12 bytes earlier.

What is known:
- Most of their methods have 0 direct callers, so they are virtual.
- Shared default methods live in `0x15590`–`0x15740` and `0x22040`–`0x2C140`. Each class adds 0–22 unique
  overrides, for example `0x3A98A0` overrides `0x2B5C0`–`0x2C070`.
- The current mode is selected through a pointer at `0x4D4788`. Code all over the game compares a register
  with specific mode objects: `cmp reg, 0x4D4B40` and similar, for example `0x10DCD1`, `0x11C01F` and
  `0x193E7F`.
- `0x5F4A0` (event records) sets `0x4D4788` to `+0x2D9A0`, `+0x2D9EC`, `+0x2DA88` and `+0x2DAFC` while
  building record IDs `OffSgRcF`, `OffRRgeF` and `OffBrLpF`. That suggests:
  - Single Race, Road Rage and Burning Lap are among those first objects;
  - `F` is perhaps "fastest", and `On…` is online.
- 16 matches the number of Burnout 3 event types: Race, Grand Prix, Burning Lap, Face-Off, Eliminator,
  Preview Lap, Road Rage, Crash, Crash online/party, online Race and Road Rage, and so on.

To be confirmed: the exact mapping from object to mode. The next step is to follow which object is
selected per event type in the event-list data (`Data/PrgData.bin`?) or the frontend.

Related task classes (8 slots each) live in the same constructor: `0x3A9154`, `0x3A939C`, `0x3A9ACC`,
`0x3A9E5C`, `0x3A9E7C`, `0x3A962C`, `0x3A987C`, `0x3AA0F8`. Their methods are in `0x12760`–`0x2DAB0`;
they look like per-frame processes, such as the frontend loader and world time.

---

## 5. ValueDB, the tuning-parameter system

**Summary.** Game code declares tuning variables as ordinary globals (or struct members) with compiled-in
defaults.
- At start-up, or when an object is created, it **registers** each variable with a central registry under
  a (name, group, cfg-file) triple.
- The registry hashes the triple with a CRC32 variant and looks the hash up in a binary database loaded
  from the disc file **`Data/vdb.xml`**. Despite the extension, the file is binary.
- If a value is found, it is **copied into the variable**; otherwise the compiled default stays.
- A registration is dropped only when its cfg file is listed in the database *with a zero flag*. None is in
  retail.
- After that, game code reads the variables directly. Nothing is looked up at run time.

The names (`Crash Escape Radius`, `Aftertouch Takedown BP`, …) are only registration keys. In the retail
build they also feed a stubbed hook for a PC tweak tool, "GtComm" (§5.6).

### 5.1 Objects and layout

The ValueDB object is constructed inline in `0x15A60` at `0x4A71A0+0x83E0`. Its address is stored in
`0x4A1E94`. All registration code uses `R = [0x4A1E94] + 0x10`.

| Offset in R | Type | Field |
|---|---|---|
| `+0x00` | vtable* | `0x3A9FA4` |
| `+0x04` | int | next-free-slot cursor (ring search start) |
| `+0x08` | int | number of live entries |
| `+0x0C` | Entry* | entries (= `R+0xC20`) |
| `+0x10` | int | capacity, **1736** (`0x6C8`) |
| `+0xC14`…`+0xC1C` | | three fields cleared at init (`+0xC24`/`+0xC28` dword, `+0xC2C` byte of the outer object) |
| `+0xC20` | Entry[1736] | 32 bytes each, `0xD900` bytes (zeroed with `rep stosd 0x3640`) |
| `+0xE520` | int | number of values in the loaded database |
| `+0xE524` | ValueRec* | value table (= blob + `0x14`) |
| `+0xE528` | int | number of cfg files in the database |
| `+0xE52C` | FileRec* | file table (= blob + header `+0x10`) |
| `+0xE530` | byte[] | **raw image of `Data/vdb.xml`**, read in 2 KB sectors |

The vtable at `0x3A9FA4` has 4 slots:

| Slot | Address | Behaviour |
|---|---|---|
| `[0]` | `0x249B0` | `ret 4`, a no-op in retail. Called with the entry after a successful registration; this is the tool-notify hook. |
| `[1]` | `0x1AEFD0` | `Remove(entry)`: `entry.type = 0; count--` |
| `[2]` | `0x1AF040` | `Apply(entry)`: finds `entry.hash` in the value table and copies the value into `*entry.pVar` |
| `[3]` | `0x1AF180` | `IsFileEnabled(const char* cfgPath)`: CRC32 of the path, then binary search in the file table. Returns **true if the file is absent**, or its record's `present` field ≠ 0 if it is found. All 348 records in retail have `present = 1`, so the check never fails. |

**Entry (32 bytes):**

| Off | Type | Meaning |
|---|---|---|
| `+0x00` | void* | `pVar`: address of the variable that receives the value |
| `+0x04` | float | max (range) |
| `+0x08` | float | min (range) |
| `+0x0C` | const char* | name, for example `"Crash Escape Radius"` |
| `+0x10` | const char* | group, for example `"Score/Boost/Crash Escape"` |
| `+0x14` | const char* | cfg path, for example `"../Export/ValueDB/Score.cfg"` |
| `+0x18` | u32 | key hash (§5.3) |
| `+0x1C` | u8 | element count (0 or 1 = scalar, >1 = array; for example `4` for the Boost Bar arrays and the doppler point tables) |
| `+0x1D` | u8 | flags: bit 0 = "has range" (set when min or max ≠ 0). The rest comes from the 3rd argument of `Register`. |
| `+0x1E` | u8 | type: **0 = free**, **1 = int32**, **2 = float**, **3 = bool** (byte, value ≠ 0), 4 = unused (Apply ignores it), **5 = vector** (16 bytes, copied with `0x116A0`) |
| `+0x1F` | u8 | padding |

### 5.2 Functions

| VA | Signature (LTCG custom conventions) | Role |
|---|---|---|
| `0x1AEDB0` | `Entry* Register(edi=R, ebx=cfgPath; stack: name, group, flags)`, `ret 0xC` | builds the key, claims a slot, fills `+0x0C`…`+0x1D`, `count++`. The caller then sets `pVar`, type, count and range, and runs the Apply/IsFileEnabled/notify sequence. Often **inlined** (for example `0x10C5F0`, `0x137F50`, `0x13B480`, `0x1434E0`). The tell is a `call 0x1AEEB0` followed by a free-slot scan over `[edi+4]`/`[edi+0x10]`. |
| `0x1AEE20` | `RegisterFloat(edx=name, ecx=group, eax=flags; stack: R, float* pVar, cfgPath, float min, float max, u8 count)`, `ret 0x18` | float wrapper: type 2, sets the range, then `vt[2]` Apply, `vt[3]` IsFileEnabled; if true `vt[0]` (notify), otherwise type=0 and `count--` |
| `0x1AEEB0` | `u32 MakeKey(eax=name; stack: group, cfgPath)` | 512-byte buffer `name + group [+ "/"] + cfgPath`, then `0x1AF250` |
| `0x1AF250` | `u32 Crc(ecx=buf, edx=len)` | CRC32 variant, table `0x3F7700` |
| `0x1AED70` | `int FindFreeSlot(ecx=R)` | ring search from `R+4` |
| `0x1AEF80` | `Unregister(edi=R; stack: pVar)` | finds the live entry whose `pVar` matches and removes it. Called from the subsystem destructors `0x201A0`, `0x133EC0`, `0x192320`, `0x161990`, … |
| `0x1AEFE0` | `ValueRec* FindValue(eax=R; stack: hash)` | signed binary search over 8-byte records |
| `0x1AF0F0` | `ReapplyAll(esi=R)` | after a database (re)load: sets the table pointers from the blob header, then for every live entry runs Apply and IsFileEnabled, dropping the ones whose file is disabled |
| `0x1AF200` | `bool Load(eax=path, ebx=outer)` | opens the file through the file system (`0x1B33A0`), reads it into `R+0xE530` rounded up to `0x800`, then `ReapplyAll`. Called once from `0x15F10` with `"Data/vdb.xml"`. |

**Registration order at boot** (`0x15F10`):
1. load `vdb.xml` (`0x1652E`);
2. `0x16AFD0` AI (this = `0x47A140`);
3. `0x190430` Score;
4. `0x17A0F0` Boost Bar;
5. `0x1F7C0` Rumble;
6. `0x135350` sound.

Per-instance registrations run later, when their object is created:
- vehicle physics, `0x132D10`, per vehicle with `VehiclePhysics/%s.cfg`;
- vehicle audio, `0x135B40`/`0x136210`, with `VehicleAudioAI/%s.cfg`;
- camera, `0x160840`/`0x160B90`;
- track bloom, `0x19AE10`, with `TrackBloom/<track>.cfg`;
- crash/material, `0x10C5F0`, with the `VehicleMaterial/` cfg held in global `0x3EBDC8`.

Each has a matching unregister function.

### 5.3 Key hash

```c
key  = name + group;                        // concatenated with no separator
if (key[strlen(key)-1] != '/') key += "/";  // only if the group has no trailing '/'
key += cfgPath;
// CRC-32 table 0x3F7700 (poly 0xEDB88320), init 0xFFFFFFFF, no final XOR,
// and an ARITHMETIC shift: h = (int32)h >> 8 ^ T[(h ^ (signed char)c) & 0xFF]
```

The arithmetic shift (`sar`) means **`zlib.crc32` does not reproduce it**. Example:
`"Minimum Air Distance (Metres)" + "Score/Boost/Air" + "/" + "../Export/ValueDB/Score.cfg"` gives
`0x58C54868`, whose `vdb.xml` value is 5.0f.

Cfg paths are hashed exactly as written, case included: `../Export/…` and `../export/…` both occur.

### 5.4 `Data/vdb.xml` format (70,648 bytes on the disc)

| Off | Field | Value in retail |
|---|---|---|
| `+0x00` | version? | `2` |
| `+0x04` | number of values | `7525` (`0x1D65`) |
| `+0x08` | ? | `0x1C4` (452). Maybe a count of arrays or strings; unknown. |
| `+0x0C` | number of cfg files | `348` |
| `+0x10` | offset of the file table | `0x10918` |
| `+0x14` | value table: `{u32 valueOrOffset; u32 hash;}` × N, sorted by **signed** hash | |
| … | array and vector payloads, addressed as `blob + valueOrOffset` | |
| `+0x10918` | file table: `{u32 present; u32 crc(cfgPath);}` × 348, sorted by signed hash | `present` is 1 in every record |

For scalars (int, float, bool), the first word is the value itself. For arrays (`count > 1`) and vectors
(type 5), it is a byte offset from the start of the blob.

**Verification** (`build/agent_subsys/vdbcheck.py`):
- Of the 411 registrations whose cfg path is a literal, **404 hash to records in `vdb.xml`**.
- The 7 misses are all in `Sound/Movie.cfg` and `Sound/HUD.cfg` "Gain" entries. `Movie.cfg` is absent from
  the file table. Those variables stay registered (an absent file counts as enabled) but keep their
  compiled defaults.
- `../Export/ValueDB/VehiclePhysics/HEVYCAR1.cfg` and `../Export/ValueDB/Camera/Camera.cfg` are present in
  the file table, which confirms the per-vehicle and camera path patterns.
- 45 scalar entries have **shipping values that differ from the compiled defaults**. This is how the data
  was tuned late. For example:

| Variable | Code default | `vdb.xml` |
|---|---|---|
| `Score/Burnout Points/Takedown BP` | 1000 | 150 |
| `Score/Burnout Points/Aftertouch Takedown BP` | 250 | 1250 |
| `Score/Boost/Takedowns/Takedown Boost value` | 720.0 | 360.0 |
| `Score/Boost/Crash Escape/Crash Escape Radius` | 8.0 | 30.0 |
| `Score/Boost/Drift/Minimum Drift Speed (MPH)` | 30.0 | 90.0 |
| `Boost Bar/Minimum Boost Time (seconds)` | 1.0 | 0.5 |

The matching build must keep the *code* defaults in `.data`.

### 5.5 What is registered

These counts come from emulating every direct call to `0x1AEDB0` and `0x1AEE20` (541 sites). Inlined
registrations add more.

| Cfg file (literal or pattern) | Registered by | Count | Storage |
|---|---|---|---|
| `../Export/ValueDB/Score.cfg` | `0x190430` (82), `0x17A0F0` (5) | 87 | globals `0x3F72E4`… and `0x3F73A0`… (ints for BP, floats for boost) |
| `../Export/ValueDB/AI/defaults.cfg` | `0x16AFD0` | 73 | members of the AI object `0x47A140` |
| `../Export/ValueDB/Input/rumble.cfg` | `0x1F7C0` | 47 | globals `0x3C8414`… (group names in the pointer array `0x3C83E4`) |
| `../export/ValueDB/Sound/Surface.cfg` | `0x137F50` | 87 + inlined | globals |
| `../export/ValueDB/Sound/Payload.cfg` | `0x14A710` | 32 | |
| `../export/ValueDB/Sound/Skids.cfg` | `0x13B480` | 22 + inlined | |
| `../export/ValueDB/Sound/{HUD,Esm,LTrain,Misc,Traffic,Voice,Movie}.cfg` | `0x13FE10`, `0x148C10`, `0x146A70`, `0x136DA0`, `0x1434E0`, `0x135040`, `0x1476A`/`0x71000` | 14, 14, 14, 9, 8, 1, 3 | |
| `../Export/ValueDB/VehiclePhysics/%s.cfg` | `0x132D10` (64), `0x134AC0` (9), `0xC0080` (2, frontend car stats) | 75 | per-vehicle struct |
| `../Export/ValueDB/VehicleAudioAI/%s.cfg` | `0x135B40`, `0x136210` | 12 | per-vehicle |
| `../Export/ValueDB/Camera/Camera.cfg` | `0x160840`, `0x160B90` | 40 (mostly type 5 vectors: Spring Coeff, Damping, Force per `InGame/Effect/*/Position|Angular/`) | camera object |
| `../export/ValueDB/TrackBloom/<track>.cfg` | `0x19AE10` | 2 (Threshold, Intensity, range 0–1) | |
| `VehicleMaterial/…` (crash `Air Ram *`, `CAD Properties`) | `0x10C5F0` (inlined) | 7+ | |

`build/agent_subsys/vdb_entries.csv` lists every extracted registration with these columns:
- `func`, `site`, `cfg`, `group`, `name`;
- `type`, `var`, `default`, `count`, `min`, `max`.

**Readers.** Variables are read directly; `build/agent_subsys/vdbreaders.pkl` maps 68 reader functions to
the groups they read. The useful mappings:
- the `Score/*` globals are read by about 30 handlers in `0x192320`–`0x19A050`;
- the `Boost Bar` globals are read by the game-mode classes (`0x24A40`…`0x29DF0`), HUD/boost (`0x17A320`…)
  and audio (`0x137600`, `0x13B270`);
- the `Rumble/Collision/*` globals are read by the collision handlers `0x183EF0`, `0x184590` and `0x185360`;
- the `Rumble/Car/*` globals are read by the player car (`0x117870`).

These readers are the best anchors for naming gameplay code: the name of a variable says what the reading
function does.

### 5.6 GtComm (tweak-tool link) vestige

`Register` formats `"GtCommVa%04d"` (`0x3B12C0`) with the slot index into a 16-byte local that is then
thrown away. `vt[0]` (`0x249B0`) is an empty stub.

This is probably what remains of Criterion's PC-side tweaker protocol: `Gt` as in the "GtID" names, `Comm`
for communications. A debug build would publish each variable to the tool. The unreferenced debug-menu
strings at `0x3A8300` (`Variable Absolute`, `Variable Relative`, `Constant`, the category list `0 -
General`…`7 - Misc`) belong to the same family.

### 5.7 Related: CgsID / base-40 identifiers

The game names assets with 64-bit IDs that hold up to 12 characters in base 40.

| Value | Character |
|---|---|
| 0 | space |
| 1 | `-` |
| 2 | `/` |
| 3–12 | `0`–`9` |
| 13–38 | `A`–`Z` |
| 39 | `_` |

The encoding uses `__aullrem`/`__aulldiv` by 40.
- `0x1AEAA0`: string → ID, case-insensitive (`'a'-0x54`, `'A'-0x34`, `'0'-0x2D`, `'_'` → 39). It has 24
  callers, for example the sound names `AS_m1_v2` at `0x14C4E0` and the record IDs at `0x5F4A0`.
- `0x1AECC0`: ID → 12-character string; `0x1AED30` trims it. It has 52 callers.

The IDs appear in `pveh/vlist.bin` (`COMPCAR1`…), `HEVYCARn`, and so on. This is the same scheme as
Criterion's later "CgsID" or GtID.

---

## 6. Library code next to the game (leads for `game-architecture.md`)

- **EA online/lobby library**, in the "mixed" non-LTCG region `0x210000`–`0x221000`. It uses protocol tags
  at `0x36F7EC`–`0x3704D0` (`USER`, `VOCBAN`, `OPPART%d`, `LCOUNT`, `SEED`, `PRES`, `PROD`, `CHAT`, `AWAY`)
  and NAT/UPnP templates at `0x3A6A6E`. The game-side client at `0x1B5E70`–`0x1BF760` uses the matching
  `NAME=`/`IDENT`/`SYSFLAGS` vocabulary. It looks like EA's DirtySock-family library, linked as a
  prebuilt library, and should be treated like the XDK libraries.
- **Audio library inside the RenderWare range.**
  - The game audio code (`0x134F80`–`0x156400`, `0x1C9600`–`0x1CE1F0`) calls mostly into `0x1F5000`–`0x1FC000`
    and `0x20A000`–`0x20D000`. Rendering code calls `0x1D7000`–`0x1E0000` instead.
  - `0x20A3F0` loads `d:\data\dsstdfx.bin`, the DSP effects image (`sound/DSP/dsstdfx.bin` on the disc).
  - So `0x1F5000`–`0x20D000` probably holds **RenderWare Audio** (`.awd` = Audio Wave Dictionary, `.rws` =
    RenderWare Stream) and/or EA audio, not RW graphics plugins. To be checked against the "RW plugins?"
    row of the `game-architecture.md` memory map.

---

## 7. Disc assets → loaders

`python tools/xdvdfs.py list` shows 772 entries.

| Disc path / type | Count | What it is | Loader / user |
|---|---|---|---|
| `/default.xbe`, `/update.xbe`, `/dashupdate.xbe` | 3 | game, title update, dashboard update | `XLaunchNewImageA` from frontend `0x70CB0`, `0xB4590`, `0xB50C0` |
| `Data/vdb.xml` | 1 | ValueDB binary (§5.4) | `0x1AF200` via `0x15F10` |
| `Data/PrgData.bin` | 1 | progression/event data (18 KB) | `0x15F10` → `0x11240` |
| `Data/Global.txd`, `Data/Frontend.txd` | 2 | RW texture dictionaries | `0x15F10`; `0x14860` |
| `Data/stagehed.bin` | 1 | frontend stage header | `0x14860` |
| `Data/Head??.bin`, `Data/Global??.bin` (US on this disc) | 2 | localised text | `0x173B0`, `0x776D0` (En/Fr/Ge/Sp/It/Du/Sw/… names) |
| `Data/LoadScrn.bin` | 1 | loading screens | `0x62BD0`, `0x62EE0` |
| `Data/Intro.kfs`, `Data/After.kfs` (`Replay.kfs` is a save-side name) | 2 | camera keyframe scripts | `0x161DE0`; replay classes `0x15F5E0`/`0x160080` |
| `Data/EALogin.ico` | 1 | EA login icon | `0x15F10` |
| `Graphics/0..16.bum` | 17 | water bump-map frames | `0x40820` (`Graphics/%d.bum`, `WaterFresnel`) |
| `Tracks/<AS,EU,US>/<C?,M?,P?>_V<1,2>/Gamedata.bgd` | 36 | track game data | `0x2D5B0`, `0x2DB60`, `0x5F0A0`–`0x5FD30` |
| `…/static.dat` | 36 | static world geometry | `0x19AE10` (with TrackBloom cfg) |
| `…/streamed.dat` | 36 | streamed world sectors | `0x19D870` |
| `…/enviro.dat` | 36 | environment / sky | `0x1888F0` |
| `…/SOUND.AWD` | ~20 | per-track sound bank | `0x13EA20` (`%ssound.awd`, `tracks\`) |
| `…/CRASH1..3.RWS`, `Tracks/crash1..20.rws` | ~60 | crash audio streams | `0x150E80`, `0x14B600` (`tracks\crash%d.rws`) |
| `…/MUSIC.RWS` (124-byte stub), `…/E_DJRACE.xwb`, `Tracks/E_DJ*.xwb`, `Tracks/_EATrax0/1.xwb` | | DJ voice and EA Trax music wave banks | `0x153390`–`0x1554A0` (`%s%s%s%s`, `.xwb`, `djmrr`/`djmfo`/…); soundtrack API `0x155720`, `0x1B3B40` |
| `Tracks/*.xmv` (track previews), `Tracks/_FEMain.xmv`, `Tracks/Static.xmv`, `ovid/*.xmv` (crash heads, signature takedowns, end screens) | 109 | XMV movies | path table `0x383600` → `0x151D0`; decoder `0x1C92C0` |
| `Tracks/_femain.rws` | 1 | frontend music stream | table `0x3C837C` → `0x14FB0` |
| `ovid/movie.xwb` | 1 | movie audio bank | `0x14FB0`, `0x71000` |
| `pveh/vlist.bin`, `Tracks/tlist.bin` | 2 | vehicle and track lists (base-40 IDs) | `0x15F10`; `0x157300`, `0x1574F0` |
| `pveh/<CLASS>/CarN.bgv` | 67 | player-vehicle graphics | `0x18D0E0` |
| `pveh/<CLASS>/CarN.hwd`, `.lwd` | 67 + 67 | high- and low-detail engine wave dictionaries | `0x148EE0` (`%swd`) |
| `pveh/<HEVY,TSPC>/CarN.btv` | 40 | traffic-vehicle graphics | `0x1A4260` |
| `sound/{Fe,Generic,Single,crash,crashmod,elim,roadrage}.awd` | 7 | sound banks | `0x140110` (fe), `0x135240`/`0x142550` (generic), `0x13F9C0` (per-mode banks single/roadrage/crash/elim) |
| `sound/Ident0..9.awd` | 10 | ident jingles | `0x1543B0` (`%s%s%d.awd`, `ident`) |
| `sound/g_crsh{04,14,24,34,44}.awd` | 5 | crash banks | `0x14B600` (`g_crsh04`) |
| `sound/DSP/B3XboxFx.bin`, `dsstdfx.bin` | 2 | DSP effect images | `0x14A4E0`; `0x20A3F0` |

Vehicle classes, from the `0x157300` table and the directories: `TSPC`, `TRAF`, `HEVY`, `HSPC`, `SUPR`,
`SPRT`, `CUPE`, `MSCL`, `COMP`. The extensions are probably named like this:
- `.bgv`: "Burnout graphics, vehicle";
- `.btv`: "Burnout traffic vehicle";
- `.bgd`: "Burnout game data";
- `.hwd`/`.lwd`: high/low wave dictionary.

---

## 8. Open questions and next steps

1. **Mode identities:** map the 16 mode objects (§4) to event types, using the `cmp reg, 0x4D4Bxx` sites and
   the frontend event list.
2. **Frontend:** about 90 screen classes are installed by `0x63B80` (two-slot vtables
   `0x3ABDE4`–`0x3AC0F8`). Slot 1 is each screen's main method. Naming them from the text IDs they use (in
   `Global??.bin`) would cut the frontend into per-screen files.
3. **Low-confidence ranges:**
   - `0x125A50`–`0x132D10` (physics world);
   - `0x162D70`–`0x168170` (race management);
   - `0x1A4710`–`0x1A98C0` (traffic population);
   - `0x1AABD0`–`0x1AE200` (debug overlays);
   - `0x1AF280`–`0x1B2230`.

   For each, check the globals they use and their callers.
4. **Audio library region `0x1F5000`–`0x20D000`:** see whether it is RenderWare Audio or EA audio, and
   whether it is LTCG (16-byte aligned) or prebuilt.
5. **ValueDB symbols:** add the §5.2 functions and the §3 global objects to `config/symbols.csv`. This
   document doesn't do it, because it was a read-only research task.
