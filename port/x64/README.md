# The port as a 64-bit Windows program

The same game and the same port as `tools/portbuild.py` builds, as 64-bit code, without WebAssembly and without a change in `src/` or
`include/`. It plays every test scene exactly as the 32-bit build does. The Linux version is made from the same converted code
([../linux/README.md](../linux/README.md)).

```sh
python tools/portbuild.py --link --data    # the 32-bit build: its tables and libraries are needed (here or in the main checkout)
python port/x64/build.py                   # -> build/port64/deburn3_x64.exe; 1.5 minutes, or seconds when little changed
python tools/portpackage.py                # the zip and the installer of it: this is the version that is released
```

It needs Visual Studio's headers and libraries. The first run downloads clang 23 with its linker and `libclang` from LLVM's own release
(`toolchain.py`) and builds the 64-bit sound, film and network helper DLLs (`deps64.py`).

## How it works

`src/` and `include/` are only read. Each file is preprocessed, converted in a copy under `build/port64/`, and compiled by clang.

1. **Pointers keep 4 bytes** (`convert.py`). Every `*` of a declaration in our code gets clang's `__ptr32 __uptr`, so that structures, files
   loaded in place and casts between `int` and pointers stay as they are. Everything the game points to lies in the low 4 GB: the exe at
   `0x10000`, the game's data at its Xbox addresses, heap, stacks (`port_host.cc` checks that at start-up).
2. **Classes with virtual functions** (`convert.py`, `vt32.h`). The compiler's 8-byte table pointer would move every member. `virtual` goes;
   the class gets a 4-byte `__vt32`, a table, and dispatchers that the calls are renamed to.
3. **Following a pointer** (`ir32.py`, on LLVM's intermediate code before optimisation). Each use becomes a full address. The same pass widens
   pointers passed to functions outside the game's code.
4. **Linking** (`link64.py`). Names are spelled differently in 32-bit, converted and ordinary 64-bit code; it joins them, makes the table of
   the functions that the game's data points to, and places the Xbox address range inside the exe.

The parts of the port that talk to graphics, window and disc stay ordinary 64-bit code (`build.py` HOST). `fixes.py` has the places where single files
need another text, each with its reason.

The C++ files here are called `.cc` because `tools/portbuild.py` takes every `.cpp` below `port/` into the 32-bit build.

## Tests

```sh
python port/x64/compare.py race crash [--gfx d3d11|vulkan]   # scenes of porttest with the 32-bit and the 64-bit build, step by step and picture by picture
python port/x64/sound.py race                                # what both builds mix, compared as recordings
python port/x64/porttest64.py saves|options|movies|timing    # tools/porttest.py with the 64-bit build
python port/x64/layout.py                                    # every class's size and member offsets, 32-bit against 64-bit
python port/x64/trial.py -O0|-O1|-O2                          # a few functions of the game alone, with the memory below and above 4 GB
```

| Test | Result (Windows 11, AMD Radeon) |
|---|---|
| `compare.py`, all 13 scenes, each with Direct3D 11 or Vulkan | camera, cars, traffic and menus equal at every step; 430 of 430 pictures equal to the pixel |
| `sound.py` race, boot, crash | as near to the 32-bit build's sound as that is to itself from run to run |
| `porttest64.py saves` / `options --scene split` | 11 of 11 / 7 of 7 exact |
| `layout.py` | 102,008 layouts, 0 differ |
| `trial.py` | no difference |
| time for the race scene without graphics | 15.7 s; the 32-bit build 27.1 s (another compiler with other options, so not the 64 bits alone) |

`tools/onlinetest.py --exe build/port64/deburn3_x64.exe`, a race of two players over ICE, passes.

Not tested: other graphics cards, hours of play. 196 functions and variables have no definition in this build;
calling such a function ends the program with a message (`TRAP: .. is not in the 64-bit build`). `build/port64/gen/link.log` lists them.

**A player's crash report** has addresses only. `where.py REPORT.txt --map FILE.map` names them with the map of the same build. Releases do not
include it: build the release's tag (`build/port64/deburn3_x64.map`). With another compiler or Windows SDK than GitHub's the addresses can differ,
so check that the names make sense as a call stack.

When a scene differs: `dumpdiff.py` names the variables that differ first; `where.py` names the addresses of a crash; `lint.py` lists code that
works by luck with Microsoft's compiler only.

## What 64-bit code does differently

- **A float passed to a function that declares an `int`** (`PlayerCarUpdate`'s time step): one place on the 32-bit stack, two registers here.
  Calls through a pointer pass it in both (`ir32.py` untyped).
- **A 4-byte pointer as the fifth or a later argument** leaves half of its stack slot as it was. Windows reads all of it (`ir32.py` outward).
- **A virtual function that returns a class, declared as what a 32-bit call makes of it** (`const CVec4 *GetPos(CVec4 *buf)` for `CVec4 GetPosition()`):
  the address for the result and `this` are in exchanged registers here. Every online race ended in a crash at its start until `fixes.py` gave
  `vehicle/networkcarphysics.cpp` the real declaration. For calls through the table of functions `link64.py` exchanges them (`ret_`).
- **Winsock's sets of sockets** hold 8-byte sockets; the game's own 4-byte ones are copied (`port/online/xonline.cpp`, `XnetSelect`).
- **Double arithmetic on the x87.** The game sets the x87 to float precision (`src/assets/main.cpp`, `_PC_24`). Microsoft's 32-bit compiler
  does some double arithmetic there, so those steps are rounded to float: `fabs(sideways) + 1.0f` in a wreck's tyre friction
  (`vehicle/playercarphysics.cpp`). One such sum was the whole difference in three scenes.
- **`powf`, `sinf` ..** of the 64-bit C library differ in the last bit from the 32-bit one's, which computes in double (`math64.cc`).
- **Temporaries used after their end** (`const CMatrix *m = &CMatrix::Rotation(..);`): `ir32.py` drops the marks that let clang reuse their memory.
- clang 19's x86 backend compiles a call through a 4-byte function pointer wrongly (it loads 8 bytes) and rejects addresses in static data.
  `ir32.py` removes both; never compile converted source without it.

## Mac and Linux

**Linux (x64):** the same scripts make it, with `B3_BUILD_FOR=linux`: [../linux/README.md](../linux/README.md).

**Mac: not started.** macOS keeps the low 4 GB from 64-bit programs, so there every address needs a base; `ir32.py` can write that, and `trial.py`
runs with it, but the whole game does not. ARM also needs a replacement for the SSE functions.
