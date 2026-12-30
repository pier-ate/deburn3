# Working on the source

For a programmer who wants to read or change this code. [DECOMP_WORKFLOW.md](DECOMP_WORKFLOW.md) is about matching functions; this page is about
finding your way around, the style, and what a change must not break.

![Source quality](images/quality.svg)

## What this source is

C++ written from the machine code of Burnout 3: Takedown (Xbox, USA). There was no original source to look at. The compiler turns this source back into the
game's own bytes, so **what the code does is right; what things are called is our reading of it**. Some names are the game's own (from its strings and from
the symbols of a PS2 prototype), many are ours, and some things have no name yet.

## Setting up

Reading needs nothing but the repository. To build a file and compare it with the game you need, on Windows:

1. **Python 3.12** with `pip install capstone` (version 5), and Git Bash or PowerShell.
2. **Your disc image** of the USA version as `*.iso` in the root of the repository (or its path in `B3_ISO`). Take the game's program out of it:
   `python tools/xdvdfs.py extract /default.xbe orig/default.xbe`. In Git Bash put `MSYS_NO_PATHCONV=1` in front of any command with an argument that starts
   with `/`.
3. **The Xbox XDK 5849**, unpacked (not installed) into `sdk/xdk5849/`, so that the compiler is `sdk/xdk5849/XDK/xbox/bin/vc71/CL.Exe`. It is not part of the
   repository and we cannot hand it out. How to unpack it: [research/xbox-platform.md](research/xbox-platform.md).
4. **The list of the game's functions**, `build/map/functions.csv`, which `tools/progress.py` reads. It comes from Ghidra 12 with the ghidra-xbe extension, once:
   `python tools/ghidra_env.py import`, then `python tools/ghidra_export.py`. `python tools/ghidra_decompile.py` also writes Ghidra's view of every function
   to `build/decomp/`; that is optional.

`orig/`, `sdk/` and `build/` are not in git. The scripts find them from a second git worktree too, in the main one; never link the folders into a worktree.

Then try one small file (addresses are in the `// FUNCTION:` lines):

```sh
python tools/tryfn.py 0x59850              # builds src/hud/speedo.cpp with its test driver, shows how one function differs: MATCH
python tools/progress.py --no-map speedo   # every function of the files whose path contains "speedo"
```

| Folder | What is in it |
|---|---|
| `src/app`, `src/game` | the game object with its start-up and per-frame step, the stages it runs (front end, race, online race), saving. `main()` itself is in `src/assets/main.cpp` |
| `src/frontend` | menus: `screens`, `flow` (which screen comes next), `widgets`, `online`, `render` |
| `src/race`, `src/gamemodes`, `src/score` | the race, its modes, points and boost |
| `src/vehicle`, `src/physics`, `src/traffic`, `src/ai` | cars, how they move and break, traffic, the other drivers |
| `src/world`, `src/track`, `src/assets` | the object that holds the whole world (`src/world/b3world.cpp`, drawn by `entitymgr.cpp`), its streamed scenery, track data, lists of cars and events |
| `src/render`, `src/fx`, `src/camera`, `src/hud` | drawing, particles and crash effects, cameras, the display in a race |
| `src/audio`, `src/input`, `src/profile` | as named |
| `src/net`, `src/online` | online races: the session between the consoles; statistics and rankings on EA's servers |
| `src/core`, `src/cg1` | maths and containers; Criterion's shared engine code ("CG1": 2D drawing, sound, files, movies) |
| `src/renderware`, `src/eaonline` | RenderWare 3.6 and EA's online library, plain C |
| `include/` | the types, mostly in a folder of the same name. Not always: `src/frontend/widgets/x.cpp` often has `include/frontend/x.h`, `src/profile` uses `include/game/savegame.h`, and `include/net/netsession.h` has the whole class in spite of its name. Search for `class <name>` |
| `harness/` | test drivers for matching. Not part of the game |
| `port/` | the PC version. Nothing for the PC goes into `src/` |

To see how the game hangs together, read `src/assets/main.cpp`, then `include/game/b3game.h` (the game object `g_game`) and `CB3Game::Update` in
`src/game/gameobj.cpp`, then a stage such as `src/app/oneplayerstage.cpp` (the race for one player) and a mode such as `src/gamemodes/raceslots.cpp`.
For a first change take something of the size of `src/hud/speedo.cpp`, not `src/physics`. Look an address up in `config/symbols.csv`; ideas about how the game is built are in
[research/game-architecture.md](research/game-architecture.md).

## Things that look odd

| You see | It means |
|---|---|
| `// FUNCTION: 0x000d6d20` | the function's address in the game. Tools read this line, and the symbol that may follow it: never change it |
| `// 0x004080D8` behind a global, `// +0x44` behind a member | its address, or its offset in the object. Tools and people look things up by it: keep it |
| `Func_D6D20`, `g_567820`, `m_1c`, `Slot3` | nobody has worked out what this is. The number is its address, its offset, or its virtual slot |
| `kDegToRad`, `kTenth`, `k500` beside `krDegToRad`, `krTenth` | macros for the constants named by address (`g_k3A1248`), at the end of `include/core/rdataconst.h`: the game reads this very object. Use them, not the bare name; a `kr` constant or a plain number is another object and gives other code |
| about twenty `#include "core/consts/..."` lines at the top of a file | headers of constants that the original file had too. Which ones and in which order decides where data lies in the game's file: leave them ([research/header-constants.md](research/header-constants.md)) |
| `#define krFoo g_k3A9250`, `extern const float krFoo`, "in the game's order" | a constant that this file owns or reads, tied to its place in the game's data. The order of such lines matters |
| `UnplacedConstants<n>`, files like `src/ai/headerconstants.cpp` that hold only constants | leftovers of original files or headers whose code is unknown, unused or elsewhere. They only keep data in its place |
| `(this=ESI, x on the stack, ret 4)` in a comment | in which registers the game's own function gets its arguments and how many bytes it takes off the stack. The compiler chose them; you only need it next to a disassembly |
| `IN_OBJECT(g_game, 0x2d0f0, CCarViewer *)` | a global that is really a part of a big object, named by its distance from the start (`include/core/inobject.h`) |
| `class CFooView`, or a list of empty `virtual void Slot();` in a `.cpp` | a second, partial description of a class that has a full one elsewhere. New code should use the full one |
| `#ifdef B3_WHOLE_PROGRAM`, `#ifdef B3_MVP` | code for the build of the whole game, and for an older playable test build. A single file's check defines neither |
| `// ==== datadefs: generated ...` blocks | definitions of data written by a tool from the game's file. Do not edit by hand |
| `CONV_STACK(x)`, `CONV_EXPOSE(x)`, `MATCH_VOLATILE`, `LOOP_UNROTATED()` | no effect on what the game does. They make the compiler choose the same registers as in 2004 (`include/core/conv.h`) |
| `extern inline`, `__forceinline` on a helper | says whether the game has a separate copy of it. Do not tidy it away |
| `ONLY-MATCHING` in a comment | an unnatural form that is the only one found that gives the right bytes |
| `g_textBank->strings[TEXT_GET_READY]` | a text of the game by number. `python tools/gametext.py 0x4A5` prints it with its name, `--find word` finds its number (needs the disc image) |
| `Cgs...`, `CB3...`, `Fe...` | Criterion's own prefixes: its shared engine library, a class of this game, the front end (the menus) |
| `krFooValue20`, `krFooB` | a float constant (`kr`) whose meaning nobody has worked out; the number or letter only tells it from its neighbours |
| `numA`, `numB` of `SRaceSetupData` | the cars of the players on this console, and the cars of the AI. `m_numA` / `m_numB` of the world stream are something else |
| `Mvp...` | helpers first written for a playable test build. The name says nothing about them; rename one when you know what it does |
| a value read twice, a strange order of statements | often needed for the bytes. Try the natural form; if the check fails, put it back |

## Style

- Four spaces; braces on their own lines, as in the files around it. Lines up to about 120 characters.
- Classes `CB3Something`, functions `UpperCamelCase`, members `m_lowerCamelCase`, globals `g_lowerCamelCase`, constants `kSomething` (`krSomething` for the
  tuning constants), files in lower case after what is in them (`crashtimer.cpp`).
- One definition of a type, in a header. No private half-copies of a class in a `.cpp`.
- A real member instead of `*(float *)((char *)car + 0x13D4)`, as soon as it is known what is at 0x13D4.
- A named constant or an `enum` for a state, a button, a text id, when it is known what the number stands for. The shared lists are below.
- At least a word for a parameter or a local, except the usual `i`, `n`, `x`, `y`, `z`.

### Numbers that have a name

One list for each kind of number, in one header. Use it, add to it, do not start a second one. They are enumerators or constants of the number itself, so
the compiled code stays the same. The member keeps its type (`int m_phase`, not `EPhase m_phase`): changing that can change the code.

| Number | Names | Header |
|---|---|---|
| texts, `g_textBank->strings[..]` | `TEXT_`; the first of a run + an index: `strings[TEXT_1ST + place]`; a byte offset `strings[0xE9C / 4]` is `strings[TEXT_DASH]` | `core/textids.h` |
| sounds, `g_sfx.Play(..)` | `SOUND_` | `audio/soundids.h` |
| `g_feFade.m_phase`, how far a menu screen is | `CFeFade::PHASE_` | `frontend/fefade.h` |
| states of the menu flow | `kMenuState..` | `frontend/menustates.h` |
| messages to a state | `STATEMSG_`, in the menu flow `FLOW_MSG_` | `cg1/statemachine.h`, `frontend/flow.h` |
| states of the race camera, of the memory card | `CAMSTATE_`, `MCSTATE_` | `race/playerflow.h`, `gamemodes/savestate.h` |
| buttons of the menus and of the pad | `kMenu..`, `kPad..` | `game/input.h` |
| `g_game.mode` and `.state`: what the program does | `GAMESTATE_` | `game/gamemodes.h` |
| kind of game, single and multiplayer event | `GAMEMODE_`, `SINGLE_`, `MULTI_`, `EVENTSTATE_` | `game/gamemodes.h` |
| `GetOnlineGameModeType()`, `GetOfflineGameModeType()` | `ONLINETYPE_`, `OFFLINETYPE_` | `game/gamemodes.h` |
| why a race ended, medals, combo steps | `FINISH_`, `MEDAL_`, `COMBOSTEP_` | `score/scorestate.h` |
| state and kind of a racer, who drives a car | `RACESTATE_`, `RACERKIND_`; `DRIVERKIND_` | `game/racers.h`; `vehicle/driverkind.h` |
| car classes, regions | `VCLASS_`, `REGION_` | `assets/idlist.h` |
| messages between consoles | `NETMSGTYPE_` | `net/netmsg.h` |

A state or a result that only one class knows (`m_state`, `g_feFade.m_result` of a screen) gets an `enum` in that class. The same number can mean different
things: a 3 is `CFeFade::PHASE_FORWARD` only where it is compared with a phase.

- **Which text is it?** `python tools/gametext.py 0x4A5`, or `--offset 0xE9C` for a byte offset, or `--find ready`. A text without a name gets one made from
  its first words, in the order of the numbers.
- **Which sound, state or car is it?** A 64-bit id is a name of up to 12 characters in base 40, not a hash:
  `python tools/numbernames.py --id 0xB701A7E2A9E00000` says `SELECT`, `--id KBMOVE` gives the number.
- `python tools/numbernames.py <file>` lists the numbers in a file that it can name for certain, `--apply` writes them. `--check <commit>` proves that
  nothing but names changed since then.

### Helpers for what every screen does

| Helper | What it does |
|---|---|
| `g_sfx.PlaySelect()`, `PlayBack()`, `PlayVertical()`, `PlayKbMove()` .. (`audio/sfxplayer.h`) | a sound of the menus |
| `PlayFeStartSound()`, `PlayFeBackSound()` (`frontend/fescreen.h`) | the sound for going on or back, once for each screen |
| `BeginScreenExit(flag)` (`frontend/fescreen.h`) | leaves the screen forwards with result 2 and its sound |
| `FeStartScreenForward(&g_feFade, result, flag)` (`frontend/raceresults.h`), `FeStartScreenBack(..)` (`frontend/online/signin.h`) | leaves the screen forwards or backwards with a result |

A block that is written out may be the same as a helper and still compile to other code: replace one at a time and check the file.

### Comments

Write for someone who knows C++ but not this game and not how it was matched.

- **Say what the code does for the player, why, and what is surprising.** Units, ranges, who calls it, what a state means.
- **Do not repeat the code**, and do not write a comment only to have one. No comment is fine.
- **No matching diary.** No batch names (`esc123`, `f19a`), no scores (`74 -> 33`), no "tried and worse", no dates, no names of tools. That history is in
  the git tag `decomp-archive-2` ([README.md](README.md#what-was-removed-and-how-to-read-it)), one file per source file, word for word.
- **A form that must stay gets one short line that says so:** `// Must be read twice: one read gives other code.` or
  `// Kept as a pointer: the compiler orders the stores differently otherwise.` The next reader needs the warning, not the story.
- **Keep addresses and offsets**, and say so when something is a guess: "probably", "seems to".

### Names

- A name needs a reason you could give: what the code does with the thing, a string, the PS2 prototype's symbol, the same thing in a file already named.
- **A wrong name is worse than an address.** If you do not know, leave the number. If you are fairly sure, use the name and put "probably" in the comment.
- Use a name that exists: look in `config/symbols.csv`, `docs/research/classes.md` and the headers before making one up.
- Renaming a function, a global or a class means all of `src/`, `include/`, `harness/`, the `// FUNCTION:` symbols, `config/` and `port/`.
  Names decide the order of some things in memory, so a rename needs the whole link checked, not only its file.

## Before you commit

| You changed | Run | It must say |
|---|---|---|
| only comments | `python tools/commentcheck.py` | 0 with other code or annotations |
| code in one file | `python tools/progress.py --no-map <file>` | every function still matches |
| names, types, anything shared | `python tools/progress.py --no-map --jobs 4`, then `python tools/datacheck.py --report` | 4254 matched of 4254 *attempted*, EA 433 of 433, no ` ERROR` or `DRIFT` line; the same WRONG and ORDER rows as before |
| anything, after a few rounds | `python -X utf8 tools/fullbuild.py NAME` ([research/final-link.md](research/final-link.md)) | `PROVEN`: the original's SHA-1 |

**Read the "attempted" number.** A file that does not compile shows `0/0 matched  ERROR` and is only missing from the totals, which then still say that
everything matched. `C1083 Permission denied` and `LNK1257` are passing errors of the tools: run it again.

`python tools/qualitymap.py` draws the picture above; `--show <file>` lists what it found in a file, `--against <commit>` tells whether a change made it
worse. It only searches text: blue means that nothing was found, not that the file reads well. Its checks: the file's name, names and fields that are
addresses, raw offsets, bare numbers (`case 3:`, `m_state == 3`, `strings[0x3A7]`), short names (five or more like `a` or `f1` in a function), work notes.

Commit no game data, no Xbox SDK files, and nothing under `orig/`, `sdk/` or `build/`.
