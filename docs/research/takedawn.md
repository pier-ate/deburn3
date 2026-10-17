# takedawn (third-party static recompilation): what it gives us

Survey of 2026-10-18. `github.com/xenophobentx/takedawn` (MIT, © 2026 sp00nz and xenophobentx; toolkit
`xenophobentx/xboxrecomp` branch `takedawn`, MIT + LGPL-2.1 APU code from xemu). It pins the same XBE as ours
(`default.xbe` sha256 `9f497acd…0d4b85a504a75743`), so every address it cites applies to `orig/default.xbe` directly.
Credit it as `source=takedawn` in config/symbols.csv rows taken from it.

## What it is

A static recompilation of the whole XBE to C (game, RenderWare, CRT, XDK sections) on top of emulated hardware: an
NV2A pushbuffer executor (software and Vulkan/Metal) running the game's own D3D8LTCG, an MCPX APU model (from xemu),
OHCI USB pads, 147 kernel imports, XMV playback. Version 0.2.0 plays every mode on Windows/Linux/macOS/Steam
Deck/Android, with widescreen, 60 fps crash cameras, LOD/bloom options and custom music. The lifted C is not in the
repo (`regen.sh` regenerates `gen/*.c`): no function-boundary list, and no calling-convention table (xboxrecomp keeps
every x86 register as a C global, so it never recovered the LTCG conventions). Nothing in its tooling helps matching.

## What is useful

1. **Names.** About 20 Xbox functions mapped to PS2 prototype names (e.g. 0x165F0 `CB3Game::Update`, 0x52AB0
   `CB3HUDManager::Prepare`, 0x18C510 `CB3PlayerCar::Update`, 0x1A4710 `CB3TrafficSystem::Draw`), implying class
   names for ours: `CRaceObj`/`g_raceObj` (0x4A71A0) = `CB3Game`, `CHud` (0x54F900) = `CB3HUDManager`, `CHudPlayer` =
   `CB3HUD`, `C_vt_003B11A0` = `CB3PlayerCar`, `CTrafficWorld` = `CB3TrafficSystem`, `CFeNodeOwner`/`CFeNode` =
   `CGt2dScene`/`CGt2dFrame`. Conflicts with our correlation to review: 0x18CB60, 0x18DE00, 0x1C17A0, 0x1C1670.
   Candidate rows (117, with evidence): build/takedawn/candidate_names.csv (local).
2. **Fields and globals** documented in its game-memory helpers (`src/game/*.c`) and docs (`race-clock`, `crash60`,
   `draw-distance`, `effects`, `widescreen-hud`, `split-screen`, `controls`, `custom-music`, `boot`): CB3Game's
   stepper mode at +0x2E1F0 (0 fixed, 1 clock, 2 menus) and half-rate bytes, the player car records (0x73A1D0, stride
   0x27E0: +0x27D8 AI flag, +0x10D0 placing, +0x10DC race time, +0x10E4 laps, +0x110C best lap, +0x1A00 AI driver),
   HUD layout/scene globals, the graphics manager's switches and LOD distances (0x4D61D8-E8), the profile unlock
   arrays (0x44CFC8), pad records (0x4AE20C; 0x4AE724 is four 0x188-byte controller records, our
   `g_onlinePlayers` looks misnamed), the EA Trax table (0x3EC450, 44 x 24 bytes).
3. **Runtime facts for the port and xemu work:** x87 precision control must be 24-bit or a RenderWare draw-list
   compare never ends; the D3D device context is static at 0x35D6A0 (`g_pD3DDevice` 0x35FB48; fence +0x2C/+0x30,
   vblank counter +0x1DE8, vblank event +0x1DBC, frame counter +0x2478; xboxrecomp's
   `docs/technical/d3d8ltcg-device-context.md` maps ~30 fields); D3D spin-waits at 0x351BF0/0x351A70; the game drops to
   30 Hz only for crash cameras and split screen; `config/patches.json` (112 annotated patch sites) is in effect a
   to-do list of enhancements for a native port.
4. **The emulation layer (xboxrecomp, surveyed 2026-10-18; full notes build/takedawn/emulation_findings.txt,
   local).** Its kernel, USB, APU core, NV2A executor and Vulkan/Metal backends are emulator-only for us (they run
   the game's own D3D8LTCG/DSOUND/XPP/XMV on emulated hardware). For the native port (never the matching build):
   the MIT NV2A vertex-microcode and register-combiner to HLSL translators (`src/d3d/d3d8_vsh_*`,
   `d3d8_combiners_*`, field tables, fuzz tests), swizzle/input/rumble helpers, and `takedawn/docs/audio-gp.md`
   (mixbin routing, engine hard-clip, I3DL2 reverb). Its D3DRS_* numbers are PC D3D8 values, not the XDK's: do not use
   them. The LGPL files (`src/apu/*`, `src/nv2a/*` from xemu) are reference only. Facts verified against our XBE:
   XAPI's QueryPerformanceCounter (0x1D20AC) is a bare rdtsc with a compiled-in 733,333,333 Hz frequency (0x1D20BD),
   and RenderWare has its own 32-bit rdtsc timer (0x1FC930, 733 MHz at 0x1FC950): the port must replace both; the
   five CreateThread (0x1D18B0) sites: main 0x1D2793, DvdIoThread 0x1B3CA0, sound service 0x20EB60, a 20 Hz service
   pump 0x21C830, VoIP 0x242340; the 13 stores to the simulation stepper mode; the x87 24-bit precision RenderWare
   needs is set by no game/D3D/RW code (so it comes from the kernel's initial thread state; on x64 the port must round
   to float explicitly). For xemu testing: byte 0x73C9A8 (`g_racers+0x27D8`) set to 1 makes the AI drive player 1
   (untested here); per-scene file-open anchors (`_FEMain.xmv`, `SaveMeta.xbx`, `CAR1.bgv`, `streamed.dat`,
   `crash1.rws`); frame-anchored timing via the device's vblank count (+0x1DE8); masking the EA Trax box in golden
   frames. Corrections to their docs: kernel ordinal 49 is HalReturnToFirmware; D3D8LTCG is 246 functions (our
   cilmatch names 245), not one; 0x351BD0 is FlushWCCache.
5. **A second PS2 symbol source** it cites: Nahelam's `PS2-Game-Mods` lists (`SLES_525.85.txt`: 1,214 names at PAL
   retail PS2 addresses, 150 not in our PS2 maps, with full parameter types and enum names). No licence and derived
   from leaked prototype symbols: keep it out of the repo like our PS2 maps, use it only as evidence for names we verify
   (through tools/ps2correlate.py), and credit Nahelam.
