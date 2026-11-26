// PC port: test aids for tools/porttest.py (port/platform/testscript.cpp; docs/research/port-testing.md).
//
// $B3_TESTSCRIPT=<file>: an event-anchored scene script run on the game's thread at each Swap (waits on the game's
//   own state: the current front-end screen, the task, the race clock, a file opened, memory; presses retried until
//   accepted; named screenshots; marks; hard timeouts). Deterministic with the virtual clock and the sync aids.
// $B3_EVENTS=1: `deburn3: event ...` lines when the screen, task, menu-flow state, pause, HUD or game mode change and
//   when a race starts (on whenever a test script runs); 2 also logs file opens and screen phases.
// $B3_FRAMETIME=<csv>: one row per present (simulation and extra frames): times for tools/porttest.py `timing`.
#pragma once

#include <stdint.h>

struct PortPadState;

// device.cpp, at the end of every simulation Swap (after its screenshots): advances the script, logs events.
void PortTestScriptFrame();
// window.cpp: the script's held buttons on pad `port`, OR-ed into `out`.
void PortTestScriptPad(uint32_t port, PortPadState *out);
// A script runs: the host's devices are ignored as in a $B3_INPUT run.
bool PortTestScriptActive();
// xapi.cpp: a file the game opened (for `file:` conditions and $B3_EVENTS=2).
void PortTestScriptFileOpened(const char *name);
// device.cpp, after each gfx::Present: extra = an interpolated frame.
void PortFrameTimePresent(bool extra);
void PortFrameTimeFlush();

// device.cpp: writes the back buffer to shot_<name>.png (and out_<name>.png with $B3_SHOTOUTPUT).
void PortScreenshotNamed(const char *name);
// device.cpp: shuts the backend down and ends the process with `code`.
void PortExitRun(int code);
