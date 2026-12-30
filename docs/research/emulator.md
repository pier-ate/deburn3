# Running builds in an emulator

Used for the first playable build (docs/research/mvp-link.md): boot our XBE, see where it traps or crashes, fix, repeat.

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
      - (Changed 2026-10-08: it no longer closes every xemu.exe. See "Parallel runs" below.)
- xemurun additions (round 5):
  - `--shots START:EVERY` screenshots the window on a timer without interrupting the guest. `--sample` rarely
    fires while trap skips keep the stub busy.
  - `--shots race+START:EVERY` (mvploop49) starts that timer START s after the macro's last step fires (the race
    start, 0x1674B0), and each log line reads `shot race+N.Ns`. Shots of our build and the original then pair by
    time after the race start, whatever their boot times. `build/agent_mvploop49/mkpairs.py ORIG.log OURS.log DIR`
    pairs two such logs on a 5 s grid into half-size side-by-side PNGs (`pair.py`, no PIL; left = original).
  - Each `--break` line now carries its hit number (`#N`), and the end of the run prints the hit count of every
    break.

### Guest memory writes: `--poke` (mvploop52)
- `--poke [race+]T:MEM=VALUE` writes VALUE once, T s after the race-start anchor (`race+T`, the macro's last step)
  or T s after the run started. MEM is the cursor-step syntax `BASE[+0xOFF][@0xFIELD][/SIZE]` (0xVA or a map
  symbol, SIZE 1/2/4, default 4). The guest is halted for the write (the `halt()` of `--arm-at`), the old value is
  logged (`POKE va/size: old -> new`), the value is written with the GDB `M` packet and read back. Repeatable.
- **1-lap races** (a finish in ~3 min instead of ~7): the player's lap count is CRaceProgress::numLaps,
  racerPool[0] + 0x10D0 + 0x2C4 = g_raceState + 0x13E0:
  - original: `--poke race+3:0x73B564=1` (round 52 o1: `POKE 0x73b564/4: 3 -> 1`, finish at race+173 after one
    lap, the normal results screen; gallery mvploop52);
  - ours: `--poke 'race+3:?g_raceState@@3UCRaceState@@A+0x13e0=1'` (r1: 3 -> 1, finish at race+146).
  - Only the player's count changes; the rivals keep 3 laps (they cross the line during the results).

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
- **Run directories and the gallery (2026-10-09).**
  - Each xemurun run writes to `build/xemurun/runs/<YYYYMMDD_HHMMSS>_<xiso stem>/`: `run.log`, `meta.json` (argv, image, xbe) and `NN.png`.
  - Black frames are deleted as they are taken; the log line has no `shot=` then.
  - A frame identical to the previous kept one is deleted too, and its `shot=` names the earlier file.
  - The blackness test skips the top 60 rows (the title bar and menu bar). A frame is black if fewer than 0.01% of its bytes are above 24.
  - `tools/shots.py prune` removes black frames and exact repeats from old runs. `sort` moves the legacy flat `HHMMSS_NN.png` files into `runs/<date>_<HHMMSS>_legacy/`.
  - The first clean-up removed 2753 black frames and 530 repeats from 8177; 318 runs were sorted.
  - **Gallery:** `gallery/` in the repo root, untracked because it holds game imagery. It is the visual history of the MVP.
    - After a run that makes visible progress, keep its best shot or two: `python tools/shots.py keep <png> --caption "..." --tag mvploopNN`.
    - `harvest` backfills from the shots that check-in POST blocks name.
    - Browse it in `gallery/index.html`; the data is in `gallery/index.json`.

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

### Input timing (mvp_loop9)
- **Skip the intros with A.** On the original, A presses every 3 s from 12 s skip the EA/Criterion movies and the
  intro FMV: the title ("Press START to continue") is up by ~44 s instead of ~95 s. A does nothing on the title;
  only START leaves it. Our build skips the same way.
- Our build's boot time still varies a lot (title built at 76 s, 133 s, 134 s, 159 s in four runs of the same XBE),
  so absolute key times drift into the wrong screen. `--keys-from SPEC[:N]` starts a second key clock at the Nth
  hit of SPEC (map symbol or 0xVA; the breakpoint is removed after the hit); keys written `+T:key` count from it,
  plain `T:key` keys stay absolute. The title anchor is `?Func_EE710@C_vt_003AB510@@QAEXXZ` (BuildTitle 0xEE710).
- A held key's key-down is now re-posted every 0.1 s (like auto-repeat), in case SDL dropped its state on a focus
  change.
- Most "lost" presses in our build were really early presses: a screen ignores input while it slides in
  (g_feScreenPhase != 5), and our slower frames stretch that. Leave 12-16 s between steps.
- Shortest route from the title to the main menu, original and ours (`--keys-from` the title):
  `+6:start` (SELECT OPTION), `+18:start` (NEW PROFILE: the name keyboard, default name BURNOUT, cursor on Done),
  `+38:a` (Done: "Would you like to save your profile?", NO highlighted), `+54:a` (NO: "Autosave will be
  disabled. Are you sure?", NO highlighted), `+66:up`, `+74:a` (YES): the main menu (SELECT OPTION: BURNOUT 3 WORLD
  TOUR ...). YES on the save question goes to the save-slot "Loading" box instead. On the original the same steps
  work with ~8 s gaps (main menu at ~147 s without the intro skip).

### Input reliability and chained anchors (mvp_loop10)
- **Lost A presses were a harness bug.** The screenshot xemurun takes at each key-down (PrintWindow) stalls
  xemu's UI thread for ~0.5 s. The key-down, its 0.1 s repeats and the key-up were then all handled in one SDL
  pump, so the guest never saw the button (runs r1-r3, r5: a random A of the profile route lost; proved with a
  break on CInput::MenuAccept's `return true` and on Func_D1660). xemurun now measures the stall and pushes
  that key's pending repeats and key-up back by it, so the hold time survives.
- **Chained anchors.** In `--keys`, `@SPEC[:N]` starts a further anchor: the `+T:key` entries after it count
  from the Nth hit of SPEC *after the previous anchor fired* (its breakpoint is set only then, and its hit
  count starts at 0). A press that is lost stalls the chain instead of landing on the wrong screen.
- The route to the main menu, chained (build/agent_mvploop10/prof.sh):
  `--keys-from ?Func_EE710@C_vt_003AB510@@QAEXXZ` (title), `+6:start,+20:start`,
  `@?Func_CE2B0@CB3OnScreenKeyboardComponent@@QAEXXZ` (keyboard laid out) `+12:a` (Done),
  `@?Func_D0890@CB3MessageBoxComponent@@QAEX_NHPBGHH@Z` (save question) `+8:a` (NO),
  `@?Func_D0890@...` (autosave question) `+8:up,+14:a` (YES), `@?Func_77DC0@@YGXPAVCScreenMgr@@@Z` (main menu).
  Worked first time in every run after the input fix (r7-r10).
- **Hold d-pad presses short (0.15 s).** The menus auto-repeat a held direction; once the input fix kept the full
  hold, a 0.4 s `down` moved the main-menu cursor two items (run r10: MULTIPLAYER instead of SINGLE EVENT).

- **Same-function chained anchors (mvploop11).** When two consecutive `@SPEC` anchors name the same function
  (the two profile questions both start in `Func_D0890`), a second call of the set-up 0.4 s after the first
  fired the next anchor at once and both questions got their keys together. xemurun now ignores hits of a
  same-VA chained anchor in the first second after it was armed.
  - Since 2026-10-08 this is a general debounce (`--anchor-debounce`, default 1.0 s): a hit of an anchor closer
    than that to its previous counted hit is ignored, and every anchor breakpoint of a chain stays set for the
    whole run (so record and replay count hits the same way). Same effect for the mvploop11 case.

### Working key routes (mvploop15, pinned HDD with one profile)
- Intro skip: `@?LoadMovie@CB3FrontEnd@@QAE_NXZ:1` then A at +1.5/+3.5/+5.5/+7.5 only. The title (Func_EE710) comes
  ~9 s after the first LoadMovie; A presses that run on past it select LOAD PROFILE at SELECT OPTION (r1).
- NEW PROFILE: `build/agent_mvploop15/r1.keys` (title +6 START, +18 down*0.15, +24 A, then the mvploop10 chain):
  main menu at ~126 s. LOAD PROFILE: `build/agent_mvploop15/load.keys` (SELECT OPTION is itself a Func_D0890 box:
  @D0890 +8 A, @D0890 "Loading" +12 A, @D0890 "Load successful" +8 A): main menu at ~100 s.

### Parallel runs (2026-10-08)
- xemurun kills only the xemu it started, plus the leftover recorded in the pid file of its **own** image. It no
  longer closes every xemu.exe.
- Two runs can share the machine if each has its own image, GDB port and HDD:
  `--xiso C:/Tools/b3_mvp_2.xiso --port 1235 --hdd C:/Tools/xemu/hdd_macro_base.qcow2`.
  - Each `--xiso` gets its own pid file (`build/xemurun/xemu_<stem>.pid`; for the default b3_mvp.xiso, which
    runs of the original use, one per GDB port: `xemu_p<port>.pid`), its own run toml (`xemu_run_<stem>.toml` /
    `xemu_run_p<port>.toml`) and, with `--hdd`, its own HDD copy
    (`hdd_run_<stem>.qcow2`).
  - Without `--hdd`, both runs would open `hdd_work.qcow2` from the toml. Give the second run an `--hdd`.
- The link must not be shared either (mvploop20): `python tools/mvplink.py --out build/mvp_20` writes objects, map,
  traps.csv and the XBE to its own directory (default `build/mvp`, unchanged). Run xemurun on
  `build/mvp_20/default.retail.xbe --map build/mvp_20/default.map --traps build/mvp_20/traps.csv --exe
  build/mvp_20/default.exe`. A fresh directory compiles everything (no `--relink` objects yet) and reads
  `xcu_snapshot.bin` from `build/mvp` if it has none.

### Breakpoint arming and symbol checks (mvploop20)
- **`--arm-at` race, fixed.** To arm by time (and for every periodic sample) the tool interrupts the guest and reads
  one stop packet. Under `--skip-traps` that packet can be a trap stop that beat the interrupt. The old code took it
  for the interrupt and resumed the guest at the trap stub, which then executed the stub's own `int3` with no GDB
  breakpoint behind it: KeBugCheckEx 0x1E 0.5 s after arming (round 19 r2). Now `halt()` checks the stop: if EIP is
  one of our breakpoints (trap, break, anchor, fault) or the packet is a watchpoint, the packet is queued for the
  normal event handler, which handles and resumes it. Breakpoints are armed only while the guest is stopped.
- **Unknown `--break` / `--arm-after` symbols are an ERROR** before xemu starts, with up to 12 map names that contain
  the text (they used to be dropped silently: round 19 r1 logged nothing for a substring). Use the exact decorated
  name or `0xVA`.

### Run speed: silencing traps (mvploop21)
- **Every trap hit is a GDB stop** (break on `_MvpTrap`, read the stack, rewrite EIP/ESP/EAX, continue). With ~30
  per-frame traps in the race (AI steering, AddBox, flare/render stand-ins, traffic update ...) the race clock ran
  at ~0.06x real time (round 20: ~9 s of race in ~140 s).
- **`--silence-traps N`** (default 20, `0` = off; only with `--skip-traps`): once a trap has been skipped N times,
  xemurun writes the skip's effect over the start of that trap's stub in guest memory (GDB `M` packet, read back to
  verify): `mov eax, <value>` (`B8 imm32`; `mov eax, ecx` (`8B C1`) for a ctor) then `ret <pop>` (`C2 imm16`, or
  `C3`). Value and pop come from the same `trap_return()` logic and `--trap-ret` overrides as the skip, so the guest
  sees exactly what a skip gave it, without stopping. Stubs are `push str; call _MvpTrap; int3` (16 bytes; stub =
  return address - 10). QEMU invalidates the translated blocks on a debugger write, so the patch takes effect at
  once.
- Each silenced trap is logged once (`SILENCED trap <name> va= stub= after N hits (ret P, eax=V)`) and the end of
  the run lists them all. Hits after silencing are not counted, so the trap counts in the log stop at N.
- **Proof (round 21 r3/r4):** 29 traps silenced by race time. With a per-frame `--break` on ScoreUpdate (three
  stops per frame) the race clock already ran at 0.31x (r3: 33.97 s at 387 s -> 80.73 s at 539 s). Without
  per-frame breaks (r4, `--sample-float ?g_worldTime@@3MA`) the race's world clock went 2.58 s (342.2 s wall) ->
  118.52 s (462.6 s wall): **0.96x real time**. The boot is faster too (main menu at ~124 s instead of ~128-160 s).
- **`--sample-float SYM|0xVA`** (repeatable) prints that dword as a float at each `--sample` interrupt (one stop
  per 10 s): the cheap way to measure guest speed (the world clock `?g_worldTime@@3MA`, 0x60EA20 in the original).
  Per-frame `--break`s keep the stub busy so the timed sample never fires; the floats are then printed at a break
  stop once per `--sample` interval instead.
- **`--count-silenced`** (mvploop44): a silenced stub keeps counting its hits, `inc` on the first dword of
  its name string, which mvplink puts in `.data` since mvp_44. At the end the run prints one
  `census <hits> <first_s> <silenced_s> <name>` row per trap that was hit. `build/agent_mvploop44/census.py`
  makes the table (`build/reports/trap_census_race.txt`). Older links fault on the first silenced stub,
  because their strings are in `.rdata`.
- Debugging a silenced trap: a `--break` on the trap's own map name still works (the stub start is patched, the
  breakpoint sits on it), but the trap's hit count stops at N. Use `--silence-traps 0` to see every hit.
- **`--no-key-shots`**: no PrintWindow screenshot at each key-down. At full guest speed the ~0.5 s UI stall it
  causes stretched a 0.15 s (even 0.05 s) d-pad tap into the menu's auto-repeat: the main-menu `down` went from
  WORLD TOUR to DRIVER DETAILS (r1/r2, shots 043045_221, 044023_198). With `--no-key-shots`, `down*0.1` moves one
  item (r3). Use it for every run with silenced traps.

### Breakpoints slow every block on their page (mvploop33)
- **A QEMU (TCG) breakpoint makes every translated block on its 4 KB page one instruction long.** Hot code that
  shares a page with a breakpoint runs ~40x slower, even though the breakpoint itself never fires.
- The case: with `--map`, xemurun set bps on the kernel exports KeBugCheck, KeBugCheckEx and HalReturnToFirmware
  (0x80015299), and on the IDT fault handlers. HalReturnToFirmware shares page 0x80015000 with
  KeStallExecutionProcessor (0x800153A0, a calibrated `sub eax,1; jnz` loop, scale [0x8003AFF0] = 0x16F per us).
  XNetStartup's NIC PHY reset (NicInit -> kernel PhyInitialize, called from main's LoadStep case 10 via
  CNetSession::Func_FC5D0 -> CXNetLink::Connect -> NetConnStartup -> XnInit) stalls 6000 x 550 us. It took 44-67 s
  in our runs and 1.1 s in the original's, because runs of the original (no `--map`) set no kernel bps.
  This was the "30-60 s black screen before the first movie" of every MVP run since mvp_boot.
- Fix (tools/xemurun.py): `HOT_KERNEL_EXPORTS` = KeStallExecutionProcessor. No kernel or IDT bp goes on that page
  (logged as `no bp on HalReturnToFirmware ...`). `--no-kernel-bps` drops all of them.
  - Result: PhyInitialize 1.2 s, first-movie anchor at 8.4 s (was 59.3 s). The original's is at 5.8 s.
- The rule for any new `--break`: avoid kernel pages that hold busy loops, and per-frame breaks in hot pages of
  game code: the slowdown hits the whole page, not just the hits.

### The standard race route (2026-10-09): `tools/macros/race_start.keys`
- **Use this for every run that needs a race.** It is a human recording, made on the original, of boot → intro skip → LOAD PROFILE (PROFILE 1) → main menu → single event → car → race start.
- The last anchor is the race start, 0x1674B0 (our build: `?EntityMgr_ResetPlayerFlow@@YAXPAX@Z`). Drive from it with `--macro-then-keys '+3:rt*60'` (RT = accelerate). Arm breakpoints with `--macro-then-break`; they are timed from the race start, never from the wall clock.
- **Race start:** ~39 s on the original, ~78 s on our build (round 30's b1). The old timed-key route took ~385 s and ~340 s. It also stalled when the attract movie swallowed menu keys.
- **Pinned HDD:** since 2026-10-09 21:12, `C:\Tools\xemu\hdd_macro_base.qcow2` is a profile past its first race (SHA-1 017195ad…), so there is no race-training video. The old base is `hdd_macro_base_v1.qcow2` (8d648545…).
- **Anchor translation:** anchors are original addresses. On our build xemurun translates them through `ORIG_ANCHOR_SYMS` (the default anchors plus the race start) and maps `screen=0x559390+OFF` to `?g_screenMgr@@3VCScreenMgr@@A+OFF`.
- **Profile loading on our build works:** replay passed LOAD PROFILE → "Load successful" → main menu. Round 15's 0x68980 fix still holds.
- **Muted, no focus stealing (user request, 2026-10-09):**
  - xemu starts with `SDL_AUDIODRIVER=dummy`: no sound, and guest audio timing is unchanged. `--audio` plays sound.
  - Key presses no longer call SetForegroundWindow; `--focus` restores it.
  - A replay of race_start.keys without focus reached the race at 32 s and drove at 119 mph.
- Closing xemu during a recording is a clean end: `xemurun.run` turns the GDB connection reset into `end: xemu closed the GDB connection`.
- The recorder keeps the last event as its checkpoint. A trailing `screen 0x0` (a screen clear) must be replaced by the real checkpoint by hand, as was done for 0x1674B0 here.

### Cursor steps: state-driven menu selection (mvploop34, 2026-10-09)
- **Problem.** Under host load xemu's input timing drifts both ways: a timed d-pad tap is sometimes lost, sometimes
  counted twice (the main-menu `down` landed on MULTIPLAYER, build/xemurun/runs/20261009_230743_b3_mvp/127.png).
  START/A can be resent (a lost confirm leaves the screen unchanged), a d-pad tap can't.
- **Step form** (a .keys token, a chain step of its own): `~[T:]MEM==V:KEY[*HOLD]`.
  - T s after the previous step fired (default 0.3 s after its last key), xemurun halts the guest (the `halt()` used
    by `--arm-at`), reads MEM, and resumes it.
  - Not V: tap KEY (`up/down/left/right`, hold default 0.1 s) if the value is below V, its opposite if above
    (overshoot), then read again 0.4 s after the tap ends.
  - V on two reads 0.4 s apart: the step fires; the `+T:key` entries after it count from then.
  - At most 12 taps (`CURSOR_TRIES`), else `MACRO STALLED at step K (cursor ...: still X after 12 taps)`.
  - No resend timer runs into a cursor step; the confirm after it keeps the usual resend.
  - `MEM = [screen=]BASE[+0xOFF][@0xFIELD][/SIZE]`, SIZE 1/2/4 bytes (default 4). BASE is 0xVA or a map symbol.
    On our build the original's g_screenMgr 0x559390 becomes `?g_screenMgr@@3VCScreenMgr@@A`, as for the screen
    anchors.
- **Main-menu cursor** (C_vt_003ABFEC at g_screenMgr+0x0; Func_78160 0x78160): word **+0x14** = position (0 WORLD
  TOUR, 1 SINGLE EVENT, 2 MULTIPLAYER, ...), word +0x16 = count (5), dword +0x10 = sub-state (1 = the menu).
  - Original: 0x5593A4. Ours (mvp_33): 0x454264 (= g_screenMgr+0x14; same layout).
  - Found by a per-frame break on 0x78160 with `--dump 0x559390:8` across two downs: 0 → 1 → 2
    (run 20261009_231315_b3_mvp).
  - No other screen on the race route takes a d-pad press: they are all START.
- race_start.keys step 8 is `~2.20:screen=0x559390+0x0@0x14/2==1:down*0.10`, then `+1.00:start`.
  - At `+0.30` that START was lost twice: the step's PrintWindow shot stalls xemu's UI thread ~0.5 s, the same
    mechanism as mvploop10. Give the first key after any step ≥ 0.9 s.
  - The old file is `tools/macros/race_start_timed.keys`.
- **Verified:**
  - Original: 3 of 3 replays of the final file that ran to the end reached MACRO DONE (r5 46.1 s, r7 50.1 s; the
    scratch copy r2 38.2 s). r6's xemu was killed at 32 s on race LOADING by another run sharing xemu.pid (now
    per port). Overshoot test r3 (three timed downs → 3): `up`, `up`, read 1 twice, MACRO DONE.
  - Ours (mvp_33): 2 of 2 MACRO DONE (r4 37.9 s, r8 83.1 s under heavy load with seven START resends). Every
    cursor step needed exactly one tap.

### Input macros (2026-10-08; in use since 2026-10-09)
Goal: a human plays the menus once (main menu → Single Event → car pick → race start), and later runs replay it
reliably instead of blind timed presses.

- **Fixed save state.** Macros need the same starting HDD. `--hdd FILE` boots from a fresh per-run copy of FILE
  (`C:\Tools\xemu\hdd_run.qcow2`), so saves made during a run never change FILE. With `--record`/`--keys-file`
  the default is the pinned `C:\Tools\xemu\hdd_macro_base.qcow2`: a copy of `hdd_work.qcow2` taken 2026-10-08
  22:25 (SHA-1 8d648545…), which **holds a profile** saved by an earlier original-game run. With it, the title
  → START → START route goes to DRIVER DETAILS / **LOAD PROFILE** (PROFILE 1/2/3; 0x68980), not NEW PROFILE.
  Without `--record`/`--keys-file`, runs still use the toml's `hdd_work.qcow2` as before (`--hdd work` forces
  that). The .keys header records the base.
  - **Making a new base (2026-10-09):** `--keep-hdd FILE` (xemurun and xemurecord) copies the run's HDD to FILE
    once xemu exits.
    - Close xemu from its window, so qcow2 metadata is flushed.
    - Refuses the pinned base path; pin a kept image by hand: keep the old base as `hdd_macro_base_v1.qcow2`, then
      swap it, only while no agent run is starting.
    - A profile that has finished one race skips the unskippable race-training video, so races start earlier.
- **Anchors.** Every key press is timed from the latest anchor, never from the wall clock:
  - **screen changes:** a Z2 write watchpoint on `g_feCurrentScreen` (our build `?g_feCurrentScreen@@3PAXA`, the
    original 0x557A70). Every activation writes it (CScreen::MakeCurrent 0x6FC90 and the inlined
    SetCurrentScreen), and the value is the screen object, so it is the generic screen anchor. It is written as
    `@screen=?g_screenMgr@@3VCScreenMgr@@A+0x37f8[:N]`, labelled from screenmgr.h (`m_s37F8 C_vt_003AC06C`).
    - Each change writes 0 first, then the screen: those `screen=0x0` events are dropped, because no key follows
      them.
  - **pop-ups that are not screen changes:** breakpoints on Func_EE710 (title), Func_CE2B0 (name keyboard),
    Func_D0890 (yes/no box), Func_77DC0 (main menu), plus `--anchor SPEC`.
  - Both kinds work in the replay chain: `@SPEC:N` = the Nth (debounced) hit after the previous step fired.
- **Recording:** `python tools/xemurecord.py build/mvp/default.retail.xbe --out build/macros/NAME.keys`
  (= `xemurun --record FILE --skip-traps`; other xemurun options pass through).
  - It polls `GetAsyncKeyState` for the ten mapped keys only (Return, A, B, X, Y, the arrows, Backspace), and only
    while an xemu window is in the foreground. It installs no hook.
  - It rewrites the .keys file after every key and anchor. Only anchors followed by keys are kept, plus the last
    one (the checkpoint). Hold times are recorded too (at least 0.1 s).
  - At each anchor it saves a PrintWindow shot of the xemu window to `build/macros/NAME/NNN.png`. Sampling is off
    and the timeout is 7200 s. Stop it by closing xemu or with Ctrl-C.
- **Replay:** `python tools/xemurun.py build/mvp/default.retail.xbe --keys-file build/macros/NAME.keys --skip-traps`.
  - Each step waits for its anchor. If the anchor has not fired 60 s (`--macro-timeout`) after the previous step's
    last key, the run prints `MACRO STALLED at step K (anchor X #N; H hits so far)`, takes a screenshot, kills
    xemu and exits with code 3. The first anchor gets `--macro-first-timeout` (300 s) from the start.
  - When the last anchor fires, it prints `MACRO DONE`. Then:
    - `--macro-then-break SPEC` (repeatable) sets --break-style breaks;
    - `--macro-then-keys +T:key,...` presses more keys, with T counted from that last anchor;
    - `--macro-then-stop` ends the run.
  - `--keys` may add absolute `T:key` presses, but no `@`/`+`.
- **Self-tests (2026-10-08):**
  - Replay: `build/macros/selftest_profile.keys` (the mvploop10 NEW PROFILE route) on the pinned HDD fired the
    title anchor at 142.8 s, then stalled cleanly at step 2, Func_CE2B0, 60 s after its last key. The screen was
    LOAD PROFILE, because of the profile on the HDD. That is the expected result, and the stall path works.
  - Recording: driven by posted keys, a 300 s run saw the screen watch and the bp anchors, saved a shot of each, and
    stopped cleanly.
    - Screens seen: m_s0BFC (51 s), m_s37F8 ×3 (movies), m_s31E4 (title, 125 s, with Func_EE710), m_s3184, and
      m_s17D8 after the two STARTs. Then Func_D0890 fired 6 times; the posted A did not reach the main menu.
    - **Open question:** that recording caught 2 `a` presses although nobody typed (182 s, 183 s). xemurun had
      made xemu the foreground window with SetForegroundWindow. The posted WM_KEYDOWNs may set the async key state,
      or someone pressed A. Check this before relying on the recorder. A real recording has no posted keys, so it
      is unaffected either way.
- **Left to do:** a positive replay to Func_77DC0 on the pinned HDD (route through LOAD PROFILE → PROFILE 1);
  a real human recording to race start; resolving the open question above.

### Live memory watch: `--mem-watch` (2026-10-17)

- `--mem-watch EXPR[:TYPE[:LABEL]]` (repeatable), `--mem-watch-file`, `--mem-watch-sheet N`, `--mem-watch-base`,
  `--mem-watch-hz` (default 4). The parsing, the sampler and the viewer are in `tools/memwatch.py`; `play.py --watch`
  passes them through. User guide: `docs/PLAYING.md` "Watching memory while you play".
- The stub takes one client, so the sampling runs in xemurun's loop: `halt()` (the guarded interrupt), every watch
  read in that one stop through a per-stop cache of 0x100-byte blocks, `resume`. A stop that turns out to be a real
  event is left to the event handler, and the sample is taken on the next pass. Output:
  `build/memwatch/live_p<port>.json` (rewritten each sample, read by `memwatch.py view`) and
  `build/memwatch/<ts>_p<port>.log` (a line per change, then the pause statistics).
- **Cost, measured on the original (b3.xiso, port 1261, 2026-10-17):** at 4 Hz, 395 stops of 2.6 ms mean, p95
  4.9 ms, p99 6.3 ms, max 7.7 ms. At 20 Hz, 1,475 stops of 2.7 ms mean with one 307 ms outlier. `g_frameCount`
  (0x4A1EB4) at t=75 s was 2,746 at 4 Hz and 2,728 at 20 Hz, so the sampling caused no measurable slowdown.
- While the kernel loads the XBE, every guest read fails (E14) for a few hundred ms (t of about 1.2-1.4 s). A watch
  is therefore logged as unreadable only after 0.5 s.

### RNG inventory and `--seed-rng` (2026-10-10)

- **Inventory:** `tools/rng_states.json` lists 13 global `CRandom {int a, b}` states (original VAs, plus our
  decorated map names). The game's own init stores `0xFD462907 / 0x02B9D6F8` at 24 sites; `--seed-rng` writes
  that pair. Many more `CRandom`s are object members (e.g. `[ebx+0x550]`, `[eax+0x390]`); they are not pinned
  and did not need to be, since they are re-initialised the same way each race.
- **Use:** `--seed-rng step11+1.8 --seed-rng step12+0.3` with `tools/macros/race.keys` pins every state before the
  race load and again just after it, because the load re-seeds some of them. `--peek WHEN:[*]ADDR[@0xOFF][:N]` logs
  memory at a moment, for example racer positions.
- **Measurement on the original** (race.keys, b3.xiso, one-lap poke). The runs logged every
  `UpdateRaceResults` hit (0x18E890) with the world time, the six racer positions, `g_aiRandom` and
  `g_trafficRandom`. Scripts and outputs are in `build/agent_rng/` (`cmp.py`).
  - **Unseeded** (base1 vs base2): racers diverge at world time 0.83 s. A rival is 0.28 m off by 5 s and 8 m off
    by 10 s. Traffic differs too.
  - **Seeded** (seedC1 vs seedC2): racers and traffic are bit-identical up to world time 10.79 s. Both RNG states
    stay identical until 13.1 s (traffic) and 26.9 s (AI). After that the racers drift apart by a few metres, and
    by tens of metres after 60 s.
  - **Cause of the remaining drift:** it starts *before* any RNG state differs, so it is input timing.
    xemurun presses keys by wall clock, and the boost press lands on a different frame each run. The changed
    positions then feed different RNG draws.
- **Conclusion:** seeding removes RNG noise from the start of a race. Full repeatability would also need input
  pinned to game time, for example keys timed from `g_worldTime` instead of from the wall clock. The 14th
  state an earlier draft pinned (`0x478A10`, `21520ff2 deadf00d`) is not an RNG; poking it changed the race from
  frame 1, so it was dropped.

### Game-time events (agent 51, 2026-11-28)

The original's inputs, pokes and shots used to fire on the wall clock (seconds after an anchor), the port's on game
steps, so a race was never at the same moment on both sides. xemurun now also runs them **on game time**, at the
point where the port's test script runs (port/platform/testscript.cpp: the end of a Swap, before the next
simulation step polls the pads):
- The stop: a write watchpoint (`Z2`) on g_game.randomB **0x4D1FDC**, which CB3Game::Update 0x165F0 writes first thing
  every Swap (the per-Swap generator step, the store at 0x16617; the stop reports EIP 0x1661D). Other writers of it
  (the front end's random picks) are told apart by EIP. One stop per Swap, armed from the earliest event's base
  step and removed when every event is done (`game-time events done (N stops); watch removed`). A map build (MVP)
  has no fixed point there: it falls back to stops on the race clock's own writes (once per simulation step; the
  race step is then the value the previous write left).
- The race step `rS` = g_worldTime 0x60EA20 (= g_raceClock.m_time) x 60, rounded, counted once a reset of that clock
  has been seen (`race clock reset (a -> b): race steps count from here`), exactly the port's `racestep`. Give the
  events a base step before the race load, so the reset is seen.
- WHEN forms (`--poke`, `--poke-repeat`, `--peek`, `--seed-rng`, `--shot-at`, and the new `--snap-at`):
  - `[stepK+]rS` the first Swap at race step S; `rS+N` N Swaps later (the port's `frames N` after `wait racestep>=S`;
    the clock stands still while paused, Swaps go on);
  - `stepK+fN` N Swaps after the Swap in which chain step K's anchor fired (the port's `frames N` after
    `wait screen=..`): finish cards, results;
  - `--poke-repeat [stepK+]rS-rS1/1:MEM=V` a pin, written on every Swap while S <= race step <= S1 (also while paused);
  - `--poke-repeat stepK+T0-END/swap:MEM=V` a pin written on every Swap from T0 s after step K until END = T1 s or
    `rS` (`r0`: the race clock's reset), for the front end before a race;
  - `--peek [stepK+]rS-rS1/P:SPEC[:N]` a log line every P race steps;
  - `--shot-at [stepK+]rS[+N]/COUNT/EVERY:NAME` / `stepK+fN/COUNT/EVERY:NAME`: COUNT shots EVERY Swaps apart (the
    port's `shot NAME COUNT EVERY` counts frames). The guest is stopped for the shot: xemurun waits 0.3 s for the
    window, then PrintWindow. **xemu shows a Swap's frame two Swaps later**, so the port's shot at Swap X pairs
    with xemurun's at X+2 (measured: race step 540, the port's shots 0 / 2 / 4 matched xemu's +2 / +4 / +6);
  - `--snap-at [stepK+]rS[+N]:0xVA:0xLEN:NAME` saves guest memory to NAME.bin in the run directory (e.g. the port
    script's `dump` range 0x3B2360:0x3A6CA0, to diff the two builds' state at one step).
- Cost: one stop per Swap is ~2-3 ms; ~6000 stops over a race scene's front end, training video and 10 s of race
  (the watch is armed from the car select). With one simulation step per Swap (below) a slower guest changes nothing.
- **Determinism, measured**: two runs of the same race macro (race.keys, RT held from before the load, the event-car
  generator pinned, one step per Swap) gave bit-identical positions of all six race cars at every 6th race step up to
  step 1000 (two runs at once, ports 1351 / 1352). With the old per-step clock stops (the earlier
  draft of this) two runs parted at step 780; agent_rng's wall-clock runs at ~650 (10.8 s).
- **One step per Swap on the original**: CFrameTimer::Update 0x1B58E0 returns the minimum steps when its mode
  (g_frameTimer 0x4D5338 +0) is 0; CB3Game::Update writes the mode every frame from `stepNormal` (3) -> `stepSaver`
  (1), so `--poke step1+2:0x4D5390=0` (stepSaver = 0, scenes.toml macro `fixed_steps`) makes the original run one
  simulation step per Swap (two in the 30 Hz mode) whatever xemu's speed, as the port's virtual clock does; its
  per-Swap code (g_feRandom, the sound service's generators, the crash cameras' Tick) then runs as often per step as
  the port's.
- Pad 1 in memory: the keyboard pad's presses land on whatever frame xemu's USB polling gives them. For a press on a
  counted Swap, port 0 (CInput 0x4AE20C) takes the same stand-in handle as pad 2 (agent 49, port-testing.md "A second
  controller on the original"): `xemu_pad1_mem` pins, then wButtons 0x4AE218 / A 0x4AE21A / RT 0x4AE221 are plain
  game-time pokes (`xemu_pad1_*` macros). m_input keeps the keyboard's last state until the first write.

## Smoke test (`tools/smoketest.py`, 2026-10-10)

An agentless regression check: it runs the MVP build in xemu through `tools/xemurun.py`, judges the run from
`run.log` by itself and writes a report. No model is needed to run or read it.

```sh
python tools/smoketest.py --profile boot|race|loop [--link build/mvp_82c] [--xiso C:/Tools/b3_mvp_22.xiso] [--port 1246]
python tools/smoketest.py --profile race --original          # same route on C:/Tools/b3.xiso, milestones by VA, no goldens
python tools/smoketest.py --profile loop --analyze build/xemurun/runs/<ts>_b3_mvp_22   # re-judge a finished run offline
python tools/smoketest.py --record-golden build/smoke/<ts>_<profile>                   # goldens from a PASS run
python tools/smoketest.py --profile boot --dry-run           # print the xemurun command
```

- **Exit code:** 0 PASS, 1 FAIL, 2 infrastructure error (no map or xiso, xemurun left no run.log, ambiguous symbol).
- **Output:** a table on stdout and `build/smoke/<ts>_<profile>/{report.json, summary.txt, xemurun.out, shots/}`. The
  `--link` default is the newest `build/mvp*` that has a `default.map`; `--build` runs `tools/mvplink.py --out <link>`
  first. xemurun patches the XBE into `--xiso` itself, so no separate image step.
- **Profiles** (route = `tools/macros/race_start.keys` on the pinned HDD, `--skip-traps --silence-traps 20 --no-key-shots`):
  - `boot` (~35 s): title, profile loaded (macro step 7), main menu (step 8). Stops after the main-menu shot.
  - `race` (~240 s): keys = the user's recording `tools/macros/race.keys` (`keys_file`), not race_start.keys. Race 1
    start (macro step 13/13, the main-menu cursor step counts), `EntityMgr_StartRace` #2, the 1-lap poke `step13+3`
    (`--poke stepN+T`: T s after macro step N starts; N is xemurun's number, = the file's `# step` label + 1 after
    the cursor line), RT held + 2 boosts, `Func_61FC0` #1 (the finish builds the results request). Shots at race
    start, race+30, race+94 (inside the first boost) and finish+30.
  - `loop` (~430 s, was ~800 s; user recording `tools/macros/loop.keys`, replaces round 82's guessed A presses): race 1
    and race 2 both run one lap with the same inputs (RT from the intro step, boosts at +22 s and +91 s; pokes
    `step13+3` and `step23+3`; race 2's RT hold is 200 s, as 145 s let the car stop before the finish; each race step
    ends with a no-op `back` tap so xemurun does not resend the boost A presses onto the results screens). On the
    original (2026-10-10): race 1 finish 198 s, autosave 207, points 211, breakdown 221, race 2 load 238, finish 400
    (PASS). On mvp_82c the race profile and loop faulted intermittently (`#PF` cr2=1 in
    `CHudSprite::SetText` from `CB3HUDSpeedo::Update`; cause found and fixed in round 83: swapped SetBarSlot
    arguments, the loop passed twice on mvp_83b and its golden was re-recorded; the loop's shots are absolute
    `20:5` since `race+` counts from race 2); and the post-race screens (results, ABE3C, autosave box, BURNOUT POINTS, TAKEDOWN BREAKDOWN, select
    flow) are advanced by the recorded START presses. Milestones: `C_vt_003ABE4C::Activate` (AUTOSAVE),
    `Func_76430` #1 and #2, `EntityMgr_StartRace` #4 (race 2 loaded), `Func_61FC0` #2 (race 2 finished). Shots of
    race 1 HUD/boost/finish, RACE RESULTS, autosave, points, breakdown, race 2 HUD and finish.
- **Milestones** come from the log, never from a model: the macro's own lines (`macro step N/12`) and `--break` hits
  (`BREAK <fn> #N`, logged with `--break-log 8`, so the run continues). The tool resolves the profile's symbol prefixes
  against the link's map (`?Func_61FC0@@` etc.; ambiguity is an infrastructure error) and passes original VAs with
  `--original`. Each has an expected run-clock time and the window `[0.7e-10, 1.4e+40]` (`--tolerance` widens it).
  Gotchas found while calibrating (mvp_82c): `EntityMgr_StartRace` also fires once at boot (hit #1, 7.5 s) and once in
  the post-race flow (#3); `CRacer::Retire` fires for every rival too, so it is no finish marker; `Func_61FC0` is
  `?SetupFrontEnd@@...` at the same address in the map. Macro step 7 shows the DRIVER DETAILS box still sliding out,
  the main menu is step 8.
- **FAIL when:** any `FAULT`, `KeBugCheck*`/`HalReturnToFirmware code=`, `STOP`, `MACRO STALLED` or `stopped at trap` line;
  xemurun exits non-zero or reaches its timeout before the last milestone; a milestone is missing or outside its
  window; more silenced traps or distinct trap names than the golden run + margin (`--max-silenced`, `--max-traps`);
  or a trap name the golden run did not have. Only traps up to the last milestone + 3 s count (what runs after
  depends on when the run was stopped). A legitimate new trap: `--record-golden ... --merge-traps`.
- **WARN only:** screenshots. One timer shot per checkpoint (milestone + delay, or the macro's own shot on that line)
  is cropped (top 60 rows = window bar), downscaled with BOX and compared with `tools/smoke_golden/<profile>/<name>.png`
  (64x48, ~6 KB, our own emulator frames, committed): mean absolute difference (threshold per checkpoint, 0.20-0.35;
  the front-end backdrops change between runs: two good boots differ by 0.04-0.13) and a brightness-histogram distance,
  plus sanity (all black / one flat colour). Black shots (xemurun drops them) are a WARN too.
- **The run is stopped by the tool** once the last milestone and its checkpoint shots are in the log (it kills the
  xemurun it started with `taskkill /T`, then the xemu pid from the log if still alive), when a fault was seen
  (after 4 s), or at the hard deadline `--timeout + 90 s`. No unbounded waits. xemurun never leaves xemu behind
  (checked after every validation run).
- **Validation (2026-10-10, mvp_82c, port 1246):** boot PASS (main menu at 30 s), race PASS (finish at 202-206 s),
  loop PASS (race 2 finished at 766 s, 19 silenced, 44 distinct traps, no fault). FAIL demonstrations: `--timeout 12`
  (three MISS, "timeout before the last milestone"), `--add-milestone neverhit=?Func_61FC0@@:1` (MISS), a synthetic
  run.log with FAULT / KeBugCheckEx / MACRO STALLED (`--analyze`).

### Worktree MVP builds need the XCU snapshot (esc655, 2026-11-11)

- mvp_1111 (linked in a junction-free worktree of d2bb0ab8) faulted at boot in `___ascii_stricmp(NULL)`; xemurun's
  `bt` lines gave `CTexDict::Find` <- `FxInit17EE00`, and `--peek` showed `g_streakDefs[1..23].name` (0x4182A0 +
  0x80k) = 0. The original file has 0 there too: the .CRT$XCU static initialisers write them, and mvplink restores
  them from `build/mvp/xcu_snapshot.bin`, which the worktree lacked. mvplink skipped the overlay silently (link
  log: `blobs:` stats without `xcu_ptr`/`xcu_bytes`, `xcu src-global initialiser: {}`). Now it also looks in the
  main checkout (`repo_paths.INPUT_ROOT`) and stops when none is found. Check that line in any MVP link log.
- Debugging recipe that found it in 6 runs of 6-15 s each: the fault's `bt` names the caller; `--break` on the
  set-up functions (`CB3EffectsManager::Construct`, `CStreak::Init`) with `--break-log 3` shows which object was
  set up; `--peek 4:<va>:1` (repeatable) reads the table entries before the fault. Note map VAs in an MVP map
  are not `VA - 0x3F0000` for the data sections: read the address from an instruction (`--break` registers or
  xbedis of the caller) instead.
- Two more MVP-only bugs found by the next race run: esc598's `g_kXXXX__opaque` renames (ltcgfull-only) became 25
  zero-filled constants in the MVP (mvplink now sets `LTCGFULL_NO_OPAQUE=1`), and mvplink's by-address
  "src-other-name" alias joined `float Vec4LengthPlain(const CVec4 &)` (cdecl) to our thiscall `CVec4::Length`
  (FxTrailSparks `#GP` on a misaligned `movaps [ecx]` at race+25 s); aliases now need equal conventions.

### Comparing a global MVP vs original with `--peek` (esc656, 2026-11-14)

- The recipe that found the red sun (SetupFlareA 0x32DC0, batches/esc656.md) in three 110 s runs: take the
  smoketest command from `smoketest.py --profile race [--link L | --original] --dry-run`, drop the breaks and the
  1-lap poke, set `--timeout 110`, and add `--peek race+20:<addr>:<dwords>` per global. On the original `<addr>` is
  the VA (`0x4D9220`); on an MVP build it is the map symbol (`"?g_flareSunA@@3UCVec4@@A"`, a member as
  `"?g_environment@@3VCEnvironment@@A@0x70"`: `@0xOFF` is the offset). The values at a fixed race time are stable
  enough to compare bit for bit when the global does not depend on the car's position (colours, environment
  entries, tunables).
- Two runs must not share an `--xiso`, even on different ports: the pid file and the HDD copy are per image, so the
  second run kills the first's xemu ("no GDB stub on port ..." in the first log). Run the peek run and a
  smoketest of the same build one after the other, or give one of them its own image.
- `--shots` is `race+START:EVERY` (one period); a list such as `race+0:20,25` raises a ValueError after the macro.
