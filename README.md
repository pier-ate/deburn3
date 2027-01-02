# deburn3

**A native PC port of Burnout 3: Takedown, built from a decompilation of the original Xbox game whose functions all match.**

deburn3 is not an emulator, a static recompilation or a remake. The game's own code has been decompiled function by
function into C++ that compiles back to the same machine code as in the retail Xbox executable. The executable as a whole does
not come out of the compiler and linker identical yet: see [Progress](#progress). That same source is built for Windows with a new platform layer under `port/`: Vulkan or Direct3D 11 rendering, SDL3 input and windowing, and a PC audio mixer.
The game plays the way it did on the Xbox, with PC options on top.

> **You need your own copy of the game.** This repository contains no game data, no Xbox SDK files and no
> copyrighted assets. deburn3 reads everything from your disc image of the USA or European (PAL) retail
> release of *Burnout 3: Takedown* for the original Xbox.

[Download](#download) · [Build it yourself](#build-it-yourself) · [Progress](#progress) · [Source quality](#source-quality) · [Read or change the code](docs/CONTRIBUTING.md) · [All documents](docs/README.md)

> **AI disclosure.** Most of the decompiled code was written by Claude, working under human direction. That it does what
> the original does is checked against the original executable's machine code. That check says nothing about names, types
> and comments: those are our reading of the code, and some are guesses.

## Features

All the PC options sit in a new **PC SETTINGS** screen, in the main menu and in the race's pause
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
- **Controls:** gamepads, plus fully remappable keyboard controls. Rumble strength from off to 200%.
- **Metric units:** km/h and metres in every language, using the game's own metric texts.
- **Skippable movies:** every movie can be skipped.
- **One MULTIPLAYER entry:** the main menu's MULTIPLAYER opens a LOCAL / ONLINE choice: split screen and party modes,
  or online play.
- **QUIT** in the main menu closes the game.
- **Performance overlay:** an optional FPS or FPS + frame-time readout.
- **Shader cache** with start-up prewarming, so there are no shader-compile stutters after the first visit to a scene.
- **Online races again**, through a lobby server anyone can run (`deburn3-lobby`), since EA's and Microsoft's servers
  are gone. Races run peer to peer with the game's own netcode, and NAT traversal gets players behind home routers
  connected. See [Playing online](#playing-online).

Every option starts at the original game's look and behaviour, except anisotropic filtering.

[port/README.md](port/README.md) lists every feature with its settings key, the original-game bugs the port fixes,
and the original game's quirks it keeps on purpose. One of those quirks is the Silver Lake "Fly Boy" loop.

## Status

- **The offline game is playable on Windows:** World Tour, single events, split-screen multiplayer, movies, the EA
  Trax soundtrack and the crash replays. A test suite (`tools/porttest.py`) compares the port against the original
  game running in [xemu](https://xemu.app), scene by scene: screenshots and game state.
- **Online play works through our own lobby server.** The game's XBOX LIVE menu signs in, lists rooms and games, and
  starts online races of up to 8 players.
  - Racing again after a race, and NAT traversal, are tested on one PC.
  - Play between separate machines and home routers is new and still needs wider testing.
  - Friends lists, leaderboards, news and voice chat are not available, because they needed EA's own services.
- **The PC version is built from the decompiled source** of the game, of EA's online library and of RenderWare,
  graphics and audio (since 29 December 2026). What the Xbox itself did (graphics chip, sound chip, system) is written for
  the PC; the reverb and the engine's sound filter are imitations. Data still comes from your `default.xbe` at start-up.

## Requirements

- Windows 10 or 11, 64-bit, and a processor with AVX (2011 or later). deburn3 is a 64-bit program from 0.3.1 on; 0.1.0 and 0.2.0
  are 32-bit.
- A GPU with Vulkan 1.3 support (or Vulkan 1.2 with the dynamic-rendering extension), or with Direct3D 11 (feature
  level 11_0). Vulkan is used where it starts; PC Settings > Display > Renderer or
  `deburn3.exe --renderer d3d11` asks for Direct3D 11.
- To build: see [Build it yourself](#build-it-yourself).
- To play: a disc image (`.iso`) of a retail Xbox release, title ID `4541005B`. Two are supported, by the SHA-1 of
  their `default.xbe`: USA, `2b25b18c759f72386917b711291cf2fb79da5d5c`, and Europe (PAL: English, Dutch, Spanish,
  Swedish), `8b898f43583179aca4058187be9afa4580ccb508`, from version 0.3.1 on. The decompilation itself is of the USA release.

## Running

Start deburn3 from the Start menu if you used the installer, or double-click `deburn3.exe`
(`build\port64\deburn3_x64.exe` if you built it yourself).

- Only the game's window opens. The log goes to `deburn3.log` in the data folder; to have it somewhere else, redirect it in
  a Command Prompt: `deburn3.exe 2> log.txt`.
- Any setting can be overridden for one run with its `B3_*` environment variable, listed in port/README.md.
- To move a build of your own, make a package of it (`tools/portpackage.py`, below): the exe needs the DLLs beside it.

## Download

**[Get the latest release](https://github.com/pier-ate/deburn3/releases/latest)** for Windows 10 (version 1903 or later) or 11,
64-bit, with a graphics card that supports Vulkan 1.3 or, from 0.2.0 on, Direct3D 11. [CHANGELOG.md](CHANGELOG.md) says what each version
changed. Under "Assets", take one of these:

| File | What it is |
|---|---|
| `deburn3-<version>-setup.exe` | **The installer**, for everyone on the PC or only for you. It asks where your disc image is and leaves it there. Saves and settings go to `Saved Games\deburn3` and stay when you uninstall or update |
| `deburn3-<version>-win.zip` | **The portable version.** Unpack it anywhere, put your `.iso` next to `deburn3.exe` and start it. Saves and settings stay in that folder |
| `deburn3-<version>-linux-x86_64.tar.gz` | **Linux, experimental**, from 0.4.0 on: 64-bit, Vulkan 1.3, glibc 2.38 or later. Unpack it anywhere, put your `.iso` next to `deburn3` and start it. It has not been tried on a real Linux PC or a Steam Deck yet, only in WSL: please report how it goes |

You need your own disc image of the game (USA, or Europe from 0.3.1 on; original Xbox); none of the files contains it. The installer is not signed, so Windows
may show "Windows protected your PC": choose **More info**, then **Run anyway**.

The PC options are in the game's main menu under PC SETTINGS (up to version 0.2.0: Driver Details > Settings > PC Settings). If something goes wrong, `deburn3.log` beside your
settings says what happened. After a crash, deburn3 offers to report it: your browser opens a GitHub issue with the log filled in
(without your user folder's name and network addresses), which you can read and change before you submit it.

## Build it yourself

Don't trust a pre-built `.exe` from the internet? Absolutely fair! Here is how to build your own from the source in this
repository. You need Windows and:

- [Git](https://git-scm.com/downloads);
- [Python 3.12](https://www.python.org/downloads/);
- Visual Studio 2022 (the free Community edition will do) with the "Desktop development with C++" workload, including the x86
  tools.

```powershell
git clone https://github.com/pier-ate/deburn3.git
cd deburn3
python tools/portbuild.py --link --data                         # first the 32-bit version, whose tables and libraries the next step needs
python port/x64/build.py                                        # builds build\port64\deburn3_x64.exe, with its DLLs beside it
move "C:\path\to\Burnout 3 - Takedown (USA).iso" build\port64\  # your own disc image (USA or Europe), next to the exe
build\port64\deburn3_x64.exe                                    # or double-click it
```

The 32-bit `build\port\deburn3.exe` plays the same game. It is not released; the tests use it for comparison
([port/x64/README.md](port/x64/README.md) explains how the 64-bit version is made).

Only playing needs your disc image, building does not. There is nothing to extract: deburn3 reads the game straight from the
`.iso`. Saves and settings are kept in `Saved Games\deburn3` ([details](#setting-up-the-game-files)).

The first build also downloads the third-party libraries, in the exact versions listed in `tools/portdeps.lock`, and checks
each against its SHA-256:

- compiled here from their source: volk, FFmpeg's WMA and WMV2 decoders (`b3wma.dll` and `b3xmv.dll`, LGPL) and libjuice for
  NAT traversal (`juice.dll`, MPL 2.0);
- used as their own projects publish them, already built: SDL3 (`SDL3.dll`) and Microsoft's DirectX shader compiler
  (`dxcompiler.dll`).

The 64-bit step also downloads its compiler (clang 23 from LLVM's own release: an 860 MB archive, of which 330 MB are kept), again with its
SHA-256 checked.

**The Linux version** is built on Windows too, with WSL: `python port/linux/make.py` after the 32-bit version ([port/linux/README.md](port/linux/README.md)).

The source in `src/` is compiled exactly as it is for the Xbox: there are no port `#ifdef`s in it. Everything PC-specific
lives in `port/`, including the few whole-file replacements in `port/src/`.

**Your own zip and installer:** `python tools/portpackage.py --version 1.2.3` makes both in `build/port_dist/`. The installer
needs [Inno Setup 7](https://jrsoftware.org/isinfo.php); `--no-installer` leaves it out. The files under [Download](#download)
are made the same way, by GitHub Actions from a tag such as `v1.2.3` (`.github/workflows/release.yml`).

The lobby server is a separate program, built with `python port/lobbyserver/build.py` (see
[Playing online](#playing-online)).

## Setting up the game files

The **game folder** is the folder of `deburn3.exe` (`build/port64/` for a build from this repository, or wherever you
copy the exe and its DLLs to). Put your Burnout 3: Takedown (USA or Europe) Xbox disc image (`.iso`, any file name; a Redump
image or a trimmed XISO) in it. deburn3 reads the game from the image directly; the SHA-1 of its `default.xbe` is
checked (another dump only gets a warning in the log). The European disc asks for the language after the title screen:
English, Dutch, Spanish or Swedish. In this folder can be:

| | |
|---|---|
| `*.iso` | your disc image. With several `.iso` files, name the one to use in `deburn3.ini`: `[game]` `iso = file.iso` |
| `disc.txt` | instead of the image itself: one line with the full path of an image that lies somewhere else. The installer writes it |
| `portable.txt` | makes this copy portable: your files below stay in the game folder. It is in the zip |

Your own files are in the **data folder**, `Saved Games\deburn3` in your user folder. A copy with `portable.txt`, or with
saves or settings already next to the exe, keeps them in the game folder instead:

| | |
|---|---|
| `saves/` | the save games (the emulated Xbox hard disk), created on first run |
| `deburn3.ini` | the PC settings (saved from the PC SETTINGS screen) |
| `deburn3.log` | the log of the last run; `deburn3.previous.log` is the one before |

Compiled shaders and pipelines are in `%LOCALAPPDATA%\deburn3\cache`, or `cache/` in the game folder of a portable copy.

Where deburn3 looks, first match wins: the environment variable (`B3_ISO` image, `B3_DVD` extracted folder, `B3_XBE`,
`B3_HDD`, `B3_CACHE`, `B3_INI`; `B3_DATA` for the data folder), then the game folder, the data folder and the working
directory. An existing `hdd/` is used when there is no `saves/`; nothing is ever moved or renamed. If no
disc is found, a message box says what to do.

Developers can instead extract the disc once (`python tools/xdvdfs.py extract-all <folder>`, about 2.4 GB) into a
`disc/` folder next to the exe (or point `B3_DVD` at it); the test suite does this.

## Playing online

Everyone who races together connects to one lobby server: run one yourself, or use a friend's. deburn3 only connects
to deburn3 lobby servers. It won't connect to the original Xbox game, other fan ports or old EA addresses.

### Joining a server

Add the server to `deburn3.ini`, in `Saved Games\deburn3` (or next to `deburn3.exe` in a portable copy):

```ini
[online]
server = lobby.example.org
```

`server` takes a host name or an address. The port defaults to 21810; write `host:port` to use another.

1. Pick **MULTIPLAYER** in the main menu, then **ONLINE**.
2. Choose your gamertag. It is your profile's name; if someone already uses that name, you get it with a number, such
   as BURNOUT2.
3. Pick a room, then create a game or join one. The host starts the race.

Optional keys in the same section:
- `name = ...` replaces the profile name.
- `nat = auto` is the default. `off` uses plain sockets, for a LAN or with forwarded ports. `relay` sends all race
  traffic through the server's relay.

### Running a server

```sh
python port/lobbyserver/build.py      # builds build/lobbyserver/deburn3-lobby(.exe), on Windows or Linux
build/lobbyserver/deburn3-lobby       # listens on TCP and UDP 21810; --help lists the options
```

- **Ports:** open TCP 21810 (the lobby) and UDP 21810 (NAT traversal) on the server.
- **Relay:** `--turn 1` relays race traffic for players who cannot reach each other directly. It is off by default,
  because every relayed packet passes through your server. With it on, also open the UDP range you give with
  `--turn-ports A-B`.
- **Settings:** other options include room names, player limits and timeouts. They can go on the command line or in
  a `--config` file.
- **Linux guide:** [docs/research/pc-port-online.md](docs/research/pc-port-online.md), "Running the server on Linux",
  has the build steps, the ports and an example systemd unit. The same document's "Testing across two machines and
  routers" lists the log lines to check when something does not connect.

## Repository layout

| Path | What it is |
|---|---|
| `src/`, `include/` | The decompiled game. Each function is annotated `// FUNCTION: 0x<address>` with its address in the original executable. |
| `src/eaonline/` | EA's online library (lobby, friends, leaderboards), matched byte for byte in its own build mode; the port uses it for online play. |
| `src/renderware/` | RenderWare 3.6, the graphics and sound engine. |
| `port/` | The PC platform layer: rendering, audio, input, file system, settings, the PC menus and online play (`port/online/`). |
| `port/lobbyserver/` | `deburn3-lobby`, the lobby server for online play (portable C++17, Windows and Linux). |
| `harness/` | Per-function matching harnesses: drivers and stand-ins that reproduce each function's calling context. |
| `tools/` | The matching pipeline (harness, progress, final link, permuter, analysis tools) and the port build and tests. |
| `config/` | Symbol names and addresses (`symbols.csv`), source-file boundaries, link settings. |
| `docs/` | The plan, the matching workflow and the research notes. `docs/README.md` indexes them. |

## Progress

<!-- progress: written by tools/readmestatus.py -->
| Measure | Burnout 3, Xbox, USA |
|---|---|
| Game functions that match on their own | 4,254 of 4,254 (100.0%) |
| Functions that match in the whole game (with start-up) | 4,257 of 4,257 (100.0%) |
| RenderWare functions that match | 1,376 of 1,376 (100.0%) |
| The game's file, built from this source | 72.4% of 4,308,992 bytes |
| The game's file, from the real Xbox libraries | 20.6% |
| Still copied from the original | 258,011 bytes (6.0%) |
| Moved to its address by our script after the link | 197,992 bytes (4.6%) |
| Identical file from the compiler and linker alone | **not yet** |
| SHA-1 after copying and moving | `2b25b18c759f72386917b711291cf2fb79da5d5c`, the original's |
<!-- /progress -->

**The functions match; the whole file is not a full match yet.** The original compiler and linker turn this source into the
game's machine code. The linker does not put all of the data where the original has it, so our scripts finish the file, and they
do it by looking at the original:

- `tools/placerun.py` moves constants, texts and class tables to their addresses after the link and corrects the addresses in the
  code. Those bytes come from this source, but their places do not. It also sets most addresses of the memory that starts empty.
- `tools/finallink.py` copies the bytes that nothing of ours provides. A bit more than half are artwork (the fonts and the
  title pictures); most of the rest are parts of Microsoft's network and voice libraries for which no matching version is available.

The linker gets help on the way in, too: a list with the order of the library files, and small padding objects that settle a few
ties between equal choices of the compiler.

So the equal SHA-1 shows that the code is right and that nothing is unaccounted for. It does not show that this source alone builds
the original. That is the goal, and the last row but one says when it is reached. [How the final link works](docs/research/final-link.md) has the exact list, and [PROGRESS.md](PROGRESS.md) is the log.

![Decompilation progress: every kilobyte of the game's executable by where it comes from](docs/images/progress.svg)

## Source quality

<!-- quality: written by tools/readmestatus.py -->
| Check | Files where it finds nothing |
|---|---|
| The file is named after what is in it | 1,279 of 1,279 (100.0%) |
| No functions, classes or globals named by address | 1,244 of 1,279 (97.2%) |
| No fields named by offset | 1,148 of 1,279 (89.7%) |
| No memory read through a cast and a number | 1,279 of 1,279 (100.0%) |
| No bare number for a state, a `case` or a text | 1,228 of 1,279 (96.0%) |
| No function with five or more names of one letter | 1,278 of 1,279 (99.9%) |
| No matching diary in the comments | 1,278 of 1,279 (99.9%) |
| **All of them** | **1,089 of 1,279 (85.1%)** |
| **Reviewed: read in full, and every check passes** | **936 of 1,279 (73.1%)** |
<!-- /quality -->

Matching says that the code is right, not that it is easy to read. A file counts as reviewed (green) only when somebody has read
all of it, followed what it does and written down the evidence, it has not changed since, **and** every check passes. The other
files have been read too, but something in them is still open, mostly members without a name. The checks only search text, so
"nothing found" alone does not make a file good. [Source quality](docs/SOURCE_QUALITY.md) has the
rules of a review, and [the guide](docs/CONTRIBUTING.md) the style and the parts that look odd but must stay.

![Source quality: one square per source file, coloured by how many lines a reader would stumble over](docs/images/quality.svg)

## Working on the decompilation

The matching side needs the Xbox Development Kit 5849 compiler and linker, which are not part of this repository and
cannot be redistributed. The game was built with whole-program optimisation (`/GL` + `/LTCG`): each function's code
depends on its callers and callees across the whole program. Functions are therefore matched in harnesses that
recreate that context.

- [docs/CONTRIBUTING.md](docs/CONTRIBUTING.md): where things are, the style, and what a change must not break. Start here.
- [docs/DECOMP_WORKFLOW.md](docs/DECOMP_WORKFLOW.md): the per-function matching loop.
- [docs/research/ltcg-matching.md](docs/research/ltcg-matching.md): what we learned about the compiler.
- [CLAUDE.md](CLAUDE.md): the full command reference for the tools.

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
- [libjuice](https://github.com/paullouisageneau/libjuice), the NAT traversal and STUN / TURN library used for online play.
- [takedawn](https://github.com/xenophobentx/takedawn), whose MIT-licensed lobby server was a reference for the requests the
  game's lobby client makes.
