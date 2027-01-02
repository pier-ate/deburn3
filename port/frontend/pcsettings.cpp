// PC port: the PC SETTINGS screen, built from the game's own front-end widgets (port/include/port/pcsettings.h;
// docs/research/pc-port.md "PC settings").
//
// It is drawn like the game's option screens (GAMEPLAY CB3MyBurnoutSettingsGameplayPage, AUDIO CB3MyBurnoutSettingsAudioPage): a CB3VOptionsSelectComponent
// list (g_widgetMgr.m_vOptionsSelect, up to 9 rows: label, value box and value text or a volume bar), the main menu's
// heading with the page's caption, the fader and the prompt bar (Cancel / Change / Confirm). All pages share one screen
// object: the top page (DISPLAY, GRAPHICS, AUDIO, CONTROLS), a page of settings per category, and two keyboard pages
// (the keys of the d-pad / Start / Back, and of the buttons and triggers; CONTROLS' KEYBOARD row opens the first,
// whose BUTTONS AND TRIGGERS row opens the second).
// A page change leaves the screen with a result code of its own (0x70 + page), which the flow state it runs in (the main
// menu's: mpmenu.cpp, or in a race the options' port/src/frontend/flow/options.cpp) hands back to PcSettingsResult once the fade is over, so each page opens
// through the game's own screen life cycle (fade in, widgets released by CFrontEndShared::Reset).
//
// Values change with left / right and apply at once (port/platform/settings.cpp PortSettingsSet). On a category page
// A confirms (writes deburn3.ini) and B cancels (restores the settings the page was entered with, keys included for
// CONTROLS); both go back to the top page, whose B leaves the screen. On a key row A waits for a key (Escape or the
// gamepad's B cancels); a key another action has is swapped onto that action.
//
// The race's pause menu opens the same pages (port/frontend/pausemenu.cpp, PcSettingsEnter(true); pc-port.md "PC
// SETTINGS in the pause menu"): drawn as the pause menu's own AUDIO page (heading style 5, the translucent fader over
// the race, the in-race prompts), read from the pad of the player who paused, Start resumes the race (code 6), and a
// widescreen change re-shapes the race's views in place instead of SetView(0).
#include "frontend/fescreen.h"
#include "frontend/flow.h"
#include "frontend/widgetmgr.h"
#include "frontend/menudesc.h"
#include "frontend/felist.h"
#include "frontend/feheap.h"
#include "frontend/screenmgr.h"
#include "frontend/voptionsselect.h"
#include "frontend/backgroundstart.h"
#include "net/netsession.h"
#include "game/savegame.h"
#include "core/textbank.h"
#include "audio/sfxplayer.h"
#include "render/graphicsmgr.h"

#include "../gfx/gfx.h"

#include <port/gamefolder.h>
#include <port/interp.h>
#include <port/pcsettings.h>
#include <port/settings.h>
#include <port/window.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

extern const float krValueColumnX[9]; // 0x00572104 the value column x per item type
void PortWideViewsFrame();              // port/render/wideviews.cpp

namespace {

typedef unsigned short UChar;

enum { MENU_LEFT = 0, MENU_RIGHT = 1, MENU_UP = 2, MENU_DOWN = 3, MENU_SELECT = 4, MENU_BACK = 6 };
// The top page lists the categories; each opens a page of settings (the widget holds at most 9 rows). CONTROLS'
// KEYBOARD row opens the first keyboard page, which leads on to the second.
enum Page { PAGE_TOP, PAGE_DISPLAY, PAGE_GRAPHICS, PAGE_AUDIO, PAGE_CONTROLS, PAGE_GAMEPLAY, PAGE_KEYS1, PAGE_KEYS2,
            PAGE_COUNT };
// What a row shows and changes
enum RowId {
    ID_OPEN,                            // the top page's rows: open the page in RowDef::action
    ID_RES, ID_DISPLAY, ID_WIDE, ID_HUD, ID_VSYNC, ID_FPS, ID_OVERLAY, ID_RATE, ID_CRASH60, ID_UNITS, ID_RENDERER,
    ID_AA, ID_ANISO, ID_SHARPEN, ID_BLOOM, ID_MOTION, ID_VEHICLE, ID_SCENERY,
    ID_VOLUME, ID_VOL_GAME, ID_VOL_MUSIC, ID_VOL_ANNOUNCER,
    ID_RUMBLE, ID_KEYBOARD,
    ID_KEY,                             // a keyboard page's rows (RowDef::action: a PortKeyAction, kKeyReset, kKeyMore)
};
// CB3VOptionsSelectComponent item types (CItem4C8::type = COption::kind): 0 an action, 1 a fixed text (no arrows),
// 3 a text from a table (arrows), 7 a volume bar of 20 steps
enum { T_ACTION = 0, T_TEXT = 1, T_CHOICE = 3, T_BAR = 7 };
// result codes: 1 leaves the screen; kCodePage + page opens that page (a page change through the fade)
enum { CODE_DONE = kPcSettingsDone, kCodePage = 0x70 };
const int kKeyReset = -2;               // the RESET row of the first keyboard page
const int kKeyMore = -3;                // the first keyboard page's row to the second

struct RowDef {
    const char *label;
    unsigned char type;
    unsigned char id;                   // a RowId
    int action;                         // ID_OPEN: the page; ID_KEY: PortKeyAction, kKeyReset, kKeyMore
};

const RowDef kTop[] = {
    {"DISPLAY", T_ACTION, ID_OPEN, PAGE_DISPLAY},
    {"GRAPHICS", T_ACTION, ID_OPEN, PAGE_GRAPHICS},
    {"AUDIO", T_ACTION, ID_OPEN, PAGE_AUDIO},
    {"CONTROLS", T_ACTION, ID_OPEN, PAGE_CONTROLS},
    {"GAMEPLAY", T_ACTION, ID_OPEN, PAGE_GAMEPLAY},
};
const RowDef kDisplay[] = {
    {"RESOLUTION", T_CHOICE, ID_RES, 0},
    {"DISPLAY MODE", T_CHOICE, ID_DISPLAY, 0},
    {"WIDESCREEN", T_CHOICE, ID_WIDE, 0},
    {"HUD / MENUS", T_CHOICE, ID_HUD, 0},
    {"VSYNC", T_CHOICE, ID_VSYNC, 0},
    {"FRAME LIMITER", T_CHOICE, ID_FPS, 0},
    {"FRAME RATE", T_CHOICE, ID_RATE, 0},
    {"CRASH CAMERAS", T_CHOICE, ID_CRASH60, 0},
#if !defined(__EMSCRIPTEN__) && !defined(PORT_LINUX)   // there is only one renderer
    {"RENDERER", T_CHOICE, ID_RENDERER, 0},
#endif
};
const RowDef kGameplay[] = {
    {"UNITS", T_CHOICE, ID_UNITS, 0},
};
const RowDef kGraphics[] = {
    {"ANTI-ALIASING", T_CHOICE, ID_AA, 0},
    {"ANISOTROPIC FILTERING", T_CHOICE, ID_ANISO, 0},
    {"SHARPENING", T_BAR, ID_SHARPEN, 0},
    {"BLOOM", T_BAR, ID_BLOOM, 0},
    {"MOTION BLUR", T_BAR, ID_MOTION, 0},
    {"VEHICLE DETAIL", T_CHOICE, ID_VEHICLE, 0},
    {"SCENERY DETAIL", T_CHOICE, ID_SCENERY, 0},
    {"PERFORMANCE OVERLAY", T_CHOICE, ID_OVERLAY, 0},   // (DISPLAY has its 9 rows)
};
const RowDef kAudio[] = {
    {"MASTER VOLUME", T_BAR, ID_VOLUME, 0},
    // the dials under the master (pc-port.md "Separate volumes"), on top of the game's own EFFECTS / MUSIC sliders
    {"GAME AUDIO VOLUME", T_BAR, ID_VOL_GAME, 0},
    {"MUSIC VOLUME", T_BAR, ID_VOL_MUSIC, 0},
    {"ANNOUNCER VOLUME", T_BAR, ID_VOL_ANNOUNCER, 0},
};
const RowDef kControls[] = {
    {"GAMEPAD RUMBLE", T_CHOICE, ID_RUMBLE, 0},
    {"KEYBOARD", T_ACTION, ID_KEYBOARD, 0},
};
const RowDef kKeys1[] = {
    {"D-PAD UP", T_TEXT, ID_KEY, PK_UP},
    {"D-PAD DOWN", T_TEXT, ID_KEY, PK_DOWN},
    {"D-PAD LEFT / STEER", T_TEXT, ID_KEY, PK_LEFT},
    {"D-PAD RIGHT / STEER", T_TEXT, ID_KEY, PK_RIGHT},
    {"START", T_TEXT, ID_KEY, PK_START},
    {"BACK", T_TEXT, ID_KEY, PK_BACK},
    {"BUTTONS AND TRIGGERS", T_ACTION, ID_KEY, kKeyMore},
    {"RESET ALL KEYS", T_ACTION, ID_KEY, kKeyReset},
};
const RowDef kKeys2[] = {
    {"A BUTTON", T_TEXT, ID_KEY, PK_A},
    {"B BUTTON", T_TEXT, ID_KEY, PK_B},
    {"X BUTTON", T_TEXT, ID_KEY, PK_X},
    {"Y BUTTON", T_TEXT, ID_KEY, PK_Y},
    {"WHITE BUTTON", T_TEXT, ID_KEY, PK_WHITE},
    {"BLACK BUTTON", T_TEXT, ID_KEY, PK_BLACK},
    {"LEFT TRIGGER", T_TEXT, ID_KEY, PK_LT},
    {"RIGHT TRIGGER", T_TEXT, ID_KEY, PK_RT},
};
#define ROWS(a) a, (int)(sizeof a / sizeof a[0])
const struct { const RowDef *rows; int count; const char *caption; } kPages[PAGE_COUNT] = {
    {ROWS(kTop), "PC SETTINGS"},
    {ROWS(kDisplay), "DISPLAY"},
    {ROWS(kGraphics), "GRAPHICS"},
    {ROWS(kAudio), "AUDIO"},
    {ROWS(kControls), "CONTROLS"},
    {ROWS(kGameplay), "GAMEPLAY"},
    {ROWS(kKeys1), "KEYBOARD"},
    {ROWS(kKeys2), "KEYBOARD"},
};
#undef ROWS

const float kFpsChoices[] = {59.94f, 60.0f, 0.0f};
const int kAnisoChoices[] = {1, 2, 4, 8, 16};
const int kRumbleStep = 25, kRumbleMax = 200;   // percent of the game's motor speeds
// FRAME RATE (port/render/interp.cpp): the original, the display's refresh rate, or a fixed rate
const float kRateChoices[] = {0.0f, -1.0f, 120.0f, 144.0f, 165.0f, 240.0f};

// A settings page (not the top page, not a keyboard page): A confirms it, B cancels it
bool IsSettingsPage(int page) { return page >= PAGE_DISPLAY && page <= PAGE_GAMEPLAY; }

// UTF-16 copies of the ASCII texts (the game's text is UTF-16, `unsigned short`)
void Widen(UChar *dst, size_t n, const char *src)
{
    size_t i = 0;
    for (; src[i] && i + 1 < n; i++)
        dst[i] = (unsigned char)src[i];
    dst[i] = 0;
}

class CPcSettingsScreen : public CScreen
{
public:
    void Update();                       // the per-frame input (the front end's screen tick)
    void Release() {}                     // release: the widgets are released by CFrontEndShared::Reset

    void Open(int page, int cursor);
    void ShowRow(int i);
    void ShowId(int id);                // the row of that RowId on this page, if it has one
    void ChangeValue(int row, int dir);
    void Leave(int code, bool accept);
    void OpenPage(int page, bool accept);   // leaves with the code that opens `page` (remembering this page's row)

    CFeListPos m_list;                  // the cursor and row count (also the CFeListPos the widget takes)
    COption m_before;                 // always zero: the widget's first tick reads the row in front of the table
                                        // (0xF0372 with selection -1) and recolours row 9 from its disabled
    COption m_body[9];
    const UChar *m_table[9][1];         // T_CHOICE: the one text of each row's table (value 0)
    UChar m_value[9][64];
    UChar m_cut[9][64];                 // COption::shortened: the widget's buffer for a text cut with an ellipsis
    UChar m_label[9][40];
    UChar m_caption[24];
    int m_page;
    void AskRestart();                  // the message box after a changed renderer was confirmed
    bool m_asking;                      // .. which is open
    int m_capture;                      // the row waiting for a key, -1 = none
    bool m_fullscreenShown;             // the DISPLAY MODE value on screen (F11 can change it meanwhile)
    uint32_t m_outShownW, m_outShownH;  // the output size the RESOLUTION row last showed
};

CPcSettingsScreen s_screen;
PortSettings s_entry;                   // what a category page's Cancel restores (taken when it is opened from the top)
bool s_active;                          // between PcSettingsEnter and leaving the screen with CODE_DONE
bool s_inRace;                          // entered from the pause menu (pc-port.md "PC SETTINGS in the pause menu")
int s_cursor[PAGE_COUNT];               // each page's row to come back to

// The view slots' shapes (ratio +0x74, view-window scale +0x70 of g_graphicsManager + 0x90 + n * 0xA0) that SetView
// 0x2F380 / SetSplitViews 0x2F480 write: full screen, split top / bottom, split side by side; 4:3 and 16:9
struct ViewShape { float ratio, scale; };
const ViewShape kShape43[] = {{4.0f / 3.0f, 1.0f}, {2.6666667f, 1.35f}, {0.6666667f, 0.55f}};
const ViewShape kShape169[] = {{16.0f / 9.0f, 1.2f}, {3.5555556f, 1.62f}, {0.8888889f, 0.75f}};

// In a race the views keep their layout (one player, split screen, the split-screen results' winner view) and only
// change shape: each slot holding one of the game's pairs of the other shape gets its counterpart, as the race's own
// SetView / SetSplitViews would have written it. Fill's widening is undone first and re-applied after
// (port/render/wideviews.cpp recognises its own values).
void SwapRaceViewShapes(bool on)
{
    PortWideViewsFrame();
    const ViewShape *from = on ? kShape43 : kShape169, *to = on ? kShape169 : kShape43;
    for (int slot = 0; slot < 2; slot++) {
        float *scale = (float *)((char *)&g_graphicsManager + 0x90 + slot * 0xA0 + 0x70);
        float *ratio = scale + 1;
        for (int i = 0; i < 3; i++)
            if (*ratio == from[i].ratio && *scale == from[i].scale) {
                *ratio = to[i].ratio;
                *scale = to[i].scale;
                break;
            }
    }
    PortWideViewsFrame();
}

// The game's side of widescreen: CGraphicsManager::m_widescreen (Construct read the dashboard flag once) and the
// view the front end shows (SetView 0x2F380 gives it the 16:9 ratio); a race re-runs SetView when it loads, and from
// the pause menu the race's views change shape at once (SwapRaceViewShapes). On and Fill both set the flag; Fill's
// wider views follow at once through port/render/wideviews.cpp (its per-frame pass).
void ApplyWidescreenToGame(int mode)
{
    bool on = mode != WIDE_OFF;
    if (g_graphicsManager.m_widescreen != on) {
        g_graphicsManager.m_widescreen = on;
        if (s_inRace)
            SwapRaceViewShapes(on);
        else
            g_graphicsManager.SetView(0);
    }
}

void Apply(const PortSettings &st)
{
    PortSettingsSet(st);
    ApplyWidescreenToGame(st.widescreen);
}

void FormatValue(int page, int row, char *out, size_t n)
{
    const PortSettings &st = PortSettingsGet();
    const RowDef &def = kPages[page].rows[row];
    if (def.id == ID_KEY) {
        snprintf(out, n, "%s", def.action >= 0 ? PortKeyName(st.keys[def.action]) : "");
        return;
    }
    static const char *const kDetail[DETAIL_COUNT] = {"Original", "High  (2x distance)", "Ultra  (4x distance)"};
    static const char *const kScenery[DETAIL_COUNT] = {"Original", "High  (2x distance)", "Far  (full detail)"};
    switch (def.id) {
    case ID_AA: {
        static const char *const kAa[AA_COUNT] = {"Off", "FXAA", "SSAA 4x  (2x2)", "SSAA 9x  (3x3)"};
        int want = st.antiAlias == AA_SSAA9 ? 3 : st.antiAlias == AA_SSAA4 ? 2 : 1, got = gfx::SupersampleFactor();
        if (want > 1 && got < want && !gfx::IsHeadless())   // lowered by the size limit at this resolution
            snprintf(out, n, "%s  (%dx%d here)", kAa[st.antiAlias], got, got);
        else
            snprintf(out, n, "%s", st.antiAlias >= 0 && st.antiAlias < AA_COUNT ? kAa[st.antiAlias] : "?");
        break;
    }
    case ID_ANISO:
        if (st.anisotropy <= 1)
            snprintf(out, n, "Off");
        else
            snprintf(out, n, "%dx", st.anisotropy);
        break;
    case ID_VEHICLE:
        snprintf(out, n, "%s", st.vehicleDetail >= 0 && st.vehicleDetail < DETAIL_COUNT ? kDetail[st.vehicleDetail] : "?");
        break;
    case ID_SCENERY:
        snprintf(out, n, "%s", st.sceneryDetail >= 0 && st.sceneryDetail < DETAIL_COUNT ? kScenery[st.sceneryDetail] : "?");
        break;
    case ID_OVERLAY:
        snprintf(out, n, "%s", st.perfOverlay == PERF_FULL ? "FPS + Frame Time" : st.perfOverlay == PERF_FPS ? "FPS"
                                                                                                           : "Off");
        break;
    case ID_RES: {
        uint32_t ow = 0, oh = 0;
        float fixed = gfx::FixedScale();
        if (fixed > 0.0f)
            snprintf(out, n, "x%g  (B3_RES_SCALE / scripted)", fixed);
        else if (st.resWidth > 0)
            snprintf(out, n, "%d x %d", st.resWidth, st.resHeight);
        else if (gfx::OutputSize(&ow, &oh))
            snprintf(out, n, "Native  (%u x %u)", ow, oh);
        else
            snprintf(out, n, "Native");
        break;
    }
    case ID_DISPLAY: snprintf(out, n, "%s", st.fullscreen ? "Fullscreen" : "Windowed"); break;
    case ID_WIDE: {
        static const char *const kWide[WIDE_COUNT] = {"Off (4:3)", "On (16:9)", "Fill"};
        if (st.widescreen == WIDE_FILL)   // the shape in force: the display's, at least 16:9
            snprintf(out, n, "Fill (%.2f:1)", gfx::DisplayAspect());
        else
            snprintf(out, n, "%s", st.widescreen >= 0 && st.widescreen < WIDE_COUNT ? kWide[st.widescreen] : "?");
        break;
    }
    case ID_HUD: {
        static const char *const kHud[HUD_LAYOUT_COUNT] = {"Stretched (original)", "4:3 centred", "Edges"};
        const char *v = st.hudLayout >= 0 && st.hudLayout < HUD_LAYOUT_COUNT ? kHud[st.hudLayout] : "?";
        // only the widescreen picture stretches the 2D: shown greyed in words without it
        snprintf(out, n, st.widescreen ? "%s" : "%s  (widescreen only)", v);
        break;
    }
    case ID_VSYNC: snprintf(out, n, "%s", st.vsync ? "On" : "Off"); break;
    case ID_FPS:
        if (st.fps <= 0.0f)
            snprintf(out, n, "Off");
        else if (fabsf(st.fps - 59.94f) < 0.001f)
            snprintf(out, n, "59.94 Hz (Xbox)");
        else
            snprintf(out, n, "%g Hz", st.fps);
        break;
    case ID_RUMBLE:
        if (!st.rumble || st.rumbleStrength <= 0)
            snprintf(out, n, "Off");
        else
            snprintf(out, n, st.rumbleStrength == 100 ? "%d%%  (original)" : "%d%%", st.rumbleStrength);
        break;
    case ID_RATE:
        if (st.frameRate == 0.0f) {
            snprintf(out, n, "Original  (59.94 Hz)");
        } else if (st.frameRate < 0.0f) {
            double hz = PortInterpRateHz();
            if (hz > 0.0)
                snprintf(out, n, "Display  (%.0f Hz)", hz);
            else
                snprintf(out, n, "Display  (60 Hz: original)");
        } else {
            snprintf(out, n, "%g Hz", st.frameRate);
        }
        break;
    case ID_CRASH60: snprintf(out, n, "%s", st.crash60 ? "60 Hz" : "30 Hz  (Xbox)"); break;
    case ID_RENDERER: {
        static const char *const kRenderer[RENDERER_COUNT] = {"Auto", "Vulkan", "Direct3D 11"};
        const char *v = kRenderer[st.renderer];
        if (gfx::RendererNeedsRestart(st.renderer))
            snprintf(out, n, "%s  (after restart)", v);
        else if (st.renderer == RENDERER_AUTO)
            snprintf(out, n, "Auto  (%s)", kRenderer[strcmp(gfx::BackendName(), "d3d11") ? RENDERER_VULKAN : RENDERER_D3D11]);
        else
            snprintf(out, n, "%s", v);
        break;
    }
    case ID_UNITS:
        if (st.units == UNITS_METRIC)
            snprintf(out, n, "Metric  (km/h, m)");
        else
            snprintf(out, n, "%s", g_language == 0 || g_language == 1 ? "Original  (mph, ft)" : "Original  (km/h, m)");
        break;
    default: out[0] = 0; break;
    }
}

// A bar row's value in percent
int BarValue(int id)
{
    const PortSettings &st = PortSettingsGet();
    switch (id) {
    case ID_SHARPEN: return st.sharpen;
    case ID_BLOOM: return st.bloom;
    case ID_MOTION: return st.motionBlur;
    case ID_VOL_GAME: return st.gameVolume;
    case ID_VOL_MUSIC: return st.musicVolume;
    case ID_VOL_ANNOUNCER: return st.announcerVolume;
    default: return st.volume;
    }
}

void CPcSettingsScreen::ShowId(int id)
{
    for (int i = 0; i < m_list.count; i++)
        if (kPages[m_page].rows[i].id == id)
            ShowRow(i);
}

// The row's value, drawn by the widget (SetItem: value text, or the bar's level)
void CPcSettingsScreen::ShowRow(int i)
{
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[i].kind;
    if (type == T_ACTION)
        return;
    if (type == T_BAR) {
        int v = BarValue(kPages[m_page].rows[i].id) / 5;
        if (v > 20)
            v = 20;
        if (v < 0)
            v = 0;
        g_widgetMgr.m_vOptionsSelect.Items()[i].count = (unsigned char)v;  // the bar's level, as the AUDIO screen keeps it
        g_widgetMgr.m_vOptionsSelect.SetItem(i, v, krValueColumnX[type]);
        return;
    }
    char text[64];
    if (i == m_capture)
        snprintf(text, sizeof text, "Press a key   (Esc: cancel)");
    else
        FormatValue(m_page, i, text, sizeof text);
    Widen(m_value[i], 64, text);
    g_widgetMgr.m_vOptionsSelect.SetItem(i, 0, krValueColumnX[type]);
}

void CPcSettingsScreen::Open(int page, int cursor)
{
    SetCurrentScreen(this);
    m_page = page;
    m_capture = -1;
    m_asking = false;
    m_fullscreenShown = PortSettingsGet().fullscreen;
    m_outShownW = m_outShownH = 0;
    const RowDef *rows = kPages[page].rows;
    int count = kPages[page].count;
    m_list.pos = (unsigned short)(cursor < count ? cursor : 0);
    m_list.count = (unsigned short)count;
    for (int i = 0; i < count; i++) {
        COption *b = &m_body[i];
        Widen(m_label[i], 40, rows[i].label);
        m_value[i][0] = 0;
        m_table[i][0] = m_value[i];
        b->label = m_label[i];
        b->shortened = m_cut[i];
        // T_TEXT reads its text pointer at +8 itself, T_CHOICE a table of them
        b->choices = rows[i].type == T_TEXT ? (void *)m_value[i] : (void *)m_table[i];
        b->count = rows[i].type == T_BAR ? 0x13 : 1;
        b->kind = rows[i].type;
        b->disabled = 0;
        b->choiceDisabled = 0;
    }
    // centred lower than the game's 240 when the page is long: the widget's panel starts 48 above the first row and
    // would cover the DRIVER DETAILS heading with 9 rows
    float centre = count > 7 ? 240.0f + (float)(count - 7) * 16.0f : 240.0f;
    g_widgetMgr.m_vOptionsSelect.OpenList((const CFeListPos *)&m_list, centre, m_body);
    for (int i = 0; i < count; i++)
        ShowRow(i);
    Widen(m_caption, 24, kPages[page].caption);
    if (s_inRace) {
        // from the pause menu: as the AUDIO screen opened from there (CB3MyBurnoutSettingsAudioPage::Prepare 0x828F0, modes 1 / 2):
        // the pause menu's heading (style 5, no logo), the translucent fader over the race (style 7, the fader layers'
        // modes 16 / 8, as the pause menu's FeFaderBegin) and the in-race prompt set (0x80 on top of the front end's)
        g_widgetMgr.m_heading.SetText(5, m_caption);
        g_widgetMgr.m_background.BeginOpen(CB3BackgroundComponent::STYLE_NOTHING);
    } else {
        g_widgetMgr.m_heading.SetText(HEADING_WIDE_PICTURE, m_caption);      // the main menu's logo
        g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    }
    // the prompts: Cancel / Change / Confirm on a category page, as GAMEPLAY and AUDIO; Back / Change / Select on the
    // top and keyboard pages (B goes back, A picks a row), as the SETTINGS menu
    unsigned race = s_inRace ? 0x80 : 0;
    if (IsSettingsPage(page))
        g_widgetMgr.m_prompts.Prepare(0x10A | race, 0xF);
    else
        g_widgetMgr.m_prompts.Prepare(0x105 | race, 3);
    g_widgetMgr.m_promptBar.Refresh();
}

void CPcSettingsScreen::ChangeValue(int row, int dir)
{
    PortSettings st = PortSettingsGet();
    int id = kPages[m_page].rows[row].id;
    switch (id) {
    case ID_RES: {
        // Native, then the standard sizes up to the desktop's; a size from the file that is not in the list steps to
        // its neighbour by area
        int choices[16][2];
        int n = PortResolutionChoices(choices, 16), cur = -1;
        long long area = (long long)st.resWidth * st.resHeight;
        for (int i = 0; i < n; i++)
            if (choices[i][0] == st.resWidth && choices[i][1] == st.resHeight)
                cur = i;
        int next;
        if (cur >= 0) {
            next = cur + dir;
        } else {   // between two list entries
            next = dir > 0 ? n : 0;
            for (int i = 1; i < n; i++) {
                long long a = (long long)choices[i][0] * choices[i][1];
                if (dir > 0 && a > area) { next = i; break; }
                if (dir < 0 && a < area) next = i;
            }
        }
        if (next < 0 || next >= n || (gfx::FixedScale() == 0.0f && next == cur))
            return;
        st.resWidth = choices[next][0];
        st.resHeight = choices[next][1];
        break;
    }
    case ID_DISPLAY: st.fullscreen = !st.fullscreen; break;
    case ID_WIDE: st.widescreen = (st.widescreen + dir + WIDE_COUNT) % WIDE_COUNT; break;
    case ID_HUD: st.hudLayout = (st.hudLayout + dir + HUD_LAYOUT_COUNT) % HUD_LAYOUT_COUNT; break;
    case ID_VSYNC: st.vsync = !st.vsync; break;
    case ID_OVERLAY: st.perfOverlay = (st.perfOverlay + dir + PERF_COUNT) % PERF_COUNT; break;
    case ID_AA: st.antiAlias = (st.antiAlias + dir + AA_COUNT) % AA_COUNT; break;
    case ID_ANISO: {
        int n = (int)(sizeof kAnisoChoices / sizeof kAnisoChoices[0]), cur = 0;
        for (int i = 0; i < n; i++)
            if (kAnisoChoices[i] <= st.anisotropy)
                cur = i;
        cur = (cur + dir + n) % n;
        st.anisotropy = kAnisoChoices[cur];
        break;
    }
    case ID_SHARPEN:
    case ID_BLOOM:
    case ID_MOTION: {
        int *v = id == ID_SHARPEN ? &st.sharpen : id == ID_BLOOM ? &st.bloom : &st.motionBlur;
        *v += dir * 5;
        if (*v < 0) *v = 0;
        if (*v > 100) *v = 100;
        break;
    }
    case ID_VEHICLE: st.vehicleDetail = (st.vehicleDetail + dir + DETAIL_COUNT) % DETAIL_COUNT; break;
    case ID_SCENERY: st.sceneryDetail = (st.sceneryDetail + dir + DETAIL_COUNT) % DETAIL_COUNT; break;
    case ID_FPS: {
        int n = (int)(sizeof kFpsChoices / sizeof kFpsChoices[0]), cur = -1;
        for (int i = 0; i < n; i++)
            if (fabsf(st.fps - kFpsChoices[i]) < 0.001f)
                cur = i;
        cur = cur < 0 ? 0 : (cur + dir + n) % n;
        st.fps = kFpsChoices[cur];
        break;
    }
    case ID_VOLUME:
    case ID_VOL_GAME:
    case ID_VOL_MUSIC:
    case ID_VOL_ANNOUNCER: {
        int *v = id == ID_VOL_GAME ? &st.gameVolume : id == ID_VOL_MUSIC ? &st.musicVolume
                 : id == ID_VOL_ANNOUNCER ? &st.announcerVolume : &st.volume;
        *v += dir * 5;
        if (*v < 0) *v = 0;
        if (*v > 100) *v = 100;
        break;
    }
    case ID_RUMBLE: {
        // Off, then kRumbleStep to kRumbleMax percent; a value from the file between two steps goes to its neighbour
        int v = st.rumble ? st.rumbleStrength : 0;
        v = dir > 0 ? (v / kRumbleStep + 1) * kRumbleStep : (v + kRumbleStep - 1) / kRumbleStep * kRumbleStep - kRumbleStep;
        if (v > kRumbleMax)
            return;
        st.rumble = v > 0;
        if (v > 0)
            st.rumbleStrength = v;          // (Off leaves the strength in the file as it was)
        else if (!PortSettingsGet().rumble)
            return;
        break;
    }
    case ID_RATE: {
        int n = (int)(sizeof kRateChoices / sizeof kRateChoices[0]), cur = -1;
        for (int i = 0; i < n; i++)
            if (fabsf(st.frameRate - kRateChoices[i]) < 0.001f)
                cur = i;
        cur = cur < 0 ? 0 : (cur + dir + n) % n;
        st.frameRate = kRateChoices[cur];
        break;
    }
    case ID_CRASH60: st.crash60 = !st.crash60; break;
    case ID_RENDERER: st.renderer = (st.renderer + dir + RENDERER_COUNT) % RENDERER_COUNT; break;
    case ID_UNITS: st.units = (st.units + dir + UNITS_COUNT) % UNITS_COUNT; break;
    default: return;
    }
    if (!memcmp(&st, &PortSettingsGet(), sizeof st))
        return;
    Apply(st);
    g_sfx.PlayVertical();                 // the option screens' change cue
    ShowRow(row);
    if (id == ID_RUMBLE) {                // felt at once, on the pad that changes it
        char who = s_inRace && g_game.pausedBy >= 0 ? (char)g_game.pausedBy : 0;
        PortPadRumbleTest((uint32_t)g_game.input.padOfPlayer[who]);
    }
    if (id == ID_WIDE) {
        ShowId(ID_RES);                  // the resolution's width follows the shape
        ShowId(ID_HUD);                  // and the HUD layout applies or not
    }
}

void CPcSettingsScreen::OpenPage(int page, bool accept)
{
    s_cursor[m_page] = m_list.pos;
    Leave(kCodePage + page, accept);
}

// Leaves through the fade with a result code (phase 3 keeps the selected label, as an accept; 4 slides everything)
void CPcSettingsScreen::Leave(int code, bool accept)
{
    g_frontEndShared.m_result = code;
    g_frontEndShared.m_pad = g_game.input.acceptPad;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = g_feFadeDuration;
    g_frontEndShared.m_phase = accept ? 3 : 4;
    if (accept)
        PlayFeStartSound();
    else
        PlayFeBackSound();
}

// The renderer is chosen at start-up only: the game's message box offers to start again. In a race the cursor is on LATER
// at first: a restart loses the race.
void CPcSettingsScreen::AskRestart()
{
    static UChar s_text[160], s_now[16], s_later[8];
    Widen(s_text, 160, s_inRace ? "The new renderer is used when the game is started again. Restarting now ends this event."
                                : "The new renderer is used when the game is started again. Restart now?");
    Widen(s_now, 16, "RESTART NOW");
    Widen(s_later, 8, "LATER");
    g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_CUSTOM, s_text, s_now, s_later,
                                            s_inRace ? ANSWER_CUSTOM_2 : ANSWER_CUSTOM_1, false);
    m_asking = true;
}

void CPcSettingsScreen::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
#ifndef __EMSCRIPTEN__
    if (m_asking) {
        char player = s_inRace && g_game.pausedBy >= 0 ? (char)g_game.pausedBy : 0;
        int answer = g_game.input.MenuBack(player) ? ANSWER_CUSTOM_2 : g_widgetMgr.m_messageBox.Poll(player, true);
        if (answer == ANSWER_NONE)
            return;
        if (answer == ANSWER_CUSTOM_1)
            PortRestartGame();               // comes back only when it failed: as LATER
        m_asking = false;
        g_widgetMgr.m_messageBox.DoRelease();
        OpenPage(PAGE_TOP, false);
        return;
    }
#endif
    if (m_page == PAGE_DISPLAY && m_fullscreenShown != PortSettingsGet().fullscreen) {
        m_fullscreenShown = PortSettingsGet().fullscreen;   // F11 toggled it while the page is open
        ShowId(ID_DISPLAY);
    }
    uint32_t ow = 0, oh = 0;
    if ((m_page == PAGE_DISPLAY || m_page == PAGE_GRAPHICS) && gfx::OutputSize(&ow, &oh) &&
        (ow != m_outShownW || oh != m_outShownH)) {
        m_outShownW = ow;                                    // Native shows the window's size, which can change
        m_outShownH = oh;
        ShowId(ID_RES);
        ShowId(ID_AA);                                       // and so can the supersampling factor in force
    }
    // the pad of the player who paused (the AUDIO screen's Update 0x82BB0 in a race), else player 0's
    char who = s_inRace && g_game.pausedBy >= 0 ? (char)g_game.pausedBy : 0;
    CPad *pad = &g_game.input.pads[g_game.input.padOfPlayer[who]];
    if (m_capture >= 0) {
        // waiting for a key: the keyboard feeds no pad meanwhile; Escape or the gamepad's B cancels
        int row = m_capture, code = PortKeyCapturePoll();
        if (code < 0 && pad->menu.rep[MENU_BACK].pressed) {
            PortKeyCaptureCancel();
            code = 0;
        }
        if (code < 0)
            return;
        m_capture = -1;
        int a = kPages[m_page].rows[row].action;
        if (code > 0 && a >= 0) {
            PortSettings st = PortSettingsGet();
            int old = st.keys[a];
            for (int j = 0; j < PK_COUNT; j++)
                if (j != a && st.keys[j] == code)
                    st.keys[j] = old;   // the key another action had: swapped
            st.keys[a] = code;
            Apply(st);
            g_sfx.PlayVertical();
        }
        for (int i = 0; i < m_list.count; i++)
            ShowRow(i);
        return;
    }
    if (s_inRace && (char)pad->StartButton(true)) {
        // Start resumes the race from any page, as from the pause menu's AUDIO screen (CB3MyBurnoutSettingsAudioPage::Update 0x82BB0:
        // code 6 with the slide-out, which the options flow state turns into the race state +0x30). The settings stay
        // as they are now (every change is already live) and are saved, as a Confirm would.
        PortSettingsSave();
        s_active = false;
        g_frontEndShared.m_result = 6;
        g_frontEndShared.m_startFlag = true;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        PlayFeBackSound();
        return;
    }
    if (pad->menu.rep[MENU_UP].pressed && m_list.pos) {
        m_list.pos--;
        return;
    }
    if (pad->menu.rep[MENU_DOWN].pressed && m_list.pos + 1 < m_list.count) {
        m_list.pos++;
        return;
    }
    int row = m_list.pos;
    const RowDef &def = kPages[m_page].rows[row];
    if (pad->menu.rep[MENU_LEFT].pressed || pad->menu.rep[MENU_RIGHT].pressed) {
        if (IsSettingsPage(m_page))
            ChangeValue(row, pad->menu.rep[MENU_RIGHT].pressed ? 1 : -1);
        return;
    }
    if (pad->menu.rep[MENU_SELECT].pressed) {
        if (m_page == PAGE_TOP) {
            s_entry = PortSettingsGet();   // what this category's Cancel restores
            s_cursor[def.action] = 0;
            OpenPage(def.action, true);
        } else if (IsSettingsPage(m_page)) {
            if (def.id == ID_KEYBOARD) {
                s_cursor[PAGE_KEYS1] = 0;
                OpenPage(PAGE_KEYS1, true);
            } else {
                PortSettingsSave();        // Confirm: the page's changes stay and go into deburn3.ini
                int renderer = PortSettingsGet().renderer;
                if (renderer != s_entry.renderer && gfx::RendererNeedsRestart(renderer))
                    AskRestart();
                else
                    OpenPage(PAGE_TOP, false); // the game's option screens confirm through phase 4 too
            }
        } else if (def.action == kKeyMore) {
            s_cursor[PAGE_KEYS2] = 0;
            OpenPage(PAGE_KEYS2, true);
        } else if (def.action == kKeyReset) {
            PortSettings st = PortSettingsGet();
            for (int a = 0; a < PK_COUNT; a++)
                st.keys[a] = PortDefaultKey(a);
            Apply(st);
            g_sfx.PlayVertical();
            for (int i = 0; i < m_list.count; i++)
                ShowRow(i);
        } else if (def.action >= 0) {
            m_capture = row;
            PortKeyCaptureBegin();
            ShowRow(row);
        }
        return;
    }
    if (pad->menu.rep[MENU_BACK].pressed) {
        if (m_page == PAGE_TOP) {
            s_active = false;            // every category was confirmed or cancelled on its own page
            Leave(CODE_DONE, false);
        } else if (IsSettingsPage(m_page)) {
            Apply(s_entry);              // Cancel: the settings the page was entered with (keys too, for CONTROLS)
            OpenPage(PAGE_TOP, false);
        } else {
            // the keyboard pages back up (the second to the first, the first to CONTROLS) keeping their changes
            OpenPage(m_page == PAGE_KEYS2 ? PAGE_KEYS1 : PAGE_CONTROLS, false);
        }
    }
}

} // namespace

const unsigned short *PcSettingsMenuLabel()
{
    static UChar s_label[16];
    if (!s_label[0])
        Widen(s_label, 16, "PC SETTINGS");
    return s_label;
}

void PcSettingsEnter(bool fromPause)
{
    s_entry = PortSettingsGet();
    s_active = true;
    s_inRace = fromPause;
    memset(s_cursor, 0, sizeof s_cursor);
    s_screen.Open(PAGE_TOP, 0);
}

bool PcSettingsResult(int code)
{
    if (!s_active || code < kCodePage || code >= kCodePage + PAGE_COUNT)
        return false;
    int page = code - kCodePage;
    s_screen.Open(page, s_cursor[page]);
    return true;
}
