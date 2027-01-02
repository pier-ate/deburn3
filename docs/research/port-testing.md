# Port testing: tools/porttest.py (agent 41, 2026-11-26)

One command checks the PC port (deburn3) against the original game (xemu) and against itself. It packages what
the earlier agents each built under build/agent_portNN/ (scripted input, deterministic runs, screenshots, state
hashes, xemu side by side) into committed tooling, with the ideas from takedawn's testing approach
(pc-port-gaps.md "Testing"): named scenes, waits anchored on the game's own events, golden screenshots with
EXACT / CLOSE / FAIL verdicts, neighbouring-frame windows, masks, a determinism mode, movies against FFmpeg,
frame-time statistics and unit tests of port pieces.

Files:
- `tools/porttest.py`: the runner, comparisons and report.
- `config/porttest/scenes.toml`: scenes, their port scripts, compare thresholds, masks, KNOWN differences,
  options, movies, units.
- `config/porttest/xemu/*.keys`: the original's macros (tools/xemurun.py `--keys-file`).
- `port/platform/testscript.cpp` + `port/include/port/testscript.h`: the port side (`$B3_TESTSCRIPT`,
  `$B3_EVENTS`, `$B3_FRAMETIME`).
- Outputs (never in git: game imagery): `build/porttest/runs/<stamp>_<tag>/<scene>/`, references in
  `build/porttest/refs/{baseline,xemu}/<scene>/`, the report `build/porttest/report/index.html` + `summary.json`.

## Commands

```sh
python tools/porttest.py list                                  # scenes, suites, shots
python tools/porttest.py init                                  # copy the pinned saves (build/porttest/hdd/saved1)
python tools/porttest.py unlock --against both --exe ...       # the unlocked profiles, port + original ("Unlocks and forced results")
python tools/porttest.py baseline --full --exe build/port/deburnNN.exe     # the port's own references
python tools/porttest.py check --full --exe build/port/deburnNN.exe        # = run --against baseline (regressions)
python tools/porttest.py run --full --against both --exe ...   # baseline + the original; --quick = 3 scenes
python tools/porttest.py xemu --full --jobs 2 --port 1341      # the original's references (never port 1250)
python tools/porttest.py determinism --scene race              # the same scene twice: shots + state must agree
                                                               # (--env B3_RNGLOG=1 / B3_STEPLOG=a-b / B3_STATEDUMP=f:
                                                               #  diagnostics in both runs)
python tools/porttest.py options [--scene race] [--option frame_rate ..]  # option off vs on: game state must agree
python tools/porttest.py movies                                # XMV playback vs FFmpeg's decode of the same file
python tools/porttest.py timing [--real] [--refresh 144]       # frame-time statistics ($B3_FRAMETIME) + hitch list
python tools/porttest.py pacing [--selftest] [--rates 180,120] # real clock + VSync: FRAME RATE alphas on the rate grid
python tools/porttest.py units                                 # settings round trip, b3port.ini migration, key map, mixer
python tools/porttest.py saves --exe ...                       # save safety: save, quit, reload; damaged slot files ("Save safety")
python tools/porttest.py compare DIR_A DIR_B                   # two finished scene directories
python tools/porttest.py rescore build/porttest/runs/<stamp>_<tag> [--against both]   # compare a finished run again
                                                               # (after changing masks / thresholds / KNOWN)
python tools/porttest.py options build/porttest/runs/<stamp>_options   # re-score a finished options run
```

Note `check` always compares against the baseline only; use `run --against both` for both references.

`--exe` defaults to build/port/deburn3.exe (the user's play build; tests only read it) or `$B3_PORTTEST_EXE`.
A name without an extension is the Linux version, which runs in WSL (`build/linux64/deburn3-linux/deburn3`).
The game's windows are hidden (`B3_WINDOW_HIDDEN=1`, also for tools/onlinetest.py): nothing appears on the desktop or
takes the focus, and shots still work; `--show` shows them. `pacing` and `timing --real` always show theirs, because they
measure real presents. `--gfx headless` runs without any picture (no shots; state only). `--jobs N` runs scenes in parallel (each its own
HDD copy, B3_CACHE and working directory). Exit code: 0 when every run PASSes and no verdict is FAIL, 1 otherwise.

Every port run: `B3_AUDIO=null` (muted), a fresh copy of its HDD (empty, or a pinned save), its own `B3_CACHE`
(deleted after the run), `B3_INI=` (no settings file), the virtual clock with every deterministic aid
(`B3_FPS=0 B3_VCLOCK=1 B3_DVDSYNC=1 B3_AUDIO_NULLSYNC=1 B3_FIXEDTIME=1`, and `B3_CRASHSEED=0`: "Synchronised
intros, turntables and movies" below), `B3_STATELOG=60`, `B3_EVENTS=1`,
`B3_FRAMES` as a frame cap, `B3_HANGDUMP=20`, below-normal priority, a wall-clock timeout per scene
(`timeout_s`, default 420 s) and a hang check (no new log line for `hang_s` = 60 s: the port prints a line every
300 frames). Statuses: PASS (the script ran to its end), SCRIPT-FAIL (a wait / press / cursor timed out: the line
and the game's screen, task and menu-flow state are in the message), CRASH (the port's `deburn3: CRASH:` report),
TRAP (a link trap ended the run), FRAME-CAP, TIMEOUT, HANG, EXIT-n.
Movies play at their real length (the scripts skip the intro with A, as the xemu macros do), so a menu's backdrop
movie is at about the same frame as in the original's capture.

## The port side: event-anchored scripts (`$B3_TESTSCRIPT`)

port/platform/testscript.cpp runs a script at the end of every simulation Swap on the game's thread, so with the
virtual clock and the sync aids a scene does the same thing at the same frames every run, whatever the host's speed.
The full command list is in the file's header comment; the useful ones:

- `wait <conditions> [timeout N]`: every condition must hold. Conditions read the game's own state at its Xbox
  addresses (the port keeps the game's data there): `screen=+0x214` (g_feCurrentScreen 0x557A70 = g_screenMgr
  0x559390 + offset: the same names as xemurun's `screen=0x559390+0x214` anchors), `screenchanged`, `phase=5`
  (g_feScreenPhase 0x557A64: 2 entering, 5 ready, 3 leaving), `task=fe|race|split|online|boot` (g_game.current),
  `pause` / `nopause` (g_game.feLocalPlayer), `hud` / `hudhidden` (g_hudHidden 0x73BACA: crash / Impact Time
  cameras, replays), `racestep>=N` (1/60 s steps of g_worldTime since the last race start), `file:<name>` (a file
  opened since the step began, incl. movies), `mem:<va>/<size><op><value>`, `memchanged:<va>`, `after=N`.
- `press <button> until <conditions> [every N] [tries K]`: press-until-accepted. Presses again every N frames (90)
  until the conditions hold, at most K times (8), then FAIL.
- `cursor <va>/<size> <value> <dec> <inc>`: taps until a menu's own cursor reads the value twice (12 taps at most).
- (mm1) Port screens by name: `screen=mpchoice` is the merged main menu's LOCAL / ONLINE choice, and `mpchoice` in
  place of `<va>/<size>` (`cursor mpchoice 1 up down`, `mem:mpchoice==1`) is its cursor (0 LOCAL, 1 ONLINE).
  **Every scene runs the original main menu** (`B3_CLASSIC_MENU=1`, so the paths compare with xemu and the
  baselines) unless it sets `classic_menu = 0` (mp_menu, pc_settings_fe, pc_renderer; tools/onlinetest.py's instances) for the port's
  own menu, which players always get; there DRIVER DETAILS is row 3 and MULTIPLAYER leads to the choice.
- `shot <name> [N [EVERY]]`: `shot_<name>.png`, or a window of N shots EVERY frames apart (`shot_<name>.<i>.png`);
  comparisons take the best-matching pair.
- `mark <name>`: splits the run into named parts (state lines are compared per mark).
- `pin <va>[/size] <value>` / `unpin <va>|all` (agent 46): a write repeated after every Swap until unpinned (the
  forced results; `unpin` logs on how many Swaps the game had changed the value).
- `peek <va>[/size]` (agent 50): logs the value (hex, unsigned, float), e.g. a clock to anchor a scene on.
- `hold <button> [pad N] <frames>` / `release`, `poke`, `hash <name> <va>:<len>,..`, `dump <name>` (the data range
  0x3B2360..0x759000, for finding cursors: diff two dumps), `exit`.

Failing waits end the run with code 3 and `deburn3: script FAIL line <n>: <text> (<why>; frame, screen, task, flow)`.

`$B3_EVENTS=1` (on with a script) logs `deburn3: event frame F ...` when the screen (with its vtable), the task, the
menu-flow state (0x567174), the pause, the HUD flag or g_game.mode change, and `race clock reset` when the world
clock goes back. `$B3_EVENTS=2` adds file opens (and the movies) and the screen phases. This is how the scenes were
written: run once, read the events, anchor on them.

Cursors found this way (`dump` + a diff, build/porttest/runs/*/x_*): main menu word 0x5593A4 (g_screenMgr+0x14:
0 WORLD TOUR, 1 SINGLE EVENT, 2 MULTIPLAYER, 3 XBOX LIVE, 4 DRIVER DETAILS), SELECT MODE word 0x5595F2 (+0x214
+0x4E: 0 RACE, 1 TIME ATTACK, 2 ROAD RAGE, 3 CRASH), DRIVER DETAILS dword 0x559684 (+0x2F0 +4: 0 PROGRESS ..
6 EXTRAS), the pause menu word 0x5593E8 (+0x54 +4: RESUME, RESTART, AUDIO, CONTROLLERS, PC SETTINGS, QUIT), the
message box (g_widgetMgr+0x68F0 = 0x556820): word 0x55682A = 1 while a box is up, word 0x55682C its cursor
(0 = YES), word 0x55682E its row count; 0x550A98 follows whichever list has the focus.
Screens: +0x31E4 title, +0x3184 SELECT OPTION, +0x1810 NEW PROFILE keyboard, +0x0 main menu, +0x2F0 DRIVER DETAILS,
pages +0x1004 PROGRESS / +0x1030 REWARDS / +0x3294 RECORDS / +0x17D0 PROFILE / +0x1834 SETTINGS, +0x214 SELECT
MODE, +0x2340 SELECT OPTIONS, +0x2B8 SELECT CAR, +0x3304 JUNCTION SELECTION, +0x37F8 movies (intro, training,
loading), +0xBFC the fader / loading, +0xC14 a crash junction's intro card, +0xC0C race / crash start, +0x54 the
pause menu, +0xD90 the results over the crash / race, +0xD28 CRASH RESULTS, +0x3174 the autosave / SAVE PROFILE
prompt.

## Scenes (config/porttest/scenes.toml)

The first seven start from an empty HDD (world_tour, face_off and agent 46's scenes load the unlocked profile): NEW PROFILE without saving (autosave disabled), as agent 31's xsl.keys
does on the original, so both sides play a fresh profile (a fresh profile sees the race / crash training videos;
the scripts wait them out with `wait task=race timeout 12000`).

| Scene | Suites | Anchors and shots |
|---|---|---|
| boot | quick, full | intro skipped with A until `screen=+0x31E4` (title: shot 3 s after), START until `screen=+0x3184`, A until `+0x1810`, A until the box is up (`mem:0x55682A/2==1`), NO, the autosave box's cursor to YES, A until `screen=+0x0` (main menu: shot) |
| driver_details | quick, full | DRIVER DETAILS (`+0x2F0`), per row 0-6 the cursor (0x559684) and a shot of the info panel; rows 0-4 A until `screenchanged` (page shot), B until `screen=+0x2F0` |
| race | quick, full, options | SELECT MODE / OPTIONS / CAR (`+0x214`, `+0x2340`, `+0x2B8`), A until the screen leaves the car select, RT held from there, `task=race` (after the training video), race intro at `racestep>=60`, HUD at step 540 (agent 51: was 1800 + `hud`), START until `pause`, the pause cursor to PC SETTINGS, each PC SETTINGS page (DISPLAY, GRAPHICS, AUDIO, CONTROLS, GAMEPLAY; B cancels), START until `nopause`, step 2700 |
| pc_settings_fe | full | `classic_menu = 0`: main menu > PC SETTINGS and its five pages (port only) |
| mp_menu | full | (mm1) port only, `classic_menu = 0`, two pads: the merged main menu (six rows: `mem:0x5593A6/2==6`), PC SETTINGS and back, QUIT answered with NO and with B, MULTIPLAYER A until `screen=mpchoice`, LOCAL to SELECT MODE (0x55C460), B until `screen=mpchoice`, `cursor mpchoice 1`, the NTSC / PAL notice, A until SELECT GAMERTAG (`+0x684C`), B until `screen=mpchoice` (ONLINE selected), B until `screen=+0x0` (MULTIPLAYER selected), DRIVER DETAILS on row 3 |
| crash | full | SELECT MODE cursor 3, JUNCTION SELECTION (`+0x3304`), car, `task=race`, the intro card (`+0xC14`), A until `+0xC0C`, A until `racestep>=30`, RT, `hudhidden`, the score (`+0xD90`), A to CRASH RESULTS, A to SAVE PROFILE |
| road_rage | full | SELECT MODE cursor 2, options, car, `task=race`, the intro card (A at race step 105), HUD at step 640 |
| split | full | `B3_PADS=2`: MULTIPLAYER, RACE, P1 / P2 SELECT CAR (A on pad 0 / pad 1), both pads on RT, `task=split`, the card's A 40 frames after it, split HUD at step 540 (xemu: pad 2 by memory writes, agent 49 below) |
| world_tour | full | (agent 49) `hdd = build/porttest/hdd/unlocked`: SELECT OPTION, LOAD PROFILE, 'Load successful' (`mem:0x55682C/4==0x10000`: one row), CRASH NAV globe / map / Silver Lake's events, SELECT A COMPACT (RACE), the intro card, `win_race`, the finish card, RACE RESULTS. Was agent 15's save `saved1` and a HUD shot (the pacing scene still uses saved1) |
| face_off | full | (agent 49) the unlocked profile, the USA map's location cursor to LAKESIDE GETAWAY, FACE-OFF 1, `win_race`: YOU WON, FACE OFF RESULTS |
| x_* | explore | discovery scripts (dumps, many shots); not part of a suite |

The xemu macros (config/porttest/xemu): menu.keys (boot), driver_details.keys, race.keys, crash.keys,
road_rage.keys, split.keys, world_tour.keys, face_off.keys (and agent 46's unlock_gen, grand_prix, eliminator,
burning_lap). Their shots are `--shot-at stepN+T/3/EVERY:<name>` (a tools/xemurun.py option added for this: lossless PNGs
named in the run directory, `--stop-after-shots` ends the run). porttest crops the window capture to the guest
picture (the Windows 11 frame: 8 px sides, 31 px title bar; the 4:3 picture fitted in the client) and scales it to
640x480 before saving it as the reference.

## Verdicts

Per shot, after masks (zeroed on both sides), the best pair of the two windows:
- `mad`: mean absolute difference per channel (0-255); `over`: the share of pixels whose largest channel difference
  is above `tol`; `tile`: the worst 64x64 tile's mean difference.
- **EXACT** identical; **CLOSE** all three within the thresholds; **FAIL** otherwise; **KNOWN** a FAIL listed in
  the scene's `known` (baseline) / `xemu_known` (the original) with its reason; **SKIP** no reference.
- Thresholds (`[compare.*]`): baseline and determinism mad 0.5 / over 0.5 % (tol 16) / tile 4; xemu mad 14 /
  over 30 % (tol 40) / tile 45 (another renderer, bilinear-scaled window captures, the original's inputs on the wall
  clock).
- Masks: the EA Trax box and the prompt row under it (the box follows the music's clock: `[0, 380, 400, 92]`) on
  every shot, the main menu's scrolling line, the Driver Details ticker.
- Against a baseline from another build, `state_exclude` leaves out `widgets` and compares `ui` by its node count
  (port-side pointers in those hashes move with a relink); a front-end screen outside g_screenMgr (PC SETTINGS: a
  heap object) is compared as "heap".
- State (baseline / determinism / options): the `B3_STATELOG` lines of both runs, keyed by mark + world time (race:
  camera, race cars, traffic, car 0's position, the extra items, the 2D nodes, the widgets) or mark + g_frameCount
  (front end: screen, menu flow, lobby cars, 2D nodes, widgets), plus every `hash` line. Known noise: none since
  agent 50 (the race intro's camera for its first 4.1 s was the flow cameras' seed from the clock; `[[known_state]]`
  is empty now).
- Per-shot thresholds against the original: `xemu_thresholds = { shot = {mad = .., over = .., tile = ..} }` in a
  scene (agent 50), for synchronised 3D shots whose renderer differences exceed `[compare.xemu]`; each with its
  reason in the scene's comment.

## The report

`build/porttest/report/index.html`: one row per run (status, seconds, frames, the script's failure) and one per shot
(verdict, metrics, port / reference / difference x4 at 320x240); `summary.json` holds the same data. Images of each
comparison: build/porttest/report/img/<against>/<scene>/<shot>.{port,ref,diff}.png.

## Options on vs off ("options never change game results")

`porttest.py options` runs the options suite's scenes (race) once plain and once per `[options.*]` entry
(environment overrides: FRAME RATE 144, CRASH CAMERAS, both, AA 4x, widescreen, HUD 4:3, metric units) and compares
the state lines. FRAME RATE / CRASH CAMERAS must not change any state; render-only options (AA, widescreen, HUD,
units) may change only the 2D / widget hashes where they touch the HUD (listed per option as `fields` when needed).

## Movies

`porttest.py movies` plays the boot movies whole (no skip, `B3_XMV_FRAMES` unset) with `B3_SHOTEVERY=7`, finds each
movie's open in the `$B3_EVENTS=2` log (xmv.cpp reports XMVDecoder_CreateDecoderForFile as a file open), decodes the
same .xmv with FFmpeg (imageio-ffmpeg's binary; FFmpeg's own xmv demuxer + wmv2 decoder) at 640x480, and matches each
shot against the decoded frames in a window of ±4 around the expected one (30 fps from the open): best MAD and the
frame offset. A steady offset is fine (the first frame is shown a little after the open); a jump in the offset is a
skipped / repeated frame or a restarted movie (the bug class of the old jumping menu movie). Verdict FAIL when the
worst best MAD is above `mad` (6) or the offset jumps.

## Frame-time statistics (`$B3_FRAMETIME`)

`B3_FRAMETIME=<csv>` (port/platform/testscript.cpp, called after each present in device.cpp) writes one row per
present: `present,frame,steps,extra,t_ms,dt_ms,blanks` (QueryPerformanceCounter; extra = an interpolated FRAME RATE
frame; blanks = the vertical blanks the game asked that Swap to wait).
`porttest.py timing [--scene race] [--real] [--refresh 144] [--from <mark>]` runs the scene and prints presents / s,
simulation frames / s, game steps / s, p50 / p95 / p99 / max frame time, the share over 20 ms, the share of Swaps in
the game's 30 Hz mode (`blanks2_share`: the CSV's 7th column `blanks`) and `late_share` (a present that took more
than its own period, blanks x 16.68 ms, + 4 ms), from the scene's `timing_from` mark (race: `race_hud`) to the end.
- Without `--real` the run is unpaced on the virtual clock: it measures how fast this host runs the game
  (a throughput number for before / after comparisons of CPU-side changes), not pacing.
- `--real` drops the virtual clock and the sync aids and paces at `--fps` (59.94): this measures pacing. It is only
  meaningful with the window visible and the display awake: an unfocused or occluded window, or a sleeping display,
  throttles presents on this machine (the "slow while the display sleeps" of agent 36). Run it attended, nothing
  else heavy running (no xemu, no build), and compare runs made the same way.

`timing` also writes `$B3_FRAMETRACE` (frametrace.csv beside frametime.csv) and lists every present of the whole
run longer than `--hitch-ms` (25) with the script mark it falls in and its renderer parts (shader_compile, pipeline,
tex_create, ..., other), into timing.json too. Each run has a fresh `B3_CACHE`, so this is the first-use hitch list
of an empty cache; `--no-seed` makes it a cold first launch (see "The cache seed"), and a copy of the exe under a new
file name gives a cold driver cache too (AMD keeps its disk cache per executable name).

## Pacing check (`porttest.py pacing`, agent 47)

The virtual-clock suite cannot see FRAME RATE pacing bugs: its present clock is the present count. The 180 Hz
"looks like 60" bug of 2026-11-26 (pc-port.md "High refresh rate with VSync: extra frames bunched") computed the
extra frames' times from the CPU clock, which with VSync bursts a period's frames into the swapchain queue. `pacing`
runs the `pacing` scene (scenes.toml, suite `pacing`: World Tour from the pinned save, so no training video; RT held;
the window is the marks `pacing` .. `pacing_end` = race steps 300-1500, 20 s) on the **real clock with VSync**
(`B3_VSYNC=1`, `B3_FPS=59.94`, no virtual clock / sync aids), once per rate: the display's refresh (Windows
EnumDisplaySettings) and a rate below it (120 when the display is faster than 130 Hz, else half the display's, if
above 61). `--rates 144,120` overrides. Each run logs every present with `B3_INTERPLOG=1-4000000000` and
`$B3_FRAMETIME`.

Check (`pacing_analyse`): consecutive presented extra frames must be one rate slot apart in present time, i.e. their
alphas `(t - period start) / period` step by `(1 / rate) / (blanks / 59.94)`, across period boundaries too
(`alpha' + 1 - alpha`; a period is the Swap's vertical blanks, interp.cpp SimPeriod). A step within +- 25 % of that is
on the grid; a smaller one is a **repeat** (nearly the same picture twice), a larger one **uneven**. PASS needs at
least 100 pairs, 95 % on the grid and at most 1 % repeats. It also reports presents / s from the CSV (a WARN under
90 % of the rate: a host too slow, or the window hidden: pacing runs only mean something attended, with the window
visible and nothing heavy running, like `timing --real`). Runs one after another (never in parallel), ~1 min each.

`--selftest` adds a run with `B3_INTERPVSYNCNOW=1` (interp.cpp: the pre-fix VSync timing `t = now + 1 / rate`, a
test aid) at the display's rate, which must FAIL: the negative control. `porttest.py pacing <run dir>` re-analyses a
finished run (the `_old` run must FAIL there).

First result (deburn47, 180 Hz display, RX 9060 XT; build/porttest/runs/20261126_232721_p1):

| Run | on the grid | uneven | repeated | presents / s | alphas (a sample) |
|---|---|---|---|---|---|
| 180 Hz | 3588 / 3598 | 10 | 0 | 177.5 | 0.104, 0.271, 0.437, 0.604, 0.770, 0.937, 0.103 |
| 120 Hz (waits for its grid, VSync) | 2385 / 2399 | 7 | 7 | 119.2 | 0.188, 0.438, 0.688, 0.938, 0.187 |
| 180 Hz, old timing (selftest) | 0 / 2765 | 222 | 2543 | 179.8 | 0.989, 0.989, 0.989, 0.989, 0.926, 0.926 .. |

The off-grid steps on HEAD are rare and expected: a new schedule after a late game frame (`alpha -> 0.0000`, the grid
restarted) and a period whose blanks changed (the 30 Hz mode switching). The old timing showed the same alpha four
or five times running, then a jump: 2543 repeats in 20 s.

## The cache seed (agent 47)

Every porttest run starts with an empty `B3_CACHE`, so each one used to compile ~65 shaders (~9 ms each) and, with a
cold driver, ~110 pipelines (~15 ms each) in the frames that first need them. Now a passing Vulkan run merges its
cache's new pipelines (vk_pipelist.txt lines whose two `.spv` exist, and those `.spv`) into `cache_seed/` next to the
executable (build/port/cache_seed: build output, never in git: the shaders are made from the game's), and the port
reads that seed on a cache miss and prewarms its pipelines at start-up (shadercache.h ShaderSeedDir). The pictures
are the same (the same SPIR-V by name = a hash of the HLSL). `--no-seed` runs without it (`B3_CACHE_SEED=0`) and
does not grow it; delete the folder to start it again (lines of shaders a newer build no longer makes are only built
in vain at start-up). Numbers: pc-port.md "Pacing check, fresh-cache hitches, race-start frame".

Worktrees: porttest reads the extracted disc, the pinned saves (`build/porttest/hdd/..`) and the references from the
main checkout when the worktree has none (`input_dir`: repo_paths.INPUT_ROOT, read only); `baseline` and `xemu`
always write the tree's own build/porttest/refs.

## Unit tests (`porttest.py units`)

Headless runs of the real executable (no picture):
1. A Confirm on PC SETTINGS > GRAPHICS (anti-aliasing one step right) with `B3_INI=<new file>` writes the file
   with `anti_aliasing=1`.
2. Round trip: that file with ten values mutated (graphics, units, volumes, two key bindings: `[units.mutate]`),
   the same Confirm again: every value kept, the change applied.
3. Migration: only `b3port.ini` in the working directory, no `B3_INI`, not a scripted run: the port logs "reading
   the old b3port.ini", the Confirm writes `deburn3.ini` with every value, `b3port.ini` stays.
4. Mixer routing (`B3_AUDIO_STATS=1`, the menu music then a race's first 15 s): by default the game and music
   categories both sound; `B3_AUDIO_MUSIC=0` silences music only (-180 dB) and `B3_AUDIO_GAME=0` game only.

## First results (agent 41, 2026-11-26)

Executables: deburn41.exe built from the shared tree (HEAD 2bcb8c55, later 955cc6cc, + these additions + other
agents' uncommitted port/gfx work). References: `build/porttest/refs/baseline/<scene>/` (8 scenes, the first
deburn41 build) and `build/porttest/refs/xemu/<scene>/` (boot, driver_details, race, crash, road_rage: 5 scenes,
78 PNGs; xemu on ports 1341-1343, fresh copies of hdd_macro_base.qcow2, muted).

Runtimes (this machine, Vulkan, `--jobs 4`): `--quick` (boot, driver_details, race) 37 s; `--full` (8 scenes, 99
shot + state rows) 44 s; `determinism --full` 80 s; `options` (race x 8 runs) about 6 min; `movies` 9 s; `units`
53 s; `timing` 38 s (virtual) / about 4 min (`--real`: the race scene at real time); `xemu --full --jobs 2` about
9 min (the fresh profile's race / crash training videos are 128 s each on the original).

**Full suite, the second build against the first build's baseline and the original** (build/porttest/runs/
20261126_204502_final2, rescored after the fixes below): 71 EXACT, 18 CLOSE, 10 KNOWN, 0 FAIL, 8/8 runs PASS.
- vs baseline: every shot EXACT except race_intro (KNOWN); every scene's state EXACT (the intro noise KNOWN).
- vs the original: CLOSE for the main menu (mad 4.2), SELECT MODE / OPTIONS (9.4 / 6.5), JUNCTION SELECTION (7.1),
  the crash intro card (11.0), CRASH RESULTS (8.2: the layout; the score differs: another crash), all twelve
  Driver Details menu / page shots but one (5.7-10.0); KNOWN: the title (backdrop movie at another frame), car
  select (turntable angle), the race intro / HUD / pause and the Road Rage intro / HUD (another moment: the
  original's keys run on the wall clock), the crash score tally, SELECT MODE (Crash) (backdrop movie).

**Determinism** (`determinism --full`, same exe twice): every shot and every state sample EXACT except the race
intro shots (race_intro, rr_card, rr_intro) and the race state samples of the first 4 s (t 0.017-4.0), which differ
run to run in the **cars** hash too, not only the camera as agent 28 found (the hashes are cumulative: the car
matrices differ during the intro fly-by; car 0's position does not). Listed as `[[known_state]]` and per-scene
`known`. (Agent 50: the flow cameras' variant drawn from the performance counter at every race start; fixed, see
"Synchronised intros, turntables and movies".)

**Options** (race, world-time part): FRAME RATE 144, CRASH CAMERAS, both, AA 4x, HUD 4:3 and metric units change no
race state (EXACT over 29-33 samples). Widescreen changes the camera hash at t 28-31 s (an Impact Time crash camera;
car 0 and the extra items equal): the game's own behaviour, PlaceAt 0x162A90 (src/camera/cameratuning.cpp, a
NONMATCHING function) casts the view frustum's corners with the lens aspect, which the widescreen flag changes;
KNOWN for that option.

**Movies**: englis30 (EA) CLOSE, steady offset -3..-5 (60 Hz frames; the first frame shows a little after the
open), MAD median 6.7 at 160x120; cri_rw30 (Criterion) CLOSE, MAD 0.9; Titles30 SKIP (the title's backdrop). The
original agrees with the port, not with FFmpeg's colours: an xemu capture of the same movies (config/porttest/xemu/
movie.keys) is MAD 0.4 (Criterion) and 1.9 (EA) from the port, both ~7 (EA) from FFmpeg's decode (FFmpeg's
YUV -> RGB in saturated blues; the geometry matches: no scale or offset helps).

**Timing**: virtual clock (throughput): 216 presents / s, p50 4.4 ms, p95 5.6 ms, p99 8.7 ms, max 28.8 ms over the
race's last part (pause, PC SETTINGS, resume). Real clock, paced at 59.94 (window visible, nothing else running):
56.4 presents / s, 60.0 steps / s, p50 16.7 ms, p95 33.3 ms, max 35.1 ms, 6.45 % over 20 ms, of which the game's
own 30 Hz mode (two blanks per Swap: the crash camera in the window) is 6.36 % (`blanks2_share`, from the CSV's
`blanks` column); presents later than their own period + 4 ms: 0.08 % (`late_share`). So the pacing holds; judge
pacing changes by `late_share`, not by the share over 20 ms.

**Units**: 7 / 7 PASS: the Confirm writes the file (anti_aliasing=1), the round trip keeps all 37 values (incl. the
mutated graphics / units / volumes and two key bindings), b3port.ini migrates to deburn3.ini with every value and
stays, game and music both sound by default (-13.7 / -15.7 dB rms), `B3_AUDIO_MUSIC=0` silences music only and
`B3_AUDIO_GAME=0` game only (-180 dB).

**FAILs met on the way, with their diagnosis** (none is a game or port bug in the code under test):
1. The first `--full --against both`: race_intro / rr_card / rr_intro and the race / road_rage / split state
   (t 0-4 s) vs baseline: the intro fly-by is not repeatable (above). Now KNOWN.
2. dd_0_menu vs xemu (tile 54-56): the EA Trax box was on screen in the port and not in the original's capture (the
   box follows the music's clock) and covered the "Change" prompt; the mask is now `[0, 380, 400, 92]` on every
   front-end shot.
3. options: CRASH CAMERAS "changed" 42 samples: a test artefact. The pause / resume presses after the HUD shot are
   frame-counted, and CRASH CAMERAS takes one step per Swap in the 30 Hz scenes, so the pause came at another
   world time. Options now compare only the race lines (`kinds`) of the part whose inputs are keyed on the race
   clock (`option_marks = ["race"]`). FRAME RATE / AA / widescreen / units "changed" the front-end `ui` hash on the
   PC SETTINGS pages: those pages show the option's own value (front-end lines are left out of options now);
   units changes the HUD's 2D (kph) by design (`fields`).
4. A rebuild made while another agent's portbuild ran: every scene CRASHed at frame 3 (`exception 0xC0000005 at
   exe+0x1F9013, reading 0x00000000`): the link had lost `g_boostCfgPath` (a data trap, null: CVehicleAudioMgr's
   tuning registration strlen'd it). The shared build/port/obj race the brief warned about; a relink with no other
   build running fixed it. porttest now reports such runs as CRASH with the crash line.
5. The next build (with other agents' uncommitted port changes) vs the first build's baseline: every `widgets` state
   sample and the `ui` hash on the PC SETTINGS rows / pause menu and the PC SETTINGS screen's address (a heap
   object) differed while every picture stayed EXACT: values holding port-side pointers / allocations move with a
   relink. Against a baseline, `widgets` is not compared, `ui` only by its node count (`state_exclude`), and a
   heap screen is "heap"; determinism (one exe) still compares everything.

## Unlocks and forced results (agent 46, 2026-11-27)

Test "cheats", as takedawn's suite has them (ideas only): a profile with everything unlocked, made by the game's own
save code on both sides, and race results forced by memory writes that behave the same in the port and in the
original. Together they reach end screens the scripted driving never reached (a whole Grand Prix, the Eliminator
end, a Burning Lap result).

### The unlocked profile: `porttest.py unlock`

```sh
python tools/porttest.py unlock --exe build/port/deburnNN.exe               # the port's: build/porttest/hdd/unlocked
python tools/porttest.py unlock --against xemu --port 1341                  # the original's: build/porttest/hdd/unlocked_xemu.qcow2
python tools/porttest.py unlock --against both --exe ...                    # both (~20 s + ~4.5 min)
```

Both run the scene `unlock_gen` (its port script, and its `[scene.xemu]` macro config/porttest/xemu/unlock_gen.keys):
1. NEW PROFILE, saved (YES, PROFILE 1 on the port; PROFILE 2 in xemu, whose base HDD's PROFILE 1 holds another
   profile). The creation save resets the record (the NEW PROFILE screen calls `CSaveJob::StartSlot(slot, name, 1)`,
   resetProfile = 1: src/frontend/screens/newprofile.cpp), so the unlock writes come after it.
2. The macro `unlock_pokes` writes the live profile record (g_profile 0x44CB20, SProfileRecord in
   include/game/savegame.h): Burnout points +0x40 (0x44CB60) = 20,000,000; the event levels +0x386 (0x44CEA6, one
   byte per event of the 73: 255 not played, 1-3 bronze-gold) = 3 for events 0-69; the garage carOwned[67] +0x451
   (0x44CF71) = 1. Events 70-72 (the Far East GP, the last two special series) stay unplayed: with all 73 gold the
   next result runs the "CONGRATULATIONS, YOU HAVE COMPLETED THE BURNOUT WORLD TOUR" trophy and the series-unlock
   movies before anything else (and skipping that trophy hit the port bug below).
3. A Single Event race won with `force_finish` (below). RACE RESULTS: "64 NEW CARS UNLOCKED, 70 NEW EVENTS UNLOCKED,
   9 NEW AWARDS UNLOCKED" on both sides (ApplyProfile 0x1BE60 re-derives the live tables from the record).
4. The autosave (C_vt_003ABE4C, `StartSlot(slot, 0, 0)`: CSaveGame::Save 0x18300 copies `*g_profile`, sums it and
   signs it with XCalculateSignature). So each file is valid for its own build: the port's signature is its FNV
   stand-in (port/platform/xsave.cpp), the original's the console-keyed NON_ROAMABLE one, and the files are not
   interchangeable; each side writes its own from the same writes.

porttest checks the port's slot (version 0x10, the levels, the garage, the points) before copying the HDD folder;
the xemu image is kept with xemurun's `--keep-hdd` (xemu killed after the autosave: the image was consistent in every
run). **The original accepts its save**: LOAD PROFILE > PROFILE 2 > 'Load successful', Crash Nav shows Silver Lake
"ALL EVENTS COMPLETE", and the new scenes below run from it. Neither file is in git (generated under build/).

Not the way: DRIVER DETAILS > PROFILE > SAVE PROFILE ignores A on the slot list for a profile made without saving,
in the port and in the original alike (xemu probe build/agent_port46/xsave.keys: three A presses, the list stays),
so the generator saves through the creation + the autosave instead.

### Forced results

Racer 0's race progress is CRaceProgress at **0x73B2A0** (g_raceState 0x73A184 + racerPool +0x4C + 0x10D0,
include/game/racers.h). The fields used (addresses for racer 0):

| Field | Address | Use |
|---|---|---|
| lap (+0x14) | 0x73B2B4 | Eliminator: held at -5 |
| start-gate ref (+0x290) | 0x73B530 | (0x735348: the gate refs are static, the gates heap) |
| lap-gate ref (+0x294) | 0x73B534 | -> the built gate |
| numLaps (+0x2C4) | 0x73B564 | 1 |
| split count / lap slots (+0x2DC / +0x2E0) | 0x73B57C / 0x73B580 | 0 / 0 |
| the result block's place (racer + 0x16D0) | 0x73B8A0 | read: 1 = 1st |
| the finish counter (g_raceState + 8) | 0x73A18C | read |

**`force_finish`: a finish line everywhere.** ScoreUpdate 0x1935F0 (src/score/score.cpp) checks the lap gate
(`CheckLapGate` 0x194550) once the split count reaches the lap slots; CrossedGate 0x19A9E0 (scoregate.cpp) is a
sphere test plus a facing test; ScoreLapEvent 0x194600 advances the lap and, at numLaps, calls
CRacer::Retire(1) 0x18E050: finished, place = ++finish counter. The macro builds a gate in memory that never runs
in retail, the CHEATS screen g_screenMgr+0xC0 (0x559450..0x5595A4; its menu flow state C_vt_003AC100 has no
caller): at 0x559560 a sphere at (-1e6, 0, -1e6) with radius 1e7 and direction (1, 0, 1) (every position inside
it, every position "past" it), at 0x559580 a CScoreGateRef to it; then points racer 0's lap gate at it, sets the
split counters to 0 and numLaps to 1. The first racing frame after GO finishes the race for the player, first:
the finish card "CONGRATULATIONS! You finished 1st", BEST LAP 0:00.03 (a Burning Lap gold, a GP race's 6 GP
points), 0x73B8A0 = 1, 0x73A18C = 1. The AI field is placed by its progress at that moment.

**`eliminated`:** Eliminator ends a lap by removing the field's unique last racer by lap count
(C_vt_003A9D50::V26 0x24E30, src/gamemodes/crashmode.cpp); racer 0's lap held at -5 makes the player that
racer when the first AI lap ends (~100 s of game time; RT held): "ELIMINATED! You didn't win a medal", 6th place.
(force_finish does not end an Eliminator: the lap event fires, but the mode does not retire the player.)

**One mechanism, both builds.** The writes are pinned: the race set-up writes the racer's fields, so they are
written again after every Swap in the port (the script commands `pin <va>[/size] <value>` / `unpin <va>|all`,
port/platform/testscript.cpp, inert without `$B3_TESTSCRIPT`) and every 0.5 s in xemu (`[scene.xemu] pokes =
[{when = "step12+0.5-40/0.5", macro = "force_finish"}]`: porttest turns the macro's `pin` lines into xemurun
`--poke-repeat`, its `poke` lines into one `--poke`). Before GO the writes change nothing (the countdown state
never checks the gate), so the wall-clock timing of the original's writes does not matter. The original gives the
same results: the same unlock counts after the generator's race, the same Burning Lap gold with BEST LAP 0:00.03,
the same GP standings (BURNOUT 18, DRIVER5 16, DRIVER4 14, DRIVER3 9, DRIVER1 3, DRIVER2 0).

### The new scenes

All three load the port's unlocked profile (`hdd = "build/porttest/hdd/unlocked"`; xemu: `hdd =
"build/porttest/hdd/unlocked_xemu.qcow2"`), WORLD TOUR > USA > Silver Lake (macros `load_unlocked`,
`wt_silver_lake`), and pick the event with the event list's cursor, **word 0x5501F0** (0 RACE, 1 COMPACT GRAND
PRIX, 2 ELIMINATOR, 3 SPECIAL EVENT = Burning Lap; found by `dump` + diff). Screens: +0xC0C the event's intro card,
+0xD10 the finish card (C_vt_003ABE6C), +0xD28 STANDINGS / RESULTS (C_vt_003ABE3C), +0x3174 the autosave, +0x37E0
BURNOUT POINTS, +0xCE0 CRASH NAV.

| Scene | Suites | Anchors and shots |
|---|---|---|
| grand_prix | full | gp_event (the list), gp1_intro (RACE GRAND PRIX targets), each race: `win_race` (force_finish, RT, until +0xD10), gp1_finish, gp1_standings, gp2_standings, gp3_finish, gp_final (FINAL STANDINGS), gp_autosave, gp_points |
| eliminator | full | el_intro, `eliminated` from race step 240, (agent 51) AI racer 1 lapped at step 480 (`el_lap`), el_finish (ELIMINATED), el_results (ELIMINATOR RESULTS) |
| burning_lap | full | bl_event, bl_intro (medal times), bl_finish (gold, 0:00.03), bl_results |
| unlock_gen | gen | the generator (`porttest.py unlock`); shots created / unlocked / autosaved |

`porttest.py init` does not make the unlocked HDDs: run `porttest.py unlock` (both sides) once before these scenes;
a missing image makes the xemu capture NO-HDD.

**Results (deburn46 = HEAD 80554387 + these changes; `run --full --against both`, build/porttest/runs/
20261127_003108_a46full):** 11/11 runs PASS, 86 EXACT / 29 CLOSE / 19 KNOWN, 0 FAIL. The old eight scenes are
unchanged (69 / 18 / 12). The new three: every shot and state EXACT against their baseline except the intro cards
(KNOWN: the fly-by noise); against the original CLOSE for the event list (mad 6.4-6.7), the GP finish cards, both
STANDINGS, FINAL STANDINGS (mad 7.3-10.3; the same points: 18 / 16 / 14 / 9 / 3 / 0), the autosave (3.4), BURNOUT
POINTS (7.5), the Burning Lap gold card and results (8.3 / 8.6); KNOWN the intro cards and the Eliminator's
ELIMINATED / RESULTS (another place on the track after ~100 s of wall-clock driving; the layout is the same).
`determinism` on the three: 18 EXACT + gp1_intro KNOWN. Runtimes: port 7-34 s per scene (the full suite now
~71 s at --jobs 4); xemu 133 s (burning_lap), 202 s (eliminator), 319 s (grand_prix); `unlock` 17 s (port) /
260 s (xemu: the race-training video). The xemu macros need the map's zoom before the event list (A at +3 / +8 s,
the cursor from +12 s); three captures at once stalled once at that cursor, the rerun alone passed.

Not done: Face-Off. The Silver Lake list has none; the USA map's cursor (other locations) was not found in the time.

### A hang that was the test aids' (fixed): the WORLD TOUR completion's car unlock

With every one of the 73 events gold (`unlock_pokes` + `unlock_rest`), a Crash event's results run the WORLD TOUR
completion: "CONGRATULATIONS, YOU HAVE COMPLETED THE BURNOUT WORLD TOUR" (the trophy, C_vt_003ABEFC +0x37E4), then
the car unlock "ALL CRASH GOLDS: CUSTOM COUPE ULTIMATE UNLOCKED" (CCarUnlockScreen +0x37D0). Skipping the trophy
with A, every scripted port run stopped at frame 10710 (`HANG at frame 10710`, B3_HANGDUMP), repeatably, with or
without B3_AUDIO_NULLSYNC; the original in xemu with the same pokes and presses goes on to the car unlock (the scene
`x_tour_complete`, explore suite, with an xemu side; g_frameCount watched at 1 Hz: 55 frames / s throughout).
- Where: the hang dump's stack (build/port/deburn46.map) is CB3Game::Update > CFeObject::Func_636D0 >
  C_vt_003AC15C::OnMessage > FlowStepC 0x65BF0 > CCarUnlockScreen::Show 0x71000 > CSoundMgr::Service: Show's
  `do { g_soundMgr.Service(); } while (!m_stream4->Play(movie.xwb, 1, 0));` (src/frontend/screens/caraward.cpp).
- Why (`B3_HANGMEM`, a new watchdog aid: dwords of game data printed with each hang dump): m_stream4 is stream 0 of
  g_audioStreamPool 0x40B318, in STREAM_OPENING (m_state +0x24 = 1, m_file +0x244 set): its bank open is a pending
  disc request. With `$B3_DVDSYNC` (porttest's deterministic disc) requests are served only at a Swap or inside a
  blocking wait; this loop polls `CDvdFile::Poll` (m_state) with neither, so the open never completed. With
  `B3_DVDSYNC=0` the same script reaches the car unlock at frame 10725. Not a port or game bug: a test-aid bug.
- Fix (port/src/cg1/fs/filedevice.cpp): in DVDSYNC mode a watcher thread serves the pending requests when the
  frame counter has stood still for 3 s (then every 0.1 s), as the original's I/O thread would at once (the code is
  written for a second thread; Pump is now under a critical section). The scene then reaches the car unlock at frame
  10711. Ordinary frames are far shorter than 3 s, so other runs keep their timing (the full suite below is EXACT
  against the baseline made before the change).

Found on the way, not a bug: DRIVER DETAILS > PROFILE > SAVE PROFILE ignoring A (above) is the original's behaviour
too.

## Split screen, World Tour, Face-Off and save safety (agent 49, 2026-11-27)

### A second controller on the original (`split`)

xemu binds controller port 1 to the keyboard (`input.bindings.port1 = 'keyboard'`); its keyboard can be bound to one
port only, and the machine has no virtual-gamepad driver (ViGEmBus / vJoy), so the second pad is made inside the
guest, with xemurun's existing `--poke` / `--poke-repeat` (tools/ only; the user's xemu setup is untouched):
- CInput 0x4AE20C starts with four SPadPort (include/cg1/xinputpad.h, stride 0x20: m_state +0, m_handle +4,
  m_input +8). CInput::PollDevices 0x1B57E0 only opens a port on an insertion bit and only reads one with a handle;
  CXInputPad::Update 0x1B5180 treats a port as connected when m_state == 2 and reads m_input.
- So port 1 (0x4AE22C) gets m_state 2 and a stand-in handle whose device pointer (handle +0xA3) points at a block
  with flags byte (+0x28) = 0x30. XInputGetState 0x363C86 tests flag 0x10 and XInputSetState 0x363CF9 flag 0x20
  first and return ERROR_INVALID_PARAMETER at once, without touching m_input or the rumble block (a NULL handle
  would make rumble's XInputSetState read address 0xA3). The pointer and the flags sit in port 3's unused slot
  (handle 0x4AE1C9: +0xA3 = 0x4AE26C; block 0x4AE24C: +0x28 = 0x4AE274; port 3's m_state reads 0x4AE24C, not 2).
- The buttons are then plain writes: A = bAnalogButtons[0] 0x4AE23A = 255 then 0, the right trigger
  0x4AE241 = 255. scenes.toml macros `xemu_pad2_connect` (pins, repeated every 1 s from the main menu),
  `xemu_pad2_a_down` / `_up`, `xemu_pad2_rt`; `[scene.xemu] pokes` places them on the macro's steps
  (config/porttest/xemu/split.keys: P2's A at step12+7 s, RT at step13+2 s).
The original accepted it at once: MULTIPLAYER, P2 SELECT CAR on pad 2's A, and the split-screen race with both cars
driving (P2's car crashing on the first corner with RT held). The capture takes 108 s.

Results: mp_mode CLOSE (mad 9.6); P1 / P2 SELECT CAR KNOWN (the turntable's angle follows the clock, as
race/car_select; the screens are otherwise the same); split_hud KNOWN (another moment of the race: wall-clock keys).
Not compared: the port's own P2 inputs (B3_PADS=2) against these writes beyond the screens.

### World Tour (`world_tour`, reworked)

The old scene loaded agent 15's port save (`saved1`), which has no xemu twin (each build's signature is its own),
and shot the HUD at race step 1200, which the original's wall-clock keys cannot hit. It now loads the unlocked
profile both sides have (`porttest.py unlock`), shows SELECT OPTION, LOAD PROFILE, 'Load successful', the CRASH NAV
globe, the USA map, Silver Lake's event list, SELECT A COMPACT, the RACE's intro card, then `win_race`
(force_finish): the finish card and RACE RESULTS (config/porttest/xemu/world_tour.keys). The pacing scene keeps
`saved1`.

Results: nav_globe, nav_map, nav_events, wt_finish, wt_results CLOSE (mad 6.9-9.3); KNOWN select_option, load_profile,
load_ok (the title's backdrop movie behind the boxes is at another frame, as boot/title; the original's slot list
also has the xemu base HDD's PROFILE 1 above the unlocked PROFILE 2), wt_car (turntable), wt_intro (fly-by). The
xemu shot times matter on the CRASH NAV screens: at +1.5 s the globe's USA / EUROPE / FAR EAST list was not up yet and
2.5 s after the zoom A the map was still at its low-resolution stage (the original streams it from the disc more
slowly), so the shots are at +2.4 s and +7.2 s (A at +3 s and +8 s).

### Face-Off (`face_off`) and the USA map's cursor

The map's location cursor is **dword 0x55021C** (0x2C after the event list's word 0x5501F0, the same CRASH NAV data):
1 SILVER LAKE, 2 LAKESIDE GETAWAY, 3 WATERFRONT; found with the explore scene `x_map` (`dump` after each d-pad press,
diffed: 0x550218 / 0x55021C followed the presses). Right / left step through nearby locations only (a cursor command
from 3 to 4 did not reach it in 12 taps: the order is spatial), so scenes use 2 or 3. Event lists: LAKESIDE GETAWAY
0 FACE-OFF 1, 1 RACE, 2 FACE-OFF 2, 3 SPECIAL EVENT (locked); WATERFRONT 0 BURNING LAP, 1 FACE-OFF, 2 MUSCLE GRAND
PRIX, 3 PREVIEW LAP.

The scene: the unlocked profile, CRASH NAV, the cursor to 2, FACE-OFF 1, SELECT A COMPACT, the intro card,
`win_race` (force_finish works for a Face-Off: "CONGRATULATIONS! YOU WON", BEST LAP 0:00.03), FACE OFF RESULTS
(200 BURNOUT POINTS, 0 TAKEDOWNS). config/porttest/xemu/face_off.keys uses a cursor step on 0x55021C. On the
original the finish card ignored the A at +4 s once and took the macro's retry (58 s later); the shots were not
affected.

Results: fo_map, fo_event, fo_finish, fo_results CLOSE against the original (mad 9.4 / 7.9 / 6.4 / 5.5); fo_intro
KNOWN (fly-by). `determinism` on face_off and world_tour: 15 EXACT, the two intro cards KNOWN.

### Save safety (`porttest.py saves`, port only)

Scenes `save_write`, `save_reload`, `save_corrupt`, `save_truncated` (suite `saves`, run by the command, not by
`run`), about 20 s in all:
1. save_write: the unlocked profile loaded (hash of the profile record g_profile 0x44CB20 + 0x49C and the progress
   g_progress 0x44D680 + 0xE330, both copied into the slot by CSaveGame::Save 0x18300), a Silver Lake RACE won by
   force_finish, RACE RESULTS, the autosave ('Autosave successful'), the same hash, then the script ends: the process
   quits.
2. Checks: the race changed the hash; the slot file differs from the unlocked one, is 0xEA00 bytes, version 0x10.
3. save_reload boots from save_write's HDD and loads the profile: the hash equals the saved one, and the slot file is
   byte-equal afterwards (a load writes nothing).
4. save_corrupt (one bit of the saved Burnout points flipped in the file, offset 0xE3B4 = profile +0xE374, +0x40) and
   save_truncated (the file cut to 4 KB): LOAD PROFILE lists the slot as **'Unusable Burnout 3 Profile'**
   (CSaveGame::Validate 0x18510 returns 2 on a checksum / signature mismatch and the block is cleared), A on it does
   nothing, B goes back to SELECT OPTION; the live profile stays the boot default (hash differs from the saved one);
   no crash. The truncated file is read short by the port's XAPI file layer and refused the same way.

First run (deburn49 = deburn3 of 2026-11-27 00:36): 11/11 checks PASS. Not covered: the original's behaviour with a
damaged file (the code path is the game's own Validate, shared by both builds; no FATX writer for the xemu image),
and killing the process during a save (pc-port-gaps.md "Testing" 4: atomic writes).

### Full suite (agent 49)

`run --full --against both --exe build/port/deburn49.exe --jobs 4` (build/porttest/runs/20261127_005549_a49full):
**12/12 runs PASS, 93 EXACT / 39 CLOSE / 29 KNOWN, 0 FAIL**, 80 s. No port bug showed in the new screens (no trap,
crash or wrong picture against the original).

## Racing shots on game time (agent 51, 2026-11-28)

The racing shots against the original were KNOWN because the original's keys ran on the wall clock and the port's on
game steps: race/race_hud, pause, road_rage/rr_hud, split/split_hud, crash/crash_score, eliminator/el_finish,
el_results showed another moment of the race (traffic, places, takedowns). Now both sides do the same thing on the
same game step, and five of the seven are real comparisons.

### Mechanism

1. **xemurun game-time events** (emulator.md "Game-time events"): pokes, pins, peeks, memory snapshots and shots at
   a race step (`rS`, the port's `racestep`), N Swaps after one (`rS+N`), or N Swaps after a chain anchor's Swap
   (`stepK+fN`, the port's `frames N` after `wait screen=`). The guest is stopped once per Swap at the top of
   CB3Game::Update (a write watchpoint on g_game.randomB 0x4D1FDC): the point where the port's script runs, so a write
   lands before the next step's pad poll and a shot shows the frame the port's shot shows (xemu displays a Swap's
   frame two Swaps late: the xemu shot specs are +2). porttest's `[scene.xemu] pokes` take the same forms
   (`step12+r540+4`, `step13+f120`, `step12+r530-r99999/1`, `step12+0.3-r0/swap`).
2. **One simulation step per Swap on the original** (`fixed_steps`, both sides: stepSaver 0x4D5390 = 0, so
   CFrameTimer::Update returns the minimum steps, as the port's virtual clock does; the port is unchanged by it).
   Without it a slow xemu runs two steps on some Swaps and the per-Swap code (g_feRandom, the sound service's
   generators, the crash cameras' Tick) runs a different number of times per step.
3. **The event cars' generator** (`fe_rng` / `xemu_fe_rng`). g_feRandom 0x4D1FD8 (= g_game.randomA / randomB) is stepped
   once per Swap from boot on, and CEventCars::PickRandomCars 0x5FFD0 picks the rivals' cars and colours from it at
   the car select's A: on the original its state there followed the wall clock of every menu before, so race cars 1,
   2 and 5 were already 4 cm apart at race step 1 (a different car model sits at another height and length). It is
   pinned through the car select and the load on both sides; xemurun's pin is written after Update's own step of it,
   so the original's pin holds the stepped value (0x2BC0D43E / 0x2E7AAB36 for the port's 0xFD462907 / 0x02B9D6F8).
   The other generators (B3_RNGLOG's columns, the same addresses peeked in xemu) are equal at race steps 60-600:
   g_aiRandom, g_trafficRandom, g_fxRng, g_trailRng, g_random64ACE8, the music / DSP ones; g_soundRandom (seeded from
   GetSystemTime: the music shuffle and the sound player's jitter) and g_random40FBB8 (g_soundMgr) differ, audio
   only. B3_RNGLOG's `scrape` column reads 0 in the port: the port's g_scrapeRandom is not at the Xbox address
   0x460768 (deburn3.map: .bss 0xA3EE70, scrapes.cpp's own), a column of the log, not a game difference.
4. **The inputs**: RT is held from before the race clock starts on both sides (the port's `hold rt 0` right after
   the car select's A; xemu: the keyboard's RT during the training video, or a pad write at `r0`), so every race step
   sees it whatever the wall clock. The presses that matter after that (the pause's START, the intro cards' A, the
   finish card's A) are made on pad 1 **in memory** in xemu (`xemu_pad1_mem`: port 0 takes pad 2's stand-in handle,
   then wButtons / A / RT are pokes on the port's Swaps).
5. **Shots inside the window where both builds still drive the same race** (below): race_hud at race step 540 (was
   ~1964), rr_hud at 640 (the card's A at 105), split_hud at 540, and the Eliminator's elimination forced early:
   AI racer 1 (racers[1] 0x73F190, its CRaceProgress at +0x10D0 like the player's) gets the force_finish gate for two
   Swaps at race step 480 (`el_lap`), laps at once, and the mode's lap end removes the unique last, the player held
   at lap -5: ELIMINATED at race step ~482 instead of after ~100 s.

### How far the two builds agree

Every race car's position, both sides, the same script (`--peek stepK+rS-rS1/P:*0x73A1A8@0x40:3`, racers[i]; the
port's `--env B3_STATELOG=6 --env B3_STATELOG_V=1`, compared per race step):
- original vs original (two xemu runs at once, swap stops): bit-identical at every 6th step up to step 1000;
- port vs original: identical at step 60; AI cars 1 and 3 0.5 mm apart at step 120, 1-7 cm by step 540 (the other
  three still < 1 mm, car 0 identical); car 0 0.4 mm at 600, 0.36 m at 660, then metres (a contact amplifies it).
- The first difference is in the cars' orientation matrices while they settle on the grid (race step 80, the low
  bits of car 1's rotation rows: `--snap-at` of the data range vs the port's `dump`, diffed dword by dword), not in a
  generator or an input. Likely cause (not proven): the game's fast normalise uses the SSE `rsqrtss` estimate
  (include/core/vec4.h 0xFF030, anglebetween.h, crashdirector.cpp, markerboard.cpp), whose low bits are the CPU's own:
  QEMU computes it exactly (1/sqrt), the port gets the host CPU's estimate, and a real Xbox its Pentium III's; the
  port's other float code (another compiler) adds its own last-bit differences. Shots after ~10 s of driving
  therefore cannot match, whatever the timing.

### Results

`run --full --against both --exe build/port/deburn51.exe` (= the main checkout's deburn3.exe of 2026-11-27, no port
code changed): **12/12 PASS, 94 EXACT / 44 CLOSE / 23 KNOWN, 0 FAIL** (before, the same exe and references:
91 / 39 / 31).

| Shot | Before (vs xemu) | After | Mechanism / why it stays KNOWN |
|---|---|---|---|
| race/race_hud | KNOWN mad 42.1, over 49 %, tile 105 | **CLOSE** 7.9 / 4.7 % / 39.0 | race step 540, shots +2 Swaps |
| race/pause | KNOWN 37.9 / 38 % / 109 | **CLOSE** 5.3 / 2.6 % / 34.1 | START written on the port's Swap (`r540+4`); the menu column is masked (`xemu_masks`): the port's PC SETTINGS row centres the list half a row higher |
| road_rage/rr_hud | KNOWN 35.8 / 41 % / 118 | **CLOSE** 7.7 / 4.4 % / 41.3 | the card's A at race step 105 (pad write), the shot at 640 |
| eliminator/el_finish | KNOWN 30.9 / 32 % / 104 | **CLOSE** 9.5 / 7.0 % / 31.5 | early elimination (`el_lap`), card A presses in memory, `stepK+fN` shots |
| eliminator/el_results | KNOWN 31.8 / 34 % / 85 | **CLOSE** 6.9 / 2.9 % / 24.7 | the same |
| split/split_hud | KNOWN 41.1 / 48 % / 92 | KNOWN 12.2 / 10 % / 56.1 | the same moment in both halves; the original's P2 view has a dust / smoke cloud around P1's car ahead that the port does not draw: a port drawing difference or the millimetre drift deciding a wall contact (open) |
| crash/crash_score | KNOWN 37.0 / 37 % / 128 | KNOWN 32.1 / 36 % / 98 | both reach the score screen on the same race step (1672), but the crash itself differs (CRASH $ 92,768 port / 84,074 original, 12 vehicles both): it comes ~12 s into the event, past the window above |
| crash/crash_intro (also on game time now) | CLOSE 11.1 | CLOSE 7.2 | the card's shots `step14+f122` |

`determinism` on the five scenes: 28 EXACT, 9 CLOSE at mad 0.00 (race's shots from race_hud on: a few pixels of the
intro's render noise carried on), the 3 intro KNOWN; 0 FAIL.

The scenes' scripts changed (race, road_rage, split, crash, eliminator): their baselines must be recorded again
(`porttest.py baseline --scene race --scene road_rage --scene split --scene crash --scene eliminator`) and their
xemu references captured again (`porttest.py xemu --scene ... --port 1341`), ~4 min each (eliminator ~1.5 min).
Their intro shots (agent 50's race_intro, rr_card, rr_intro, el_intro, car selects) are untouched as specs but show
other rival cars now (the pinned generator). The xemu eliminator capture stalled once at the event list's cursor
(agent 46's known flake: the map's zoom not ready); the rerun passed.

Tools: `porttest.py run --env K=V` (test aids for a diagnostic run, e.g. `B3_RNGLOG=1`, `B3_STATELOG=6
B3_STATELOG_V=1`); the xemu capture finds an `hdd` image under the main checkout from a worktree (input_dir).

## Synchronised intros, turntables and movies (agent 50, 2026-11-28)

The clock-driven KNOWN shots are real comparisons now: the race intros' fly-by, the intro cards, the car-select
turntables and the menu backdrop movies show the same moment in the port and in the original. 22 KNOWN shots became
CLOSE / EXACT; a negative control (below) FAILs them all.

### The intro noise between two port runs: the flow cameras' seed

`determinism` (agent 41) found the race intro's state differing run to run in its first 4 s (`[[known_state]]`) and
the intro shots KNOWN. Found with `determinism --env` (new: diagnostics in both runs):
- `B3_RNGLOG=1`: all 16 generators equal at all 13827 common step counts; the race state lines equal in frame
  numbers, world time, car 0's position, every hash but the camera's (part 0). Over seven runs the first sample's
  camera hash took six values: a discrete choice, not a drift.
- `B3_STEPLOG=9760-9775` (new in the range lines: the camera target's pointer, rotation and position): the target is
  flow 0's context (0x4CFD70 = g_playerFlows + 0x250), already in a different pose at the race's first step
  (frame 9767), a whole different shot (quaternion (0, 0.237, 0, 0.971) vs (0.086, 0.147, -0.013, 0.985)).
- `B3_STATEDUMP=9767` of two runs that differed, diffed past the port-side heap pointers (they differ in every run):
  besides g_playerFlows' pose records, three bytes **CPlayerFlow +0x408 / +0x448 / +0x488 = 0 vs 11**, the dvd device's
  counters and g_frameTimer+8 (the counter's absolute value).
- The writer: **EnterCrash 0x169390** (src/race/rollingstartcamerastate.cpp; the flow state C_vt_003A94F4's ENTER, run at every
  race start): `QueryPerformanceCounter`, a CRandom seeded with `~low, low`, `variant = rnd.Int() % 12` into those
  three bytes: the flow cameras' variant. The port's virtual counter (device.cpp, `$B3_VCLOCK`) was the host's real
  counter at its first read plus the vertical blanks, so its low dword differed in every run. On the console it
  differs too: the original picks a random intro fly-by per race.

Fixes (test aids only, inert in normal play; pc-port.md "Deterministic race intros"):
- `B3_FIXEDTIME=1` also starts the virtual counter at 1000 s (device.cpp PortQueryPerformanceCounter), so every
  absolute read of it is the same run to run.
- `B3_CRASHSEED=<n>` (port/src/race/rollingstartcamerastate.cpp, a partial override): EnterCrash's read returns n as its low dword.
  porttest sets `B3_CRASHSEED=0` in every virtual-clock run; the original gets the same with a one-time code patch
  (below).

`determinism --full`: 99 EXACT, no KNOWN (was 18 EXACT + 3 KNOWN on race / road_rage alone, and every intro card
KNOWN); `[[known_state]]` is empty, the scenes' `known` intro entries are gone.

### Same moment on both sides

**One-time code patches in the original** (scenes.toml macros, xemu `pokes` at `step3+0.5`, written once with the
GDB `M` packet; xemu invalidates its translated code on the write; read back in the log):
- `xemu_crash_seed0`: 0x1693A6 `mov edx,[esp+8]` (8B 54 24 08) -> `xor edx,edx; nop; nop` (0x9090D233): EnterCrash's
  low dword is 0, as the port's `B3_CRASHSEED=0`. In every scene with a race (race, road_rage, split, world_tour,
  grand_prix, eliminator, burning_lap, face_off; it also makes the crash cameras' variant the port's).
- `xemu_turntable_hold`: the car-select turntable (CB3CarViewComponent at g_widgetMgr+0x60C0, Func_C07E0 0xC07E0:
  `m_88 += 20 deg/s x dt`, m_88 = 0x556078) loses its store at 0xC0822 (8 bytes -> nop), so it stays at the 180 deg
  the car load sets. The port pins the angle instead (`turntable_hold`: `pin 0x556078 0x4333AAAB` = 179.667, so the
  next frame's step draws 180), from before SELECT CAR to after the shot.

**Frame-exact shots in the original: `xemurun.py --halt-shot`** (new; `[scene.xemu.halt_shots]` in scenes.toml):
`WHEN:VA[#N][?MEM<op>VALUE[&..]]:NAME`. From WHEN a breakpoint at VA; on its Nth hit at which every condition holds
(guest memory, unsigned; `1.0f` = a float's bits) the window is captured **with the guest halted**, then the
breakpoint goes. A step anchored on a screen write or a breakpoint arms its `+0` shots before the guest resumes, so
the hits count from that frame. VA here is CB3Game::Update 0x165F0 (one call per frame, one caller). The picture
in the window is the frame presented before the hit; it trails the hit by 1-3 frames (xemu's GPU), so the port takes
a short window around it and the best pair counts. Each hit costs a GDB stop: the guest runs at ~25-30 frames / s
while one is armed (its clocks pause with it; the intro's timer mode 0 takes one step per frame anyway).

| Shot | The moment (port / original) |
|---|---|
| race_intro, rr_intro | race steps 58-62 (`wait racestep>=58`, `shot 5 1`) / the frame where g_worldTime 0x60EA20 >= 61.5 / 60 (and < 1.5, so the front end's clock before the race reset cannot fire it), from the race start anchor (EntityMgr_ResetPlayerFlow 0x1674B0). rr_intro was shot at race step ~99 before (`frames 300` after the task ran past step 60); now rr_card follows it at step 97 |
| wt_intro, gp1_intro, el_intro, bl_intro, fo_intro | card frames 118-124 after the screen write (`shot 7 1`) / Update hit 123 after the card's screen anchor |
| boot/title | the backdrop movie's clock 2936-3736 ms (25 shots 2 frames apart, unchanged timing) / its clock >= 3036 on the title screen |
| boot/menu | `wait mem:0x4D4234>=47000`, `shot 9 2` / clock >= 47100 (< 52000) on the main menu: the original's wall-clock NEW PROFILE macro reaches the menu at ~44 s of the movie, the port at ~13 s |
| world_tour/select_option, load_ok | the port waits for the movie's clock 7500 / 15500 ms (`shot 9 2`) / >= 7600 on SELECT OPTION (0x55C514), >= 15600 with 'Load successful' up (0x55682C) |
| car_select, wt_car, mp_p1car, mp_p2car | the turntable held at 180 deg (above); the shot times unchanged |

The movie clock is CXmvMovie::m_frameClock, the front-end movie 0x4D41D8 + 0x5C (ms, the decoder's time of the last
frame; the port's xmv.cpp gives the frame's time stamp the same way): both sides decode the same Titles30.xmv, so the
same clock is the same picture. Found with the new script command `peek <va>[/size]` and xemurun `--peek`.

**Results** (deburn50, `run --full --against both`, references of this worktree: build/porttest/runs/
20261128_163714_a50full): **12/12 PASS, 99 EXACT / 53 CLOSE / 9 KNOWN, 0 FAIL** (before: 91 / 39 / 31).
`determinism --full` 99 EXACT; `options` 7/7 EXACT (with `[[known_state]]` empty); `pacing` 2/2 PASS (180 Hz
3588 / 3597 on the grid, 120 Hz 2392 / 2397, 0 repeats).

| Shot | Before (vs original) | After |
|---|---|---|
| boot/title | KNOWN (movie frame) | CLOSE mad 4.7 |
| boot/menu | CLOSE 4.2 by chance (the menu's backdrop movie; a recapture FAILed at 16.0) | CLOSE 4.3 |
| world_tour/select_option | KNOWN (movie frame) | CLOSE 3.9 |
| world_tour/load_ok | KNOWN (movie frame) | CLOSE 3.3 |
| race/car_select, world_tour/wt_car, split/mp_p1car, mp_p2car | KNOWN (turntable angle) | CLOSE 4.6 / 4.6 / 4.7 / 4.7 |
| race/race_intro, road_rage/rr_intro | KNOWN (fly-by on the clock) | CLOSE 13.9 / 13.4 (tile limit 95, below) |
| world_tour/wt_intro, grand_prix/gp1_intro, eliminator/el_intro, burning_lap/bl_intro, face_off/fo_intro | KNOWN | CLOSE 12.8 / 10.3 / 10.3 / 11.6 / 8.8 (wt / bl / fo tile limit 60) |
| vs the port baseline: race_intro, rr_card, rr_intro, wt_intro, gp1_intro, el_intro, bl_intro, fo_intro | KNOWN (noise) | EXACT |

Negative control (`run --env B3_CRASHSEED=1`: another flow camera variant in the port only): race_intro mad 39.7,
wt_intro 34.1, gp1_intro 34.1, fo_intro 26.5, all FAIL. A frame off is MAD 17-22 against ~13 at the right frame
(a 121-frame port window, `shot wt_intro 121 1`, against one halt shot).

**Per-shot thresholds** (`xemu_thresholds`, porttest.py, new): the synchronised 3D intros differ from the original by
more than the global `[compare.xemu]` tile limit (45) in one place: the player car's windscreen and headlights
reflect a bright sky in the port and stay dark in the original's first second of the race (race_intro / rr_intro,
where the car fills the frame: one 64 px tile 86-87; the cards: 47-53). The original's picture is also softer (its
motion blur through xemu's scaling). mad and over stay at the global limits, so a wrong moment or variant still
FAILs. **Lead for the renderer**: the car's environment reflection in the race's first second (the cube probe at
g_graphicsManager+0x9D0, RenderEnvCube 0x3FA20; pc-port.md "Car reflections"): does the original draw its faces later
(or one per frame) after the race start, where the port has the sky at once? Not investigated.

**Left KNOWN** (truly not synchronised by this): world_tour/load_profile (the original's slot list has the xemu base
HDD's own PROFILE 1: another list); the racing moments (race_hud, pause, rr_hud, split_hud, crash_score, the
Eliminator end screens: agent 51).

**After a merge**: the xemu references of these shots must be recaptured once (`porttest.py xemu --scene boot
--scene world_tour --scene split --scene race --scene road_rage --scene grand_prix --scene eliminator --scene
burning_lap --scene face_off`: the old wall-clock captures are another moment and another variant) and the baseline
re-recorded (`B3_CRASHSEED` changes every race intro and the windows changed). A World Tour capture stalls now and
then at the event list's cursor (the map's second A lost: burning_lap, face_off and grand_prix with two xemus at
once, grand_prix once more alone, then it passed); run them one at a time and retry a STALLED one.

## Both merged (agent 52, 2026-11-28)

Agent 50's work (above) was made next to agent 51's (before it), and the two met in race, road_rage, split and
eliminator. Merged so that each keeps its own anchors:
- **pokes**: the union. The racing scenes keep agent 51's `fixed_steps`, `xemu_fe_rng`, pad-1-in-memory and
  game-time events and get agent 50's one-time code patches (`xemu_crash_seed0`, plus `xemu_turntable_hold` where
  there is a car select). Agent 50's old wall-clock `eliminated` poke gave way to agent 51's race-step one. crash got
  `xemu_crash_seed0` too: the port runs every virtual-clock scene with `B3_CRASHSEED=0`, so without the patch the
  original's EnterCrash variant would be the only clock-driven input left there.
- **race**: agent 51's `race_start_rt` (RT from before the load, race_hud at race step 540) with agent 50's intro window
  (`wait racestep>=58`, `shot race_intro 5 1`; xemu: the halt shot at g_worldTime >= 61.5 / 60). The turntable is
  pinned through SELECT CAR and unpinned before it.
- **road_rage**: agent 50's rr_intro (steps 58-62) and rr_card (step 97), then agent 51's card A at step 105 and
  rr_hud at 640.
- **split**: agent 50's turntable pin / unpin around the car selects, then agent 51's single P2 A and both RTs.
- **eliminator**: agent 50's el_intro window (card frames 118-124, the halt shot at hit 123) ends on frame 124, where
  the port's `press a` now lands (agent 51's had `frames 120`, one shot, A on frame 120): the original's memory-written
  card A moved with it, `step12+f120 / f126` -> `step12+f124 / f130`.
- **grand_prix** (new here): the first full run of the merge FAILed gp_final against a fresh capture (tile 70; agent
  50's capture had passed at 44.4): the FINAL STANDINGS rows show the rivals' car models and colours, which the
  original picked from g_feRandom on the wall clock. grand_prix now pins the generator through SELECT A COMPACT's A
  and the load as race / eliminator do (`fe_rng` / `xemu_fe_rng` at `step11+0.3-r0/swap`). With the same rivals the
  shot still differed in its title (STANDINGS / 1st PLACE alternate on game time; xemu's shot was wall-clock
  `step20+5.0`), so gp_final is frame-exact as the intro cards: `fixed_steps` on both sides, the port's frames
  298-304 after FINAL STANDINGS' screen write (`shot gp_final 7 1`), the original's halt shot at Update hit 303;
  grand_prix.keys' FINAL STANDINGS A moved from +7 s to +16 s (the guest runs at ~25 fps while a halt shot is armed).
  The GP's races still end on the wall-clock force_finish pokes.
- **Known limit: the Swap watch next to wall-clock pins and a halt shot.** A first try put gp_final on game time
  (`step20+f302/3/12`, as el_finish). That keeps xemurun's Swap watch (g_game.randomB) armed from the rivals' pin at
  step 11 through all three races, where the force_finish pins halt the guest every 0.5 s on the wall clock and
  gp1_intro's halt-shot breakpoint is armed too: two captures hung at race 1 (`halt()`: the GDB stub never answered
  the interrupt, `TimeoutError` in read_packet). Each pair alone works (race / eliminator: watch + halt shot;
  grand_prix before: halt shot + wall-clock pins, the watch removed at r0). Not debugged: keep a scene's game-time
  events and its wall-clock pins apart in time, or make the pins game-time (`rS-rS1/1`).
- **xemurun**: `--snap-at` and `--halt-shot` both kept; `--stop-after-shots` waits for the named shots, the game-time
  shots and the halt shots at every one of its three checks. The halt shots' breakpoint (CB3Game::Update 0x165F0)
  and the game-time Swap stop (a write watchpoint on g_game.randomB at 0x16617) are different GDB stops and coexist.
- **porttest `--env`**: one option for timing / determinism / run (`partition`, so `NAME=` alone is allowed);
  refused for `baseline`.

**Results** (deburn52, 136 traps; every xemu reference of boot, race, road_rage, split, crash, eliminator, world_tour,
grand_prix, burning_lap and face_off captured again one at a time on port 1341, burning_lap and grand_prix after a
STALLED try; the port baseline of all 12 scenes recorded again): `run --full --against both` **12/12 PASS, 99 EXACT /
58 CLOSE / 4 KNOWN, 0 FAIL** (agent 50: 99 / 53 / 9; agent 51: 94 / 44 / 23). Both agents' numbers held: race_intro
13.8 / tile 86.4, rr_intro 13.5, the car selects 4.6-4.7, boot title 4.4 / menu 4.3 (agent 50); race_hud 7.9, pause 5.3,
rr_hud 7.7, el_finish 9.5, el_results 6.9, crash_intro 7.2 (agent 51); gp_final 8.3 / tile 18.4 (was 10.3 / 44.4). The
4 KNOWN: dd_4_page (by design), world_tour/load_profile (another slot list), split/split_hud and crash/crash_score
(agent 51's open ones). `determinism --full` 99 EXACT (grand_prix again after its change: 10 EXACT); `options` 7/7
EXACT; `pacing` 2/2 PASS (180 Hz 3590 / 3598 on the grid, 120 Hz 2392 / 2397, 0 repeats). Negative control
(`run --full --against both --env B3_CRASHSEED=1`): all seven intros FAIL against both references (race_intro mad
39.3 vs xemu, rr_intro 39.0, wt_intro 34.0, gp1_intro 34.2, el_intro 38.6, bl_intro 31.9, fo_intro 26.3), plus the
race state lines against the baseline; 23 FAIL.

## Online race test: tools/onlinetest.py (on3, 2026-11-29)

Two muted deburn3 instances and our lobby server on this PC, on loopback only (pc-port-online.md "Two instances on
one PC (on3)"):

```sh
python port/lobbyserver/build.py                       # build/lobbyserver/deburn3-lobby.exe
python tools/onlinetest.py --exe build/port/deburn3_on3.exe [--out build/onlinetest/<stamp>] [--race-seconds 30]
                           [--timeout 420] [--port-offsets 40000,40010] [--netlog 0|1|2]
```

- **The server** runs on 127.0.0.1 on a free port with `--log-level debug`. Its log is `<out>/lobby.log`.
- **The instances**: A ("Alpha", port offset 40000) and B ("Bravo", 40010). Each has its own run folder
  (`<out>/a`, `<out>/b`: script, err.log, shots, its own empty HDD) and porttest's environment on the **real
  clock**: the session times its peers in frames, so both must keep the same pace.
- **A** signs in, goes to LOBBY SELECT > Room 1 > CREATE GAME and the car select, and waits in its game lobby.
- **B** is started once A's log shows `script log lobby-ready`. It goes to Room 1 > JOIN GAME, joins, picks a car
  and waits.
- **Starting the race**: when its session counts two players, A presses START until the lobby page is in state 0xB
  (the game started). Both then wait for the online task's race clock and hold RT for `--race-seconds`.
- **Milestones**, from the server log and both err.logs:
  - server: both sign-ins, the game created, B's 'gjoi', the 'gsta';
  - signin: both instances signed in;
  - peers: both registered the other's race port (DBUDP) and received race datagrams;
  - players: both sessions counted two players;
  - race: both reached the race and logged state lines over 90 % of `--race-seconds` of race clock;
  - clean: no TRAP or CRASH line, both scripts ran to their end and exited 0.

  Exit 0 when all hold, 1 otherwise. `<out>/summary.json` has the details. A run takes about 4-5 minutes; run it in
  the background (`--timeout` is per instance).
- Never pass build/port/deburn3.exe (refused). The default exe is **build/port/deburn3_online.exe**: link every
  online test build under that one name (`B3_PORT_EXE=deburn3_online.exe`), since each new exe name asks for a
  Windows Firewall approval. The server stays at build/lobbyserver/deburn3-lobby.exe.
- `--env K=V` (repeatable) passes extra variables to both instances (porttest drops the caller's B3_* variables),
  e.g. `--env B3_ONLINE_WATCHPOINT=1`.
- **2026-11-29 result (on3)**: every milestone except `race` and `clean`. A races 30 s with two cars. B fails to
  launch and returns to the sign-in screen.
- **2026-11-29 result (on4)**: all six milestones, three runs in a row (pc-port-online.md "How a joiner launches
  (on4)").
- **on5 options** (pc-port-online.md "The online name (on5)", "Online races in a row (on5)", "Any number of players
  on one address (on5)"):
  - `--races N`: N races in a row.
    - After each race but the last, every player's finish is forced (`force_finish`).
    - A on RESULTS: the game signs in again and enters Room 1 through LOBBY SELECT by itself; the script presses A
      through the BURNOUT POINTS screens. (Builds before 022216b9c, 2026-12-25, went to SELECT GAMERTAG, an error of
      the decompilation; the script waited for that screen until 2026-12-29 and fails with those builds now.)
    - The host creates the game again, and the others join it 30 s later.
    - The next race is awaited by the world clock going back (g_worldTime 0x60EA20 < 5 s).
    - Marks race<k> / raced<k> / finished<k> / back<k> / room<k> / lobby<k>; the `race` milestone needs every race.
  - `--players N` (2-8): instances a, b, c, ... named Alpha, Bravo, Charlie, ... with port offsets 40000 + 10 i
    (`--port-offsets` overrides). Each joiner starts once the previous one logged `script mark joined`.
  - `--profile-names`: no `B3_ONLINE_NAME`, so every instance signs in with its profile's name, BURNOUT. The `names`
    milestone checks that the server named them BURNOUT, BURNOUT2, ... and that each client took its name
    (`the server signed us in as`).
  - `--server-arg=ARG` (repeatable) passes an extra deburn3-lobby argument, e.g. `--server-arg=--resume-games
    --server-arg=1`.
  - The default `--timeout` grows with the races (+300 s each) and the players (+60 s each).
- **on6 option `--nat auto|off|relay`** (default auto; pc-port-online.md "NAT traversal (on6)"): `$B3_ONLINE_NAT` of
  every instance.
  - auto / relay add the milestone `nat`: each instance logged its ICE connection with every other player (`peer
    '...' (<virtual>) connected over ICE`) and received at least 100 race datagrams over ICE. The summary's
    `ice_peers` lists the selected pair's candidate types per peer (local/remote: host/host on one PC).
  - relay starts the server with `--turn 1`, gives each instance's agents a loopback address of their own
    (`B3_ONLINE_NAT_BIND=127.0.0.11`, .12, ...: the TURN server's permissions are per IP address, so on one PC only
    distinct addresses keep the direct path closed; with one shared address the first run picked srflx/prflx), and
    `nat` also wants `relay` in every selected pair.
  - `udp_rx` also counts datagrams received over ICE (relay mode receives none on the plain socket).
- **cp1 option `--crash-party`** (with `--players N`): a Crash Party of 3 rounds instead of a race, up to the start of round 2.
  - The mode is chosen in CREATE GAME's second page (GAME MODE, one step left of the first; junction 1).
  - Everyone drives straight on until the crash is over, presses Continue once all results are in, and A presses Next Round
    during the winner's replay. Nothing is forced.
  - Milestone `race` = every instance began round 2. The line `A after the order` lists the players whom A noted as having the
    order: only the first one, a bug of the original (0x2BE90) that has no effect in play and is not fixed.
  - `--owner-waits` pins the others' `m_dropped` to 0 on A's console from the order on. In this mode the game leaves it at 1,
    so that A's STATE_WAIT_ORDER_SENT ends at once; with the pin and three players A waits for ever, so this run must fail.
  - `--after-order LINES`: extra script lines of A after the order.
- **cp2 options `--double-impact`, `--team-crush`** (two players): these modes up to the results of round 2. The player limit is
  set to 2 in CREATE GAME, without which both modes are grey. Milestone `race` = both instances have the results of round 2.
  - `--kill-b round1|before-order|after-order` (`--kill-delay S`) ends B's process, so that no "leave" message goes out; the
    milestones then look at A alone. `--order-delay FRAMES`: how long A stays at the results before the order.
  - `--force LINES`: extra script lines of A just before the order, for forced runs.
- Limit of the test:
  - Never run two onlinetests at once: both bind the same UDP ports (41000, 41010, ...), and the second's instances
    fail to bind (`bind FAILED` in err.log).

## What is left

- ~~xemu references for split screen (xemurun binds one keyboard pad) and World Tour from a progressed profile~~
  (agent 49: split by in-guest pad-2 writes; World Tour from the unlocked profile.)
- ~~The original's inputs run on the wall clock, so race / crash moments never line up with the port's~~ (agent 51:
  game-time events, above). Left: the two builds drive the same race for ~10 s only (the float drift above); split's
  dust cloud; the crash. A port aid computing `rsqrtss` exactly (as QEMU does) would test the drift hypothesis.
- Save safety: killing the process at each step of a save (the round trip and damaged files: agent 49, `saves`), a
  release smoke test with the save / settings folders byte-checked, a `--bug-report` bundle (pc-port-gaps.md
  "Testing" 4, 6, 7).
- More scenes: Time Attack, Crash Party, XBOX LIVE (agent 31). (Grand Prix, Eliminator and Burning Lap ends: agent
  46; Face-Off: agent 49, above.) Split screen's later moments (P2's inputs are memory writes in xemu: a P2 pause or
  result screen needs more `xemu_pad2_*` macros).
