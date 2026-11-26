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
python tools/porttest.py baseline --full --exe build/port/deburnNN.exe     # the port's own references
python tools/porttest.py check --full --exe build/port/deburnNN.exe        # = run --against baseline (regressions)
python tools/porttest.py run --full --against both --exe ...   # baseline + the original; --quick = 3 scenes
python tools/porttest.py xemu --full --jobs 2 --port 1341      # the original's references (never port 1250)
python tools/porttest.py determinism --scene race              # the same scene twice: shots + state must agree
python tools/porttest.py options [--scene race] [--option frame_rate ..]  # option off vs on: game state must agree
python tools/porttest.py movies                                # XMV playback vs FFmpeg's decode of the same file
python tools/porttest.py timing [--real] [--refresh 144]       # frame-time statistics ($B3_FRAMETIME)
python tools/porttest.py units                                 # settings round trip, b3port.ini migration, key map, mixer
python tools/porttest.py compare DIR_A DIR_B                   # two finished scene directories
python tools/porttest.py rescore build/porttest/runs/<stamp>_<tag> [--against both]   # compare a finished run again
                                                               # (after changing masks / thresholds / KNOWN)
python tools/porttest.py options build/porttest/runs/<stamp>_options   # re-score a finished options run
```

Note `check` always compares against the baseline only; use `run --against both` for both references.

`--exe` defaults to build/port/deburn3.exe (the user's play build; tests only read it) or `$B3_PORTTEST_EXE`.
`--gfx headless` runs without a window (no shots; state only). `--jobs N` runs scenes in parallel (each its own
HDD copy, B3_CACHE and working directory). Exit code: 0 when every run PASSes and no verdict is FAIL, 1 otherwise.

Every port run: `B3_AUDIO=null` (muted), a fresh copy of its HDD (empty, or a pinned save), its own `B3_CACHE`
(deleted after the run), `B3_INI=` (no settings file), the virtual clock with every deterministic aid
(`B3_FPS=0 B3_VCLOCK=1 B3_DVDSYNC=1 B3_AUDIO_NULLSYNC=1 B3_FIXEDTIME=1`), `B3_STATELOG=60`, `B3_EVENTS=1`,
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
- `shot <name> [N [EVERY]]`: `shot_<name>.png`, or a window of N shots EVERY frames apart (`shot_<name>.<i>.png`);
  comparisons take the best-matching pair.
- `mark <name>`: splits the run into named parts (state lines are compared per mark).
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

All but world_tour start from an empty HDD: NEW PROFILE without saving (autosave disabled), as agent 31's xsl.keys
does on the original, so both sides play a fresh profile (a fresh profile sees the race / crash training videos;
the scripts wait them out with `wait task=race timeout 12000`).

| Scene | Suites | Anchors and shots |
|---|---|---|
| boot | quick, full | intro skipped with A until `screen=+0x31E4` (title: shot 3 s after), START until `screen=+0x3184`, A until `+0x1810`, A until the box is up (`mem:0x55682A/2==1`), NO, the autosave box's cursor to YES, A until `screen=+0x0` (main menu: shot) |
| driver_details | quick, full | DRIVER DETAILS (`+0x2F0`), per row 0-6 the cursor (0x559684) and a shot of the info panel; rows 0-4 A until `screenchanged` (page shot), B until `screen=+0x2F0` |
| race | quick, full, options | SELECT MODE / OPTIONS / CAR (`+0x214`, `+0x2340`, `+0x2B8`), A until the screen leaves the car select, `task=race` (after the training video), race intro at `racestep>=60`, RT from step 120, HUD at step 1800 once `hud` (not in a crash camera), START until `pause`, the pause cursor to PC SETTINGS, each PC SETTINGS page (DISPLAY, GRAPHICS, AUDIO, CONTROLS, GAMEPLAY; B cancels), START until `nopause`, step 2700 |
| pc_settings_fe | full | DRIVER DETAILS > SETTINGS > PC SETTINGS and its five pages (port only) |
| crash | full | SELECT MODE cursor 3, JUNCTION SELECTION (`+0x3304`), car, `task=race`, the intro card (`+0xC14`), A until `+0xC0C`, A until `racestep>=30`, RT, `hudhidden`, the score (`+0xD90`), A to CRASH RESULTS, A to SAVE PROFILE |
| road_rage | full | SELECT MODE cursor 2, options, car, `task=race`, the intro card, HUD at step 1800 |
| split | full | `B3_PADS=2`: MULTIPLAYER, RACE, P1 / P2 SELECT CAR (A on pad 0 / pad 1), `task=split`, both pads on RT, split HUD at step 1200 |
| world_tour | full | `hdd = build/porttest/hdd/saved1` (agent 15's save: 210 points, one gold): SELECT OPTION, LOAD PROFILE, 'Load successful' (`mem:0x55682C/4==0x10000`: one row), CRASH NAV globe / map / event list, the car, the event's intro card (A until `racestep>=30`), HUD at step 1200 |
| x_* | explore | discovery scripts (dumps, many shots); not part of a suite |

The xemu macros (config/porttest/xemu): menu.keys (boot), driver_details.keys, race.keys, crash.keys,
road_rage.keys; split screen (xemurun binds one pad) and world_tour (the xemu base HDD holds another profile) have
none. Their shots are `--shot-at stepN+T/3/EVERY:<name>` (a tools/xemurun.py option added for this: lossless PNGs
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
  (front end: screen, menu flow, lobby cars, 2D nodes, widgets), plus every `hash` line. Known noise: the race
  intro's camera for its first 4.1 s (`[[known_state]]`).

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
  original's keys run on the wall clock), the crash score tally, SELECT MODE (Crash) (backdrop movie), Driver
  Details > SETTINGS (the port's PC SETTINGS row by design).

**Determinism** (`determinism --full`, same exe twice): every shot and every state sample EXACT except the race
intro shots (race_intro, rr_card, rr_intro) and the race state samples of the first 4 s (t 0.017-4.0), which differ
run to run in the **cars** hash too, not only the camera as agent 28 found (the hashes are cumulative: the car
matrices differ during the intro fly-by; car 0's position does not). Listed as `[[known_state]]` and per-scene
`known`.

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

## What is left

- xemu references for split screen (xemurun binds one keyboard pad) and World Tour from a progressed profile (a
  saved, progressed xemu HDD: none exists; see pc-port.md agent 31 "Not done").
- The original's inputs run on the wall clock, so race / crash moments never line up with the port's; those shots
  are KNOWN. Pinning the original to game time (keys on g_worldTime through `--poke`-style halts, `--seed-rng`) would
  make race HUD comparisons meaningful.
- Save safety (kill at each step of a save), a release smoke test with the save / settings folders byte-checked, a
  `--bug-report` bundle (pc-port-gaps.md "Testing" 4, 6, 7).
- More scenes: Time Attack, Grand Prix / Face-Off / Eliminator ends, Burning Lap, Crash Party, XBOX LIVE (agent 31).
