# wb6: movies, sound, Firefox and the saves fallback in the browser build (2026-12-02)

Details: pc-port-web.md "Movies, sound, Firefox and the saves fallback (wb6)".

## Result

1. **Movies** decode and play in the browser, read from the packed image through the block cache (a `fopencookie` stream over
   `PortVf*`, no cache/disc copy). The "DLL missing" message was a red herring: the decoder was linked in; the failure was the
   copy to a real file path.
2. **Sound**: the mixer's own thread feeds an AudioWorklet through a ring in the wasm memory; "click to enable sound" until the
   first gesture. Chrome 158: 0 underruns in 14,800 blocks (40 s), ring fill 1,800 avg, output latency 40-56 ms, non-silent
   music / movie audio. Firefox 161: 0 underruns in 16,700 blocks (45 s).
3. **Firefox 161** (installed under D:/Tools/firefox from the release installer with 7-Zip; no registry): it showed a black
   screen. Cause: the pretransformed vertex shaders put vertices exactly on the far plane (z == w); Naga's code rounds past it and
   the primitive is clipped. `ScreenToClip` in port/xd3d/shadergen_wgsl.cpp now clamps z to [0, w]. Firefox renders the movies,
   the title and the main menu (script boot at 24 s). Headless Firefox on Windows has no adapter, so the tests use a visible
   window.
4. **Saves fallback**: OPFS when the server has no endpoints (`serve.py --no-saves` to test), proxied to the main thread (the
   game's thread never services promises); Export / Import saves buttons (zip).
5. **Output folder**: `webbuild.py --site DIR` (`$B3_WEB_SITE`); this batch's site is build/web_wb6/site (obj / gen copied to
   build/web_wb6 with `B3_WEB_OUT`), its game/ links to the existing XISO; build/web/site and the user's server were not touched.

## Files

port/web/shell/{webaudio.js (new), browserio.js, index.html, serve.py}, port/web/platform/{webaudio.cpp (new), browserfs.cpp},
port/audio/mixer.cpp (`#ifdef __EMSCRIPTEN__` in StartSdl), port/platform/xmv.cpp (web-only path),
port/xd3d/shadergen_wgsl.cpp (z clamp), port/gfx/webgpu/wgpu_exec.cpp (env-gated diagnostics),
tools/{webbuild.py (--site), webdata.py (js-library, FS export), webbrowser_test.py, webfirefox_test.py (new)}, PROGRESS.md,
docs. Not committed.

## Checks

- Windows: `B3_PORT_EXE=deburn3_wb6.exe portbuild.py --link --data`; `porttest run --full --against baseline --exe
  build/port/deburn3_wb6.exe`: 13/13 PASS, 109 EXACT (the z clamp is in a file the Windows build compiles).
- Node link (own dir: `B3_WEB_OUT=build/web_wb6 webbuild.py --link`) + `porttest --exe build/web_wb6/deburn3.js --gfx headless
  --scene mp_menu --scene boot`: 2/2 runs pass (state EXACT; the shots are "no port shot" under the headless gfx, as in wb5).
- tools/test_webserve.py: all passed (with the new `--no-saves` code in place).
- Chrome boot script to the main menu with the new build: mark mainmenu at 19.1 s (wb5: 18.8 s).

## Open

Safari; rumble; fill-size tuning for audio latency; a user without a mouse needs one click for sound; the diagnostics in
wgpu_exec.cpp (`B3_WEBGPU_TESTCLEAR / ERRSCOPE / TRACE`) are documented and inert unless set.
To serve this build to the user: `python D:/Projects/burnout3recomp/build/web_wb6/site/serve.py --host 0.0.0.0 --https --port <port>`.
