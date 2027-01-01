// PC port: the player's settings (port/platform/settings.cpp; docs/research/pc-port.md "PC settings").
//
// One table of settings, read from deburn3.ini in the working directory (the run folder, beside disc/ and hdd/;
// $B3_INI=<path> names another file, $B3_INI= (empty) turns the file off). The B3_* environment variables still
// override what the file says (B3_RES_SCALE / B3_RES_HEIGHT, B3_FULLSCREEN, B3_WIDESCREEN, B3_VSYNC, B3_FPS,
// B3_AUDIO_VOLUME, B3_AUDIO_GAME, B3_AUDIO_MUSIC, B3_AUDIO_ANNOUNCER, B3_RUMBLE, B3_HUD43; the graphics: B3_AA, B3_ANISO, B3_SHARPEN, B3_BLOOM, B3_MOTIONBLUR,
// B3_VEHICLE_DETAIL, B3_SCENERY_DETAIL, B3_PERF_OVERLAY; B3_REFRESH, B3_CRASH60, B3_UNITS, B3_CLASSIC_MENU). Scripted runs ($B3_INPUT, $B3_SCREENSHOT or $B3_FRAMES set) never read or write the
// file unless $B3_INI names one, so unattended tests behave exactly as before the file existed.
//
// The game's own PC SETTINGS screen (port/frontend/pcsettings.cpp) changes them through PortSettingsSet, which applies
// each change live (window mode, swapchain, render targets, mixer gain, rumble, key map) and PortSettingsSave writes
// the file. Nothing here knows about the game.
#pragma once

#include <stdint.h>

// The keyboard's pad-0 actions (the Xbox pad's buttons; port/platform/window.cpp).
enum PortKeyAction {
    PK_UP, PK_DOWN, PK_LEFT, PK_RIGHT, PK_START, PK_BACK,
    PK_A, PK_B, PK_X, PK_Y, PK_WHITE, PK_BLACK, PK_LT, PK_RT,
    PK_COUNT
};

// The 2D's shape with widescreen on (pc-port.md "HUD and menus at 4:3 in widescreen"): the game draws its HUD and
// menus for a 4:3 640x480 screen, which the anamorphic 16:9 picture stretches 33 % wide.
enum PortHudLayout {
    HUD_STRETCHED = 0,   // the console's look: stretched across the 16:9 picture
    HUD_CENTRED = 1,     // squeezed to an unstretched 4:3 area in the middle (full-screen passes keep the width)
    HUD_EDGES = 2,       // the race HUD's corner elements at the 16:9 edges, the rest as HUD_CENTRED
    HUD_LAYOUT_COUNT
};

// The picture's shape (pc-port.md "Ultrawide: Widescreen Fill"). On is the Xbox's anamorphic 16:9 (the dashboard flag
// the game reads); Fill is the same flag with the output's real aspect (at least 16:9, at most 4:1): the views are
// widened from the 16:9 ones (Hor+, port/render/wideviews.cpp) and the 2D squeeze follows the aspect.
enum PortWidescreen {
    WIDE_OFF = 0,        // 4:3
    WIDE_ON = 1,         // 16:9, exactly as the console
    WIDE_FILL = 2,       // the display's aspect (16:9 displays: the same as On)
    WIDE_COUNT
};

// Anti-aliasing (pc-port.md "Graphics settings"): a post filter on the final picture and / or supersampling (every
// render target at k x k the size, box-filtered down at Present).
enum PortAntiAlias {
    AA_OFF = 0,
    AA_FXAA = 1,         // FXAA on the final picture
    AA_SSAA4 = 2,        // 2 x 2 supersampling
    AA_SSAA9 = 3,        // 3 x 3 supersampling (limited by the device's image size)
    AA_COUNT
};

// Level-of-detail distance multipliers (pc-port.md "Graphics settings": vehicle = the car and traffic LOD switch
// distances, scenery = the instanced scenery's near-model distance).
enum PortDetail {
    DETAIL_ORIGINAL = 0, // the console's distances
    DETAIL_HIGH = 1,     // 2x
    DETAIL_ULTRA = 2,    // vehicles 4x; scenery: the detailed model all the way to the type's draw distance
    DETAIL_COUNT
};

// The units of the speedometer and the distances (pc-port.md "Metric units").
enum PortUnits {
    UNITS_ORIGINAL = 0,  // the game's: mph and feet / miles in English (languages 0 and 1), metric otherwise
    UNITS_METRIC = 1,    // km/h and metres / kilometres in every language
    UNITS_COUNT
};

// The performance overlay (pc-port.md "Performance overlay levels"). An older file's perf_overlay=1 is FPS.
enum PortPerfOverlay {
    PERF_OFF = 0,
    PERF_FPS = 1,        // frames per second
    PERF_FULL = 2,       // frames per second, the mean frame time and WORK (the frame less the limiter's wait)
    PERF_COUNT
};

// The renderer (pc-port.md "Direct3D 11"), read at start-up only: gfx::Init. `--renderer` and $B3_GFX go before it.
enum PortRenderer {
    RENDERER_AUTO = 0,   // Vulkan, or Direct3D 11 when it does not start
    RENDERER_VULKAN = 1,
    RENDERER_D3D11 = 2,
    RENDERER_COUNT
};

struct PortSettings {
    int renderer;        // a PortRenderer: the one that the next start uses
    int resWidth;        // output resolution (the window's client size / what fullscreen renders at); 0 x 0 = Native
    int resHeight;       // (follows the window, the desktop in fullscreen). $B3_RES_SCALE / $B3_RES_HEIGHT override
                         // it with a fixed factor of the game's 640x480 (port/gfx/gfx.cpp)
    bool fullscreen;     // borderless fullscreen (F11 toggles it too)
    int widescreen;      // a PortWidescreen: 0 4:3, 1 the Xbox's anamorphic 16:9 (the dashboard flag), 2 Fill
    int hudLayout;       // the 2D (HUD, menus, fonts) with widescreen on: a PortHudLayout (port/xd3d/draw.cpp)
    bool vsync;          // FIFO present (off: immediate / mailbox)
    float fps;           // frame limiter in Hz (59.94 = the Xbox's NTSC rate; 0 = off: VSync or nothing paces)
    float frameRate;     // presentation rate of races (port/render/interp.cpp): 0 = the original (one frame per
                         // simulation frame), -1 = the display's refresh rate, else Hz; above 61 Hz the extra frames
                         // are interpolated between the simulation's 59.94 Hz states
    bool crash60;        // the game's 30 Hz mode (crash / takedown / replay cameras, results, split screen) at 60 Hz
    int units;           // a PortUnits: the speed and distance units the game shows
    int antiAlias;       // a PortAntiAlias (port/gfx: FXAA pass / supersampling factor)
    int anisotropy;      // max anisotropic filtering on the world's mipmapped textures: 1 (off), 2, 4, 8, 16
    int sharpen;         // contrast-adaptive sharpening of the final picture, percent (0 = off)
    int bloom;           // the bloom's strength, percent of the game's (100 = the original)
    int motionBlur;      // the speed blur and the boost zoom blur, percent of the game's (100 = the original)
    int vehicleDetail;   // a PortDetail: the car / traffic LOD switch distances (composes with Fill's scaling)
    int sceneryDetail;   // a PortDetail: the instanced scenery's (trees, roadside objects) detailed-model distance
    int perfOverlay;     // a PortPerfOverlay: the frame rate (and frame time) in the picture's top-right corner
    int volume;         // master volume in percent (0-100; the environment's gain may go above)
    // the volume dials under the master (port/audio/mixer.cpp categories; pc-port.md "Separate volumes"), percent,
    // on top of the game's own EFFECTS / MUSIC sliders
    int gameVolume;      // engines, crashes, tyres, effects, ambience, menu cues
    int musicVolume;     // EA Trax, the title and crash music, movie soundtracks
    int announcerVolume; // the Crash FM DJ and the station idents
    bool rumble;         // drive the host gamepads' motors
    bool skipMovies;     // A / B / Start ends a non-looping movie (port/platform/xmv.cpp); ini only, no menu row
    bool classicMenu;    // the original main menu (MULTIPLAYER and XBOX LIVE rows); off: one MULTIPLAYER row with a
                         // LOCAL / ONLINE choice (port/frontend/mpmenu.cpp)
    int keys[PK_COUNT];  // SDL scancodes (USB HID usage ids), 0 = none
};

// The current settings (loaded on first use).
const PortSettings &PortSettingsGet();
// Replaces the settings and applies what changed, live where the subsystem allows it (see pc-port.md).
void PortSettingsSet(const PortSettings &s);
// Writes the file (no-op when the run has none). True if written.
bool PortSettingsSave();
// The ini file in use, or NULL (scripted runs, $B3_INI=).
const char *PortSettingsPath();
// The settings the port starts with when there is no file and no environment (the defaults).
void PortSettingsDefaults(PortSettings *s);
// A run with scripted input, screenshots or a frame limit ($B3_INPUT / $B3_SCREENSHOT / $B3_FRAMES).
bool PortRunScripted();
// The desktop's size in pixels (false when there is no window system: headless).
bool PortDesktopSize(int *w, int *h);             // port/platform/window.cpp
// The default keyboard map (arrows, Enter, Esc, Z X C V, Q W, Left Shift, Space).
int PortDefaultKey(int action);
// A key's display name (ASCII: "A", "Left Shift", "Keypad 7", ...); "None" for 0.
const char *PortKeyName(int scancode);
// The action's name in the ini file ("up", "a", "lt", ...).
const char *PortKeyActionId(int action);

// The resolutions the menu offers (Native first, as 0 x 0), without those larger than the desktop when it is known.
int PortResolutionChoices(int (*out)[2], int max);

// Live hooks, called by PortSettingsSet (each owner implements its own):
void PortWindowApplyFullscreen(bool on);          // port/platform/window.cpp
void PortWindowApplySize(int w, int h);           // port/platform/window.cpp: a windowed client size (clamped)
void PortAudioSetMasterVolume(float gain);        // port/audio/mixer.cpp
void PortAudioSetCategoryVolume(int category, float gain);   // port/audio/mixer.cpp (a paudio::Category)
