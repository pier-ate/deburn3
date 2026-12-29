// The front-end itself (CFrontEndShared, g_frontEndShared): its colours and memory, the change from one screen to the next with a fade,
// and the per-frame update of the current screen and the widgets.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "core/inobject.h"
#include "frontend/raceresults.h"
#include "frontend/fesprite.h"
#include "hud/hudwidget.h"
#include "game/savegame.h"
#include "core/conv.h"
#include "core/textbank.h"
#include "game/eventrequest.h"
#include "frontend/screenmgr.h"
#include "frontend/feheap.h"
#include "frontend/fetext.h"
#include "game/racers.h"
#include "frontend/fecommon.h"
#include "frontend/online/lobbypage.h"
#include "audio/sfxplayer.h"
#include "game/b3game.h"
#include "gamemodes/onlinemodeglobals.h"
#include "net/netsession.h"
#include "vehicle/snapshotbuffer.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"           // FindTrackIndex
#include "gamemodes/gamemode.h"
#include "app/racetask.h"
#include "cg1/cgsid.h"
#include "fx/fxtypes.h"
#include "cg1/packedtexture.h"
#include "cg1/hddfile.h"
#include "core/loadqueue.h"                // g_fileDevice
#include "game/memoryblock.h"
#include "cg1/spheretree.h"               // CPackedTable
#include "app/feloadtask.h"               // FixupTextureTable
#include "frontend/online/gameoptions.h"
#include "gamemodes/racestats.h"
#include "profile/calculateddata.h"
#include "frontend/randomunlock.h"         // g_feRandom
#include <string.h>
#include <float.h>
#include "render/graphicsmgr.h"
#include "gamemodes/memorymanagerxbox.h"
#include "app/appstate.h"
#include "frontend/menuflow.h"
#include "cg1/twod.h"
#include "frontend/feicons.h"
#include "frontend/widgetmgr.h"
#include "core/vec4init.h"
#include "cg1/twod.h"
#include "frontend/feicons.h"
#include "frontend/widgetmgr.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
#include "core/vec4init.h"
const float krScreenRestartTime = 0.4f;
const float krByteToUnit        = 0.003921569f;

extern const CVec4F kColourScale(1.0f / 255.0f, 1.0f / 255.0f, 1.0f / 255.0f, 1.0f); // 0x003FFE70
float g_feFadeDuration = krScreenRestartTime;                                // 0x00557838 0.4
extern const float krFadeInSpeed = 1.0f / g_feFadeDuration;                  // 0x00557868 2.5
extern const float krScreenExitSlope = 1.0f / krScreenRestartTime;      // 0x00557854 2.5

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants125(float r) { return r * krByteToUnit + r * krPopupWidth; }

extern char g_feSpriteViewMemory[];               // 0x00464730 (the front-end sprite view's memory)
void InitFrontEndWidgets(CWidgetMgr *mgr);              // 0x00060570
void ResetFrontEndRequest(CFrontEndRequest *request);
void __stdcall LoadHudSlotTextures(SCarSlotTextures *slots);

static inline void SetColour(CVec4 &colour, float red, float green, float blue, float alpha)
{
    colour.x = red;
    colour.y = green;
    colour.z = blue;
    colour.w = alpha;
}

// Init must multiply through this helper: written there directly, CPool::Init (0x1BEF30) takes its parameters in
// other registers.
static inline void MulColour(CVec4 &c, const CVec4 &scale)
{
    c.v = _mm_mul_ps(c.v, scale.v);
}

// FUNCTION: 0x00063050 ?Init@CFrontEndShared@@
// Front-end start-up (this = g_frontEndShared 0x557880): the sprite view, the front-end colours (0..255 RGB, scaled to 0..1
// by kColourScale), the glyph UVs and the widgets.
void CFrontEndShared::Init()
{
    InitSpriteView(0x64, 0x3000, (CSpriteView *)&m_spritePool, 0x77, 0xF, g_feSpriteViewMemory);
    m_phase = PHASE_NONE;
    SetColour(colour, 175.0f, 210.0f, 255.0f, 1.0f);
    m_timer = 0.0f;
    m_screen = 0;
    m_widgets = 0;
    m_startFlag = false;
    SetColour(m_selected, 212.0f, 231.0f, 255.0f, 1.0f);
    SetColour(m_dimmed, 175.0f, 210.0f, 255.0f, 0.4f);
    SetColour(m_colour30, 88.0f, 147.0f, 180.0f, 1.0f);
    SetColour(m_text, 193.0f, 239.0f, 255.0f, 1.0f);
    SetColour(m_text2, 36.0f, 62.0f, 78.0f, 1.0f);
    SetColour(m_colour60[0], 254.0f, 254.0f, 248.0f, 1.0f);
    SetColour(m_colour60[1], 106.0f, 79.0f, 7.0f, 1.0f);
    SetColour(m_colour60[2], 248.0f, 245.0f, 251.0f, 1.0f);
    SetColour(m_colour60[3], 129.0f, 138.0f, 152.0f, 1.0f);
    SetColour(m_colour60[4], 209.0f, 202.0f, 157.0f, 1.0f);
    SetColour(m_colour60[5], 160.0f, 101.0f, 10.0f, 1.0f);
    SetColour(m_panelA, 90.0f, 153.0f, 192.0f, 1.0f);
    SetColour(m_panelB, 34.0f, 42.0f, 53.0f, 1.0f);
    SetColour(m_colour140, 17.0f, 36.0f, 64.0f, 1.0f);
    SetColour(m_panelWide, 54.0f, 89.0f, 145.0f, 1.0f);
    SetColour(m_colour160[0], 255.0f, 180.0f, 73.0f, 1.0f);
    SetColour(m_colour160[1], 255.0f, 106.0f, 32.0f, 1.0f);
    SetColour(m_boxColour, 12.0f, 15.0f, 26.0f, 1.0f);
    SetColour(m_promptColour, 90.0f, 153.0f, 192.0f, 1.0f);
    SetColour(m_promptShade, 45.0f, 77.5f, 96.0f, 1.0f);
    SetColour(m_colourF0, 128.0f, 128.0f, 128.0f, 0.2f);
    SetColour(m_black, 0.0f, 0.0f, 0.0f, 1.0f);
    SetColour(m_white, 255.0f, 255.0f, 255.0f, 1.0f);
    SetColour(m_caption, 255.0f, 210.0f, 0.0f, 1.0f);
    SetColour(m_caption2, 255.0f, 0.0f, 0.0f, 1.0f);
    CVec4 *colours = &colour;
    for (int i = 0; i < NUM_COLOURS; i++)
        MulColour(colours[i], kColourScale);
    InitFeGlyphUvs();
    InitFrontEndWidgets(&g_widgetMgr);
    m_loading = false;
    m_inGameMenu = false;
    g_screenMgr.m_carSelect.m_shownClass = 0;
    g_screenMgr.m_carSelect.m_shownIndex = 0;
    m_setupStage = LOADSTEP_BEGIN;
}

bool HudLoadSignTextures();             // 0x4DD00 (src/hud/hudcomponent.cpp; the result is unused here)

// FUNCTION: 0x00063590
// Resets the front-end sprite view and root node scale, reloads the HUD slot textures and the request block.
bool CFrontEndShared::Restart()
{
    ((CHudView *)&m_spritePool)->Reset();
    CGt2dFrame *root = (CGt2dFrame *)m_spritePool.m_rootNode;
    root->pos.x = 0.0f;
    root->pos.y = 0.0f;
    root->size.x = 1.0f;
    root->size.y = 1.0f;
    root->colour.x = 1.0f;
    root->colour.y = 1.0f;
    root->colour.z = 1.0f;
    root->colour.w = 1.0f;
    float sx = krMenuTotalWidth * 578.0f;
    sx = sx * 2.44140625e-6f;
    float sy = krLayoutSizeY * 448.0f;
    sy = sy * 4.3402778e-6f;
    CVec2 scale(sx, sy);
    root->size = scale;
    LoadHudSlotTextures((SCarSlotTextures *)&g_carSlots);
    HudLoadSignTextures();
    m_phase = PHASE_NONE;
    m_setupStage = LOADSTEP_READY;
    CFeStringPool *pool = &m_strings;
    pool->m_next = pool->m_buf;
    memset(pool->m_buf, 0, sizeof(pool->m_buf));
    ResetFrontEndRequest(&g_frontEndRequest);
    return true;
}

// FUNCTION: 0x00063670 ?Reset@CFrontEndShared@@
// Releases the current screen and every active widget, then clears the pool of the screens' texts.
void CFrontEndShared::Reset()
{
    CScreen *screen = (CScreen *)m_screen;
    m_phase = PHASE_NONE;
    screen->Release();
    CFeWidget *w = m_widgets;
    m_screen = 0;
    for (; w; w = w->m_next) {
        if (w->m_active)
            w->Release();
    }
    CFeStringPool *pool = &m_strings;
    pool->m_next = pool->m_buf;
    memset(pool->m_buf, 0, sizeof(pool->m_buf));
}
#define g_movieState IN_OBJECT(g_game, 0x2d0a4, int *)  // 0x004D4244 (include/frontend/femisc.h)
#define g_input IN_OBJECT(g_game, 0x706c, CInput *)  // 0x004AE20C

// Update must call CStateMachine::SetState through this helper: called directly, SetState and FindState take their
// parameters in other registers.
static __forceinline void FeFadeEnterMenu(CgsID menu)
{
    ((CStateMachine *)&g_menuFlow)->SetState(menu, 0);
}

// The same for the prompt widget's tick (CB3ControllerRemovedComponent::UpdateFrame 0xC2DF0, which calls FreeEntry 0xC3260).
static __forceinline void FeTickPrompt(int dt)
{
    g_widgetMgr.m_controllerRemoved.UpdateFrame(dt);
}

// Whether a controller is in its port. The result goes into g_game.pauseRequest, a player's number: the first player's
// (0) for a controller that was taken out.
static __forceinline int IsPadAttached(const CPadDevice *device)
{
    if (device->port != -1)
        return 1;
    return 0;
}

// FUNCTION: 0x000636d0 ?Update@CFrontEndShared@@QAEXXZ
// Per-frame front-end update: scales the root node to the safe area, advances the fade (m_phase), and when a screen has
// faded out hands its result to the menu flow (STATEMSG_NOTIFY), which opens the next one. Then it updates the screen and the
// open widgets, and shows "controller removed" when a needed pad is missing. Nothing
// moves while the program is held (g_app.running is false).
// ONLY-MATCHING: the order of the reads at the top and the two reads of g_feFadeDuration in PHASE_FADE_IN.
void CFrontEndShared::Update()
{
    // The menus fill what the television shows of the picture.
    float width = (float)(g_graphicsManager.m_displayWidth - g_graphicsManager.m_safeAreaLeft - g_graphicsManager.m_safeAreaRight);
    float height = (float)(g_graphicsManager.m_displayHeight - g_graphicsManager.m_safeAreaTop * 2);
    float dt = g_timeStep;
    CVec2 scale(width * krMenuTotalWidth * 2.44140625e-6f, height * krLayoutSizeY * 4.3402778e-6f);
    ((CGt2dFrame *)m_spritePool.m_rootNode)->size = scale;
    // ONLY-MATCHING: reached through a byte pointer, not as members.
    char *self = (char *)this;
    float &timer = *(float *)(self + offsetof(CFrontEndShared, m_timer));
    float &progress = *(float *)(self + offsetof(CFrontEndShared, m_progress));
    int &phase = *(int *)(self + offsetof(CFrontEndShared, m_phase));
    bool done;
    if (g_app.running) {
        // The fade.
        done = false;
        switch (phase) {
        case PHASE_START:
            if (timer >= 0.4f) {
                phase = PHASE_FADE_IN;
                timer = 0.0f;
                progress = 0.0f;
            } else {
                timer = dt + timer;
                if (timer >= 0.4f)
                    progress = 1.0f;
                else
                    progress = timer * krScreenExitSlope;
            }
            break;
        case PHASE_FADE_IN: {
            if (timer >= g_feFadeDuration) {
                phase = PHASE_SHOWN;
            } else {
                float hold = g_feFadeDuration;
                timer = dt + timer;
                if (timer >= hold)
                    progress = 1.0f;
                else
                    progress = timer * krFadeInSpeed;
            }
            break;
        }
        case PHASE_FORWARD:
        case PHASE_BACK:
            if (timer <= 0.0f) {
                if (m_startFlag) {
                    timer = 0.4f;
                    progress = 1.0f;
                    phase = PHASE_END;
                    m_startFlag = false;
                } else {
                    timer = 0.0f;
                    done = true;
                }
            } else {
                timer = timer - dt;
                if (timer <= 0.0f)
                    progress = 0.0f;
                else
                    progress = timer * krFadeInSpeed;
            }
            break;
        case PHASE_END:
            if (timer <= 0.0f) {
                timer = 0.0f;
                done = true;
            } else {
                timer = timer - dt;
                if (timer <= 0.0f)
                    progress = 0.0f;
                else
                    progress = timer * krScreenExitSlope;
            }
            break;
        }
        // The screen has faded out: its result to the menu flow, but not while a movie file is being opened
        // (FEMOVIE_OPEN_FILE); MOVIESTATE_OPENING means that this has not begun yet.
        if (!m_loading) {
            int movieState = g_movieState;
            if ((movieState == MOVIESTATE_DONE || movieState == MOVIESTATE_CLOSED || movieState == MOVIESTATE_OPENING) && done) {
                Reset();
                int result = m_result;
                int pad = result < RESULT_BACK ? m_pad : 0;
                if (g_menuFlow.m_current)
                    g_menuFlow.m_current->OnMessage(STATEMSG_NOTIFY, g_menuFlow.m_context, result, pad);
            }
        }
        // The screen and its widgets.
        CScreen *screen = (CScreen *)m_screen;
        if (screen) {
            screen->Update();
            for (CFeWidget *w = m_widgets; w; w = w->m_next) {
                if (w->m_active)
                    w->UpdateFrame(*(int *)&dt);
            }
        } else if (g_widgetMgr.m_controllerRemoved.m_active) {
            FeTickPrompt(*(int *)&dt);
        }
        // A controller of a player is missing: say so, and pause an offline event.
        if (!g_input.ActivePadsConnected() && m_screen != &g_screenMgr.m_loadingScreen && g_game.state != GAMESTATE_LOAD_WORLD) {
            if (!g_onlineStage) {
                if (!g_widgetMgr.m_controllerRemoved.m_active) {
                    g_widgetMgr.m_controllerRemoved.m_active = true;
                    g_widgetMgr.m_controllerRemoved.m_0B = false;
                }
                if (g_game.pausedBy == -1 && m_screen == 0) {
                    const CPadDevice *device = g_pads[g_padOfPlayer1].device;
                    // pauseRequest, not pausedBy, which is only tested above
                    g_game.pauseRequest = IsPadAttached(device);
                }
            } else {
                if (!g_widgetMgr.m_controllerRemoved.m_active) {
                    g_widgetMgr.m_controllerRemoved.m_active = true;
                    g_widgetMgr.m_controllerRemoved.m_0B = false;
                }
            }
        }
    }
    // Something is loaded and no screen is up: the loading screen.
    if (m_loading) {
        if (m_screen == 0) {
            CgsID menu = kMenuStateLoading;
            FeFadeEnterMenu(menu);
        }
        m_loading = false;
    }
}

// FUNCTION: 0x00063a80
// Starts the forward fade (PHASE_FORWARD) with `result`, with the sound of accepting, at most once a frame (fade = g_frontEndShared).
// `flag`: the bars at the top and bottom slide out afterwards (PHASE_END).
void FeStartScreenForward(CFrontEndShared *fade, int result, bool flag)
{
    float restart = g_feFadeDuration;
    fade->m_result = result;
    fade->m_startFlag = flag;
    fade->m_timer = restart;
    fade->m_phase = CFrontEndShared::PHASE_FORWARD;
    if (result < CFrontEndShared::RESULT_BACK)
        fade->m_pad = g_game.input.acceptPad;
    if (!g_sfx.m_selectStarted) {
        g_sfx.m_selectStarted = true;
        if (g_sfx.m_inGame)
            g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x00063b00
// The same backwards (PHASE_BACK), with the sound of going back.
void FeStartScreenBack(CFrontEndShared *fade, int result, bool flag)
{
    float restart = g_feFadeDuration;
    fade->m_result = result;
    fade->m_startFlag = flag;
    fade->m_timer = restart;
    fade->m_phase = CFrontEndShared::PHASE_BACK;
    if (result < CFrontEndShared::RESULT_BACK)
        fade->m_pad = g_game.input.acceptPad;
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_inGame)
            g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
    }
}

// ==== data this file owns (from raceresults.cpp, q10x) ====
char g_feSpriteViewMemory[12288];                           // 0x00464730
CFrontEndShared g_frontEndShared;                                        // 0x00557880 (0x1A00 bytes)
// ==== end of data ====
