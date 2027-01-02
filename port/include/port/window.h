// PC port: the window and the host's input (port/platform/window.cpp, SDL3).
//
// One window, created by the graphics backend that needs it (port/gfx/vulkan, port/gfx/d3d11); headless runs have none. Events are
// polled from the thread that created the window (the game's render thread, in gfx::Present). Input reaches the
// game through port/platform/xinput.cpp as Xbox pad state.
#pragma once

#include <stdint.h>

struct SDL_Window;

// Creates the window (SDL_INIT_VIDEO + SDL_INIT_GAMEPAD); `sdlFlags` are extra SDL_WindowFlags (e.g. Vulkan).
SDL_Window *PortWindowCreate(const char *title, int width, int height, uint64_t sdlFlags);
SDL_Window *PortWindow();
void PortWindowDestroy();
// Polls events: closing the window exits the process; keyboard and gamepads update the pad state.
void PortWindowPump();

// Xbox pad layout (XINPUT_GAMEPAD's fields): digital button bits, 8 analog buttons (A B X Y Black White LT RT),
// thumbsticks (y up positive).
struct PortPadState {
    uint16_t buttons;
    uint8_t analog[8];
    int16_t thumbLX, thumbLY, thumbRX, thumbRY;
};
// The host's input for an Xbox port (0..3): gamepad `port` (in connection order) merged with the keyboard (port 0)
// and the scripted input of $B3_INPUT (see window.cpp). Neutral when nothing is pressed.
void PortPadRead(uint32_t port, PortPadState *out);
// The Xbox ports with a pad plugged in (bit n = port n): port 0 always (the keyboard), plus port n for each
// connected host gamepad in its connection slot n (none in scripted runs unless $B3_HOSTINPUT=1).
uint32_t PortPadsConnected();
// The Xbox rumble motors of pad `port` (XInputSetState: left = low-frequency, right = high-frequency), onto the host
// gamepad in that slot; held until changed.
void PortPadRumble(uint32_t port, uint16_t low, uint16_t high);
// A short rumble of both motors at the strength of the settings (PC SETTINGS > CONTROLS, when the strength is changed).
void PortPadRumbleTest(uint32_t port);

// Key capture for the PC SETTINGS key bindings (port/frontend/pcsettings.cpp): Begin starts waiting for the next key
// press, during which (and until every key is released afterwards) the keyboard feeds no pad. Poll: -1 still waiting,
// 0 cancelled (Escape), else the SDL scancode. Scripted runs stand in a key with `frame:key<scancode>` in $B3_INPUT.
void PortKeyCaptureBegin();
int PortKeyCapturePoll();
void PortKeyCaptureCancel();

// The frame counter the scripted input follows (port/xd3d: one per Swap).
uint32_t PortFrameNumber();
// The vertical blanks the Swaps have waited (port/xd3d/device.cpp): one per Swap, two in the game's 30 Hz mode.
// Game time is blanks / 59.94 s.
uint32_t PortVblankNumber();
