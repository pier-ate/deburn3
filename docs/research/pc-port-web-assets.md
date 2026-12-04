# Web build: game assets (plan, 2026-12-02)

User decisions, 2026-12-02:
- The web build is **not a hosted or shared web site**. People run it on their own setup.
- Players are not made to pick the ISO on every visit. A **pack step** puts the assets into the local environment, and a
  local web server serves them with the game.
- Hosting is decided later; local comes first.

The build itself is documented in pc-port-web.md (batches wb1 / wb2).

## What the game reads

The disc's game partition holds 2.4 GB of files the game uses:
- `Tracks/` 1.8 GB;
- `ovid/` 332 MB of XMV movies;
- `pveh/` 98 MB;
- `sound/` 18 MB;
- `Data/` 13 MB;
- `Graphics/` 0.75 MB;
- `default.xbe` 4.2 MB, read at start-up for the data image (port/platform/xbedata.cpp) and checked by SHA-1.

`dashupdate.xbe` (56 MB) and `update.xbe` are never read. The Redump image is 7.8 GB, mostly padding and the video
partition.

## Layout

```
deburn3-web/                  what the build produces (our code only, no game bytes)
  index.html  deburn3.js  deburn3.wasm  deburn3.worker.js ...
  serve.py                    local server: COOP/COEP headers, HTTP range requests, 127.0.0.1 by default
  game/                       written by the pack step, never by the build
    deburn3-assets.xiso       the used files only (~2.4 GB), one file, range-readable
    manifest.json             XBE SHA-1, image size, pack tool version
  saves/  deburn3.ini         written by the game through serve.py (see Saves)
```

## The pack step: `deburn3-web pack <image or extracted folder>`

- **Input:** a Redump `.iso`, an XISO, or an extracted disc folder.
- **Check:** `default.xbe` must be the USA retail XBE (SHA-1 `2b25b18c...`); any other XBE is refused with a clear
  message.
- **Output:** a trimmed **XISO** holding only the files the game reads, written into `game/`, plus `manifest.json`.
- **Why one image file rather than a folder:**
  - port/platform/disc.cpp already reads XISO with positioned reads (loc1);
  - one file is one URL for range requests;
  - it is half the size of the Redump image and leaves the user's ISO untouched.
- **Shortcut:** `--link` points the manifest at the user's existing `.iso` (serve.py serves it at the same URL), so
  nothing is copied. This costs no disk, but the ISO must stay where it is.
- **Tooling:** one tool written once and used by every build. Either Python (tools/xdvdfs.py already reads both image
  layouts and has `extract-all`) or the port's own disc.cpp in a small C++ tool. The XISO writer is new.

## How the game reads it in the browser

- The game thread runs in a Web Worker (PROXY_TO_PTHREAD), where blocking reads are allowed.
- disc.cpp's positioned-read interface gets a web backend: **synchronous HTTP range requests** (sync XHR with an
  `arraybuffer` response is allowed in workers) against `game/deburn3-assets.xiso`.
- The backend keeps a block cache (e.g. 256 KB blocks, LRU in memory) so the game's small reads don't each cost a
  request. Against 127.0.0.1 a request takes about a millisecond.
- The same backend serves the **movies** straight from the image. This also settles the native build's open item:
  loc1 copies the movies to cache/disc today.
- Emscripten's preloading, `--preload-file` and lazy-file FS are not used: the image is too big to preload, and
  disc.cpp already does the indexing.

## Saves and settings

- **serve.py mode (default):** the game writes `saves/` and `deburn3.ini` through small `PUT` / `GET` endpoints on
  serve.py, on the server's disk next to the assets. They survive clearing browser data, and backing them up works as
  it does for the native build. The save format and folder layout are the native ones, so saves can be copied between
  the native and web builds.
- **Any other static server (fallback):** saves go to the browser's OPFS, with Export / Import buttons on the page.
- **Shader / pipeline cache:** browser storage (IndexedDB or OPFS). It is derived per machine and never written to
  the server.

## Our own files must carry no game bytes

The native build's generated `build/port/data/portdata_xcu.cpp` is the XBE's 16,433 `.CRT$XCU` initialiser results,
evaluated at build time by tools/portxcu.py from the user's `default.xbe`. They are compiled into the exe, so every
built exe contains values taken from the game. That is fine for a personal build, but not for anything handed to
someone else, native or web.

**DONE (xcu1, 2026-12-04):** the XCU table is evaluated at start-up from the `default.xbe` the game already reads
(port/platform/xcueval.cpp, called by xbedata.cpp), in portable C++ with no inline asm; the same code is in the native
exe and the wasm. The build no longer generates or links `portdata_xcu.cpp`; it carries only the addresses of the table
(0x3B2390..0x3BFDB0) and the 8 constructor initialisers (xcu.cpp's switch). Runtime result == the old build-time table,
16,433 entries, 0 differences (`B3_XCU_CHECK`). The other generated files were re-checked: they hold addresses, names
and sizes, not game values (pc-port.md "XCU at run time (xcu1)", batches/xcu1.md).

## Serving

- `serve.py` uses only the Python standard library. It:
  - sends `Cross-Origin-Opener-Policy: same-origin` and `Cross-Origin-Embedder-Policy: require-corp` (threads need
    SharedArrayBuffer);
  - serves `.wasm` as `application/wasm`;
  - handles `Range` requests;
  - provides the save endpoints;
  - binds to 127.0.0.1 unless asked otherwise.
- The documentation also gives equivalent Caddy and nginx snippets for people with their own server. Saves then fall
  back to OPFS.
- Browsers: Chrome and Edge 113+, and Firefox with WebGPU (141+ on Windows; check macOS and Linux).

## Open questions for later

- A public host (the legal question of distributing the compiled decompilation, as for the release repo).
- Gamepads through the Gamepad API (SDL3's Emscripten backend).
- Audio latency in Web Audio.
- Online play is out of scope in the browser: there is no UDP. WebRTC data channels would be a separate project.
