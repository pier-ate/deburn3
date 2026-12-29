# rv8: the maths, the core conventions, the state machine, the clocks and the start of the program

34 files reviewed (`build/coord/reviews_rv8.json`): 16 headers of `core/`, `core/loadqueue.cpp`, `core/vec4.cpp`, 9 files of `cg1/`, 6 of `app/`, `assets/main.cpp`. Only comments and parameter names changed; every function still matches in the harness. No full link was run.

Where a newcomer finds each convention: vectors `core/vec4.h`, matrices `core/matrix.h`, `CONV_*` `core/conv.h`, `IN_OBJECT` `core/inobject.h`, ids `cg1/cgsid.h`, states `cg1/statemachine.h`, the two clocks `cg1/raceclock.h` and `cg1/frametimer.h`.

## Read but not recorded

- `app/appstate.h/.cpp`: corrected, but `showA` needs its name. `app/discerror.cpp`: corrected, but WaitDiscReady waits for nothing.
- `app/invalidids.cpp`: its name says nothing about its content. `core/assign.h`: "the two sections on dead tuples" should name them (esc631, esc633, perhaps esc636). `core/loadsteps.h`: "the same in all of them" not checked in every class.
- Read without following a behaviour: `core/{startvalue,deadlocals,byval,ftoi,anglebetween,anglesdeg,normaliseone,vec4init,vec2init}.h`, most of `core/consts/`, `assets/{skin,hull,hulldebug,meshdebug,headlines}`, `cg1/{viewcamera,viewfrustum,frustum,geometry,unicode,wstring,hddfile,filedevice,dvddevice,datetime,pad}`. `wstring.cpp` still has a batch name ("R6e") in a comment.

## Wishes for names

| Address | Old | New | Reason |
|---|---|---|---|
| 0x4A4B91 | `CAppState::showA` | `showRace` | the race's picture is drawn while it is set |
| 0x4A1C77 | `g_reqPauseState` | `g_heldFrameRuns` | no request, a note inside ApplyPauseRequests |
| 0x4A1C76 | `g_reqPauseHold` | `g_reqStepFrame` | lets a held game run for one frame |
| 0x21790 | `WaitDiscReady` | `InitPadsFilesAndSound` | what it does |
| 0x1D9420 | `RwCameraSetup` (discerror.cpp, gameobj.cpp) | `RwCameraShowRaster` | the same function has this name in main.cpp and RenderWare |
| file | `app/invalidids.cpp` | `app/cpumonitors.cpp` | its function is ResetCpuMonitors |

## False statements corrected

- **statemachine.h** the "app owner around 0x167400" is the two players' camera managers; the menus have 58 states, not 57. **statemachine.cpp** is the machine, not a base class of its owners.
- **raceclock.h** the second clock is `g_raceClock` at the start of `g_world`, not the ghost car's.
- **consts/frametime.h**, **assets_s401.cpp** the two film lengths are the Crash Training and Race Training films. **consts/highlightfade.h** 87 files, not 86.
- **textbank.h** 0x3AC034 is no loader. **loadqueue.h** `done` is also set after a failed read. **discerror.cpp** the parameters are an error and a user word, not a drive.
- **matrix.h**, **vec4.h** not every method is an inline. **maths.h** SSE was missing. **random.h** Float can give exactly 1.0.
- **appstate.cpp** DrawDebug has no fade counter; the stars show how far `b` is below `c`; nothing calls DebugReadout. **appstate.h** nothing in the retail game sets the pause requests.
- **mathcopies.cpp** ResetCpuMonitors is called by CB3Game::Init and its block is `g_cpuMonitors`.

## Possible mistakes of the original

- 0x11240 (CLoadQueue::Load): with all 24 places taken it leaves `m_tail` on `m_head`; Update then takes the queue for empty after the first file, and the rest wait for another Load. Read from the code; no case of 24 waiting files is known. Marked ORIGINAL BUG in the source, not yet in `original-bugs.md`.
- 0x1B58E0 (CFrameTimer::Update): the time of a bonus step is added to `m_ticksPassed`, the step itself is not counted, so in the catch-up modes it is probably made twice. Not tested.
- 0x141D0 (CText3D::Draw): signs are counted from '!' in a table that starts at ':' (already noted in the source; debug only).
- 0x1AED30 (CgsIDToTrimmedString): reads one byte in front of the buffer for an empty id (harmless).
- 0x1AED70 (FindFreeSlot): never ends when all 1,736 slots are taken; not shown that it can happen.
