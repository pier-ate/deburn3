# The port as a Linux program

The same game and the same port as on Windows, native: no Wine, no Proton, no WebAssembly, no change in `src/` or `include/`. x86-64 only, Vulkan only.

```sh
python tools/portbuild.py --link --data    # the 32-bit Windows build: its tables and libraries are needed (here or in the main checkout)
python port/linux/make.py                  # -> build/linux64/deburn3-linux/; 1.5 minutes, the first time a few more
```

It is built **on Windows with WSL** (tried with Ubuntu 24.04). Inside WSL it needs `gcc`, `g++`, `cmake` and `python3`, no root. The first run downloads SDL3's
source, Microsoft's shader compiler and the packages with the headers that SDL's build wants, and unpacks them in `~/.cache/deburn3-build`.

Playing: put the disc image next to `deburn3` in that folder and start it. Saves, settings and the log are in `~/.local/share/deburn3`
(`$XDG_DATA_HOME`), the cache in `~/.cache/deburn3` (`$XDG_CACHE_HOME`); with `portable.txt`, or saves that are there already, in the game's folder.

## How it works

The converted code of the 64-bit Windows build ([../x64/README.md](../x64/README.md)) stays as it is: 4-byte pointers, a `long` of 4 bytes, a `wchar_t` of 2,
Microsoft's calling convention and class layouts. Only the file format changes.

1. **On Windows** `make.py` runs `port/x64/build.py` with `B3_BUILD_FOR=linux`. Microsoft's headers are read as usual; clang's intermediate code is then
   compiled for the target `x86_64-pc-windows-msvc-elf` (`elf.py`): Windows code in Linux objects.
2. `pack.py` joins the names and makes the table of functions as `link64.py` does for Windows, and renames every symbol: C functions get the prefix
   `w32_`, as Linux' function of that name has another calling convention. Everything goes into `objects.tar`.
3. **On Linux** `link.py` compiles this folder with GCC, builds SDL3, the two FFmpeg decoders and libjuice, and links. What nothing provides becomes a trap, as on
   Windows; `build/linux64/link.log` lists them.

None of Microsoft's libraries is in the result but the DirectX shader compiler, in its Linux version (open source).

| File | What the game gets from it |
|---|---|
| `memory.c` | the heap, the stacks and the Xbox' address ranges, all below 4 GB (its head has the map) |
| `crt.c` | Microsoft's C library: strings, `printf` / `scanf`, files, sorting in the same order, mathematics |
| `files.c`, `threads.c`, `sockets.c` | Windows' functions for files, threads, events, locks, clocks and Winsock |
| `start.c` | start and end, the sound callback, the decoders |
| `crash.c` | the log and the crash report |
| `dxc.cc` | the shader compiler |

These functions have the attribute `W` (`ms_abi`). **Everything they hand to the game must lie below 4 GB**, also what a library gives back: copy it with
`b3_low_alloc` / `b3_low_text`. Converted code must not run on a stack above 4 GB either, so a library's callback from a thread of its own goes through
`b3_call_on` (`start.c`, `on_sound`).

Files are found in any case of letters (`b3_path`): a disc unpacked to a folder has names like `sound`, the game asks for `Sound`.

Linux' own heap starts at a random place up to 1 GB behind the program. That is why nothing fixed lies below `0x42000000`.

In the port's own sources, `PORT_LINUX` marks the differences. There is no Direct3D 11 and so no RENDERER row in PC SETTINGS. A crash shows a message
with the log's path, without the offer to open a GitHub issue.

## Tests

The tools run the program in WSL when the name of `--exe` / `--b` has no extension:

```sh
python port/x64/compare.py race crash --a build/port64/deburn3_x64.exe --b build/linux64/deburn3-linux/deburn3 [--gfx vulkan]
python tools/porttest.py saves|movies --exe build/linux64/deburn3-linux/deburn3
wsl -e env B3_INPUT_ROOT=/mnt/c/path/to/main/checkout python3 tools/onlinetest.py --exe build/linux64/deburn3-linux/deburn3     # (B3_INPUT_ROOT: in a worktree only)
```

| Test (WSL2, Ubuntu 24.04, 2027-01-02) | Result |
|---|---|
| `compare.py`, all 13 scenes without graphics, against Windows | camera, cars, traffic and menus equal at every step |
| the same, `race` and `driver_details` with the European disc (`--set B3_ISO=FILE --set B3_XBE=`) | equal at every step |
| `compare.py boot split race --gfx vulkan` | state equal; the pictures of Mesa's software renderer differ from the graphics card's by 0.15 to 1.6 of 255 on average |
| `porttest.py saves` / `movies` | 11 of 11 / the two movies that it can compare play right |
| sound | the mix is as loud as Windows' over a whole race; through SDL into a file |
| `onlinetest.py`, also with `--crash-party` and `--double-impact` | two players over ICE: all pass |

**Not tested: a real Linux PC or Steam Deck**, so no graphics card's driver, no controller, no speaker, no full screen, no speed.

## The release

`.github/workflows/linux.yml`, a part of `release.yml`, makes `deburn3-<version>-linux-x86_64.tar.gz`: its Windows job compiles up to `objects.tar` (`make.py --no-link`), its
Ubuntu 24.04 job runs `link.py` and `package.py`, unpacks the archive and starts the game without a disc. `README.txt` is the text for players in it.

It needs glibc 2.38 or newer. An older Ubuntu to link on would not change that: Microsoft's `libdxcompiler.so` needs 2.38 itself.
