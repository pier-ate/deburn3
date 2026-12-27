// The front-end itself (CFeFade, g_feFade): its colours and memory, the change from one screen to the next with a fade,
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
#include "frontend/loadscreen.h"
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
#include "game/raceobj.h"
#include "gamemodes/modec.h"
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"           // FindTrackIndex
#include "gamemodes/gamemode.h"
#include "app/racetask.h"
#include "cg1/cgsid.h"
#include "fx/fxtypes.h"
#include "cg1/packedtexture.h"
#include "cg1/hddfile.h"
#include "core/loadqueue.h"                // g_fileDevice
#include "game/locks.h"
#include "cg1/spheretree.h"               // CPackedTable
#include "app/feloadtask.h"               // FixupTextureTable
#include "frontend/online/gameoptions.h"
#include "gamemodes/racestats.h"
#include "profile/calculateddata.h"
#include "frontend/randomunlock.h"         // g_feRandom
#include <string.h>
#include <float.h>
#include "render/graphicsmgr.h"
#include "gamemodes/memorytable.h"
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

extern char g_feViewMem464730[];               // 0x00464730 (the front-end sprite view's memory)
#define g_fe559668 IN_OBJECT(g_screenMgr, 0x2d8, int *)  // 0x00559668
#define g_fe55966C IN_OBJECT(g_screenMgr, 0x2dc, int *)  // 0x0055966C
extern char g_feViewMem464730[];               // 0x00464730 (the front-end sprite view's memory)
#define g_fe559668 IN_OBJECT(g_screenMgr, 0x2d8, int *)  // 0x00559668
#define g_fe55966C IN_OBJECT(g_screenMgr, 0x2dc, int *)  // 0x0055966C
void InitFrontEndWidgets(CWidgetMgr *mgr);              // 0x00060570
void ResetFrontEndRequest(CFrontEndRequest *request);
void __stdcall LoadHudSlotTextures(SCarSlotTextures *slots);

static inline void SetColour(CVec4 &c, float r, float g, float b, float a)
{
    c.x = r;
    c.y = g;
    c.z = b;
    c.w = a;
}

// Init must multiply through this helper: written there directly, CPool::Init (0x1BEF30) takes its parameters in
// other registers.
static inline void MulColour(CVec4 &c, const CVec4 &scale)
{
    c.v = _mm_mul_ps(c.v, scale.v);
}

// FUNCTION: 0x00063050 ?Init@CFeFade@@
// Front-end start-up (this = g_feFade 0x557880): the sprite view at +0x1A0, the 26 front-end
// colours (0..255 RGB, scaled to 0..1 by 0x3FFE70), the glyph UVs and the widget manager.
// g_fe559668 / g_fe55966C are only ever written, here.
void CFeFade::Init()
{
    char *c = (char *)this;
    InitSpriteView(0x64, 0x3000, (CSpriteView *)(c + 0x1A0), 0x77, 0xF, g_feViewMem464730);
    CVec4 *col = (CVec4 *)c;
    *(int *)(c + 0x1E4) = 6;
    SetColour(col[0], 175.0f, 210.0f, 255.0f, 1.0f);
    *(float *)(c + 0x1DC) = 0.0f;
    *(int *)(c + 0x1F0) = 0;
    *(int *)(c + 0x1D8) = 0;
    c[0x19FF] = 0;
    SetColour(col[1], 212.0f, 231.0f, 255.0f, 1.0f);
    SetColour(col[2], 175.0f, 210.0f, 255.0f, 0.4f);
    SetColour(col[3], 88.0f, 147.0f, 180.0f, 1.0f);
    SetColour(col[4], 193.0f, 239.0f, 255.0f, 1.0f);
    SetColour(col[5], 36.0f, 62.0f, 78.0f, 1.0f);
    SetColour(col[6], 254.0f, 254.0f, 248.0f, 1.0f);
    SetColour(col[7], 106.0f, 79.0f, 7.0f, 1.0f);
    SetColour(col[8], 248.0f, 245.0f, 251.0f, 1.0f);
    SetColour(col[9], 129.0f, 138.0f, 152.0f, 1.0f);
    SetColour(col[10], 209.0f, 202.0f, 157.0f, 1.0f);
    SetColour(col[11], 160.0f, 101.0f, 10.0f, 1.0f);
    SetColour(col[18], 90.0f, 153.0f, 192.0f, 1.0f);
    SetColour(col[19], 34.0f, 42.0f, 53.0f, 1.0f);
    SetColour(col[20], 17.0f, 36.0f, 64.0f, 1.0f);
    SetColour(col[21], 54.0f, 89.0f, 145.0f, 1.0f);
    SetColour(col[22], 255.0f, 180.0f, 73.0f, 1.0f);
    SetColour(col[23], 255.0f, 106.0f, 32.0f, 1.0f);
    SetColour(col[12], 12.0f, 15.0f, 26.0f, 1.0f);
    SetColour(col[13], 90.0f, 153.0f, 192.0f, 1.0f);
    SetColour(col[14], 45.0f, 77.5f, 96.0f, 1.0f);
    SetColour(col[15], 128.0f, 128.0f, 128.0f, 0.2f);
    SetColour(col[16], 0.0f, 0.0f, 0.0f, 1.0f);
    SetColour(col[17], 255.0f, 255.0f, 255.0f, 1.0f);
    SetColour(col[24], 255.0f, 210.0f, 0.0f, 1.0f);
    SetColour(col[25], 255.0f, 0.0f, 0.0f, 1.0f);
    for (int i = 0; i < 26; i++)
        MulColour(col[i], kColourScale);
    InitFeGlyphUvs();
    InitFrontEndWidgets(&g_widgetMgr);
    c[0x19FD] = 0;
    c[0x19FE] = 0;
    g_fe559668 = 0;
    g_fe55966C = 0;
    *(int *)(c + 0x1F4) = 1;
}

bool HudLoadSignTextures();             // 0x4DD00 (src/hud/hudsigns.cpp; the result is unused here)

// FUNCTION: 0x00063590
// Resets the front-end sprite view and root node scale, reloads the HUD slot textures and the request block.
bool CFeFade::Restart()
{
    char *c = (char *)this;
    ((CHudView *)(c + 0x1A0))->Reset();
    float *root = *(float **)(c + 0x1B4);
    root[0] = 0.0f;
    root[1] = 0.0f;
    root[2] = 1.0f;
    root[3] = 1.0f;
    root[4] = 1.0f;
    root[5] = 1.0f;
    root[6] = 1.0f;
    root[7] = 1.0f;
    float sx = krMenuTotalWidth * 578.0f;
    sx = sx * 2.44140625e-6f;
    float sy = krLayoutSizeY * 448.0f;
    sy = sy * 4.3402778e-6f;
    CVec2 scale(sx, sy);
    *(CVec2 *)(root + 2) = scale;
    LoadHudSlotTextures((SCarSlotTextures *)&g_carSlots);
    HudLoadSignTextures();
    *(int *)(c + 0x1E4) = 6;
    *(int *)(c + 0x1F4) = 0x17;
    char *buf = c + 0x1F8;
    *(char **)(buf + 0x1800) = buf;
    memset(buf, 0, 0x1800);
    ResetFrontEndRequest(&g_frontEndRequest);
    return true;
}

// FUNCTION: 0x00063670 ?Reset@CFeFade@@
// Resets the front-end object at 0x557880: releases the current screen and every
// active widget, then clears the transient string pool at +0x1F8 (CFeStringPool, m_next at +0x1800).
void CFeFade::Reset()
{
    char *self = (char *)this;
    CFeWidget *screen = *(CFeWidget **)(self + 0x1F0);
    *(int *)(self + 0x1E4) = 6;
    screen->Release();
    CFeWidget *w = *(CFeWidget **)(self + 0x1D8);
    *(CFeWidget **)(self + 0x1F0) = 0;
    for (; w; w = w->m_next) {
        if (w->m_active)
            w->Release();
    }
    CFeStringPool *pool = (CFeStringPool *)(self + 0x1F8);
    pool->m_next = pool->m_buf;
    memset(pool->m_buf, 0, sizeof(pool->m_buf));
}
#define g_movieState IN_OBJECT(g_game, 0x2d0a4, int *)  // 0x004D4244 (include/frontend/femisc.h)
#define g_pausedBy IN_OBJECT(g_game, 0x2e1dc, int *)  // 0x004D537C (g_game+0x2E1DC)
#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[])  // 0x00559F8C
#define g_input IN_OBJECT(g_game, 0x706c, CInput *)  // 0x004AE20C
struct CFeScreenView { virtual void Tick(); };                          // the current screen (g_feFade+0x1F0), slot 0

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

// Whether an online player record (its address) has something at +0x11C (-1 = nothing).
static __forceinline int OnlinePlayerHasSlot(int player)
{
    if (*(int *)(player + 0x11C) != -1)
        return 1;
    return 0;
}

// FUNCTION: 0x000636d0 ?Update@CFeFade@@QAEXXZ
// Per-frame front-end update: scales the root node to the safe area, advances the
// fade state machine (+0x1E4: 0 fade-in, 1 fade-out, 2 fade-in of the screen itself, 3/4 fade to the caller's result,
// 5/6 idle), hands a finished screen's result to the menu flow, then ticks the screen and the registered widgets.
// ONLY-MATCHING: the order of the reads at the top and the two reads of g_feFadeDuration in case 2.
void CFeFade::Update()
{
    char *c = (char *)this;
    float w = (float)(g_graphicsManager.m_displayWidth - g_graphicsManager.m_safeAreaLeft - g_graphicsManager.m_safeAreaRight);
    float h = (float)(g_graphicsManager.m_displayHeight - g_graphicsManager.m_safeAreaTop * 2);
    float dt = g_timeStep;
    CVec2 scale(w * krMenuTotalWidth * 2.44140625e-6f, h * krLayoutSizeY * 4.3402778e-6f);
    *(CVec2 *)(*(char **)(c + 0x1B4) + 8) = scale;
    float &timer = *(float *)(c + 0x1DC);
    float &alpha = *(float *)(c + 0x1E0);
    int &state = *(int *)(c + 0x1E4);
    bool done;
    if (g_app.paused) {
        done = false;
        switch (state) {
        case 0:
            if (timer >= 0.4f) {
                state = 2;
                timer = 0.0f;
                alpha = 0.0f;
            } else {
                timer = dt + timer;
                if (timer >= 0.4f)
                    alpha = 1.0f;
                else
                    alpha = timer * krScreenExitSlope;
            }
            break;
        case 2: {
            if (timer >= g_feFadeDuration) {
                state = 5;
            } else {
                float hold = g_feFadeDuration;
                timer = dt + timer;
                if (timer >= hold)
                    alpha = 1.0f;
                else
                    alpha = timer * krFadeInSpeed;
            }
            break;
        }
        case 3:
        case 4:
            if (timer <= 0.0f) {
                if (c[0x19FF]) {
                    timer = 0.4f;
                    alpha = 1.0f;
                    state = 1;
                    c[0x19FF] = 0;
                } else {
                    timer = 0.0f;
                    done = true;
                }
            } else {
                timer = timer - dt;
                if (timer <= 0.0f)
                    alpha = 0.0f;
                else
                    alpha = timer * krFadeInSpeed;
            }
            break;
        case 1:
            if (timer <= 0.0f) {
                timer = 0.0f;
                done = true;
            } else {
                timer = timer - dt;
                if (timer <= 0.0f)
                    alpha = 0.0f;
                else
                    alpha = timer * krScreenExitSlope;
            }
            break;
        }
        if (!c[0x19FD]) {
            int mode = g_movieState;
            if ((mode == 0x17 || mode == 0x18 || mode == 1) && done) {
                Reset();
                int a = *(int *)(c + 0x1E8);
                int b = a < 3 ? *(int *)(c + 0x1EC) : 0;
                if (g_menuFlow.m_current)
                    g_menuFlow.m_current->OnMessage(5, g_menuFlow.m_context, a, b);
            }
        }
        CFeScreenView *screen = *(CFeScreenView **)(c + 0x1F0);
        if (screen) {
            screen->Tick();
            for (CFeWidget *w = *(CFeWidget **)(c + 0x1D8); w; w = w->m_next) {
                if (w->m_active)
                    w->UpdateFrame(*(int *)&dt);
            }
        } else if (g_widgetMgr.m_controllerRemoved.m_active) {
            FeTickPrompt(*(int *)&dt);
        }
        if (!g_input.ActivePadsConnected() && *(void **)(c + 0x1F0) != (void *)g_fe_559F8C && g_game.state != 4) {
            if (!g_onlineStage) {
                if (!g_widgetMgr.m_controllerRemoved.m_active) {
                    g_widgetMgr.m_controllerRemoved.m_active = true;
                    g_widgetMgr.m_controllerRemoved.m_0B = false;
                }
                if (g_pausedBy == -1 && *(void **)(c + 0x1F0) == 0) {
                    int id = *(int *)((char *)&g_onlinePlayers[g_onlineActivePlayer] + 4);
                    // 0x4D5380, not feLocalPlayer (0x4D537C), which is only tested above
                    g_game.pauseRequest = OnlinePlayerHasSlot(id);
                }
            } else {
                if (!g_widgetMgr.m_controllerRemoved.m_active) {
                    g_widgetMgr.m_controllerRemoved.m_active = true;
                    g_widgetMgr.m_controllerRemoved.m_0B = false;
                }
            }
        }
    }
    if (c[0x19FD]) {
        if (*(void **)(c + 0x1F0) == 0) {
            CgsID menu = 0x94413FA737AAA797ui64;
            FeFadeEnterMenu(menu);
        }
        c[0x19FD] = 0;
    }
}

// FUNCTION: 0x00063a80
// Starts the forward fade (phase 3) with `result`; plays the start cue once (this = g_feFade).
void FeStartScreenForward(CFeFade *fade, int result, bool flag)
{
    char *self = (char *)fade;
    float restart = g_feFadeDuration;
    *(int *)(self + 0x1E8) = result;
    self[0x19FF] = flag;
    *(float *)(self + 0x1DC) = restart;
    *(int *)(self + 0x1E4) = 3;
    if (result < 3)
        *(int *)(self + 0x1EC) = g_game.input.m_b38;
    if (!g_sfx.m_started) {
        g_sfx.m_started = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x00063b00
// Starts the back fade (phase 4) with `result`; plays the back cue once (this = g_feFade).
void FeStartScreenBack(CFeFade *fade, int result, bool flag)
{
    char *self = (char *)fade;
    float restart = g_feFadeDuration;
    *(int *)(self + 0x1E8) = result;
    self[0x19FF] = flag;
    *(float *)(self + 0x1DC) = restart;
    *(int *)(self + 0x1E4) = 4;
    if (result < 3)
        *(int *)(self + 0x1EC) = g_game.input.m_b38;
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
    }
}

// ==== data this file owns (from loadscreen.cpp, q10x) ====
char g_feViewMem464730[12288];                           // 0x00464730
CFeFade g_feFade;                                        // 0x00557880 (0x1A00 bytes)
// ==== end of data ====
