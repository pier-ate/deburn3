# Playing the Xbox build in an emulator

This is about the Xbox version. The PC version is started as the top-level [README](../README.md#quick-start) says.

The "MVP" build is the game linked from our source by an older, simpler link (`tools/mvplink.py`) and run in the emulator xemu. It dates
from the time when functions were still missing; a missing one is a "trap" that stops the game. `tools/play.py` starts it with sound and
your controller. The final link ([research/final-link.md](research/final-link.md)) gives the original file, so that one plays like the retail game.

## Quick start

```sh
python tools/play.py                 # the newest MVP build that passed a smoke test
python tools/play.py --keyboard      # play with the keyboard instead of a controller
python tools/play.py --original      # the retail game, to compare
```

Close the xemu window to stop (or press Ctrl-C in the terminal). The first run copies the disc image once
(`C:/Tools/b3_mvp_play.xiso`, 7.4 GB), so it takes a minute longer.

What you need (the paths are those of the machine it was written on, set at the top of `tools/play.py`): xemu in `C:/Tools/xemu`, the game disc image
`C:/Tools/b3.xiso`, and an MVP link in `build/mvp_*` (see "Making a fresh build" below).

## Options

| Option | What it does |
|---|---|
| `--link build/mvp_NN` | Play a specific build instead of the newest one that passed a smoke test |
| `--original` | Play the retail game (no traps) |
| `--keyboard` | Bind the keyboard to controller port 1 (see Controls) |
| `--mute` | No sound |
| `--fresh-save` | Reset your play save to the pinned test save before starting |
| `--hours N` | End the session after N hours (default 4) |
| `--watch SPEC`, `--watch-file F`, `--sheet N`, `--base ADDR`, `--watch-hz HZ`, `--no-viewer` | Watch game memory live (see "Watching memory while you play") |

## Controls

With a controller connected, xemu's own input settings apply (set them in xemu's menu if needed). With
`--keyboard`:

| Pad | Key |
|---|---|
| START | Return |
| BACK | Backspace |
| A / B / X / Y | A / B / X / Y |
| D-pad | Arrow keys |
| Accelerate (right trigger) | O |
| Brake (left trigger) | W |

## Your save

Progress is kept in `C:/Tools/xemu/hdd_play.qcow2`, separate from the saves the automated runs use. It starts as a
copy of the pinned test save (one profile, cars unlocked) and keeps whatever the game saves, as long as you close
xemu from its window (that flushes the disk image). `--fresh-save` starts over.

## Trying other tracks and modes

Use the menus as in the retail game: SINGLE EVENT, then SELECT MODE, SELECT OPTIONS (the event/track) and the car.
The automated tests only ever drive one route: the first race on the default track, two races in a row with the
results, autosave and points screens in between. Everything else is untested, so expect some of these:

- **Something just doesn't happen or isn't drawn.** A trap was hit: the unwritten function returns 0 and the game
  carries on without it. This is the most common symptom.
- **Wrong-looking graphics or behaviour.** A function was written but still differs from the original. Comparing
  with `--original` at the same point is the quickest way to tell.
- **A freeze.** A fault, or the game waiting on something a trap never does. Close xemu.

Known gaps at the moment: the LOAD PROFILE screen's stats box, glass shards in crashes (dark instead of
translucent), burning-wreck fire effects, the car-select turntable angle, and all online and Xbox Live screens.

## When something looks wrong

Each session writes a run folder, `build/xemurun/runs/<timestamp>_b3_mvp_play/`, with `run.log` and a few
screenshots. The log lists every trap the session hit ("TRAP ..." and the "SILENCED" summary at the end) and any
fault with its address. Note roughly when and where it happened (the menu or the point in the race); the trap list
from that run usually points straight at the missing function. A screenshot of the same moment in `--original`
makes it easy to fix.

## Watching memory while you play

Some questions (for example in `docs/research/frontend-widgets-questions.md`) ask you to watch a value while you do
something in game. Add `--watch` to the usual command. A second window opens with a live table of the values; keep
it next to xemu.

```sh
# byte +0x8E4 of the World Tour map widget (instance 0x54FFA0), labelled mapState
python tools/play.py --original --watch 0x54FFA0+0x8E4:byte:mapState

# every *xemu* address of one section of the question sheet (by number, or class: --sheet AB4D0)
python tools/play.py --original --sheet 1

# several fields of one object: --base sets the object, +0xN is a field of it
python tools/play.py --original --base 0x54FFA0 --watch +0x8E4:byte:state --watch +0x27C:dword:pin --watch +0x250:word:row
```

A watch is `ADDRESS[:TYPE[:LABEL]]`:

| Part | Forms |
|---|---|
| ADDRESS | `0x550884`; `0x54FFA0+0x8E4` (object + field); `+0x8E4` (field of `--base`, or of the `--sheet` section's instance); `*0x4D532C+0xC` (follow the pointer at 0x4D532C, then +0xC); `[[0x4D532C]+0x10]+4` (longer pointer chains); names: `g_textBank`, `g_frameCount` (data in `config/symbols.csv`) or a sheet class (`CB3SatNavComponent+0x8E4`) |
| TYPE | `byte` `word` `short` `dword` (default) `int` `float` `double` `qword` `ptr` `bool` `i8` `i16`, `str32` / `wstr32` (text, N characters), `hex16` (N raw bytes) |
| LABEL | any text; the default is the address |

With many watches, put them in a file (one per line, `#` comments, `base 0x...` lines set the object for the `+0xN`
lines after them) and pass `--watch-file my.watch`.

**The live table** shows each value, the one before it, how often it changed and how long ago. A row stays
highlighted (black on yellow) for 3 s after a change, then turns yellow. With `--sheet` the sheet's instructions
("watch byte 0x550884 entering a region...") are listed under the table. Closing the table window does not stop the
game; reopen it with `python tools/memwatch.py view`.

**The log.** Every change is also written to `build/memwatch/<date>_<time>_p1250.log`, one line each:

```
   60.06  18:23:17.290  numLaps: 0 -> 3
   76.56  18:23:33.783  feScreen: 0x0055cb88 -> 0x0055c574
```

The first column is seconds since the start and the second the wall clock, so you can tell me "it went 0 -> 2 when I
entered the map at about 18:23", or just send the log. The last line gives the pause statistics.

**Effect on the game.** QEMU's debugger can only read memory while the game is stopped, so 4 times a second
(`--watch-hz`) the game is paused, every watch is read in that one pause, and the game continues. A pause takes about
2.6 ms on average (p99 6.3 ms, max 7.7 ms over 400 samples). That is less than a frame, and about 1% of the time
in total, so you should not notice it. A higher rate shows quick changes better; 20 Hz still paused for 2.7 ms on
average, with one 307 ms hitch in 75 s.

**Notes.**
- The sheet's addresses are the **retail game's**: use `--original`. Our MVP build lays its data out differently
  (map symbol names such as `?g_worldTime@@3MA` work there instead of addresses).
- `?` means the address could not be read, or a pointer on the way was null (`? (null at 0x4d532c)`). A watch
  only counts as unreadable after 0.5 s, so the boot-time memory switch does not fill the log.
- Check a spec without starting anything: `python tools/memwatch.py check 0x54FFA0+0x8E4:byte`. List what
  `--sheet` would watch: `python tools/memwatch.py sheet 1` (`sheet` alone lists the sections). Questions whose
  instructions give no address (e.g. "read the four dwords for that pin") are marked; add those with `--watch`.

## Making a fresh build

`play.py` picks the newest build that passed a smoke test, so a fresh build needs both steps:

```sh
python tools/mvplink.py --out build/mvp_play                                   # link (a few minutes)
python tools/smoketest.py --profile race --link build/mvp_play --port 1246     # boot + one race, judged automatically
python tools/play.py --link build/mvp_play                                     # or skip the smoke test and pick it directly
```

## How it works (briefly)

`play.py` calls `tools/xemurun.py`, which patches the build into a copy of the disc image and starts xemu with its
debugger (GDB) stub. Trap functions are tiny stubs that stop the emulator; the first time each one is hit,
xemurun steps over it (returning 0) and then patches the stub to return by itself, so after the first few seconds
the game runs at full speed. Port 1250 and the separate disc image keep it out of the way of the agents' and smoke
tests' emulator runs, so you can play while they work.
