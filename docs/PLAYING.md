# Playing the MVP build

The MVP build is the game linked from our decompiled source and run in xemu. Most of the game is real code now;
the functions nobody has written yet are "traps". `tools/play.py` starts it in xemu with sound and your controller
so you can play it by hand.

## Quick start

```sh
python tools/play.py                 # the newest MVP build that passed a smoke test
python tools/play.py --keyboard      # play with the keyboard instead of a controller
python tools/play.py --original      # the retail game, to compare
```

Close the xemu window to stop (or press Ctrl-C in the terminal). The first run copies the disc image once
(`C:/Tools/b3_mvp_play.xiso`, 7.4 GB), so it takes a minute longer.

What you need, all already set up on this machine: xemu in `C:/Tools/xemu`, the game disc image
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
