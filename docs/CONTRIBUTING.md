# Working on the source

For a programmer who wants to read or change this code. [DECOMP_WORKFLOW.md](DECOMP_WORKFLOW.md) is about matching functions; this page is about
finding your way around, the style, and what a change must not break.

![Source quality](images/quality.svg)

## What this source is

C++ written from the machine code of Burnout 3: Takedown (Xbox, USA). There was no original source to look at. The compiler turns this source back into the
game's own bytes, so **what the code does is right; what things are called is our reading of it**. Some names are the game's own (from its strings and from
the symbols of a PS2 prototype), many are ours, and many things have no name yet.

| Folder | What is in it |
|---|---|
| `src/app`, `src/game` | start-up, the main loop, the game object, saving |
| `src/frontend` | menus: `screens`, `flow` (which screen comes next), `widgets`, `online`, `render` |
| `src/race`, `src/gamemodes`, `src/score` | the race, its modes, points and boost |
| `src/vehicle`, `src/physics`, `src/traffic`, `src/ai` | cars, how they move and break, traffic, the other drivers |
| `src/world`, `src/track`, `src/assets` | the streamed world, track data, lists of cars and events |
| `src/render`, `src/fx`, `src/camera`, `src/hud` | drawing, particles and crash effects, cameras, the display in a race |
| `src/audio`, `src/input`, `src/net`, `src/profile`, `src/debug` | as named |
| `src/core`, `src/cg1` | maths and containers; Criterion's shared engine code ("CG1": 2D drawing, sound, files, movies) |
| `src/renderware`, `src/eaonline` | RenderWare 3.6 and EA's online library, plain C |
| `include/` | the types, in the same folders |
| `harness/` | test drivers for matching. Not part of the game |
| `port/` | the PC version. Nothing for the PC goes into `src/` |

Start with `src/hud/speedo.cpp`-sized things, not with `src/physics`. Look an address up in `config/symbols.csv`; ideas about how the game is built are in
[research/game-architecture.md](research/game-architecture.md).

## Things that look odd

| You see | It means |
|---|---|
| `// FUNCTION: 0x000d6d20` | the function's address in the game. Tools read this line, and the symbol that may follow it: never change it |
| `// 0x004080D8` behind a global, `// +0x44` behind a member | its address, or its offset in the object. Tools and people look things up by it: keep it |
| `Func_D6D20`, `g_567820`, `m_1c`, `Slot3` | nobody has worked out what this is. The number is its address, its offset, or its virtual slot |
| `kDegToRad`, `kTenth`, `k500` beside `krDegToRad`, `krTenth` | macros for the constants named by address (`g_k3A1248`), at the end of `include/core/rdataconst.h`: the game reads this very object. Use them, not the bare name; a `kr` constant or a plain number is another object and gives other code |
| `CONV_STACK(x)`, `CONV_EXPOSE(x)`, `MATCH_VOLATILE`, `LOOP_UNROTATED()` | no effect on what the game does. They make the compiler choose the same registers as in 2004 (`include/core/conv.h`) |
| `extern inline`, `__forceinline` on a helper | says whether the game has a separate copy of it. Do not tidy it away |
| `ONLY-MATCHING` in a comment | an unnatural form that is the only one found that gives the right bytes |
| a value read twice, a strange order of statements | often needed for the bytes. Try the natural form; if the check fails, put it back |

## Style

- Four spaces; braces on their own lines, as in the files around it. Lines up to about 120 characters.
- Classes `CB3Something`, functions `UpperCamelCase`, members `m_lowerCamelCase`, globals `g_lowerCamelCase`, constants `kSomething` (`krSomething` for the
  tuning constants), files in lower case after what is in them (`speedometer.cpp`).
- One definition of a type, in a header. No private half-copies of a class in a `.cpp`.
- A real member instead of `*(float *)((char *)car + 0x13D4)`, as soon as it is known what is at 0x13D4.
- A named constant or an `enum` for a state, a button, a text id, when it is known what the number stands for.

### Comments

Write for someone who knows C++ but not this game and not how it was matched.

- **Say what the code does for the player, why, and what is surprising.** Units, ranges, who calls it, what a state means.
- **Do not repeat the code**, and do not write a comment only to have one. No comment is fine.
- **No matching diary.** No batch names (`esc123`, `f19a`), no scores (`74 -> 33`), no "tried and worse", no dates, no names of tools. That history is in
  [matching-notes/](matching-notes/), one file per source file, word for word.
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
| code in one file | `python tools/progress.py <file>.cpp` | every function still matches |
| names, types, anything shared | `python tools/progress.py`, then `python tools/ltcgfull.py` | nothing lost |
| anything, at the end of a round | the final link ([research/final-link.md](research/final-link.md)) | the original's SHA-1 |

`python tools/qualitymap.py` draws the picture above; `--show <file>` lists what it found in a file, `--against <commit>` tells whether a change made it
worse. It only searches text: blue means that nothing was found, not that the file reads well.

Commit no game data, no Xbox SDK files, and nothing under `orig/`, `sdk/` or `build/`.
