# Running builds in an emulator

Used for the MVP track (docs/research/mvp-link-census.md): boot our XBE, see where it traps or crashes, fix, repeat.

## Cxbx-Reloaded (works, no BIOS needed)

- Installed outside the repo at `C:\Tools\cxbx` (official GitHub CI release CI-585c49a, 2026-04-19), in portable mode
  (`settings.ini` next to the exe).
- Game files extracted from the user's ISO to `C:\Tools\b3game` (`tools/xdvdfs.py list` + `extract` per file). Never
  copy them into the repo.
- **Launch through the loader, from its own folder:**
  `Start-Process C:\Tools\cxbx\cxbxr-ldr.exe -WorkingDirectory C:\Tools\cxbx -ArgumentList '/load','"C:\Tools\b3game\default.xbe"'`.
  `cxbx.exe /load ...` fails with "Emulation must be launched from cxbxr-ldr.exe!".
- The original `default.xbe` (SHA-1 2b25b18c…) boots: the loading screen, then the front-end globe ("CRASH NAV 3.0").
- To test our build, copy it over `C:\Tools\b3game\default.xbe` (keep the original as `default.orig.xbe`).
- Screenshot only the emulator window (not the desktop): a small PowerShell script using `GetWindowRect` on the
  `cxbxr-ldr` main window and `Graphics.CopyFromScreen`.
- Logging: `CxbxDebugMode`/`KrnlDebugMode = 0x2` with a log path in `settings.ini` did not produce a file; still to
  sort out (the GUI's Settings menu may use different values).

## xemu (not set up)

Downloaded to `C:\Tools\xemu` (v0.8.136). It needs an MCPX boot ROM, a flash BIOS and an HDD image dumped from the
user's own console; never download those.
