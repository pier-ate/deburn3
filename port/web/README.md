# deburn3 in a web browser

The PC port, built for WebAssembly and drawn with WebGPU. You run it from your own machine: a local web server
serves the page together with game data packed from **your own disc image**. No game data is ever part of the build.

Technical details are in docs/research/pc-port-web.md. The plan for game data is in
docs/research/pc-port-web-assets.md.

## Browser support

| Browser | Status |
|---|---|
| Chrome / Edge 113+ | Works. |
| Firefox | Works, but can stop updating the picture after a few seconds (being fixed). |
| Safari | Runs, but textures are missing (being investigated). |

Sound starts after your first click or key press (a browser rule). Online play is not available in the browser,
because browsers cannot send raw UDP.

## Building

Run every command from the repository root.

**Requirements**
- **Emscripten SDK** in `D:/Tools/emsdk`, where `tools/webbuild.py` looks for it. To install it:

  ```
  git clone https://github.com/emscripten-core/emsdk
  emsdk install latest
  emsdk activate latest
  ```
- **The Windows build's generated data** in `build/port/data`. If it is missing, run
  `python tools/portbuild.py --link --data` once.

**Build**

```
python tools/webbuild.py --browser --jobs 14 --link
```

- This writes `build/web/site/`: `index.html`, `deburn3.js`, `deburn3.wasm` and `serve.py`.
- A full compile takes about 20 s and the link 1 to 3 minutes. Later builds are incremental.
- `--site <folder>` builds into another folder.

## Packing the game data (once)

```
python tools/webpack_game.py "Burnout 3 - Takedown (USA).iso" --link
```

- The tool accepts a Redump `.iso`, an XISO or an extracted disc folder.
- Only the USA retail release is accepted (`default.xbe` SHA-1 `2b25b18c...`).
- **`--link`** copies nothing. The site reads your image where it is, so the image must stay there. This only works
  with `serve.py`.
- **Without `--link`** the tool writes `game/deburn3-assets.xiso` into the site folder: about 2.4 GB, only the files
  the game reads. Use this for any other web server.
- If the page ever says the game data is missing after a rebuild, run the pack step again. With `--link` it takes
  about a second.

## Running with serve.py

**On this computer**

```
python build/web/site/serve.py
```

Then open http://127.0.0.1:8000/.

**For other computers on your network**

```
python build/web/site/serve.py --host 0.0.0.0 --https
```

- It prints the addresses to open.
- Browsers only allow WebGPU and threads over HTTPS or on localhost, so plain `http://<your-ip>` does not work from
  another machine.
- `--https` makes a self-signed certificate on first use, in the site's `cert/` folder. Each browser asks you to
  accept it once:
  - Chrome / Edge: Advanced > Proceed;
  - Firefox: Advanced > Accept the Risk and Continue.
- Anyone who can reach the port can read the disc data and the saves: there is no login.
- Windows Firewall may ask about Python the first time.

**Saves**
- Saves and settings are kept on the server, in `<site>/saves/` and `<site>/deburn3.ini`, laid out like the Windows
  build's.
- They can be copied between the web and Windows builds.

**Options**
- `--port N` serves on another port.
- `--log FILE` collects the page's console when the page is opened with `?log=1`.
- `--no-saves` behaves like a plain static host.

## Hosting with another web server

Any static web server works if it provides all of these:

1. These headers on every response (the game's threads need them):

   ```
   Cross-Origin-Opener-Policy: same-origin
   Cross-Origin-Embedder-Policy: require-corp
   ```
2. HTTP Range requests: the game reads the disc image in pieces. nginx, Caddy, Apache, IIS and most CDNs support
   this by default.
3. `.wasm` served as `application/wasm`.
4. HTTPS, unless the page is opened on localhost.

**Game data:** pack without `--link`, so that `game/deburn3-assets.xiso` is a real file in the site folder, or a
symlink your server follows.

**Saves:** without serve.py, saves stay in the browser's own storage (OPFS). They are kept per browser, and clearing
the site's data deletes them. Use the **Export saves / Import saves** buttons, top right, to back them up or move
them.

**Caddy**

```
example.lan {
    root * /path/to/site
    file_server
    header Cross-Origin-Opener-Policy same-origin
    header Cross-Origin-Embedder-Policy require-corp
}
```

**nginx**

```
location / {
    root /path/to/site;
    add_header Cross-Origin-Opener-Policy same-origin always;
    add_header Cross-Origin-Embedder-Policy require-corp always;
}
```

Hosts that cannot set headers, such as GitHub Pages, do not work as they are.

## Page options

Add these to the address, e.g. `https://host:8000/?log=1&frame=960x720`.

| Option | Effect |
|---|---|
| `?log=1` | Sends the page's console to the server (`serve.py --log FILE`). |
| `?frame=WxH` | The game in a fixed-size frame instead of the whole window. |
| `?dpr=N` | Overrides the device pixel ratio used for the canvas size. |
| `?B3_<NAME>=value` | Any of the game's environment settings, e.g. `?B3_WEBGPU_NOBC=1` (decode compressed textures on the CPU). |
| `?B3_WEB_PROF=1` | Frame timing in the page log every 2 seconds: game thread, render thread, GPU latency, present intervals. Summarise a log with `python tools/webprof.py <log>`. |
| `?B3_WEB_PACE=0` | The game's own frame limiter paces the game instead of the page's animation frames (the behaviour before wb8). |
| `?B3_WEBGPU_BATCH=0` | One upload and every state call per draw (the behaviour before wb8; much slower in Firefox). |
