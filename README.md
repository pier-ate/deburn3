# deburn3

**A native PC port of Burnout 3: Takedown, built from a byte-matching decompilation of the original Xbox game.**

deburn3 is not an emulator, a static recompilation or a remake. The game's own code has been decompiled function by
function into C++ that compiles back to the exact bytes of the retail Xbox executable, and that same source is built
for Windows with a new platform layer under `port/`: Vulkan rendering, SDL3 input and windowing, and a PC audio mixer.
The game plays the way it did on the Xbox, with PC options on top.

> **You need your own copy of the game.** This repository contains no game data, no Xbox SDK files and no
> copyrighted assets. deburn3 reads everything from your disc image of the USA retail release of
> *Burnout 3: Takedown* for the original Xbox.

## Features

All the PC options sit in a new **PC SETTINGS** screen, under Driver Details > Settings, and also in the race's pause
menu. They are drawn with the game's own menu widgets and apply live.

- **Any resolution**, windowed or borderless fullscreen (F11).
- **True 16:9 widescreen, plus ultrawide** (Hor+, any aspect up to 4:1). The HUD stays 4:3, or moves to the screen
  edges, or stretches as the original did.
- **High refresh rate:** races and menus are presented at your monitor's rate (or 120 / 144 / 165 / 240 Hz). Frames
  are interpolated between the game's 59.94 Hz simulation steps, so the gameplay itself is unchanged.
- **60 Hz crash cameras:** crashes, takedowns and replays, which the original drew at 30 Hz, can be shown at 60 Hz.
- **Graphics:** FXAA or 4x / 9x supersampling, 16x anisotropic filtering, sharpening, adjustable bloom and motion blur.
  You can also push out the distances at which cars and scenery switch to lower-detail models.
- **Audio:** master, effects, music and announcer volumes.
- **Controls:** gamepads, plus fully remappable keyboard controls. Rumble on or off.
- **Metric units** in every language. Skippable intro movies. An optional FPS / frame-time overlay.
- **Shader cache** with start-up prewarming, so there are no shader-compile stutters after the first visit to a scene.

Every option starts at the original game's look and behaviour, except anisotropic filtering.

[port/README.md](port/README.md) lists every feature with its settings key, the original-game bugs the port fixes,
and the original game's quirks it keeps on purpose. One of those quirks is the Silver Lake "Fly Boy" loop.

## Status

- **The offline game is playable on Windows:** World Tour, single events, split-screen multiplayer, movies, the EA
  Trax soundtrack and the crash replays. A test suite (`tools/porttest.py`) compares the port against the original
  game running in [xemu](https://xemu.app), scene by scene: screenshots and game state.
- **Online play is offline for now.** The Xbox Live and EA online services are gone. The game's online menus report
  "no network", as the original does today. Bringing online races back through a replacement lobby server is planned
  ([docs/research/pc-port-online.md](docs/research/pc-port-online.md)). That work starts with matching EA's online
  library byte for byte, which is under way in `src/eaonline/`.
- **The decompilation is not complete.** About 3,570 of the game's 4,254 functions match byte for byte; the progress
  log is [PROGRESS.md](PROGRESS.md). Code that is not decompiled yet still runs: the port takes those functions'
  original machine code and data from your `default.xbe` at start-up. The same applies to the RenderWare engine code,
  which is outside the project's matching scope.

## Requirements

- Windows 10 or 11, 64-bit. deburn3 is a 32-bit (x86) program, like the game it comes from.
- A GPU with Vulkan 1.3 support (or Vulkan 1.2 with the dynamic-rendering extension).
- To build: Visual Studio 2022 with the "Desktop development with C++" workload, including the x86 tools; and
  Python 3.12.
- The game: a disc image (`.iso`) of the USA retail Xbox release, title ID `4541005B`.
  `default.xbe` SHA-1: `2b25b18c759f72386917b711291cf2fb79da5d5c`.

## Building

```powershell
git clone https://github.com/pier-ate/deburn3.git
cd deburn3
python tools/portbuild.py --link --data
```

This builds `build/port/deburn3.exe`. The first build downloads and builds the pinned third-party libraries listed in
`tools/portdeps.lock`, each checked against its SHA-256: Vulkan headers, volk, SDL3, the DirectX shader compiler and
FFmpeg. FFmpeg's WMA and WMV2 decoders go into their own DLLs, `b3wma.dll` and `b3xmv.dll`, under the LGPL.

The source in `src/` is compiled exactly as it is for the Xbox: there are no port `#ifdef`s in it. Everything
PC-specific lives in `port/`, including the few whole-file replacements in `port/src/`.

## Setting up the game files

Put your disc image in the repository root, or point `B3_ISO` at it, then extract the game partition into the run
folder:

```powershell
python tools/xdvdfs.py extract-all build/port/run/disc
```

This writes about 2.4 GB. The executable needs the disc's `default.xbe` as well; `B3_XBE` points at it (see below).

## Running

```powershell
cd build/port/run
$env:B3_XBE = "disc\default.xbe"
..\deburn3.exe
```

- The run folder holds the extracted disc (`disc/`) and the save data (`hdd/`, created on first run), plus
  `deburn3.ini`, where the PC settings are saved.
- Any setting can be overridden for one run with its `B3_*` environment variable, listed in port/README.md.
- To skip setting `B3_XBE`, copy `default.xbe` into the run folder.

## Repository layout

| Path | What it is |
|---|---|
| `src/`, `include/` | The decompiled game. Each function is annotated `// FUNCTION: 0x<address>` with its address in the original executable. |
| `src/eaonline/` | EA's online library (lobby, friends, leaderboards), being matched in its own build mode. |
| `port/` | The PC platform layer: rendering, audio, input, file system, settings and the PC menus. |
| `harness/` | Per-function matching harnesses: drivers and stand-ins that reproduce each function's calling context. |
| `tools/` | The matching pipeline (harness, progress, final link, permuter, analysis tools) and the port build and tests. |
| `config/` | Symbol names and addresses (`symbols.csv`), source-file boundaries, link settings. |
| `docs/` | The plan, the matching workflow and the research notes. `docs/README.md` indexes them. |

## Working on the decompilation

The matching side needs the Xbox Development Kit 5849 compiler and linker, which are not part of this repository and
cannot be redistributed. The game was built with whole-program optimisation (`/GL` + `/LTCG`): each function's code
depends on its callers and callees across the whole program. Functions are therefore matched in harnesses that
recreate that context.

- [docs/DECOMP_WORKFLOW.md](docs/DECOMP_WORKFLOW.md): the per-function matching loop.
- [docs/research/ltcg-matching.md](docs/research/ltcg-matching.md): what we learned about the compiler.
- [CLAUDE.md](CLAUDE.md): the full command reference for the tools.

Much of the decompilation was done with AI coding agents working through that pipeline, with every result checked
by the harness against the original bytes.

## Legal

deburn3 is an unofficial fan project. It is not affiliated with or endorsed by Electronic Arts, Criterion Games or
Microsoft. *Burnout* is a trademark of Electronic Arts Inc. No game assets are distributed; you must supply your own
legally obtained copy of the game. The third-party libraries the port downloads keep their own licences.

## Acknowledgements

- [xemu](https://xemu.app), the original Xbox emulator, which this project used as the reference for testing.
- [Ghidra](https://ghidra-sre.org) and the XboxDev [ghidra-xbe](https://github.com/XboxDev/ghidra-xbe) loader.
- [Capstone](https://www.capstone-engine.org), used for disassembly.
- [decomp-permuter](https://github.com/simonlindholm/decomp-permuter), whose randomizer the source permuter uses.
- [sp00nznet/burnout3](https://github.com/sp00nznet/burnout3), for asset-format notes and early function addresses.
