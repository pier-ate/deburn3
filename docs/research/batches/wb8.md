# wb8: web build performance (2026-12-04, Opus)

Goal: a steady 60 frames/s in races in Firefox and Chrome (user: 60 is the floor, the game's timing is tied to it).
Details, method and all numbers: pc-port-web.md "Performance (wb8)".

## Result

Race window of the benchmark (60 s of race steps, internal resolution 1719x1289, this PC: i7-13700K, RX 9060 XT, a 180 Hz
display; fps per 60 Hz blank, the game's own 30 Hz scenes counted as on time):

| Browser | before: avg / 1 % low / min / late frames | after: avg / 1 % low / min / late frames |
| --- | --- | --- |
| Firefox 161 (visible window) | 39.3 / 22.1 / 9.5 / 89 % (wb7 build) | **59.9 / 51.5 / 12.7 / 1.6 %** |
| Chrome (headless) | 54.5 / 29.8 / 17.5 / 14 % (wb7 build, raw) | **59.9 / 57.8 / 24.6 / 0.7 %** |

"Late" = a present interval over 17.5 ms; at 180 Hz a late frame is one animation frame (5.6 ms) late, then the next comes
early. The minimum is one 70-90 ms frame per run (a pipeline creation / the race's first frames). Firefox at 640x480: the
same (1.8 %); GPU fill is not a factor here.

Time per frame before -> after:
- Firefox: render-thread executor 14.8 -> 6.2 ms (draws 14.4 -> 4.3 ms; writeBuffer calls 1,049 -> 1-2 per frame), GPU latency
  31.6 -> 21.6 ms, animation frames skipped by the in-flight limit 247 -> 0.8 per 120 presents, game thread 3 ms of CPU
  (unchanged), the limiter's timer waking up to 16 ms late (~80 % of waits) -> no timer waits.
- Chrome: executor 5.1 -> 3.6 ms, game thread 3 ms, limiter timer 2-5 late wake-ups per 120 frames (up to 15 ms) -> none.

Headroom per change (Firefox, late frames / 1 % low): all three off 69.8 % / 34.6; + batched uploads and state 19.8 % / 30.0
(avg 48.8 -> 59.2); + render-thread pacing 9.0 % / 46.9; + in-flight limit 3 1.6 % / 51.5. Chrome: off 4.2 % / 44.8, all on
0.7 % / 57.8.

## Changes

- port/gfx/webgpu/wgpu_exec.cpp: uploads gathered into one `writeBuffer` per 8 MB batch / submit, constant blocks
  deduplicated, redundant pass state skipped (`$B3_WEBGPU_BATCH`, default 7, 0 = wb7); the present cadence (one game frame
  per limiter period x blanks on the animation frames, locked to the display near 60 Hz, an absolute schedule on faster
  displays; the rAF time stamp); futex wake of the game thread at each present; in-flight limit 3 (was 2); `$B3_WEB_PROF`
  (prof rt / prof iv lines).
- port/gfx/webgpu/wgpu_backend.cpp: `$B3_WEB_PACE` (default 1) / `$B3_WEB_AHEAD` (default 1), `b3_wgpu_paces()`, the
  presents carry the limiter rate and the frame's blanks, a futex wait for the render thread instead of a sleep loop;
  `$B3_WEB_PROF` (prof gt lines).
- port/gfx/webgpu/wgpu_protocol.h: `PresentPayload::blanks`, `hz`.
- port/xd3d/device.cpp: `#if defined(__EMSCRIPTEN__)` the frame limiter (`PaceFrame`) is skipped while `b3_wgpu_paces()`
  (a weak symbol; the Windows build compiles `WebPresentPaces()` as `false`).
- port/web/platform/win32.cpp: per-thread time in WaitFor* / Sleep and timer wake-up lateness (`b3_prof_wait`,
  `b3_prof_timer`); browserfs.cpp: per-thread disc-read and XHR time (`b3_prof_disc`). Counters only.
- tools/webprof.py (new): the summary of a prof log (fps percentiles, late share, rt / gt averages) and of DevTools CPU
  profiles. tools/webbrowser_test.py `--cpuprofile T0,T1` (DevTools profiler on every worker), `--cpu-interval`.
- port/web/README.md: the three page options. docs/research/pc-port-web.md: "Performance (wb8)".
- Benchmark script: build/web_wb8/bench_race.txt (not tracked).

Rejected / not needed, with numbers: replacing `-sEMULATE_FUNCTION_POINTER_CASTS` (the game thread needs 3 ms per frame),
compiler options (-O2, no assertions / SAFE_HEAP already), disc reads (0.01 ms / frame), the mixer (~9 % of its own core,
not on the frame's path), pipeline creation (0-5 per 2 s in races), GPU fill (640x480 = 1719x1289).

## Correctness

- Node build of this tree (`porttest run --full --against baseline --exe build/web_wb8/deburn3.js --gfx headless`): 13/13
  PASS, 5 state-EXACT scenes (boot, driver_details, pc_settings_fe, mp_menu, split), race identical through 15.7 s (first
  differing sample t16.000), crash 13 s, road_rage 5 s, world_tour / grand_prix / eliminator / burning_lap 9 s, face_off
  10 s: the same as wb4.
- Firefox freezes: `tools/webfreeze.py --site build/web_wb8/site --runs 3 --secs 200 --script <the race scene's script>` (with
  its shots): 3 runs, 0 froze (pause menu included).
- Windows: `B3_PORT_EXE=deburn3_wb8.exe python tools/portbuild.py --link --data`, `porttest run --full --against baseline
  --exe build/port/deburn3_wb8.exe`: 13/13 PASS, 109 EXACT.

## Served build

build/web_wb8/site (game/ linked to build/web/site/game/deburn3-assets.xiso): `python build/web_wb8/site/serve.py --port <p>`.

## Open

1. Not measured on a real 60 Hz display (this one is 180 Hz; Firefox's `layout.frame_rate=60` software timer itself
   delivers animation frames 31 ms apart ~12 times per 2 s, so that row, 9.3 % late, measures the timer). The user's PC
   and the Retina Mac: re-measure with `?B3_WEB_PROF=1&log=1` and `python tools/webprof.py <page log>`.
2. Firefox's GPU process answers `onSubmittedWorkDone` ~21 ms after a submit (any resolution): two frames of delay.
3. Per-draw vertex-buffer binds remain (~1-3 calls per draw); pipeline creation is synchronous.
