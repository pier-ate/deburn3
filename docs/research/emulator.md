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

## xemu (works; the boot-and-debug loop for our builds)

- Installed outside the repo at `C:\Tools\xemu` (v0.8.136). The portable config `C:\Tools\xemu\xemu.toml` points
  at the MCPX boot ROM, the flash BIOS (Complex 4627), `hdd_work.qcow2`, and `dvd_path = C:/Tools/b3.xiso`.
  - Never copy those files into the repo, and never download them.
- `C:\Tools\b3.xiso` is the game partition sliced from the user's ISO (XDVDFS; "MICROSOFT*XBOX*MEDIA" at
  0x10000). It is never modified.
- **The Complex 4627 BIOS does not check the XBE's RSA signature.** Our `build/mvp/default.retail.xbe` (retail XOR
  keys, invalid signature) loads and reaches its entry point about 1.5 s after start.
  - The debug-keyed `default.xbe` would decode to a wrong entry point under a retail kernel. Use the retail copy.
- xemu passes QEMU options through: `-config_path <toml> -gdb tcp::1234 -S` starts it paused, with the GDB stub
  open. `xemu.exe --help` prints only the version and paths.
- Facts about the GDB stub (QEMU i386):
  - `Z0` breakpoints are TCG breakpoints, so they can be set before the XBE is loaded.
  - Continuing from a breakpoint re-hits it. Lift it, single-step (`s`), re-insert it, then `c`.
  - A guest `int3` does **not** stop the stub; it goes to the guest IDT. To catch traps, break on the trap
    function's entry.
  - `qRcmd` runs QEMU monitor commands. `info registers` gives `IDT=` (base/limit) and `CR2=`.
  - The kernel is at `0x80010000`. Its PE export table gives KeBugCheck (95), KeBugCheckEx (96) and
    HalReturnToFirmware (49).
- **Tools:**
  - `python tools/xisopatch.py <xbe>` builds the patched image.
    - The first run copies b3.xiso to `C:\Tools\b3_mvp.xiso` (about 11 s).
    - Every run truncates the copy back to the original size, appends the XBE (sector aligned), and rewrites
      the root dirent of `default.xbe` (start sector and size).
    - It verifies the result by reading the file back through the directory tree.
  - `python tools/xemurun.py build/mvp/default.retail.xbe --timeout 120 [--skip-traps]` runs the build:
    - It patches the image, then starts xemu under the stub with a temporary `xemu_run.toml`.
    - Breakpoints go on the XBE entry point, `_MvpTrap` and `_main`. Once the entry point is reached, it adds
      KeBugCheck(Ex), HalReturnToFirmware, and the IDT handlers of #DE, #UD, #GP and #PF.
    - It prints one line per stop, naming the symbol from `build/mvp/default.map`. The map's section:offset is
      converted through the PE and XBE section tables by section name. For `_f_/_d_<va>+off` it also gives the
      original VA.
    - Faults also get a stack-scan backtrace. Each stop saves a PrintWindow screenshot of the xemu window only,
      under `build/xemurun/`.
    - `--skip-traps` returns from a trap to its caller and keeps going.
      - The stack pop comes from the convention in the decorated name: thiscall and stdcall pop their arguments,
        and a ctor returns `this`.
      - This is reliable, because calls to the non-/GL stubs always use the standard conventions.
      - Each skip is logged, so a single run lists the traps hit, in order.
    - Given an `.xiso` it runs the image as is, with no map. The original game plays its intro video under the
      stub.
    - **It always kills the xemu process it started**: on success, trap, crash, timeout, Ctrl-C or error
      (`finally` and `atexit`, `taskkill /T /F`).
      - A pid file catches leftovers from an aborted run on the next start.
      - Any other running xemu is closed first: two instances would share the GDB port and the HDD image.
- xemurun additions (round 5):
  - `--shots START:EVERY` screenshots the window on a timer without interrupting the guest. `--sample` rarely
    fires while trap skips keep the stub busy.
  - Each `--break` line now carries its hit number (`#N`), and the end of the run prints the hit count of every
    break.

### xemurun options added in mvp_loop6
- `--arm-after SPEC[:N]` sets the `--break` list only at the Nth hit of SPEC (e.g. the 4th
  `CMovieFrame::Create`): per-frame breaks (DrawVerticesUP) in a late window without slowing the boot.
  `--arm-at T` does the same by time (less useful: our boot time varies by ±10 s).
- `--break-log N` logs the first N hits of each break (then every 50th); `--break-bt N` adds a stack-scan
  backtrace per logged hit (plain .xiso runs scan the original .text 0x11000-0x2CC200).
- `--dump` accepts `*esp+0xc:N` / `*0xVA:N` (dereference first) and `map-symbol+0xN:N`.
- `--shots` now wakes the loop on time (shots were taken only when the 10 s sample timer fired).
- `python tools/pngstat.py "build/xemurun/<run>_*.png"` prints mean/max brightness per screenshot (no PIL), to
  tell black frames from rendered ones without opening images.

### Pad input (mvp_loop7)
- `--keys T:KEY[*HOLD][,...]` presses a pad button at T seconds (KEY: start a b x y up down left right back;
  HOLD in seconds, default 0.3). It adds `[input.bindings] port1 = 'keyboard'` to the run toml.
- It posts WM_KEYDOWN/WM_KEYUP (scan code in lParam bits 16-23) to the xemu window. SDL updates its keyboard state
  from them, and xemu's keyboard controller reads that state, so the window does not need focus. xemu's default
  keyboard map: Return = START, A/B/X/Y = A/B/X/Y, arrows = d-pad, Backspace = BACK.
- The key-up is a separate queued event, never a sleep. While the guest sits at a breakpoint or trap stop,
  nothing runs until xemurun resumes it. A blocking 2 s hold froze the guest for the whole press, so no button
  ever reached XInputGetState in runs with per-frame breaks or traps.
- Verified on the original: START at the title (~95 s) opens SELECT OPTION (load/new profile). A second START
  opens DRIVER DETAILS / NEW PROFILE, the name keyboard (build/xemurun/062841_100.png, 062841_132.png).
- `QEMU sendkey` (qRcmd) would not work: it feeds QEMU's PS/2 keyboard, not the SDL state the pad emulation reads.
