# wb7: the Firefox freeze (2026-12-02/03, Opus, overnight)

Brief: build/coord/web_freeze_brief.md. Mid-batch changes from the user: no Firefox bug report (not even a draft); no
Safari work (goal 3 dropped). Details and numbers: pc-port-web.md "Firefox freeze (wb7)".

## Result

1. **Reproduced** in Firefox 161 on Windows (visible window): `tools/webfreeze.py` (new) runs the page N times, screenshots
   the canvas every second and reads the render thread's present counter (`Module._b3_wgpu_frames()`, new export). With the
   race test script it froze in every run (9/9 at 8-9 s, at the title's `shot` lines; 2/2 at ~31 s without the shots, the
   race loading). Chrome: no freeze with the same tool.
2. **Cause**: a main-thread garbage collection of the transferred (neutered) OffscreenCanvas objects that Emscripten's
   two-hop canvas hand-over (main -> game pthread -> main -> render pthread) leaves unreferenced on the main thread. After
   Firefox collects them the canvas element stops showing what the worker presents. The game triggers full GCs through
   MEMFS (file writes are proxied to the main thread: the shots' 3.6 MB PNGs, loading); a test allocating 60 x 7.3 MB on
   the main thread froze it on demand.
3. **Fix**: port/web/shell/index.html keeps every OffscreenCanvas the main thread posts to a worker in
   `window.b3KeptOffscreen` (a `Worker.prototype.postMessage` wrapper installed before deburn3.js). Page-only, no wasm
   change, no cost. `?B3_KEEPOFFSCREEN=0` = the old behaviour.
4. **After**: race script 4 x 200 s (menus, race, pause), GC stress 4/4, idle 3 x 120 s: no freeze (two runs flagged the
   race's PAUSED menu, a still picture; see below). With `B3_KEEPOFFSCREEN=0` the GC stress froze 2/2.

## Also

- `webbuild.py --site`: the link does not touch `<site>/game` (several relinks here kept it). Guards added: the manifest is
  remembered before the link and restored if missing, and the link prints what game/ holds. `webpack_game.py --link`
  refuses a source that is the output folder's own image (it deleted it before).
- Diagnostics added (inert unless set; listed in pc-port-web.md): TESTGAP, TESTREAD(+MODE), TESTFREE, RECONFIG, KEEPALIVE,
  TESTGREAD, TESTGREADMID, TESTFS, and a `compat:` line at device start. Format switches written before Safari was dropped
  (RGBA, NOMIPS, SAMPLER, NOBGRAVTX, UPLOAD) stay inert and untested in Safari. Always on: texture mip counts are clamped to
  WebGPU's maximum.
- build/web_wb7/site/repro.html: a standalone page (worker + transferred canvas + main-thread allocation); one hop never
  froze, two hops went blank even without a GC: not a minimal repro of the bug; kept local.
- Two "froze" flags in the after-runs were the race's PAUSED menu (a still picture > 4 s); a `--keep-going` run shows the
  picture changing again 5 s later. Chrome race script on the wb7 build (webbrowser_test.py, as race_check2): completes,
  race_hud at 172.0 s, race_resumed 239.0 s, script done (build/web_wb7/race_chrome.log).

## Files

port/web/shell/index.html (the fix), port/gfx/webgpu/wgpu_exec.cpp, port/gfx/webgpu/wgpu_backend.cpp (diagnostics, export),
tools/webfreeze.py (new), tools/webdata.py (export `_b3_wgpu_frames`), tools/webbuild.py (game/ guard), tools/webpack_game.py
(--link guard), docs. Nothing the Windows build compiles changed (port/gfx/webgpu and the shell are web-only), so no
Windows suite run was needed. Not committed.

## Site

build/web_wb7/site (game/ linked to build/web/site/game/deburn3-assets.xiso). Serve:
`python build/web_wb7/site/serve.py --host 0.0.0.0 --https --port <port>`. For the user's live site only index.html matters:
copying build/web_wb7/site/index.html over build/web_main/site/index.html fixes it without a relink (deburn3.js / .wasm from
wb7 add only diagnostics and the export).
