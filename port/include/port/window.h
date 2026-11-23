// PC port: the window and the host's input (port/platform/window.cpp, SDL3).
//
// One window, created by the graphics backend that needs it (port/gfx/vulkan); headless runs have none. Events are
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

// The frame counter the scripted input follows (port/xd3d: one per Swap).
uint32_t PortFrameNumber();
