# deburn3: the Burnout 3 PC port, and its changes from the original game

deburn3 (called b3port until 2026-11-25) builds the matched decompilation in `src/` unchanged and adds everything PC-specific under `port/`.
That includes RenderWare and RenderWare Audio (`src/renderware/`).
**Sound, what is imitated:** two programs of the console's sound chip cannot be read, so the reverb and the filter on the player's engine
sound (a little distortion on the throttle) are our own approximations; so is how the chip converts sample rates.
This file lists what the port **adds to or changes about the original Xbox game**: PC features, and bugs of the
original that the port fixes.

Not listed here: bugs in our own decompilation or in the port, which only restore the original's behaviour (the
engine sound routing, car body deformation, the takedown list, Crash Nav and so on). Those are in
`docs/research/pc-port.md` and the git log. The engineering detail behind each entry below is in pc-port.md under
the section named.

## Running it

```powershell
build\port\deburn3.exe     # with your .iso (USA or Europe) next to it; no environment variables needed
```

Settings are saved to `deburn3.ini` in `Saved Games\deburn3`, or next to the exe in a portable copy (see the "File
locations" row). The `B3_*` environment variables override the file, and
scripted test runs never read or write it.

## PC features

All of these are in the **PC SETTINGS** screen in the main menu, drawn with the game's own
menu widgets: a top page of categories (DISPLAY, GRAPHICS, AUDIO, CONTROLS, GAMEPLAY), each opening its own page. Changes
apply live: on a category page A confirms and saves, B cancels that page's changes. The same pages are in the race's
**pause menu** (Start > PC SETTINGS), where every setting applies to the race in progress; Start there resumes the race
keeping (and saving) the settings.

| Feature | Original game | Port | ini key | Env override | pc-port.md section |
|---|---|---|---|---|---|
| PC SETTINGS screen | none | a row of the main menu; categories DISPLAY / GRAPHICS / AUDIO / CONTROLS / GAMEPLAY | | | "PC settings", "Graphics settings", "PC SETTINGS and QUIT in the main menu" |
| PC SETTINGS in the pause menu | the pause menu has AUDIO and CONTROLLERS only | a PC SETTINGS row before QUIT, the same pages drawn as the pause menu's own sub-pages; widescreen, resolution, HUD layout, frame rate, crash cameras, units and the graphics options all change the race in progress (the HUD layout when the HUD slides back in on resume, the speedometer's unit at its next reading) | | | "PC SETTINGS in the pause menu" |
| Resolution | 640x480 | Native or a standard size (1024x768 to 3840x2160); the picture is fitted by aspect with black bars, render targets at the fitted size | `[video] resolution` | `B3_RES_SCALE`, `B3_RES_HEIGHT` | "PC settings" |
| Display mode | n/a | windowed or borderless fullscreen; F11 toggles | `[video] fullscreen` | `B3_FULLSCREEN` | "PC settings" |
| Widescreen | only through the Xbox dashboard, anamorphic (squeezed into 640x480 for a 16:9 TV) | an in-game option: Off (4:3) = 0, On (16:9) = 1, Fill = 2. On is rendered at a true 16:9 size with square pixels; its 3D field of view is the game's own (about 20% more at the sides, 10% less at the top and bottom), kept on purpose | `[video] widescreen` | `B3_WIDESCREEN` | "Widescreen", "Widescreen field of view" |
| Ultrawide (Widescreen = Fill) | none (4:3 or 16:9 only) | the picture takes the display's own shape (any aspect from 16:9 to 4:1, e.g. 21:9 at 3440x1440; on a 16:9 display Fill equals On). The 3D keeps On's vertical view and widens at the sides (Hor+), split-screen halves too; level-of-detail distances are scaled so cars do not drop detail sooner; menu movie backgrounds keep On's proportions (cropped top and bottom, not stretched). Follows window resizes live | `[video] widescreen=2` | `B3_WIDESCREEN=2` | "Ultrawide: Widescreen Fill" |
| HUD / menus in widescreen | stretched 33% wide | 4:3 centred (default), Edges (race HUD at the picture's edges, 16:9 or Fill) or Stretched (original) | `[video] hud_layout` | `B3_HUD43` | "HUD and menus at 4:3 in widescreen", "Ultrawide: Widescreen Fill" |
| Renderer | the Xbox's graphics chip | Vulkan (default), or Direct3D 11 for graphics cards without a Vulkan 1.3 driver: the same picture and options. DISPLAY > RENDERER: Auto (default: Vulkan, or Direct3D 11 when Vulkan does not start), Vulkan, Direct3D 11; the game offers to restart, as it takes effect at the next start. A chosen one that does not start gives way to the other. `--renderer vulkan`, `d3d11` or `headless` on the command line goes before the setting | `[video] renderer` (0, 1, 2) | `B3_GFX` (a name) | "Direct3D 11" |
| VSync | always | on / off | `[video] vsync` | `B3_VSYNC` | "PC settings" |
| Frame limiter | 59.94 Hz (NTSC) | 59.94 Hz, 60 Hz or off. No unlocked frame rate: the game's speed is tied to the frame rate | `[video] frame_limit` | `B3_FPS` | "PC settings" |
| Frame rate (high refresh rate) | one frame per 59.94 Hz simulation step | Original (default), Display (the monitor's refresh rate), 120, 144, 165 or 240 Hz: races (single player and split screen), the menus and the pause menu are presented at that rate, with the cameras, the cars, the traffic, the hit traffic cars, the wheels (spin, steering, suspension), the body panels and damage, the parts knocked off, the debris and the sparks placed between the last two simulation steps (one step of latency); the HUD's and the menus' slide-ins, fades, pop-ups, list slides and bouncing arrows, the EA Trax panel and the car-pick screens' orbiting camera too; the simulation, input and audio stay at 59.94 Hz, the race plays out and the menus react exactly as with Original. Still at 60 Hz: text contents, the newest points of light streaks, scrapes and skid marks, movies, loading screens; online races are not interpolated | `[video] frame_rate` (0, -1 = display, Hz) | `B3_REFRESH` | "High refresh rate, 60 Hz crash cameras, metric units", "High refresh rate: the rest", "The HUD and the front end at the display rate" |
| Crash cameras | crash / takedown / Impact Time cameras, replays, results and split screen run at 30 Hz (two steps a frame) | 30 Hz (default) or 60 Hz: the game keeps its two steps a frame and the port presents a frame between them (the cameras, cars, traffic, parts and debris placed halfway between the last two steps, as FRAME RATE does), so the game itself runs exactly as with 30 Hz: the same physics, score, random events, sounds and pictures of its own frames, one 60 Hz frame of extra latency; in Crash mode the whole event after the impact (Impact Time, Crashbreaker, the wreck tour, Crash Results and its replay); single-player and split-screen races, not online; with FRAME RATE above 60 Hz these scenes are presented at that rate either way | `[video] crash_60hz` | `B3_CRASH60` | same, and "60 Hz crash cameras: per-Swap code" |
| Units | mph / feet / miles in English, metric in the other languages | Original (default) or Metric: km/h, metres and kilometres in every language (the game's own metric texts) | `[gameplay] units` | `B3_UNITS` | same |
| Anti-aliasing | none (jagged edges, shimmering tree cut-outs) | Off (default), FXAA (a post filter on the picture), SSAA 4x (2x2 supersampling) or SSAA 9x (3x3; lowered to 2x2 while the render targets would exceed 8192 pixels on a side). Supersampling also smooths the alpha-tested trees and fences, which MSAA would not | `[graphics] anti_aliasing` (0-3) | `B3_AA` | "Graphics settings" |
| Anisotropic filtering | none (bilinear / trilinear) | Off, 2x, 4x, 8x, **16x (default)** on the world's mipmapped textures only (roads, walls); the HUD, menus, fonts and render-target reads keep the game's filtering | `[graphics] anisotropic` (1-16) | `B3_ANISO` | "Graphics settings" |
| Sharpening | none | contrast-adaptive sharpening (the CAS algorithm) of the final picture, 0-100 % (default 0 = off) | `[graphics] sharpening` | `B3_SHARPEN` | "Graphics settings" |
| Bloom | the game's | 0-100 % of the game's bloom weight (default 100 % = original) | `[graphics] bloom` | `B3_BLOOM` | "Graphics settings" |
| Motion blur | the game's | 0-100 % of the race's speed blur and the boost zoom blur (default 100 % = original; 0 = none) | `[graphics] motion_blur` | `B3_MOTIONBLUR` | "Graphics settings" |
| Vehicle detail | cars switch to lower-detail models at 15 / 30 / 60 m, traffic at 20 / 80 m | Original (default), High (2x the distances), Ultra (4x); composes with Fill's scaling | `[graphics] vehicle_detail` (0-2) | `B3_VEHICLE_DETAIL` | "Graphics settings" |
| Scenery detail | trees and roadside objects switch to their far models (cut-outs) at a per-type distance | Original (default), High (2x the distance), Far (the detailed model all the way to the type's draw distance) | `[graphics] scenery_detail` (0-2) | `B3_SCENERY_DETAIL` | "Graphics settings" |
| Performance overlay | none | Off (default), FPS, or FPS + FRAME TIME (mean frame time and WORK, the frame time less the frame limiter's wait): small grey text in the picture's top-right corner, inside the game's own black top band | `[video] perf_overlay` (0-2) | `B3_PERF_OVERLAY` | "Graphics settings", "Separate volumes and the performance overlay levels" |
| Master volume | none | 0-100% | `[audio] volume` | `B3_AUDIO_VOLUME` (gain) | "PC settings" |
| Game audio / music / announcer volumes | only the game's EFFECTS and MUSIC sliders (the Crash FM DJ follows MUSIC) | three dials under the master, 0-100 % each, on top of the game's sliders: game audio (engines, crashes, tyres, effects, ambience, menu cues), music (EA Trax, title and crash music, movie soundtracks), announcer (the Crash FM DJ and the station idents) | `[audio] game_volume`, `music_volume`, `announcer_volume` | `B3_AUDIO_GAME`, `B3_AUDIO_MUSIC`, `B3_AUDIO_ANNOUNCER` (gains) | "Separate volumes and the performance overlay levels" |
| Gamepad rumble | on / off per controller, one strength | also Off or 25-200 % of the game's motor speeds (default 100 % = original), with a short rumble at each change to judge it by | `[input] rumble`, `rumble_strength` | `B3_RUMBLE`, `B3_RUMBLE_STRENGTH` (percent) | "PC settings" |
| File locations (loc1) | the disc is the DVD drive; saves live on the Xbox hard disk | no environment variables needed. The disc is in the game folder (the exe's): the image `*.iso` (read directly, XDVDFS, Redump or XISO; `[game] iso = name.iso` picks one of several), `disc.txt` with the path of an image somewhere else, or an extracted `disc/`. `saves/`, `deburn3.ini` and `deburn3.log` are in the data folder: `Saved Games\deburn3`, or the game folder if `portable.txt`, saves or settings are there; `cache/` is in `%LOCALAPPDATA%\deburn3` or the game folder. Search order per item: env var (`B3_ISO` / `B3_DVD`, `B3_XBE`, `B3_HDD`, `B3_INI`, `B3_CACHE`; `B3_DATA` for the data folder), the game folder, the data folder, the working directory; an existing `hdd/` stands in for `saves/`. default.xbe comes from the disc; its SHA-1 is checked (a warning for other dumps). Nothing found: a message box. There is no console window: the log is `deburn3.log` unless stderr is redirected, and a crash shows a message box that names it | | `B3_ISO` `B3_DVD` `B3_XBE` `B3_HDD` `B3_INI` `B3_CACHE` `B3_DATA` | "Game folder" |
| Keyboard controls | n/a | every pad button remappable ("press a key"), reset to defaults | `[keys]` | | "PC settings" |
| Crash report | n/a | after a crash a message box names the log and offers to open a GitHub issue in the browser with the log's start and end filled in. The user folder's path, network addresses and lines about online play are left out; nothing is sent before the player submits it | | `B3_NOMESSAGEBOX=1`: no box | `port/platform/crash.cpp` |
| Graphics prewarm | n/a (the Xbox runs its shaders as they are) | the port compiles each new shader / pipeline on first use (a stall the first time a scene is seen); every pipeline a run created is listed in the cache folder and built again on worker threads at start-up (~13 ms, ~265 ms after a driver update), so only a first visit ever stalls. A `cache_seed` folder next to the executable (shader binaries + a pipeline list; `porttest.py` grows build/port/cache_seed from every passing test run) is read on a cache miss and prewarmed too, so a first launch or an empty cache starts warm (the race test on an empty cache: 23 frames over 25 ms, 2.3 s, down to one ~0.26 s prewarm before the first picture). Textures share 64 MB blocks of video memory (one allocation per texture cost ~0.3 ms: the race start's 29.9 ms frame, now ~11 ms). `B3_FRAMETRACE=<csv>` logs what each frame spent and names every frame over `B3_HITCHMS` (50 ms) | (no menu row) | `B3_VK_PREWARM`, `B3_CACHE`, `B3_CACHE_SEED` (0 = none), `B3_VK_SUBALLOC` (0 = one allocation per texture) | "Stutter between menus and 3D scenes", "Pacing check, fresh-cache hitches, race-start frame" |
| Online lobby server (first stage) | XBOX LIVE signs in to Microsoft's service and connects to EA's servers (both gone) | XBOX LIVE lists one local account, named after the profile you started with (on5: letters, digits and spaces of its name; `[online] name` overrides it), with no passcode; when the name is already signed in on the server you get it with a number (BURNOUT2), shown in the game's player lists and results, and you keep it when you sign in again after a race. It connects the game's own EA lobby client to the lobby server set in the ini (none built in; empty = offline, as before). Only deburn3 servers are accepted (a version tag both ways: no cross-play with other ports). The game's UDP ports move by an offset (1000 -> 41000). Since on3 each player's race port goes through the lobby, so two copies on one PC can play each other when each has its own `port_offset` (and name and save folder): signing in, creating / joining a game and the host's START work, and since on4 both race (the joiner launches with the host); since on5 up to 8 copies on one PC (or behind one router) can be in one game (each player gets a virtual address from the server), and after a race (RESULTS, then the game's own way back to SELECT GAMERTAG) the players sign in again and the host creates the game again for the next race; a fix for an original-game bug: a joiner whose link table is posted just before any player's car pick no longer loses it (the game resets every message on each pick, which Xbox Live's slower links hid); since on6 NAT traversal: each pair of players opens an ICE connection (libjuice, juice.dll) through the lobby server's signalling, STUN and (if the server offers it) TURN relay, so players behind home routers can race; on a LAN or one PC the direct path wins, and until a peer's ICE connection is up (or if it never comes up) the plain UDP path is used | `[online] server` (host:port), `name` (override; empty = the profile's name), `port_offset` (no menu row), `nat` = auto (default) / off (plain UDP only, as on5) / relay (only through the server's TURN relay: for tests) | `B3_LOBBY`, `B3_ONLINE_NAME`, `B3_ONLINE_PORTOFS`, `B3_ONLINE_NAT`; `B3_ONLINE_NATLOG=1` libjuice's debug log; `B3_ONLINE_NETLOG=1` race-message diagnostics, `B3_ONLINE_WATCHPOINT=1` a hardware write watch on the link-table message | pc-port-online.md "Client side (on1)", "Two instances on one PC (on3)", "How a joiner launches (on4)", "The online name (on5)", "Online races in a row (on5)", "Any number of players on one address (on5)" |
| Main menu: QUIT | none (the console is switched off) | a last row QUIT asks "Are you sure you want to quit?" with the game's own texts and closes the game; not in the browser version | | | "PC SETTINGS and QUIT in the main menu" |
| Main menu: one MULTIPLAYER entry | MULTIPLAYER (split screen, party modes) and XBOX LIVE are two rows of five | four of the original rows (BURNOUT 3 WORLD TOUR, SINGLE EVENT, MULTIPLAYER, DRIVER DETAILS), then PC SETTINGS and QUIT; MULTIPLAYER opens a LOCAL / ONLINE choice drawn with the game's own menu widgets (the MULTIPLAYER heading, the main menu's help lines, Back / Select), LOCAL leads into the game's split-screen flow and ONLINE into its Xbox Live flow exactly as the old rows did (the NTSC / PAL notice included); backing out of either flow returns to the choice, B on the choice to the main menu with MULTIPLAYER selected | | `B3_CLASSIC_MENU` = 1: the original five rows, for tests | "MULTIPLAYER: LOCAL / ONLINE (the merged main menu)" |
| Two releases | each disc has its own program | the USA and the European (PAL) disc both play, recognised by their `default.xbe`; the PAL one with its language screen, four languages, number formats and loading screen, at 60 Hz | | | "The PAL release" |
| Skippable movies | the boot logos and the first-time mode intros cannot be skipped | A, B or Start skips any non-looping movie; the menu background never | `[input] skip_movies` (no menu row) | `B3_MOVIESKIP` | "Movies" |
| Own lobby server (`deburn3-lobby`) | EA's lobby at xblburnout05.ea.com (shut down) | a separate program anyone can run, built by `python port/lobbyserver/build.py`: no accounts (any name; a name already signed in gets a number appended, BURNOUT2, BURNOUT3, ..., and each copy of the game keeps its name across sign-ins), a virtual address per player so any number of players can share one address (on5), a started game outlives the race and lets each player go as it signs in again afterwards (on5), rooms, game create / search / join / lock / start (the started flag, SYSFLAGS 0x80000, launches the joiners) / leave with the players' addresses handed over (the race itself stays peer to peer over UDP), chat; rank and stats answer empty. Plain TCP on port 21810. Clients without the deburn3 version tag are turned away. The game side that connects to it is on1's (pc-port-online.md "Client side (on1)"). Since on6 it also carries the players' NAT traversal signalling (a second TCP connection of each player) and answers STUN on UDP (same port number by default); TURN relay for players with no direct path is off by default (it costs the server's bandwidth). Builds and runs on Windows and Linux (pc-port-online.md "Running the server on Linux") | server flags or a `key = value` config file (`--port`, `--tag`, `--rooms`, limits, `--virtual-addrs`, `--away-timeout`, `--resume-games`, `--stun-port`, `--turn`, `--turn-ports`, `--turn-quota`) | | pc-port-online.md "Lobby protocol (on2)", "Lobby server (on2)", "NAT traversal (on6)" |

## Bugs of the original game fixed

The port is meant to be faithful to the original, with improvements around it: resolution, frame rate, options, online play. After
20 years the game's bugs belong to it, so they stay, and `docs/research/original-bugs.md` lists them. Only what breaks the game is fixed:

| Bug | On the Xbox | Port fix | Where |
|---|---|---|---|
| The lobby client believes the number of players and parts that a server sends for a game (LobbyApiGameDecode 0x216810) and writes past its lists of 8 and 2 | nothing with EA's own server | at most 8 players and 2 parts are read, with a line in the log; a room's number of people is not limited | `port/src/eaonline/lobbyapi.cpp`; test: `python tools/test_lobbylimits.py` |

(A row about a text buffer of 4 characters in Crash mode's damage tally is gone: that was a wrong reading of ours. The game's buffer has
10, and DrawTallySprite 0xB6F90 in `src/` says so now.)

## Kept as the original, by choice

- **Widescreen field of view:** the game's 16:9 view is partly wider and partly cropped, not pure "more at the
  sides", and On keeps it. Fill widens from On's view (Hor+ from 16:9), so on a 16:9 display it is the same.
- **Graphics defaults:** every GRAPHICS option starts at the original look (no anti-aliasing, no sharpening, full
  bloom and motion blur, original detail distances), except anisotropic filtering at 16x: it only sharpens ground
  textures seen at grazing angles and costs nothing measurable.
- **No unlocked simulation rate:** the simulation steps once per frame, so an uncapped game would run too fast.
  FRAME RATE presents races at a higher rate with interpolated frames instead; the simulation stays at 59.94 Hz.

## Quirks of the original game

Odd behaviour that looks like a port bug but is the original's own, proven against the Xbox game running in xemu.
The port keeps them.

### The Silver Lake "Fly Boy" loop: drive backwards far enough and the world forgets you

**What you see:** in a race on Silver Lake (USA, track `C3_V1`), turn round and drive a long way the wrong way. Past
the lake the car drops through the road into the water. The game respawns it, it falls again, and so on, every 4-7
seconds, forever:
- the HUD keeps awarding "FLY BOY BONUS" and running the air timer;
- the camera sits underwater.

The race never recovers. Only quitting gets you out.

**Why:** the game never has the whole track in memory. It streams the world in blocks, and keeps a ring of loaded
blocks around the car (CWorldStream::Follow 0x19CF20). The ring only moves forward:
- the car's stream section (its slot +0x216) says which block it is in;
- when no loaded block contains the car, that section is -1, and the stream keeps its old place (m_curB) rather than
  going back.

The ground is part of those blocks, so once the car has driven out of the back of the ring there is nothing under it
and it falls. The respawn (0x18C940 / FindFreeRoadNode 0x18E2F0) picks a road node near where the road tracker last
was. The tracker follows the falling car, so the node is the same stretch of road by the lake, also outside the ring.
The car falls again, and the loop is closed.

Keep enough forward speed while falling and the tracker moves on to a node ahead, inside the ring, and the game
recovers. A car that has stopped, like one that has just respawned, never does.

**Proof:** the same car position, road node and zero speed, written into memory at the same moment of the same
race, loops in both deburn3 and the original Xbox game in xemu:
- the respawns land at the same nodes (seg 5, nodes 0x312-0x322);
- the original fell and respawned about 25 times in 140 seconds.

The full write-up is docs/research/pc-port.md "Silver Lake soft-lock against the original (agent 44)"; it was first
seen in agent 29's 15-hour soak test, where scripted inputs drove the wrong way. A human player turns round long
before.

**Not fixed, on purpose:** it is faithful. A PC-only rescue (notice the car respawning with no ground under it and
put it on the road ahead) was considered and declined (2026-11-26): the loop stays.
