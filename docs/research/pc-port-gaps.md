# deburn3: what the port does not implement yet, and how to test it better

State on 2026-11-26 (HEAD after agent 37). Regenerate the numbers with `python tools/portgaps.py` (`--list` for every
entry) after a `python tools/portbuild.py --jobs 10 --data`. Future platform work is in pc-port-future.md;
engineering detail is in pc-port.md.

## 1. Link traps: 136, none reached offline

These are functions the code references that nothing defines. portbuild generates a stub for each (porttraps.cpp)
that stops the game with "TRAP: ... is not ported yet".

| Group | Count | Why offline play never reaches it |
|---|---|---|
| Buddy* | 50 | the buddy client exists only after a sign-in |
| Screen `Slot*` members | 40 | only the port's own compiled vtables name them; live screens carry the XBE vtables |
| RankQuery / rankings | 11 | signed-in online screens |
| Lobby / net / online | 10 | online and system-link sessions |
| Voip* | 8 | guarded by m_voip, which only VoipStartup sets |
| ProtoHttp* | 6 | online screens |
| Crt_* | 6 | CRT helpers called only from online code |
| Other | 5 | C_vt_003ABFA4::Activate (online screen), SocketInTextGetAddr, TagFieldGetDate, XlUserDefaultConfig, KeWaitForSingleObject |

Classification and evidence: agent 31 in pc-port.md (build/agent_port31/traps.tsv). The 15 h soak test (agent 29)
hit none.

## 2. Code-pointer traps: 234 distinct XBE code addresses (game 12 / RenderWare 151 / other 71), none reachable

The XBE's own data still points at these: vtables, RenderWare plugin and callback tables, CRT tables. There is no
port function behind them, so tools/portcode.py points each slot at a thunk that traps when called. None fired in
the soak test. Agent 39 classified them by the table each slot sits in (build/agent_port39/trapclass.py; pc-port.md
"XBE leaves in C"):

| Table | Targets | Why the port never calls them |
|---|---|---|
| RenderWare Audio (.data 0x3C1078..0x3C3F74: the OS / driver function tables, stream-graph node types, class property tables) | 136 (none since rwp3) | bound to src/renderware/audio's own functions now |
| SEH scope tables ({-1, filter, handler} in .rdata) of the CRT, XAPI and XDK | 37 | only the XBE's own exception dispatch reads them; the port runs no XBE code and uses MSVC's CRT |
| XHV voice mode vtables (0x374DE8.., 0x374E60..) | 24 | voice chat needs a sign-in |
| RenderWare core (.data 0x3C0AD4..0x3C0FE8: plugin / engine tables) | 0 | bound to the original's functions since 2026-12-29 (src/renderware/) |
| CRT data hooks and init / term tables (0x3BFDB4.., 0x3C6118.., 0x36C270..) | 18 | MSVC's CRT replaces the XBE's |
| XVoice codec (0x3C5F0C..) | 3 | voice chat |
| XOnline (0x373FF8) | 1 | online |

The one "game" address, 0x1D189F, is XAPI's: the __except handler of XOpenSoundtrackSong's scope table (0x36BD40).
No C versions were needed. Three former targets (0x200000, 0x200020, 0x219A00) were never pointers: see 3.

## 3. XBE x86 code run as is: none (was 139 leaf functions, 3,728 bytes; agent 39)

Every leaf tools/portcode.py's copyable_leaf finds now has a C version in port/xbeleaves (134 functions: RenderWare
Audio's property accessors, ICF-folded constant returns, two RenderWare OS timer hooks, the voice codec's two SSE
helpers, XHV / XOnline interface stubs), bound with `// PORT 0x<va> Name` (kind 2). Start-up copies no XBE code:
a leaf without a C version is kind 6 and start-up refuses to run, naming it. The other 5 of the 139 (0x200010,
0x21B100, 0x290040, 0x2A002A, 0x2C8000) were not code pointers at all: their "slots" are numbers in ctype tables,
halfword tables, numeric records, DSP code and vertex microcode, which start-up used to overwrite with code
addresses; config/portcode_notptr.csv now lists those 67 sites and start-up leaves them alone. B3_LEAFCHECK=1 runs
each C version against a copy of the XBE's bytes on generated inputs (134 of 134 pass, 2000 runs each);
B3_LEAFCOPY=1 runs the game on the copies for A/B comparisons.

## 4. Inline assembly in src/ and include/: a no-asm build exists (agent 40); the default x86 build keeps the asm

src/ and include/ keep their asm (the matching forms: 152 live `__asm` lines in 32 files; portgaps' 195 / 48 also
counts comments). `python tools/portbuild.py --noasm --link` (after a default `--data` build) builds the port with
every site replaced by C: tools/portnoasm.py turns the 72 `#if defined(_M_IX86)` guards off (the matching project's
own C `#else` bodies) and applies a table of exact-text substitutions where those bodies were not exactly the asm's
result (x87 extended precision, fist's integer indefinite, denormals under the game's SSE DAZ / FTZ that the x87
ignores, maxss / minps operand order for NaN and -0.0, movmskps' sign bit, `__forceinline` so float results never
come back through ST0), plus traffic/trafficwreck's one unguarded block. Proofs: 0 project `__asm` tokens in the preprocessed
no-asm build (MSVC /E, every src/ TU and port/ source); 0 inline-asm errors from clang-cl for 32-bit ARM, aarch64 and
wasm32 over every src/ TU; a differential test of all 69 helpers / regions from the real source text, bit-identical
over 2M inputs each (also in the game's FP environment) except fptan of |x| >= 2^63 and NaN payloads; race, Crash
mode and the race script run with the same state hashes and car positions as the default exe (the remaining
differences are layout-dependent and appear between two default builds too). Detail, the site list and the non-x86
inventory (SSE intrinsics in 434 TUs, windows.h through xtl.h in 369, 32-bit layout checks): pc-port.md
"No-asm build". Left: agent 39's port/xbeleaves/leafcheck.cpp (B3_LEAFCHECK's trampoline into XBE x86 copies) is
x86-only test code; a non-x86 build leaves it out.

## 5. Decompiled but not byte-identical: about 690 of 4,253 functions

3,563 functions match exactly; the rest are readable C that compiles to different code. The port runs all of them.
Most behave correctly, but this is where the behaviour bugs found so far lived:
- swapped arguments (FeListUpdate, SetupPanelEx, FeSetPulseRect, DrawFadeQuads);
- wrong draw layers (C_vt_003AB520);
- the inline-asm `cl` clash (SpawnDebrisPiece);
- wrong case labels (switchcheck);
- a zero end scale (the junction preview).

The checking tools exist (tools/argroles.py, switchcheck.py, fieldcheck.py, constset.py, datacheck.py,
warnscan.py, deadscan.py); visual comparison against xemu catches the rest.

## 6. Port stand-ins (port/gamegaps): about 107 definitions, not behaviour gaps

- nullslots.cpp (70) and widgetnops.cpp (13): members that are empty in the original too, sharing one ICF-folded
  `ret` / `ret 4`.
- childgroup_alias.cpp, fe2d_alias.cpp, widgetgaps.cpp: second names for bodies src/ defines
  under another name.
- racegaps.cpp (4): MVP-only race helpers.

## 7. Rewritten platform layers

- **D3D8 / NV2A:** port/xd3d on Vulkan (port/gfx), with a shader translator for vertex programs and register
  combiners.
- **RenderWare:** the decompiled original (src/renderware/, single functions replaced in port/src/renderware/); its audio half runs over a DirectSound buffer layer of ours (port/audio/dsbuffer.cpp).
- **DirectSound and the GP DSP effects:** port/audio's mixer and GP-effect model.
- **XMV movies and WMA music:** FFmpeg (b3xmv.dll, b3wma.dll).
- **Online:** an offline lobby that never connects (port/online/offline.cpp).

Not supported, each printing a message if ever hit, none seen: DirectSound buffers that are 3D, submixes or ADPCM
(port/audio/dsbuffer.cpp).

## 8. Open behaviour questions

- ~~The World Tour lake respawn loop on US\C3_V1 (agents 29 and 31)~~ **Settled (agent 44): the original loops
  too.** One teleport behind the world-streaming ring puts both the port and the original in xemu into the same
  endless fall-and-respawn loop on seg 5 nodes 0x312-0x322. The cause is the game's forward-only streaming ring,
  not the port. See pc-port.md "Silver Lake soft-lock against the original (agent 44, 2026-11-26)".
- ~~Never reached in a test: a full Grand Prix, the Eliminator end screen, a Burning Lap result.~~ **Scenes since
  agent 46 (2026-11-27)**: `grand_prix` (three races, STANDINGS, FINAL STANDINGS, autosave, points), `eliminator`
  (ELIMINATED, ELIMINATOR RESULTS), `burning_lap` (gold card, results), from an unlocked profile with forced results,
  compared with the original in xemu (port-testing.md "Unlocks and forced results"). ~~Still never reached: a
  Face-Off result in a scripted scene~~ **`face_off` since agent 49** (LAKESIDE GETAWAY FACE-OFF 1, YOU WON, FACE OFF
  RESULTS; CLOSE against the original).
- ~~60 Hz crash cameras run some per-Swap code twice as often: particle pools, a few random generators
  (g_soundRandom, g_random40FBB8, g_random47A078, g_feRandom). Positions and scores match; later gameplay use of
  those generators has not been traced (agent 36).~~ **Fixed (agent 48, 2026-11-27)**: the game keeps its 30 Hz mode
  and the port presents an interpolated frame between its Swaps; all 15 global generators logged, the state log and the
  data range match the option off (pc-port.md "60 Hz crash cameras: per-Swap code"). g_feRandom fed the front end's
  random event cars / tracks / hints, so with the old option those differed after any crash camera.

## Testing: what we have, and ideas from takedawn's testing.md

What we already have:
- Scripted input by frame (B3_INPUT) or by race step (`r<step>:`).
- Deterministic runs (B3_DVDSYNC, B3_AUDIO_NULLSYNC, B3_FIXEDTIME, the virtual clock), with state hashes compared
  off vs on (B3_STATELOG, cmpstate.py).
- Screenshots (B3_SCREENSHOT, B3_SHOTEVERY, B3_SHOTOUTPUT) and contact sheets.
- Side-by-side comparison with the **original in xemu**, which takedawn lists as a TODO. That is our biggest
  advantage.
- The soak runner (build/agent_port29) and the static checkers.

**Done (agent 41, 2026-11-26): `tools/porttest.py`, docs/research/port-testing.md.** Items 1, 2, 3 and 5 below and
most of 4 are in it: event-anchored scene scripts in the port (`$B3_TESTSCRIPT`, port/platform/testscript.cpp: waits
on the current screen, the task, the race clock, the HUD flag, files, memory; press-until-accepted; menu cursors;
named shot windows; `$B3_EVENTS` logs), eight scenes (boot, Driver Details pages, Single Event race with pause and
the PC SETTINGS pages, front-end PC SETTINGS, Crash to CRASH RESULTS, Road Rage, split screen, World Tour from a
save), a port baseline and xemu references (build/porttest/refs/, outside git) with EXACT / CLOSE / FAIL / KNOWN /
SKIP verdicts, masks and neighbouring-frame windows, a determinism mode, options on vs off (state hashes), movies
against FFmpeg, `$B3_FRAMETIME` statistics, and headless unit tests (settings round trip, b3port.ini migration, key
map, mixer category routing). The full suite runs in about 45 s. Still open: save safety (4), the release smoke
test (6), the bug-report bundle (7), the change-report rule (8); xemu references for split screen and a progressed
World Tour.

**Agent 46 / 49 (2026-11-27):** an unlocked profile made by the game's own save code on both sides and forced
results (agent 46: grand_prix, eliminator, burning_lap); agent 49: xemu references for **split screen** (a second
controller made inside the original by memory writes: CInput's port 1 marked inserted with a stand-in handle that
XInputGetState / XInputSetState refuse, buttons written into its XINPUT_STATE), **World Tour** (now from the unlocked
profile with a forced RACE win: LOAD PROFILE, CRASH NAV, finish card, RACE RESULTS) and a new **face_off** scene (the
USA map's location cursor is dword 0x55021C); and part of item 4, **`porttest.py saves`**: save, quit, reload (the
profile record and progress hash as saved, the file untouched by the load), and a flipped byte / a truncated slot
file listed as 'Unusable Burnout 3 Profile' without a crash. 12 scenes, 93 EXACT / 39 CLOSE / 29 KNOWN, 0 FAIL
(port-testing.md "Split screen, World Tour, Face-Off and save safety"). Still open: killing the process during a save
(atomic writes), 6, 7, 8.

The original list (the packaging was missing: every agent built its own runner under build/agent_portNN/). Ideas
worth adopting from takedawn:

1. **A golden-screenshot suite** (a tools/portgolden.py):
   - named scenes (title, main menu, garage, race start, race HUD, pause, Crash results, split screen, each PC
     SETTINGS page) captured at anchors;
   - per-shot verdicts EXACT / CLOSE / FAIL against stored references, using the mean absolute difference, the
     share of pixels over a tolerance, and the worst 64x64 tile;
   - a small window of neighbouring frames, best match wins;
   - masks for clock-driven areas (the EA Trax box, movie backgrounds);
   - a `determinism` mode that runs twice;
   - an `--against xemu` column using our existing xemu captures.

   References stay outside git (no game data).
2. **Log-anchored scene drivers instead of fixed frame numbers.** Waits on the game's own events (a file opened,
   a screen activated, a press accepted) with press-until-accepted retries, so scripts survive timing changes. Our
   frame-numbered scripts broke whenever movie lengths or load times changed.
3. **Movie checks against FFmpeg's own decode** of the same XMV (best frame in a window): this would have caught
   the jumping-menu-movie bug automatically.
4. **Unit tests for port pieces with no disc:** settings/ini round trip and migration, the key map, mixer category
   routing (the per-dial split), the XMV/WMA decoders on synthetic input, and save safety (kill the process at each
   step of a save and check the save stays whole, with atomic writes as the fix).
5. **Frame-time statistics:** a frame-time CSV (B3_FRAMETIME=<file>) and a reader printing p50/p95/p99, the share
   over 20 ms and simulation steps per second, required before/after for pacing changes. This would have
   separated tonight's "slow while the display sleeps" from a regression at once.
6. **A release smoke test:** start, reach the menu, start a race, quit, with the save and settings folders
   byte-checked; later the same over Proton on Linux.
7. **A `--bug-report` bundle:** logs, settings, system summary and the crash report, with user paths removed.
8. **A rule for change reports**, like their CONTRIBUTING: say which modes, settings and backend were checked, and
   what was not.

Suggested order: 1 and 2 together (one tool, scenes plus goldens), then 5, then 4.
