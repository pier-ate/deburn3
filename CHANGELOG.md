# Changelog

What changed in the PC version from one release to the next, newest first. Each version is a tag of this repository (`v0.4.0` ..);
the downloads are on the [releases page](https://github.com/pier-ate/deburn3/releases). [PROGRESS.md](PROGRESS.md) has the work on the decompilation itself.

## 0.4.0 (2027-01-02)

### Added
- **Rumble strength:** PC SETTINGS > CONTROLS > GAMEPAD RUMBLE goes from Off to 200% in steps of 25%. 100% is the original's strength and the default. The
  gamepad rumbles shortly at each change.
- **A native Linux version, experimental:** `deburn3-0.4.0-linux-x86_64.tar.gz`, for 64-bit PCs with Vulkan 1.3 and glibc 2.38 or later. So far it has run in WSL with software
  graphics only, not on a real Linux PC or a Steam Deck: please report how it goes.

### Fixed
- **Online races crashed at the start** in the 64-bit version (0.3.1).
- With FRAME RATE above 60 Hz, the pictures in SELECT CAR's list were drawn over each other while the list moved.

### For those who build it
- The 64-bit build downloads clang 23 from LLVM's own release. Visual Studio's component "C++ Clang Compiler for Windows" is no longer needed, nor anything from Emscripten.

## 0.3.1 (2027-01-01)

The same program as 0.3.0. Releases no longer include the `-map.zip`, a file for reading crash reports.

## 0.3.0 (2027-01-01)

A tag only: its changes were first released as 0.3.1.

### Added
- **The European (PAL) disc** plays as well as the USA one, in English, Dutch, Spanish or Swedish, with its own number formats and loading screen. It runs at 60 Hz, not at
  PAL's 50. The port's own texts are in English only.
- **QUIT** in the main menu closes the game.
- **Crash reports:** after a crash the game offers to open a GitHub issue with the log filled in, which you can read and change before you send it.

### Changed
- **deburn3 is a 64-bit program.** It needs a processor with AVX (2011 or later).
- **PC SETTINGS** is in the main menu, no longer under Driver Details > Settings. The setting `classic_menu` is gone.

### Known problem
- Online races crash at the start, in 0.3.1 too. Fixed in 0.4.0.

## 0.2.0 (2027-01-01)

### Added
- **Direct3D 11**, for graphics cards without Vulkan 1.3. The game uses it by itself when Vulkan does not start; PC Settings > Display > Renderer or
  `deburn3.exe --renderer d3d11` asks for it.

### Changed
- Performance Overlay moved from the Display page to the Graphics page of PC Settings.

### Fixed
- Crash mode: the white flash between camera cuts flickered with Frame Rate above 60 Hz.

## 0.1.0 (2026-12-30)

The first release: Burnout 3: Takedown (USA disc) as a 32-bit Windows program with Vulkan, built from the decompiled source.

- **The offline game:** World Tour, single events, split screen, movies, the EA Trax soundtrack and the crash replays.
- **Online races** for up to 8 players through a lobby server that anyone can run (`deburn3-lobby`).
- **Picture:** any resolution, widescreen and ultrawide, refresh rates above 60 Hz, crash cameras at 60 Hz, antialiasing, anisotropic filtering, and settings for bloom, motion blur and
  the distance of detail.
- **PC Settings** in the game's own menus, with volumes, keyboard controls that can be changed, metric units, movies that can be skipped and a performance overlay.
- The game is read straight from your `.iso`; an installer and a portable zip.
