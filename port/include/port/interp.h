// PC port: presentation at the display's refresh rate with interpolated frames (port/render/interp.cpp;
// docs/research/pc-port.md "High refresh rate").
//
// The game simulates once per Swap at 59.94 Hz (two 1/60 s steps per Swap in its 30 Hz mode). With FRAME RATE set to
// a display rate, the simulation keeps exactly that schedule and its own Swap; between two simulation frames the
// port draws extra frames of the race (cameras, race cars, traffic, flow cars, wheels, panels, detached parts and
// debris placed between the last two simulated states; single-player and split-screen races; since agent 34 also
// the race HUD and the front end's menus, their 2D nodes and widget animations, and the car-pick screens' 3D)
// through the game's own render path, without running a simulation step. Off (the default) changes nothing.
#pragma once

#include <stdint.h>

// The presentation rate in use, in Hz: 0 = the original (one frame per simulation frame).
double PortInterpRateHz();

// The current Swap belongs to a race frame whose pacing the interpolation does (device.cpp skips PaceFrame).
bool PortInterpPacing();
// When the game's own Swap of such a frame is done (present clock), 0 = at once (device.cpp).
double PortInterpTrueFrameAt();
// The game's own frame of such a frame is drawn but not presented: the period's extra frames were (device.cpp).
bool PortInterpHideTrueFrame();
// The current Swap presents an extra (interpolated) frame: present only, no frame / vertical-blank count, no
// scripted input, screenshots or exits (device.cpp).
bool PortInterpExtraFrame();
// When the current extra frame is presented (present clock; 0 = at once): CRASH CAMERAS 60 Hz on the real clock
// without FIFO pacing waits for the period's start after the extra frame's render (device.cpp).
double PortInterpExtraAt();
// Called by RwCameraSetup (port/rw/bacamera.cpp) after the game's Swap at the end of CB3Game::Update: the race
// frame is over.
void PortInterpAfterShow(int camera, int dev, int flags);

// The game's 30 Hz mode kept at 60 Hz (PortSettings::crash60): the game keeps its two steps and two vertical blanks
// per Swap; interp.cpp presents an extra frame halfway between the last two states in the first blank (agent 48).
bool PortKeep60Hz();

// port/xd3d/device.cpp: the clock the interpolation schedules presents on, in seconds: the real counter, or with
// the virtual game clock ($B3_VCLOCK) the presents counted at the interpolation rate (deterministic). Presents is
// every Swap that reached the screen (simulation and extra frames).
double PortPresentClock();
uint32_t PortPresentNumber();
// device.cpp: waits until the present clock reaches `t` (real clock only; the virtual clock does not wait).
void PortPresentWaitUntil(double t);
// device.cpp: the vertical blanks the game asked the current Swap to wait (render state 0x7F).
unsigned PortBlanksPerSwap();
