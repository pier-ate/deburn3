// PC port: the player's settings and deburn3.ini (port/include/port/settings.h; pc-port.md "PC settings").
//
// One table (kTable) describes every value setting: its ini section and key, its environment override and how it is
// parsed. Load order: the defaults, then the file (unless the run has none), then the environment. The file is only
// written by PortSettingsSave (the PC SETTINGS screen's Confirm, the F11 toggle), never in scripted runs without
// $B3_INI. Live application is per subsystem: PortSettingsSet calls the hooks of what changed.
#include <port/settings.h>
#include <port/gamefolder.h>

#include "../gfx/gfx.h"

#include <windows.h>

#include <ctype.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {

enum Kind { K_FLOAT, K_BOOL, K_INT, K_RES };   // K_RES: two ints, "native" or "<w>x<h>" in the file

struct Entry {
    const char *section, *key;
    const char *env;      // environment override, or NULL
    Kind kind;
    size_t offset;        // into PortSettings
    float lo, hi;         // clamp
    float envScale;       // the environment's unit -> the setting's (B3_AUDIO_VOLUME is a gain: x100)
};

#define OFS(f) offsetof(PortSettings, f)
const Entry kTable[] = {
    // (an older file's resolution_scale is ignored; $B3_RES_SCALE / $B3_RES_HEIGHT are read by port/gfx/gfx.cpp)
    {"video", "renderer", NULL, K_INT, OFS(renderer), 0, RENDERER_COUNT - 1, 1.0f},   // ($B3_GFX: port/gfx/gfx.cpp)
    {"video", "resolution", NULL, K_RES, OFS(resWidth), 0, 16384, 1.0f},
    {"video", "fullscreen", "B3_FULLSCREEN", K_BOOL, OFS(fullscreen), 0, 1, 1.0f},
    {"video", "widescreen", "B3_WIDESCREEN", K_INT, OFS(widescreen), 0, WIDE_COUNT - 1, 1.0f},
    {"video", "hud_layout", "B3_HUD43", K_INT, OFS(hudLayout), 0, HUD_LAYOUT_COUNT - 1, 1.0f},
    {"video", "vsync", "B3_VSYNC", K_BOOL, OFS(vsync), 0, 1, 1.0f},
    {"video", "frame_limit", "B3_FPS", K_FLOAT, OFS(fps), 0.0f, 1000.0f, 1.0f},
    {"video", "frame_rate", "B3_REFRESH", K_FLOAT, OFS(frameRate), -1.0f, 1000.0f, 1.0f},
    {"video", "crash_60hz", "B3_CRASH60", K_BOOL, OFS(crash60), 0, 1, 1.0f},
    {"gameplay", "units", "B3_UNITS", K_INT, OFS(units), 0, UNITS_COUNT - 1, 1.0f},
    {"gameplay", "classic_menu", "B3_CLASSIC_MENU", K_BOOL, OFS(classicMenu), 0, 1, 1.0f},
    {"video", "perf_overlay", "B3_PERF_OVERLAY", K_INT, OFS(perfOverlay), 0, PERF_COUNT - 1, 1.0f},
    {"graphics", "anti_aliasing", "B3_AA", K_INT, OFS(antiAlias), 0, AA_COUNT - 1, 1.0f},
    {"graphics", "anisotropic", "B3_ANISO", K_INT, OFS(anisotropy), 1, 16, 1.0f},
    {"graphics", "sharpening", "B3_SHARPEN", K_INT, OFS(sharpen), 0, 100, 1.0f},
    {"graphics", "bloom", "B3_BLOOM", K_INT, OFS(bloom), 0, 100, 1.0f},
    {"graphics", "motion_blur", "B3_MOTIONBLUR", K_INT, OFS(motionBlur), 0, 100, 1.0f},
    {"graphics", "vehicle_detail", "B3_VEHICLE_DETAIL", K_INT, OFS(vehicleDetail), 0, DETAIL_COUNT - 1, 1.0f},
    {"graphics", "scenery_detail", "B3_SCENERY_DETAIL", K_INT, OFS(sceneryDetail), 0, DETAIL_COUNT - 1, 1.0f},
    {"audio", "volume", "B3_AUDIO_VOLUME", K_INT, OFS(volume), 0, 400, 100.0f},
    // the dials under the master: percent in the file, gains (0..1) in the environment like B3_AUDIO_VOLUME
    {"audio", "game_volume", "B3_AUDIO_GAME", K_INT, OFS(gameVolume), 0, 100, 100.0f},
    {"audio", "music_volume", "B3_AUDIO_MUSIC", K_INT, OFS(musicVolume), 0, 100, 100.0f},
    {"audio", "announcer_volume", "B3_AUDIO_ANNOUNCER", K_INT, OFS(announcerVolume), 0, 100, 100.0f},
    {"input", "rumble", "B3_RUMBLE", K_BOOL, OFS(rumble), 0, 1, 1.0f},
    {"input", "skip_movies", "B3_MOVIESKIP", K_BOOL, OFS(skipMovies), 0, 1, 1.0f},
};
#undef OFS

// SDL scancodes are USB HID usage ids; the names the menu shows and the file stores (SDL is not loaded in headless
// runs, so the port keeps its own table).
const struct { int code; const char *name; } kKeyNames[] = {
    {40, "Enter"}, {41, "Escape"}, {42, "Backspace"}, {43, "Tab"}, {44, "Space"}, {45, "-"}, {46, "="}, {47, "["},
    {48, "]"}, {49, "\\"}, {51, ";"}, {52, "'"}, {53, "`"}, {54, ","}, {55, "."}, {56, "/"}, {57, "Caps Lock"},
    {70, "Print Screen"}, {71, "Scroll Lock"}, {72, "Pause"}, {73, "Insert"}, {74, "Home"}, {75, "Page Up"},
    {76, "Delete"}, {77, "End"}, {78, "Page Down"}, {79, "Right"}, {80, "Left"}, {81, "Down"}, {82, "Up"},
    {83, "Num Lock"}, {84, "Keypad /"}, {85, "Keypad *"}, {86, "Keypad -"}, {87, "Keypad +"}, {88, "Keypad Enter"},
    {98, "Keypad 0"}, {99, "Keypad ."}, {224, "Left Ctrl"}, {225, "Left Shift"}, {226, "Left Alt"},
    {227, "Left Windows"}, {228, "Right Ctrl"}, {229, "Right Shift"}, {230, "Right Alt"}, {231, "Right Windows"},
};

const char *const kActionIds[PK_COUNT] = {"up", "down", "left", "right", "start", "back", "a",
                                          "b", "x", "y", "white", "black", "lt", "rt"};
// arrows, Enter, Esc, Z X C V, Q W, Left Shift, Space (pc-port.md "Renderer agent")
const int kDefaultKeys[PK_COUNT] = {82, 81, 80, 79, 40, 41, 29, 27, 6, 25, 20, 26, 225, 44};

PortSettings s_cur;
PortSettings s_file;      // what the file holds (defaults + file): an environment override is only written once the
                          // menu changes that setting
bool s_loaded;
char s_path[MAX_PATH];
bool s_hasFile;

bool EnvTrue(const char *v) { return v && atoi(v) != 0; }

void SetFromString(PortSettings &s, const Entry &e, const char *v, float scale)
{
    char *p = (char *)&s + e.offset;
    if (e.kind == K_RES) {
        int w = 0, h = 0;
        if (_stricmp(v, "native") && (sscanf(v, "%dx%d", &w, &h) != 2 || w < 320 || h < 240 || w > 16384 || h > 16384))
            return;   // unreadable: keep the default
        ((int *)p)[0] = w;
        ((int *)p)[1] = h;
        return;
    }
    float f = (float)atof(v) * scale;
    if (e.kind != K_BOOL) {
        if (f < e.lo) f = e.lo;
        if (f > e.hi) f = e.hi;
    }
    switch (e.kind) {
    case K_FLOAT: *(float *)p = f; break;
    case K_BOOL: *(bool *)p = atoi(v) != 0; break;
    case K_INT: *(int *)p = (int)floorf(f + 0.5f); break;
    default: break;
    }
}

size_t SizeOf(Kind k) { return k == K_FLOAT ? sizeof(float) : k == K_BOOL ? sizeof(bool) : k == K_RES ? 2 * sizeof(int) : sizeof(int); }

void Trim(char *s)
{
    size_t n = strlen(s);
    while (n && isspace((unsigned char)s[n - 1]))
        s[--n] = 0;
    size_t i = 0;
    while (s[i] && isspace((unsigned char)s[i]))
        i++;
    if (i)
        memmove(s, s + i, n - i + 1);
}

int KeyFromName(const char *name)
{
    if (!*name || !_stricmp(name, "None"))
        return 0;
    for (const auto &k : kKeyNames)
        if (!_stricmp(k.name, name))
            return k.code;
    if (!name[1] && isalpha((unsigned char)name[0]))
        return 4 + (toupper((unsigned char)name[0]) - 'A');
    if (!name[1] && isdigit((unsigned char)name[0]))
        return name[0] == '0' ? 39 : 30 + (name[0] - '1');
    if ((name[0] == 'F' || name[0] == 'f') && isdigit((unsigned char)name[1])) {
        int n = atoi(name + 1);
        if (n >= 1 && n <= 12)
            return 58 + n - 1;
    }
    if (!_strnicmp(name, "Keypad ", 7) && isdigit((unsigned char)name[7]) && !name[8])
        return name[7] == '0' ? 98 : 89 + (name[7] - '1');
    if (!_strnicmp(name, "SC", 2) && isdigit((unsigned char)name[2]))
        return atoi(name + 2);
    return -1;
}

void Load(const char *path, PortSettings &s)
{
    FILE *f = fopen(path, "r");
    if (!f)
        return;
    char line[256], section[32] = "";
    while (fgets(line, sizeof line, f)) {
        Trim(line);
        if (!line[0] || line[0] == ';' || line[0] == '#')
            continue;
        if (line[0] == '[') {
            char *end = strchr(line, ']');
            if (end) {
                *end = 0;
                strncpy(section, line + 1, sizeof section - 1);
                section[sizeof section - 1] = 0;
            }
            continue;
        }
        char *eq = strchr(line, '=');
        if (!eq)
            continue;
        *eq = 0;
        char *key = line, *val = eq + 1;
        Trim(key);
        Trim(val);
        if (!_stricmp(section, "keys")) {
            for (int a = 0; a < PK_COUNT; a++) {
                if (!_stricmp(key, kActionIds[a])) {
                    int code = KeyFromName(val);
                    if (code >= 0)
                        s.keys[a] = code;
                    else
                        fprintf(stderr, "deburn3: %s: unknown key '%s' for %s\n", path, val, key);
                }
            }
            continue;
        }
        for (const Entry &e : kTable)
            if (!_stricmp(section, e.section) && !_stricmp(key, e.key))
                SetFromString(s, e, val, 1.0f);
    }
    fclose(f);
}

void EnsureLoaded()
{
    if (s_loaded)
        return;
    s_loaded = true;
    PortSettingsDefaults(&s_cur);
    // the file: $B3_INI (empty = none), else deburn3.ini in the working directory unless the run is scripted
    const char *ini = getenv("B3_INI");
    if (ini) {
        s_hasFile = *ini != 0;
        if (s_hasFile)
            strncpy(s_path, ini, sizeof s_path - 1);
    } else if (!PortRunScripted()) {
        s_hasFile = true;
        // deburn3.ini in the game folder (the exe's), else the working directory's, else the game folder's (new)
        strncpy(s_path, PortSettingsPath("deburn3.ini"), sizeof s_path - 1);
    }
    bool migrated = false;
    if (s_hasFile) {
        // the port was called b3port until 2026-11-25: an old b3port.ini is read once, and the next save writes
        // deburn3.ini
        const char *oldIni = ini ? "" : PortFindExisting("b3port.ini");
        if (!ini && GetFileAttributesA(s_path) == INVALID_FILE_ATTRIBUTES && *oldIni) {
            fprintf(stderr, "deburn3: settings: reading the old %s (saved as %s from now on)\n", oldIni, s_path);
            Load(oldIni, s_cur);
            migrated = true;
        } else {
            Load(s_path, s_cur);
        }
    }
    s_file = s_cur;
    // the environment wins
    for (const Entry &e : kTable)
        if (const char *v = e.env ? getenv(e.env) : NULL)
            SetFromString(s_cur, e, v, e.envScale);
    // $B3_RES_HEIGHT (pixels) is resolved by the graphics backend, which knows the game's height (gfx.cpp)
    if (s_hasFile && !migrated)
        fprintf(stderr, "deburn3: settings: %s%s\n", s_path,
                GetFileAttributesA(s_path) == INVALID_FILE_ATTRIBUTES ? " (not there yet: defaults)" : "");
}

} // namespace

int PortResolutionChoices(int (*out)[2], int max)
{
    static const int kSizes[][2] = {
        {1024, 768}, {1280, 720}, {1280, 960}, {1366, 768}, {1600, 900}, {1600, 1200},
        {1920, 1080}, {2560, 1440}, {3840, 2160},
    };
    int dw = 0, dh = 0, n = 0;
    bool known = PortDesktopSize(&dw, &dh);
    if (n < max) {
        out[n][0] = out[n][1] = 0;   // Native
        n++;
    }
    for (const auto &s : kSizes)
        if (n < max && (!known || (s[0] <= dw && s[1] <= dh))) {
            out[n][0] = s[0];
            out[n][1] = s[1];
            n++;
        }
    return n;
}

bool PortRunScripted() { return getenv("B3_INPUT") || getenv("B3_SCREENSHOT") || getenv("B3_FRAMES"); }

int PortDefaultKey(int action) { return action >= 0 && action < PK_COUNT ? kDefaultKeys[action] : 0; }

const char *PortKeyActionId(int action) { return action >= 0 && action < PK_COUNT ? kActionIds[action] : "?"; }

const char *PortKeyName(int code)
{
    static char buf[8][16];
    static int slot;
    if (code <= 0)
        return "None";
    for (const auto &k : kKeyNames)
        if (k.code == code)
            return k.name;
    char *b = buf[slot++ & 7];
    if (code >= 4 && code <= 29)
        snprintf(b, 16, "%c", 'A' + code - 4);
    else if (code >= 30 && code <= 39)
        snprintf(b, 16, "%c", code == 39 ? '0' : '1' + code - 30);
    else if (code >= 58 && code <= 69)
        snprintf(b, 16, "F%d", code - 57);
    else if (code >= 89 && code <= 97)
        snprintf(b, 16, "Keypad %d", code - 88);
    else
        snprintf(b, 16, "SC%d", code);
    return b;
}

void PortSettingsDefaults(PortSettings *s)
{
    memset(s, 0, sizeof *s);
    // 2x when played, 1x in scripted runs (their screenshots and the tools that read them stay 640x480)
    // Native (0 x 0): the window's size, the desktop's in fullscreen. Scripted runs without a file keep the game's
    // 640x480 through port/gfx/gfx.cpp's fixed factor 1 instead
    s->resWidth = s->resHeight = 0;
    s->renderer = RENDERER_AUTO;
    s->fullscreen = false;
    s->widescreen = WIDE_OFF;
    s->hudLayout = HUD_CENTRED;
    s->vsync = true;
    s->fps = 59.94f;
    s->frameRate = 0.0f;          // the original: one frame per simulation frame
    s->crash60 = false;           // the game's 30 Hz moments stay 30 Hz
    s->units = UNITS_ORIGINAL;    // mph / feet in English, as the NTSC game
    s->classicMenu = false;       // the merged MULTIPLAYER row (LOCAL / ONLINE)
    // graphics: the original look, except anisotropic filtering (pc-port.md "Graphics settings": only sharper
    // ground textures at grazing angles, no measurable cost)
    s->antiAlias = AA_OFF;
    s->anisotropy = 16;
    s->sharpen = 0;
    s->bloom = 100;
    s->motionBlur = 100;
    s->vehicleDetail = DETAIL_ORIGINAL;
    s->sceneryDetail = DETAIL_ORIGINAL;
    s->perfOverlay = PERF_OFF;
    s->volume = 100;
    s->gameVolume = s->musicVolume = s->announcerVolume = 100;
    s->rumble = true;
    s->skipMovies = true;
    for (int a = 0; a < PK_COUNT; a++)
        s->keys[a] = kDefaultKeys[a];
}

const PortSettings &PortSettingsGet()
{
    EnsureLoaded();
    return s_cur;
}

const char *PortSettingsPath()
{
    EnsureLoaded();
    return s_hasFile ? s_path : NULL;
}

void PortSettingsSet(const PortSettings &n)
{
    EnsureLoaded();
    PortSettings old = s_cur;
    s_cur = n;
    // the file keeps what was changed (an environment override that was not touched stays out of it)
    for (const Entry &e : kTable) {
        size_t size = SizeOf(e.kind);
        if (memcmp((const char *)&old + e.offset, (const char *)&n + e.offset, size))
            memcpy((char *)&s_file + e.offset, (const char *)&n + e.offset, size);
    }
    memcpy(s_file.keys, n.keys, sizeof n.keys);
    if (old.fullscreen != n.fullscreen)
        PortWindowApplyFullscreen(n.fullscreen);
    if (old.vsync != n.vsync)
        gfx::SetVsync(n.vsync);
    bool resChanged = old.resWidth != n.resWidth || old.resHeight != n.resHeight;
    if (resChanged && n.resWidth > 0 && !n.fullscreen)
        PortWindowApplySize(n.resWidth, n.resHeight);   // windowed: the window takes that client size
    if (resChanged || old.widescreen != n.widescreen)
        gfx::SetDisplay(n.resWidth, n.resHeight, n.widescreen, resChanged);
    if (old.antiAlias != n.antiAlias)
        gfx::SetAntiAlias(n.antiAlias);   // supersampling re-sizes the render targets
    // anisotropy (port/xd3d/draw.cpp), sharpening and the overlay (gfx::Present), bloom / motion blur
    // (port/render/postfx.cpp) and the detail distances (port/render/wideviews.cpp, postfx.cpp) are read every frame
    if (old.volume != n.volume)
        PortAudioSetMasterVolume((float)n.volume / 100.0f);
    if (old.gameVolume != n.gameVolume)
        PortAudioSetCategoryVolume(0, (float)n.gameVolume / 100.0f);       // paudio::CAT_GAME
    if (old.musicVolume != n.musicVolume)
        PortAudioSetCategoryVolume(1, (float)n.musicVolume / 100.0f);      // paudio::CAT_MUSIC
    if (old.announcerVolume != n.announcerVolume)
        PortAudioSetCategoryVolume(2, (float)n.announcerVolume / 100.0f);  // paudio::CAT_SPEECH
    // the frame limiter (port/xd3d/device.cpp PaceFrame), rumble and the key map (port/platform/window.cpp) read the
    // settings every frame
}

bool PortSettingsSave()
{
    EnsureLoaded();
    if (!s_hasFile)
        return false;
    char tmp[MAX_PATH + 8];
    snprintf(tmp, sizeof tmp, "%s.tmp", s_path);
    FILE *f = fopen(tmp, "w");
    if (!f) {
        fprintf(stderr, "deburn3: settings: cannot write %s\n", tmp);
        return false;
    }
    fprintf(f, "; Burnout 3 PC port settings (Driver Details > Settings > PC Settings writes this file).\n"
               "; B3_* environment variables override these values (docs/research/pc-port.md \"PC settings\").\n");
    const char *section = "";
    for (const Entry &e : kTable) {
        if (strcmp(section, e.section)) {
            section = e.section;
            fprintf(f, "\n[%s]\n", section);
        }
        const char *p = (const char *)&s_file + e.offset;
        switch (e.kind) {
        case K_FLOAT: fprintf(f, "%s=%g\n", e.key, *(const float *)p); break;
        case K_BOOL: fprintf(f, "%s=%d\n", e.key, *(const bool *)p ? 1 : 0); break;
        case K_INT: fprintf(f, "%s=%d\n", e.key, *(const int *)p); break;
        case K_RES:
            if (((const int *)p)[0] > 0)
                fprintf(f, "%s=%dx%d\n", e.key, ((const int *)p)[0], ((const int *)p)[1]);
            else
                fprintf(f, "%s=native\n", e.key);
            break;
        }
    }
    fprintf(f, "\n[keys]\n");
    for (int a = 0; a < PK_COUNT; a++)
        fprintf(f, "%s=%s\n", kActionIds[a], PortKeyName(s_file.keys[a]));
    // on1: sections this table does not own ([online]: port/online/netcfg.cpp reads them itself) are copied from
    // the old file as they are, so saving the PC SETTINGS does not drop them
    if (FILE *old = fopen(s_path, "r")) {
        char line[512];
        bool copy = false;
        while (fgets(line, sizeof line, old)) {
            char name[64];
            if (sscanf(line, " [%63[^]]]", name) == 1) {
                copy = strcmp(name, "keys") != 0;
                for (const Entry &e : kTable)
                    if (!strcmp(name, e.section))
                        copy = false;
                if (copy)
                    fprintf(f, "\n");
            }
            if (copy)
                fputs(line, f);
        }
        fclose(old);
    }
    bool ok = !ferror(f);
    fclose(f);
    if (ok)
        ok = MoveFileExA(tmp, s_path, MOVEFILE_REPLACE_EXISTING) != 0;
    fprintf(stderr, "deburn3: settings: %s %s\n", ok ? "saved" : "could not save", s_path);
    return ok;
}
