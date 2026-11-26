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

## 2. Code-pointer traps: 237 distinct XBE code addresses (game 12 / RenderWare 153 / other 72)

The XBE's own data still points at these: vtables, RenderWare plugin and callback tables, CRT tables. There is no
port function behind them, so tools/portcode.py points each slot at a thunk that traps when called. They are mostly
RenderWare plugin callbacks (stream read/write, copy, destroy for plugins the game never uses), CRT helpers and XDK
pieces. Only one, 0x1D189F, sits in the game's address range. None fired in the soak test. They matter for
completeness and for any non-x86 build, where nothing may point at XBE code.

## 3. XBE x86 code run as is: 139 leaf functions, 3,728 bytes (all CRT / RenderWare)

Start-up (port/platform/xbedata.cpp CopyLeaves, kind 6 from tools/portcode.py copyable_leaf) copies small
self-contained leaf functions out of the user's default.xbe into executable memory and points the data slots at
the copies. They are mostly ICF-folded one-liners shared by many tables (0x1E8760 `mov eax,1; ret`) and small
RenderWare helpers (the largest are 85-92 bytes at 0x1F7310-0x1F8130). On x86 Windows they work; on any other CPU
(ARM Mac, wasm, browser) they cannot run. Each needs a C version, given to tools/portcode.py as a port function
(kind 2) so the slot points at compiled code.

## 4. Inline assembly in src/ and include/: 48 files, 195 `__asm` lines

The heaviest are include/core/maths.h (36: the x87 `fcos` / `fsin` / `fsqrt` helpers such as Cos, and clamps),
src/physics/physics_002.cpp (31), src/vehicle/vehicle_004.cpp (29), src/cg1/math/math_001.cpp (9),
src/physics/corona.cpp (7), include/core/conv.h (6), include/core/matrix.h (5), src/render/render_007.cpp (5),
include/audio/dspfilter.h (4), include/core/vec4.h (4), src/race/race_001.cpp (4) and
src/vehicle/playercarrumble.cpp (4). These are the matching forms: hand asm where VC 7.1 would not otherwise emit the
original's instructions. They are fine on 32-bit x86, and blockers elsewhere. The car-damage bug (a local named `cl`
read as the CL register) lived in one of them. src/ must keep them (matching), so the port needs C equivalents:
port-side header overrides for the shared helpers, and partial overrides (PORT_ORIGINAL_TU) for function bodies.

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
- childgroup_alias.cpp, series_alias.cpp, fe2d_alias.cpp, widgetgaps.cpp: second names for bodies src/ defines
  under another name.
- racegaps.cpp (4): MVP-only race helpers.

## 7. Rewritten platform layers

- **D3D8 / NV2A:** port/xd3d on Vulkan (port/gfx), with a shader translator for vertex programs and register
  combiners.
- **RenderWare:** the driver, audio and core are partly rewritten in port/rw; the rest of RenderWare is the
  decompiled or XBE code above.
- **DirectSound and the GP DSP effects:** port/audio's mixer and GP-effect model.
- **XMV movies and WMA music:** FFmpeg (b3xmv.dll, b3wma.dll).
- **Online:** an offline lobby that never connects (port/online/offline.cpp).

Not supported, each printing a message if ever hit, none seen: byte-swapped wave dictionaries, some RW stream
formats and open modes (port/rw/audio).

## 8. Open behaviour questions

- The World Tour lake respawn loop on US\C3_V1 (agents 29 and 31): the respawn code matches the XBE, but the
  original has not been driven into the same state.
- Never reached in a test: a full Grand Prix, a Burning Lap result, the Eliminator end screen.
- 60 Hz crash cameras run some per-Swap code twice as often: particle pools, a few random generators
  (g_rand4A1BE0, g_random40FBB8, g_random47A078, g_feRandom). Positions and scores match; later gameplay use of
  those generators has not been traced (agent 36).

## Testing: what we have, and ideas from takedawn's testing.md

What we already have:
- Scripted input by frame (B3_INPUT) or by race step (`r<step>:`).
- Deterministic runs (B3_DVDSYNC, B3_AUDIO_NULLSYNC, B3_FIXEDTIME, the virtual clock), with state hashes compared
  off vs on (B3_STATELOG, cmpstate.py).
- Screenshots (B3_SCREENSHOT, B3_SHOTEVERY, B3_SHOTOUTPUT) and contact sheets.
- Side-by-side comparison with the **original in xemu**, which takedawn lists as a TODO. That is our biggest
  advantage.
- The soak runner (build/agent_port29) and the static checkers.

What is missing is mostly **packaging**: every agent builds its own runner and scripts under build/agent_portNN/,
so nothing re-runs automatically. Ideas worth adopting from takedawn:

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
