# Burnout 3 PC port: changes from the original game

The PC port builds the matched decompilation in `src/` unchanged and adds everything PC-specific under `port/`.
This file lists what the port **adds to or changes about the original Xbox game**: PC features, and bugs of the
original that the port fixes.

Not listed here: bugs in our own decompilation or in the port, which only restore the original's behaviour (the
engine sound routing, car body deformation, the takedown list, Crash Nav and so on). Those are in
`docs/research/pc-port.md` and the git log. The engineering detail behind each entry below is in pc-port.md under
the section named.

## Running it

```powershell
cd D:\Projects\burnout3recomp\build\port\run
$env:B3_XBE = "D:\Projects\burnout3recomp\orig\default.xbe"
..\b3port.exe
```

Settings are saved to `b3port.ini` in the run folder. The `B3_*` environment variables override the file, and
scripted test runs never read or write it.

## PC features

All of these are in the **PC SETTINGS** screen (Driver Details > Settings > PC Settings), drawn with the game's own
menu widgets. Changes apply live: A confirms and saves, B cancels.

| Feature | Original game | Port | ini key | Env override | pc-port.md section |
|---|---|---|---|---|---|
| PC SETTINGS screen | none | a fifth row in Driver Details > Settings | | | "PC settings" |
| Resolution | 640x480 | Native or a standard size (1024x768 to 3840x2160); the picture is fitted by aspect with black bars, render targets at the fitted size | `[video] resolution` | `B3_RES_SCALE`, `B3_RES_HEIGHT` | "PC settings" |
| Display mode | n/a | windowed or borderless fullscreen; F11 toggles | `[video] fullscreen` | `B3_FULLSCREEN` | "PC settings" |
| Widescreen | only through the Xbox dashboard, anamorphic (squeezed into 640x480 for a 16:9 TV) | an in-game option, rendered at a true 16:9 size with square pixels. The 3D field of view is the game's own (about 20% more at the sides, 10% less at the top and bottom), kept on purpose | `[video] widescreen` | `B3_WIDESCREEN` | "Widescreen", "Widescreen field of view" |
| HUD / menus in widescreen | stretched 33% wide | 4:3 centred (default), Edges (race HUD in the 16:9 corners) or Stretched (original) | `[video] hud_layout` | `B3_HUD43` | "HUD and menus at 4:3 in widescreen" |
| VSync | always | on / off | `[video] vsync` | `B3_VSYNC` | "PC settings" |
| Frame limiter | 59.94 Hz (NTSC) | 59.94 Hz, 60 Hz or off. No unlocked frame rate: the game's speed is tied to the frame rate | `[video] frame_limit` | `B3_FPS` | "PC settings" |
| Master volume | none | 0-100% | `[audio] volume` | `B3_AUDIO_VOLUME` | "PC settings" |
| Gamepad rumble | always | on / off | `[input] rumble` | `B3_RUMBLE` | "PC settings" |
| Keyboard controls | n/a | every pad button remappable ("press a key"), reset to defaults | `[keys]` | | "PC settings" |
| Skippable movies | the boot logos and the first-time mode intros cannot be skipped | A, B or Start skips any non-looping movie; the menu background never | `[input] skip_movies` (no menu row) | `B3_MOVIESKIP` | "Movies" |

**In progress:** an ultrawide mode ("Fill") for displays wider than 16:9.

## Bugs of the original game fixed

| Bug | On the Xbox | Port fix | Where |
|---|---|---|---|
| Crash mode's damage tally writes the row points (5000 / 10000 / 20000) into a 4-character text buffer (DrawTallySprite 0xB6F90) | the overflow landed in unused stack padding, unnoticed | a 12-character buffer; without it the PC's stack check aborted the game | `port/src/frontend/widgets/widgets_002.cpp` (a partial override), pc-port.md "Port build" |

## Kept as the original, by choice

- **Widescreen field of view:** the game's 16:9 view is partly wider and partly cropped, not pure "more at the
  sides". A port option to change it is possible (pc-port.md "Widescreen field of view") but not done.
- **No unlocked frame rate:** the simulation steps once per frame, so an uncapped game would run too fast.
