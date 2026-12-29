# rvm: second reading of rv8's 34 files (core, state machine, clocks, pad, main)

**13 HOLDS, 21 FIXED, 0 OPEN** (`build/coord/second_rvm.json`). Only comments changed. `commentcheck.py` has no code row of mine (its row for `core/loadqueue.h` is rv8's parameter names);
the files `statemachine`, `raceclock`, `setstate`, `timer`, `loadqueue` were built again and match. No full link.

| Verdict | Files |
|---|---|
| HOLDS | core/`maths.h`, `vec2.h`, `mat3.h`, `colour.h`, `valuedb.h`, `rdataconst.h`, `vec4.cpp`; cg1/`cgsid.h`, `fs/statemachine.cpp`, `valuedb/cgsid.cpp`, `valuedb/valuedb.cpp`; app/`padaxis.cpp`, `padcombo.cpp` |
| FIXED | core/`conv.h`, `inobject.h`, `vec4.h`, `matrix.h`, `defs.h`, `random.h`, `basis.h`, `loadqueue.h`, `textbank.h`, `consts/frametime.h`, `loadqueue.cpp`; cg1/`statemachine.h`, `raceclock.h`, `frametimer.h`, `timer/raceclock.cpp`, `timer/timer.cpp`; app/`setstate.cpp`, `mathcopies.cpp`, `paddriving.cpp`, `padbuttons.cpp`; assets/`main.cpp` |

## False statements corrected

- **statemachine.h** "every owner passes CB3Game::clock": the camera managers pass g_raceClock (`push 0x60ea00` at 0x1673E5, playerflow.cpp:175). The menu table has 58 rows but 57 states (menuflow.cpp:39, one twice). Not "the course of a game" but the race's cameras. ChangeState is used by 12 files, not 4.
- **raceclock.h** g_frameCount counts steps of the game, not frames: one picture can have several (gameobj.cpp:1031). gamemodes/roadrage.cpp:497 sets the slow motion too. Added which clock runs on in a pause.
- **frametimer.h** the bonus steps' time goes into `m_ticksPassed` (0x1B5A57-0x1B5A69). Added who asks for one (0x1013BF, networkplayer.cpp:1294).
- **conv.h** a macro for a local cannot stand at the top of the body (aiplanner.cpp:2242); some do change instructions (MATCH_VOLATILE). Added what CONV means and how they work.
- **inobject.h** "the game has ONE object": the file declares eight big ones. Added that nothing checks offset or type.
- **matrix.h** the w of a row does take part, in the w of the result. Added an example of the convention.
- **vec4.h**, **defs.h** not "a few big callers" call the copies: Normalise 168, matrix product 82, Dot 55 calls. NormaliseFast is written out in four files, not two (also crashdirector.cpp:94, markerboard.cpp:77). 1.0 is divided by the length, not the other way round.
- **basis.h** MakeBasis normalises row 2 and makes row 1 from it (carbody.cpp:77). **random.h** still said [0,1) twice.
- **textbank.h** not the console's language: the start always takes GlobalUs.bin (gameobj.cpp:1327). **frametime.h** the frame time is the films', not the game's.
- **loadqueue.cpp** the array helper 0x11000 is also called by the game's compiled code (0x33300, 0xFC40A, 0x1A9A19), not only by RenderWare and the C runtime.
- **setstate.cpp** the two CVec4F are the grey and the origin, not the axes. **padbuttons.cpp** the dead zone holds for every input. **main.cpp** the online ids are six times the single race's.

The same small slip stands in files that I left alone: "[0,1)" for CRandom in render/hudboostbar.cpp:218 and 377, physics/corona.cpp:234, 254, 1478, 2537, 2721, physics/partdamage.cpp:2220, world/vehiclefire.cpp:35.

## The three possible mistakes (model: `build/coord/rvm_queue.py`)

| Claim | Result | Proof |
|---|---|---|
| 0x11240, full load queue | **CONFIRMED, and worse** | The loop at 0x11260-0x1128A leaves m_tail on m_head, and `return 0` at 0x11325 does not put it back. Update 0x111C1 skips its search when both are equal. The next Load does not help, as rv8 thought: it takes the free place at m_head, only its file is loaded, and the 23 others stay (corrected in the source). No case of 24 waiting files is known |
| 0x1B58E0, bonus step twice | **CONFIRMED** in the code | m_lastFrames is stored at 0x1B5A01, before the bonus is added to the result (0x1B5A4A) and its time to m_ticksPassed. In the model one bonus step gives two steps more in catch-up mode, one in fixed mode. Only online play asks for it (another console more than 4 steps ahead); the effect is one step of 1/60 s too many. Marked ORIGINAL BUG in timer.cpp |
| 0x1AED70, no end when full | **CONFIRMED** loop, **UNCLEAR** whether it can happen | 0x1AED90-0x1AEDA2 leaves only at a free entry. 1,736 places; I did not count how many variables are registered at once |

New: 0x11240 closes gaps by copying and does not free the old places. With two or more gaps left by Cancel in a ring without a free place behind the end, the last file stands in the queue twice and can be read
into its old buffer again later (0x112E9-0x11303; seen in the model). Also needs a full ring.

For `original-bugs.md`: 0x11240 and 0x1B58E0, neither is there yet.
