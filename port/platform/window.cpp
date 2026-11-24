// PC port: the window and the host's input on SDL3 (port/include/port/window.h).
//
// Keyboard (pad 0): arrows = d-pad (left / right also steer the left stick), Enter = Start, Esc = Back,
// Z X C V = A B X Y, Space = right trigger, Left Shift = left trigger, Q / W = White / Black.
// Gamepads: SDL's standard layout onto the Xbox pad (south/east/west/north = A/B/X/Y, left / right shoulder =
// White / Black, the triggers as analog buttons 6 / 7, stick y negated: the Xbox's y points up).
// Scripted input ($B3_INPUT, for unattended runs, also headless): comma-separated `frame:button[:frames]`, the
// button held on pad 0 from that frame for `frames` frames (default 6); `frame:N/button[:frames]` presses it on pad N
// (local multiplayer; run with $B3_PADS=2..4). Buttons: up down left right start back a b x y white black lt rt ls
// rs, and sleft sright sup sdown (the left stick at full deflection). Example: B3_INPUT=300:start,420:a,900:rt:600,
// 900:1/rt:600. A scripted run ignores the host's devices unless $B3_HOSTINPUT=1.
#include <port/window.h>

#include <SDL3/SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {

SDL_Window *s_window;
SDL_Gamepad *s_gamepads[4];
SDL_Mutex *s_lock;
PortPadState s_host[4];   // state read from SDL, guarded by s_lock

enum : uint16_t {
    BTN_UP = 0x0001, BTN_DOWN = 0x0002, BTN_LEFT = 0x0004, BTN_RIGHT = 0x0008, BTN_START = 0x0010,
    BTN_BACK = 0x0020, BTN_LTHUMB = 0x0040, BTN_RTHUMB = 0x0080,
};
enum { AN_A, AN_B, AN_X, AN_Y, AN_BLACK, AN_WHITE, AN_LT, AN_RT };

struct ScriptPress {
    uint32_t frame, frames;
    int digital;   // bit, or 0
    int analog;    // index, or -1
    uint32_t port; // `frame:N/name` presses on pad N (default 0)
};
ScriptPress s_script[256];
int s_numScript = -1;

void ParseScript()
{
    s_numScript = 0;
    const char *e = getenv("B3_INPUT");
    if (!e)
        return;
    static const struct { const char *name; int digital, analog; } kNames[] = {
        {"up", BTN_UP, -1}, {"down", BTN_DOWN, -1}, {"left", BTN_LEFT, -1}, {"right", BTN_RIGHT, -1},
        {"start", BTN_START, -1}, {"back", BTN_BACK, -1}, {"ls", BTN_LTHUMB, -1}, {"rs", BTN_RTHUMB, -1},
        {"a", 0, AN_A}, {"b", 0, AN_B}, {"x", 0, AN_X}, {"y", 0, AN_Y}, {"black", 0, AN_BLACK},
        {"white", 0, AN_WHITE}, {"lt", 0, AN_LT}, {"rt", 0, AN_RT},
        // left stick fully left / right / up / down (steering): digital 0, analog -2..-5
        {"sleft", 0, -2}, {"sright", 0, -3}, {"sup", 0, -4}, {"sdown", 0, -5},
    };
    char buf[2048];
    strncpy(buf, e, sizeof buf - 1);
    buf[sizeof buf - 1] = 0;
    for (char *tok = strtok(buf, ","); tok && s_numScript < 256; tok = strtok(NULL, ",")) {
        unsigned frame = 0, frames = 6, port = 0;
        char name[32] = {0};
        int got = sscanf(tok, "%u:%u/%31[a-z]:%u", &frame, &port, name, &frames);
        if (got < 3) {   // no pad prefix
            port = 0;
            frames = 6;
            got = sscanf(tok, "%u:%31[a-z]:%u", &frame, name, &frames) + 1;
        }
        if (got < 3 || port > 3) {
            fprintf(stderr, "b3port: B3_INPUT: cannot parse '%s'\n", tok);
            continue;
        }
        bool found = false;
        for (const auto &n : kNames) {
            if (!strcmp(n.name, name)) {
                s_script[s_numScript++] = {frame, frames, n.digital, n.analog, port};
                found = true;
                break;
            }
        }
        if (!found)
            fprintf(stderr, "b3port: B3_INPUT: unknown button '%s'\n", name);
    }
    fprintf(stderr, "b3port: scripted input: %d presses\n", s_numScript);
}

int16_t NegAxis(int16_t v) { return v == -32768 ? 32767 : (int16_t)-v; }

void ReadGamepad(SDL_Gamepad *g, PortPadState *p)
{
    static const struct { SDL_GamepadButton b; uint16_t bit; } kDigital[] = {
        {SDL_GAMEPAD_BUTTON_DPAD_UP, BTN_UP}, {SDL_GAMEPAD_BUTTON_DPAD_DOWN, BTN_DOWN},
        {SDL_GAMEPAD_BUTTON_DPAD_LEFT, BTN_LEFT}, {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, BTN_RIGHT},
        {SDL_GAMEPAD_BUTTON_START, BTN_START}, {SDL_GAMEPAD_BUTTON_BACK, BTN_BACK},
        {SDL_GAMEPAD_BUTTON_LEFT_STICK, BTN_LTHUMB}, {SDL_GAMEPAD_BUTTON_RIGHT_STICK, BTN_RTHUMB},
    };
    static const struct { SDL_GamepadButton b; int index; } kAnalog[] = {
        {SDL_GAMEPAD_BUTTON_SOUTH, AN_A}, {SDL_GAMEPAD_BUTTON_EAST, AN_B}, {SDL_GAMEPAD_BUTTON_WEST, AN_X},
        {SDL_GAMEPAD_BUTTON_NORTH, AN_Y}, {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, AN_BLACK},
        {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, AN_WHITE},
    };
    for (const auto &d : kDigital)
        if (SDL_GetGamepadButton(g, d.b))
            p->buttons |= d.bit;
    for (const auto &a : kAnalog)
        if (SDL_GetGamepadButton(g, a.b))
            p->analog[a.index] = 255;
    int lt = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER), rt = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
    p->analog[AN_LT] = (uint8_t)(lt > 0 ? lt * 255 / 32767 : 0);
    p->analog[AN_RT] = (uint8_t)(rt > 0 ? rt * 255 / 32767 : 0);
    p->thumbLX = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTX);
    p->thumbLY = NegAxis(SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY));
    p->thumbRX = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHTX);
    p->thumbRY = NegAxis(SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHTY));
}

void ReadKeyboard(PortPadState *p)
{
    const bool *k = SDL_GetKeyboardState(NULL);
    if (k[SDL_SCANCODE_UP]) p->buttons |= BTN_UP;
    if (k[SDL_SCANCODE_DOWN]) p->buttons |= BTN_DOWN;
    if (k[SDL_SCANCODE_LEFT]) { p->buttons |= BTN_LEFT; p->thumbLX = -32768; }
    if (k[SDL_SCANCODE_RIGHT]) { p->buttons |= BTN_RIGHT; p->thumbLX = 32767; }
    if (k[SDL_SCANCODE_RETURN] || k[SDL_SCANCODE_KP_ENTER]) p->buttons |= BTN_START;
    if (k[SDL_SCANCODE_ESCAPE] || k[SDL_SCANCODE_BACKSPACE]) p->buttons |= BTN_BACK;
    if (k[SDL_SCANCODE_Z]) p->analog[AN_A] = 255;
    if (k[SDL_SCANCODE_X]) p->analog[AN_B] = 255;
    if (k[SDL_SCANCODE_C]) p->analog[AN_X] = 255;
    if (k[SDL_SCANCODE_V]) p->analog[AN_Y] = 255;
    if (k[SDL_SCANCODE_Q]) p->analog[AN_WHITE] = 255;
    if (k[SDL_SCANCODE_W]) p->analog[AN_BLACK] = 255;
    if (k[SDL_SCANCODE_SPACE]) p->analog[AN_RT] = 255;
    if (k[SDL_SCANCODE_LSHIFT]) p->analog[AN_LT] = 255;
}

void OpenGamepad(SDL_JoystickID id)
{
    for (auto &g : s_gamepads) {
        if (g && SDL_GetGamepadID(g) == id)
            return;
    }
    for (auto &g : s_gamepads) {
        if (!g) {
            g = SDL_OpenGamepad(id);
            if (g)
                fprintf(stderr, "b3port: gamepad '%s' connected\n", SDL_GetGamepadName(g));
            return;
        }
    }
}

} // namespace

SDL_Window *PortWindowCreate(const char *title, int width, int height, uint64_t sdlFlags)
{
    if (s_window)
        return s_window;
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        fprintf(stderr, "b3port: SDL_Init: %s\n", SDL_GetError());
        return NULL;
    }
    s_lock = SDL_CreateMutex();
    // $B3_FULLSCREEN=1 starts in borderless fullscreen (F11 toggles it while running)
    const char *fs = getenv("B3_FULLSCREEN");
    SDL_WindowFlags flags = (SDL_WindowFlags)(sdlFlags | SDL_WINDOW_RESIZABLE);
    if (fs && atoi(fs))
        flags |= SDL_WINDOW_FULLSCREEN;
    s_window = SDL_CreateWindow(title, width, height, flags);
    if (!s_window) {
        fprintf(stderr, "b3port: SDL_CreateWindow: %s\n", SDL_GetError());
        return NULL;
    }
    int n = 0;
    SDL_JoystickID *ids = SDL_GetGamepads(&n);
    for (int i = 0; i < n; i++)
        OpenGamepad(ids[i]);
    SDL_free(ids);
    return s_window;
}

SDL_Window *PortWindow() { return s_window; }

void PortWindowDestroy()
{
    if (s_window) {
        SDL_DestroyWindow(s_window);
        s_window = NULL;
    }
}

static void PumpRumble();

void PortWindowPump()
{
    if (!s_window)
        return;
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        switch (ev.type) {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            fprintf(stderr, "b3port: window closed\n");
            fflush(stderr);
            _exit(0);
        case SDL_EVENT_KEY_DOWN:
            // F11: borderless fullscreen on / off (SDL3's default fullscreen: the desktop mode, no mode change)
            if (ev.key.key == SDLK_F11 && !ev.key.repeat)
                SDL_SetWindowFullscreen(s_window, !(SDL_GetWindowFlags(s_window) & SDL_WINDOW_FULLSCREEN));
            break;
        case SDL_EVENT_GAMEPAD_ADDED:
            OpenGamepad(ev.gdevice.which);
            break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            for (auto &g : s_gamepads) {
                if (g && SDL_GetGamepadID(g) == ev.gdevice.which) {
                    SDL_CloseGamepad(g);
                    g = NULL;
                }
            }
            break;
        default:
            break;
        }
    }
    PortPadState pads[4];
    memset(pads, 0, sizeof pads);
    for (int i = 0; i < 4; i++)
        if (s_gamepads[i])
            ReadGamepad(s_gamepads[i], &pads[i]);
    if (SDL_GetKeyboardFocus() == s_window)
        ReadKeyboard(&pads[0]);
    SDL_LockMutex(s_lock);
    memcpy(s_host, pads, sizeof pads);
    SDL_UnlockMutex(s_lock);
    PumpRumble();
}

// Rumble: the Xbox motors run at the last speeds set until changed; SDL rumble has a duration, so the wanted speeds
// are kept per pad and re-sent from the pump. $B3_RUMBLE=0 turns it off.
static uint16_t s_rumble[4][2];
static uint64_t s_rumbleSent[4];

void PortPadRumble(uint32_t port, uint16_t low, uint16_t high)
{
    if (port >= 4)
        return;
    static int s_off = -1;
    if (s_off < 0)
        s_off = getenv("B3_RUMBLE") && !atoi(getenv("B3_RUMBLE"));
    if (s_off)
        low = high = 0;
    if (s_lock)
        SDL_LockMutex(s_lock);
    s_rumble[port][0] = low;
    s_rumble[port][1] = high;
    s_rumbleSent[port] = 0;   // send at the next pump
    if (s_lock)
        SDL_UnlockMutex(s_lock);
}

static void PumpRumble()
{
    uint64_t now = SDL_GetTicks();
    for (int i = 0; i < 4; i++) {
        if (!s_gamepads[i])
            continue;
        SDL_LockMutex(s_lock);
        uint16_t lo = s_rumble[i][0], hi = s_rumble[i][1];
        bool due = s_rumbleSent[i] == 0 || ((lo || hi) && now - s_rumbleSent[i] >= 400);
        if (due)
            s_rumbleSent[i] = now ? now : 1;
        SDL_UnlockMutex(s_lock);
        if (due)
            SDL_RumbleGamepad(s_gamepads[i], lo, hi, (lo || hi) ? 600 : 0);
    }
}

uint32_t PortPadsConnected()
{
    if (s_numScript < 0)
        ParseScript();
    uint32_t mask = 1;   // port 0: the keyboard (and the scripted input) is always there
    bool host = s_numScript == 0 || (getenv("B3_HOSTINPUT") && atoi(getenv("B3_HOSTINPUT")));
    if (s_window && host)
        for (int i = 0; i < 4; i++)
            if (s_gamepads[i])
                mask |= 1u << i;
    return mask;
}

void PortPadRead(uint32_t port, PortPadState *out)
{
    memset(out, 0, sizeof *out);
    if (port >= 4)
        return;
    if (s_numScript < 0)
        ParseScript();
    // A scripted run ignores the host's gamepads and keyboard (a controller left connected would change the
    // run) unless $B3_HOSTINPUT=1.
    static int s_host_ok = -1;
    if (s_host_ok < 0)
        s_host_ok = s_numScript == 0 || (getenv("B3_HOSTINPUT") && atoi(getenv("B3_HOSTINPUT")));
    if (s_window && s_host_ok) {
        SDL_LockMutex(s_lock);
        *out = s_host[port];
        SDL_UnlockMutex(s_lock);
    }
    if (s_numScript > 0) {
        uint32_t f = PortFrameNumber();
        for (int i = 0; i < s_numScript; i++) {
            const ScriptPress &s = s_script[i];
            if (s.port == port && f >= s.frame && f < s.frame + s.frames) {
                out->buttons |= (uint16_t)s.digital;
                if (s.analog >= 0)
                    out->analog[s.analog] = 255;
                else if (s.analog == -2)
                    out->thumbLX = -32767;
                else if (s.analog == -3)
                    out->thumbLX = 32767;
                else if (s.analog == -4)
                    out->thumbLY = 32767;
                else if (s.analog == -5)
                    out->thumbLY = -32767;
            }
        }
    }
}
