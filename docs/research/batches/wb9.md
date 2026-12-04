# wb9: web build frame pacing and hitches (2026-12-04, Opus)

Goal (user): no visible drops in races in Firefox and Chrome; 1 % low >= 59 and 0.1 % low >= 55 fps, no frame over
25 ms after a race's first second, every frame's work well under 8 ms. Details, method and every number:
pc-port-web.md "Frame pacing and hitches (wb9)".

## Result

Race window of wb8's benchmark (build/web_wb9/bench_race.txt: 60 s of racing, internal 1719x1289, this PC: i7-13700K,
RX 9060 XT, 180 Hz display). "Delivered" = the interval between the animation frames that showed two pictures (new
`prof dv`; wb8's `prof iv` measured when the work finished), per 60 Hz blank:

| Browser | before (every wb9 switch off = wb8): avg / 1 % low / 0.1 % low / min, late, > 25 ms | after (defaults) |
| --- | --- | --- |
| Firefox 161 (window) | 59.8 / 59.9 / 45.0 / 13.9, 0.65 %, 3 | **59.9 / 59.9 / 58.8 / 56.5, 0.03 %, 0**; final build again: 59.9 / 59.9 / 58.8 / 37.2, 0.09 %, 1 (a browser-late animation frame) |
| Chrome (window) | 59.9 / 45.5 / 45.0 / 25.7, 1.79 %, 1 | **60.0 / 59.5 / 59.2 / 50.5, 0.09 %, 0** |
| Chrome (headless) | wb8 build: 1 % low 56.2, 0.1 % low 44.6 (work-done intervals), 1.2 % late | 60.0 / 59.2 / 54.6 / 44.8, 0.12 %, 0 |

CPU per frame (avg / p99): game thread 2.9 / 4.0 ms; render thread Firefox 6.1 / 8.0 ms (wb8 6.5 / 8.7), Chrome 3.4 /
4.3 ms; the present tick (the task the vertical blank waits for) 0.15 / 0.5 ms (wb8: 1.9 / 3.7 in Firefox). Firefox's
GPU latency 21.7 -> ~10 ms.

Hitches: the race start in Firefox 290 ms -> 39 ms (3 pipelines that were not in the list yet; no hitch at all in the
final run, whose list had them),
Firefox's 66-72 ms frame ~12 s into the race -> none, Firefox's single 27-28 ms frames (draws in the present's task) ->
none, the 22.2 ms frame every ~6 s on the 180 Hz display -> none. Left: an animation frame the browser itself delivers
15-20 ms late, about once a minute in Firefox (a 26-28 ms frame in most A/B runs and in one of the two default runs) and
a few times a minute in headless Chrome; none of our tasks is running long then (present tick max 1-2 ms).

## nfsu2.xyz

WebGPU only, game in wasm workers, renderer in its own JS module worker with the OffscreenCanvas transferred once (main
thread fallback), the worker's own rAF plus an `Atomics.waitAsync` loop that processes the game's GPU work as it
arrives, a Firefox-only "poke" (empty submits every 1 ms while a frame waits for the GPU), pipelines recorded and warmed
at the next start from localStorage (paced: one at a time, 16 ms apart, in Firefox), the display rate measured and the
game run at 60 / 120 / 240 fps (a variable-time-step PC game; its page says "up to 120 fps"). Taken over: the early
execution, the poke, the pipeline list, display locking. Write-up: pc-port-web.md "What nfsu2.xyz does".

## Changes (each switchable by a page parameter)

- port/gfx/webgpu/wgpu_exec.cpp
  - `$B3_WEB_LOCK` (default 1): the present cadence locks to displays at 1-4 x the game's rate (180 Hz = 3 x 60):
    no more 59.94-vs-60.00 slip every ~6 s.
  - `$B3_WEBGPU_EARLY` (default 1): a frame's commands are executed and submitted as soon as the game commits its present
    (Atomics.waitAsync on `framesQueued`, or a 0 ms timeout after each animation frame); the due animation frame only
    runs the post chain + blit + submit.
  - `$B3_WEBGPU_POKE` (default: Firefox only): empty submits every ~1 ms while presented frames are on the GPU.
  - `$B3_WEBGPU_ASYNCPIPE` (default 1): game pipelines created with `createRenderPipelineAsync`, draws left out until
    ready; shader records unique per WGSL text.
  - `$B3_WEBGPU_PREWARM` (default 1) / `$B3_WEBGPU_SEED`: the pipeline list `saves/_cache/webgpu_pipelines.bin`
    (written by a helper pthread 4 s after the last new pipeline; read at start-up and created asynchronously), plus the
    site's optional `webgpu_seed.bin`.
  - `$B3_WEBGPU_BATCH` bit 8 (default now 15): one-stream draws read the ring bound once per pass (firstVertex /
    firstIndex / baseVertex), the constant stream block reused: Firefox's draws 4.5 -> 3.5 ms per frame.
  - `$B3_WEB_PROF`: `prof dv` / `prof dl` (delivered intervals, present tick, early time, async pipelines, pokes),
    `prof hitch` lines.
- port/gfx/webgpu/wgpu_backend.cpp: `PresentImpl` notifies `framesQueued` (the early execution's wake-up).
- tools/webprof.py: work-done and delivered distributions with histograms, > 25 ms counts, hitch lines, game-thread busy
  p99 / max, present tick.
- tools/webbrowser_test.py `--visible` (a Chrome window; occlusion throttling off).
- tools/webseed.py (new): merges pipeline lists into `<web out>/webgpu_seed.bin`; tools/webbuild.py `--site` copies it
  beside index.html.
- port/web/README.md: the new page options and the seed step.

Not changed, with reasons: main-thread rendering (needs another link; the worker now delivers 99.9 % of frames on their
blank, the rest are browser-late animation frames that would hit the main thread too), render bundles (the game sends
fresh vertex data every frame).

## Correctness

- Node build of this tree (`porttest run --full --against baseline --exe build/web_wb9/deburn3.js --gfx headless`):
  13/13 PASS, 5 state-EXACT, race identical through 15.7 s (first differing sample t16.000), crash t13.017, road_rage
  t5.000: as wb8. None of the changes is in the simulation.
- Windows: not built (nothing it compiles changed: port/gfx/webgpu/ and tools only).
- Firefox freezes (`tools/webfreeze.py --site build/web_wb9/site --script <race scene script>`, shots included, 200 s
  each): 6 runs, 5 OK, 1 flagged at the static car-select screen (native baseline shots there are byte-identical; the
  script stays ~4 s, the stale limit is 4 s); 3 `--keep-going` runs passed it. No canvas freeze.
- Chrome: the race scene's script runs to its last mark (`race_resumed`, `script done` at frame 14073).
- First session from the seed: `66 shaders and 108 pipelines from webgpu_seed.bin started`, then the browser's own list
  written.

## Served build

build/web_wb9/site (game/ linked to build/web/site/game/deburn3-assets.xiso, `webgpu_seed.bin` from the benchmark's
list): `python build/web_wb9/site/serve.py --port <p>` (not 8000 / 8001).

## Open

1. Not measured on a real 60 Hz display or the user's other machines: `?B3_WEB_PROF=1&log=1`, then
   `python tools/webprof.py <page log>` (the `delivered (dv)` line).
2. 144 Hz displays alternate 2 and 3 refreshes per game frame (no multiple of 60); interpolated presents (the FRAME
   RATE setting, port/render/interp.cpp) are not tried in the browser.
3. A browser's first session without a seed still compiles new scenes' pipelines at first use (a Firefox hitch); the
   seed covers the benchmark's scenes only (boot, menus, one race).
4. Browser-late animation frames (15-20 ms gaps, ~1 per minute in Firefox: one 26-28 ms frame) are the only > 25 ms
   frames left in races; not ruled out: a GC in the render worker, or the early-execution task (up to 7-9 ms) delaying an
   animation frame (executing in ~2 ms slices would bound that).
