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
// 900:1/rt:600. A scripted run ignores the host's devices unless $B3_HOSTINPUT=1. `frame:key<scancode>` is a keyboard
// key for the PC SETTINGS bindings screen's capture (e.g. 9000:key9 = F).
// The keyboard map comes from the settings (port/include/port/settings.h: deburn3.ini [keys]).
#include "core/inobject.h"
#include <port/settings.h>
#include <port/testscript.h>
#include <port/window.h>

#include <SDL3/SDL.h>
#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {

SDL_Window *s_window;
SDL_Gamepad *s_gamepads[4];
SDL_Mutex *s_lock;
PortPadState s_host[4];   // state read from SDL, guarded by s_lock
#if defined(__EMSCRIPTEN__)
// The browser build has no SDL window: the page (port/web/shell/index.html) polls the keyboard and the Gamepad API
// with the layout above and hands the result over through b3_web_pad (called on the page's thread; plain stores, a torn
// read is one frame of input).
PortPadState s_webPad[4];
volatile uint32_t s_webConn = 1;
#endif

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
    int key;       // `frame:key<scancode>`: a keyboard key for the bindings screen's capture (0 = none)
    bool race;     // `r<step>:..`: keyed on the race's world clock in 1/60 s steps instead of the frame number
};
ScriptPress s_script[256];
}  // namespace
#define g_worldTime IN_OBJECT(g_world, 0x20, float *)  // 0x0060EA20 (world/entitymgr.h: the world clock)
namespace {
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
        unsigned frame = 0, frames = 6, port = 0, code = 0;
        char name[32] = {0};
        bool race = *tok == 'r';
        if (race)
            tok++;
        if (sscanf(tok, "%u:key%u", &frame, &code) == 2) {   // a key for the bindings capture (SDL scancode)
            s_script[s_numScript++] = {frame, 1, 0, -1, 0, (int)code};
            continue;
        }
        int got = sscanf(tok, "%u:%u/%31[a-z]:%u", &frame, &port, name, &frames);
        if (got < 3) {   // no pad prefix
            port = 0;
            frames = 6;
            got = sscanf(tok, "%u:%31[a-z]:%u", &frame, name, &frames) + 1;
        }
        if (got < 3 || port > 3) {
            fprintf(stderr, "deburn3: B3_INPUT: cannot parse '%s'\n", tok);
            continue;
        }
        bool found = false;
        for (const auto &n : kNames) {
            if (!strcmp(n.name, name)) {
                s_script[s_numScript++] = {frame, frames, n.digital, n.analog, port, 0, race};
                found = true;
                break;
            }
        }
        if (!found)
            fprintf(stderr, "deburn3: B3_INPUT: unknown button '%s'\n", name);
    }
    fprintf(stderr, "deburn3: scripted input: %d presses\n", s_numScript);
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

// Key capture for the bindings screen (PortKeyCaptureBegin): while it waits, the keyboard feeds no pad; afterwards
// it stays silent until every key is released, so the key just bound does not act at once.
int s_capture;            // 0 idle, 1 waiting for a key, 2 waiting for every key to be released
int s_captured = -1;      // the scancode caught (-1 none yet, 0 cancelled with Escape)

// The keyboard on pad 0, through the key map of the settings (deburn3.ini [keys]; PC SETTINGS > keys). Enter on the
// keypad is a second Start and Backspace a second Back while those two keep their default keys.
void ReadKeyboard(PortPadState *p)
{
    int n = 0;
    const bool *k = SDL_GetKeyboardState(&n);
    if (s_capture) {
        if (s_capture == 2) {
            bool any = false;
            for (int i = 0; i < n && !any; i++)
                any = k[i];
            if (!any)
                s_capture = 0;
        }
        if (s_capture)
            return;
    }
    const int *map = PortSettingsGet().keys;
    auto down = [&](int action) { int c = map[action]; return c > 0 && c < n && k[c]; };
    if (down(PK_UP)) p->buttons |= BTN_UP;
    if (down(PK_DOWN)) p->buttons |= BTN_DOWN;
    if (down(PK_LEFT)) { p->buttons |= BTN_LEFT; p->thumbLX = -32768; }
    if (down(PK_RIGHT)) { p->buttons |= BTN_RIGHT; p->thumbLX = 32767; }
    if (down(PK_START) || (map[PK_START] == SDL_SCANCODE_RETURN && k[SDL_SCANCODE_KP_ENTER])) p->buttons |= BTN_START;
    if (down(PK_BACK) || (map[PK_BACK] == SDL_SCANCODE_ESCAPE && k[SDL_SCANCODE_BACKSPACE])) p->buttons |= BTN_BACK;
    if (down(PK_A)) p->analog[AN_A] = 255;
    if (down(PK_B)) p->analog[AN_B] = 255;
    if (down(PK_X)) p->analog[AN_X] = 255;
    if (down(PK_Y)) p->analog[AN_Y] = 255;
    if (down(PK_WHITE)) p->analog[AN_WHITE] = 255;
    if (down(PK_BLACK)) p->analog[AN_BLACK] = 255;
    if (down(PK_RT)) p->analog[AN_RT] = 255;
    if (down(PK_LT)) p->analog[AN_LT] = 255;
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
                fprintf(stderr, "deburn3: gamepad '%s' connected\n", SDL_GetGamepadName(g));
            return;
        }
    }
}

// A windowed client size that fits the desktop's usable area (less room for the title bar and borders), keeping its
// shape
void ClampToDesktop(int *w, int *h)
{
    SDL_Rect r;
    SDL_DisplayID d = s_window ? SDL_GetDisplayForWindow(s_window) : SDL_GetPrimaryDisplay();
    if (!d || !SDL_GetDisplayUsableBounds(d, &r) || r.w <= 0 || r.h <= 0)
        return;
    int maxW = r.w - 16, maxH = r.h - 48;
    if (*w > maxW) {
        *h = (int)((long long)*h * maxW / *w);
        *w = maxW;
    }
    if (*h > maxH) {
        *w = (int)((long long)*w * maxH / *h);
        *h = maxH;
    }
}

} // namespace

bool PortDesktopSize(int *w, int *h)
{
    if (!s_window)
        return false;
    const SDL_DisplayMode *m = SDL_GetDesktopDisplayMode(SDL_GetDisplayForWindow(s_window));
    if (!m)
        return false;
    // the mode is in points; on a scaled desktop the pixels are pixel_density times that
    *w = (int)(m->w * m->pixel_density + 0.5f);
    *h = (int)(m->h * m->pixel_density + 0.5f);
    return *w > 0 && *h > 0;
}

// The refresh rate of the display the window is on (FRAME RATE = Display, port/render/interp.cpp), 0 if unknown.
// Read again every half second (the window can move to another display).
float PortDisplayRefreshHz()
{
    static float s_hz;
    static uint64_t s_at;
    if (!s_window)
        return 0.0f;
    uint64_t now = SDL_GetTicks();
    if (s_at == 0 || now - s_at > 500) {
        s_at = now;
        const SDL_DisplayMode *m = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(s_window));
        s_hz = m ? m->refresh_rate : 0.0f;
    }
    return s_hz;
}

// The resolution setting in a window: the client area takes that size (clamped to the desktop), centred
void PortWindowApplySize(int w, int h)
{
    if (!s_window || (SDL_GetWindowFlags(s_window) & SDL_WINDOW_FULLSCREEN))
        return;
    ClampToDesktop(&w, &h);
    // SDL sizes are in points: on a scaled desktop, divide the pixels by the density
    float density = SDL_GetWindowPixelDensity(s_window);
    if (density > 0.0f && density != 1.0f) {
        w = (int)(w / density + 0.5f);
        h = (int)(h / density + 0.5f);
    }
    SDL_SetWindowSize(s_window, w, h);
    SDL_SetWindowPosition(s_window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    SDL_SyncWindow(s_window);
}

SDL_Window *PortWindowCreate(const char *title, int width, int height, uint64_t sdlFlags)
{
    if (s_window)
        return s_window;
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        fprintf(stderr, "deburn3: SDL_Init: %s\n", SDL_GetError());
        return NULL;
    }
    s_lock = SDL_CreateMutex();
    // the fullscreen setting (deburn3.ini fullscreen, $B3_FULLSCREEN=1) starts in borderless fullscreen (F11 toggles it
    // while running, as does PC SETTINGS)
    SDL_WindowFlags flags = (SDL_WindowFlags)(sdlFlags | SDL_WINDOW_RESIZABLE);
    if (PortSettingsGet().fullscreen)
        flags |= SDL_WINDOW_FULLSCREEN;
    // $B3_WINDOW_HIDDEN=1 (the test tools set it): the window is never shown and never takes the focus; the pictures are
    // still drawn, so screenshots work.
    const char *hidden = getenv("B3_WINDOW_HIDDEN");
    if (hidden && *hidden && strcmp(hidden, "0") != 0)
        flags = (SDL_WindowFlags)((flags & ~SDL_WINDOW_FULLSCREEN) | SDL_WINDOW_HIDDEN);
    ClampToDesktop(&width, &height);
    s_window = SDL_CreateWindow(title, width, height, flags);
    if (!s_window) {
        fprintf(stderr, "deburn3: SDL_CreateWindow: %s\n", SDL_GetError());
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
            fprintf(stderr, "deburn3: window closed\n");
            fflush(stderr);
            _exit(0);
        case SDL_EVENT_KEY_DOWN:
            // F11: borderless fullscreen on / off (SDL3's default fullscreen: the desktop mode, no mode change); it is
            // the fullscreen setting, kept in deburn3.ini
            if (ev.key.key == SDLK_F11 && !ev.key.repeat) {
                PortSettings st = PortSettingsGet();
                st.fullscreen = !(SDL_GetWindowFlags(s_window) & SDL_WINDOW_FULLSCREEN);
                PortSettingsSet(st);
                PortSettingsSave();
            } else if (s_capture == 1 && !ev.key.repeat && ev.key.scancode != SDL_SCANCODE_F11) {
                // the bindings screen waits for a key: Escape cancels
                s_captured = ev.key.scancode == SDL_SCANCODE_ESCAPE ? 0 : (int)ev.key.scancode;
                s_capture = 2;
            }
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
    // $B3_RESIZE=<frame>:<w>x<h>[,..]: a test aid, the window's client size set at that frame (as a user's drag would)
    if (const char *rs = getenv("B3_RESIZE")) {
        uint32_t f = PortFrameNumber();
        for (const char *p = rs; p && *p;) {
            unsigned fr = 0;
            int w = 0, h = 0;
            if (sscanf(p, "%u:%dx%d", &fr, &w, &h) == 3 && fr == f && w > 0 && h > 0) {
                SDL_SetWindowSize(s_window, w, h);
                SDL_SyncWindow(s_window);
                fprintf(stderr, "deburn3: window resized to %dx%d (B3_RESIZE)\n", w, h);
            }
            p = strchr(p, ',');
            if (p)
                p++;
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
// are kept per pad as the game set them and re-sent from the pump, which applies the settings live: rumble (off: 0 is sent)
// and rumble_strength (percent; what goes over the motors' full speed is cut).
static const uint16_t kRumbleTestSpeed = 0x8000;   // half speed: each step of the setting up to 200 % feels different
static const uint64_t kRumbleTestMs = 300;
static uint16_t s_rumble[4][2];
static uint64_t s_rumbleSent[4];
static uint64_t s_rumbleTestEnd[4];   // PortPadRumbleTest runs until then, 0 = none
static int s_rumblePercent = -1;      // the strength that the last pump used, 0 = off

static uint16_t ScaleRumble(uint16_t speed, int percent)
{
    uint32_t v = (uint32_t)speed * (uint32_t)percent / 100;
    return (uint16_t)(v > 0xFFFF ? 0xFFFF : v);
}

void PortPadRumbleTest(uint32_t port)
{
    if (port >= 4 || !s_lock)
        return;
    SDL_LockMutex(s_lock);
    s_rumbleTestEnd[port] = SDL_GetTicks() + kRumbleTestMs;
    s_rumbleSent[port] = 0;
    SDL_UnlockMutex(s_lock);
}

void PortPadRumble(uint32_t port, uint16_t low, uint16_t high)
{
    if (port >= 4)
        return;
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
    const PortSettings &st = PortSettingsGet();
    int percent = st.rumble ? st.rumbleStrength : 0;
    if (percent != s_rumblePercent) {   // changed: the new speeds go out now
        s_rumblePercent = percent;
        SDL_LockMutex(s_lock);
        memset(s_rumbleSent, 0, sizeof s_rumbleSent);
        SDL_UnlockMutex(s_lock);
    }
    for (int i = 0; i < 4; i++) {
        if (!s_gamepads[i])
            continue;
        SDL_LockMutex(s_lock);
        uint16_t lo = s_rumble[i][0], hi = s_rumble[i][1];
        if (s_rumbleTestEnd[i]) {
            if (now < s_rumbleTestEnd[i]) {
                lo = hi = kRumbleTestSpeed;
            } else {                     // over: back to the game's speeds
                s_rumbleTestEnd[i] = 0;
                s_rumbleSent[i] = 0;
            }
        }
        lo = ScaleRumble(lo, percent);
        hi = ScaleRumble(hi, percent);
        bool due = s_rumbleSent[i] == 0 || ((lo || hi) && now - s_rumbleSent[i] >= 400);
        if (due)
            s_rumbleSent[i] = now ? now : 1;
        SDL_UnlockMutex(s_lock);
        if (due)
            SDL_RumbleGamepad(s_gamepads[i], lo, hi, (lo || hi) ? 600 : 0);
    }
}

// The fullscreen setting, live (PortSettingsSet)
void PortWindowApplyFullscreen(bool on)
{
    if (s_window && !!(SDL_GetWindowFlags(s_window) & SDL_WINDOW_FULLSCREEN) != on)
        SDL_SetWindowFullscreen(s_window, on);
}

void PortKeyCaptureBegin()
{
    s_capture = 1;
    s_captured = -1;
}

void PortKeyCaptureCancel()
{
    if (s_capture == 1)
        s_capture = 2;
}

int PortKeyCapturePoll()
{
    if (s_capture == 1 && s_numScript > 0) {   // scripted runs: `frame:key<scancode>` stands for the key press
        uint32_t f = PortFrameNumber();
        for (int i = 0; i < s_numScript; i++) {
            if (s_script[i].key && f >= s_script[i].frame && f < s_script[i].frame + s_script[i].frames) {
                s_captured = s_script[i].key == SDL_SCANCODE_ESCAPE ? 0 : s_script[i].key;
                s_capture = 2;
            }
        }
    }
    if (s_capture == 1)
        return -1;
    int c = s_captured;
    s_captured = -1;
    return c;
}

uint32_t PortPadsConnected()
{
    if (s_numScript < 0)
        ParseScript();
    uint32_t mask = 1;   // port 0: the keyboard (and the scripted input) is always there
    bool host = (s_numScript == 0 && !PortTestScriptActive()) ||
                (getenv("B3_HOSTINPUT") && atoi(getenv("B3_HOSTINPUT")));
#if defined(__EMSCRIPTEN__)
    if (host)
        mask |= s_webConn & 0xF;
#endif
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
        s_host_ok = (s_numScript == 0 && !PortTestScriptActive()) ||
                    (getenv("B3_HOSTINPUT") && atoi(getenv("B3_HOSTINPUT")));
    if (s_window && s_host_ok) {
        SDL_LockMutex(s_lock);
        *out = s_host[port];
        SDL_UnlockMutex(s_lock);
    }
#if defined(__EMSCRIPTEN__)
    if (s_host_ok) {
        const PortPadState &w = s_webPad[port];
        out->buttons |= w.buttons;
        for (int i = 0; i < 8; i++)
            if (w.analog[i] > out->analog[i])
                out->analog[i] = w.analog[i];
        if (w.thumbLX) out->thumbLX = w.thumbLX;
        if (w.thumbLY) out->thumbLY = w.thumbLY;
        if (w.thumbRX) out->thumbRX = w.thumbRX;
        if (w.thumbRY) out->thumbRY = w.thumbRY;
    }
#endif
    PortTestScriptPad(port, out);   // $B3_TESTSCRIPT's presses (port/platform/testscript.cpp)
    if (s_numScript > 0) {
        uint32_t f = PortFrameNumber();
        // `r<step>` presses: the world clock (g_worldTime, reset when a race starts) in steps, once it has gone back
        // (before the first race it counts from the boot); for runs whose frames do not line up (pc-port.md "High
        // refresh rate": the off / on comparison)
        static float s_lastWorld;
        static bool s_raceSeen;
        if (g_worldTime < s_lastWorld)
            s_raceSeen = true;
        s_lastWorld = g_worldTime;
        uint32_t step = s_raceSeen ? (uint32_t)(g_worldTime * 60.0f + 0.5f) : 0xFFFFFFFFu;
        for (int i = 0; i < s_numScript; i++) {
            const ScriptPress &s = s_script[i];
            uint32_t at = s.race ? step : f;
            if (s.race && at == 0xFFFFFFFFu)
                continue;
            if (s.port == port && at >= s.frame && at < s.frame + s.frames) {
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

#if defined(__EMSCRIPTEN__)
// The page's input for Xbox port `port` (0..3): `buttons` = the d-pad / Start / Back / thumb bits, `analog` = the eight
// analog buttons as bits (A B X Y Black White LT RT) in bits 0..7, plus the triggers' analog values 0..255 in bits 8..15
// (LT) and 16..23 (RT) when a gamepad reports them (a set bit still means fully pressed: the keyboard); the stick axes
// as -32767..32767 (up positive, as the Xbox's). `connected` = the bitmask of ports with a pad plugged in (bit 0 is
// always set: the keyboard).
extern "C" EMSCRIPTEN_KEEPALIVE void b3_web_pad(int port, int buttons, int analog, int lx, int ly, int rx, int ry,
                                                int connected)
{
    if (port < 0 || port > 3)
        return;
    PortPadState &p = s_webPad[port];
    p.buttons = (uint16_t)buttons;
    for (int i = 0; i < 8; i++)
        p.analog[i] = (analog >> i) & 1 ? 255 : 0;
    int lt = (analog >> 8) & 0xFF, rt = (analog >> 16) & 0xFF;
    if (lt > p.analog[AN_LT])
        p.analog[AN_LT] = (uint8_t)lt;
    if (rt > p.analog[AN_RT])
        p.analog[AN_RT] = (uint8_t)rt;
    p.thumbLX = (int16_t)lx;
    p.thumbLY = (int16_t)ly;
    p.thumbRX = (int16_t)rx;
    p.thumbRY = (int16_t)ry;
    s_webConn = (uint32_t)connected | 1;
}
#endif
