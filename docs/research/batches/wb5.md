# wb5: the game in a browser tab (2026-12-02)

Details: pc-port-web.md "Browser shell (wb5)".

## Result

Milestone reached. `webbuild.py --browser --link` + `webpack_game.py <iso>` + `serve.py`: headless Chrome 158 and Edge run
the porttest boot script to the main menu with WebGPU, 60 frames/s, ~1.5 s from page load to the first game frame, 18.8 s
to the main menu (script, movies skipped). Screenshots: build/web/shots/shot_040s.png (main menu), shot_055s.png /
shot_070s.png (profile dialogs), build/web/shots_edge, shots_link (linked Redump), shots_https (LAN IP over TLS).
Firefox not installed (not tried).

## Deliverables

1. tools/webpack_game.py (+ `--link`), XISO writer verified with tools/xdvdfs.py (now finds the partition base), a file
   comparison against the source image, and the native deburn3_wb5.exe's disc.cpp (boots to the main menu from the XISO).
2. port/web/shell/serve.py (+ tools/test_webserve.py, 40 checks): COOP/COEP, MIME, Range, linked image, saves endpoints,
   traversal-safe, `--host`, `--https` (self-signed cert in `<site>/cert/`, LAN IPs in the SAN).
3. Disc over HTTP: win32.cpp `CreateFileA` remote handles -> port/web/platform/browserfs.cpp (block cache) ->
   port/web/shell/browserio.js (sync XHR; text/x-user-defined on the main thread, where the XBE is read by a static
   constructor, arraybuffer on workers). Saves/ini through serve.py with write-back on close / rename / fclose (wrap).
4. Browser link: tools/webbuild.py `--browser`, tools/webdata.py `BROWSER`; port/web/shell/{index.html,browser_env.js};
   keyboard + Gamepad input through `b3_web_pad` (port/platform/window.cpp, `#if __EMSCRIPTEN__`).
5. tools/webbrowser_test.py (stdlib CDP client).
6. Docs: pc-port-web.md section, this file, PROGRESS.md.

## Checks

- Windows: `B3_PORT_EXE=deburn3_wb5.exe portbuild.py --link --data`; `porttest run --full --against baseline --exe
  build/port/deburn3_wb5.exe`: 13/13 PASS, 109 EXACT. build/port/deburn3.exe untouched.
- Node mode: `webbuild.py --link` links; `porttest run --exe build/web/deburn3.js --gfx headless --scene mp_menu --scene
  boot`: both PASS (state EXACT).
- Saves: settings change -> deburn3.ini PUT to the server -> loaded on the next start.
- Over `https://<lan-ip>:8765` (headless Chrome, --ignore-certificate-errors): crossOriginIsolated, secure context, WebGPU.

## Open

Movies / music not decoded in the web build (delay-load shim), AudioContext resume on first gesture, OPFS fallback,
Firefox, rumble / key remapping, race in the browser (wb4's parity first), `fclose` save path not exercised.
Files changed outside port/web and tools: port/platform/window.cpp (guarded), tools/xdvdfs.py.
