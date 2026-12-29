// The single-player race as a task of the program (CB3OnePlayerStage, vtable 0x3A9ACC), and the countdown and GO messages.
// include/app/racetask.h describes the class. The online race is in onlinestage.cpp.
// All code reads this file's copy of the header's 1/65536 (0x00384208): its name for the other files.
#define krFixed16ToFloat g_k384208
extern const float g_k384208;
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

const float krWorldTimeValue40 = 0.4f;                                  // no reader found, the meaning is not known

#include "core/consts/smallranges.h"
#include "core/consts/screen.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/inobject.h"
#include "core/conv.h"
#include "core/rdataconst.h"
#include "net/sessionhost.h"         // IsSessionHost
#include "core/defs.h"
#include "core/maths.h"
#include "app/racetask.h"
#include "world/eventmarkers.h"         // CEventHeader
#include "app/appstate.h"
#include "hud/hudwidget.h"
#include "render/graphicsmgr.h"
#include "cg1/viewcamera.h"
#include "app/feloader.h"
#include "net/netsession.h"
#include "audio/soundmgr.h"
#include "cg1/netclock.h"
#include "frontend/online/onlinefe.h"
#include <stdio.h>
#include "cg1/fenode.h"
#include "cg1/unicode.h"
#include "core/vec4.h"
#include "frontend/feicons.h"
#include "world/entitymgr.h"
#include "frontend/menuflow.h"
#include "gamemodes/onlinemodeglobals.h"
#include "gamemodes/memorymanagerxbox.h"

#include "cg1/wstring.h"
#include "core/textbank.h"
#include <math.h>

// The file's own constants, in the game's order.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants13(float r) { return r * krWorldTimeValue40; }

// The file's own data. It must stand in front of the code: that decides where its texts lie in memory.
// English praise texts, four grades each for jumps, drifts, driving in the oncoming lane and near misses. Nothing reads them; the retail
// game shows texts of the language file instead.
extern class CSaveGame g_saveGame;                       // 0x00420C88 game/savegame.cpp
extern char *g_slotData;
char *g_slotData = (char *)&g_saveGame;                  // 0x003C838C (read in profile/profiles.cpp and game/gameobj.cpp)
const char *g_praiseTexts[4][4] = {                      // 0x003C8390
    { "GOOD AIR!", "GREAT AIR!", "FANTASTIC AIR!", "AWESOME AIR!" },
    { "GOOD DRIFT!", "GREAT DRIFT!", "FANTASTIC DRIFT!", "AWESOME DRIFT!" },
    { "GOOD ONCOMING!", "GREAT ONCOMING!", "FANTASTIC ONCOMING!", "AWESOME ONCOMING!" },
    { "GOOD NEAR MISS!", "GREAT NEAR MISS!", "FANTASTIC NEAR MISS!", "AWESOME NEAR MISS!" },
};
int g_showCrashText = 1;                                 // 0x003C83D0 nothing reads it (the PS2 prototype's name)

// FUNCTION: 0x00019fb0 ?IsNearZero@@YA_NM@Z
HEADER_INLINE(bool IsNearZero(float x))

// FUNCTION: 0x00019fe0
void CB3OnePlayerStage::Construct()
{
    reset = true;
    mode = 0;
    owner = 0;
}

// FUNCTION: 0x0001a000 ?Prepare@CB3OnePlayerStage@@
// Sets the race up: the set-up of the cars, the player's pad, one view, the HUD for one player. False for the first two frames, until
// the memory manager has taken back the memory of the stage before (m_modeHold). The flag `raceStarted` must stay.
// g_player1LastInputTime is the same field as CViewSlot::m_lastInputTime.
bool CB3OnePlayerStage::Prepare()
{
    g_onlineStage = false;
    bool raceStarted = false;
    if (g_memoryManager.m_modeHold <= 0) {
        if (g_memoryManager.mode != MEMMODE_RACE)
            g_memoryManager.mode = MEMMODE_RACE;
        if (!CStageBase::Prepare())
            return false;
        raceStarted = true;
    }
    if (!raceStarted)
        return false;
    g_racePad = &g_game.input.pads[g_game.input.padOfPlayer[g_raceLocalPlayer]];
    g_player1Active = true;
    g_player1LastInputTime = g_timeNow;
    g_player2Active = false;
    g_graphicsManager.SetView(0);
    int layout = mode->GetHUDType();
    g_hudManager.players[0].rectMin.x = kThirty;
    g_hudManager.players[0].rectMin.y = 22.0f;
    g_hudManager.players[0].rectMax.x = g_hudSafeRight;
    g_hudManager.players[0].rectMax.y = g_hudSafeBottom;
    g_hudManager.hudLayout = layout;
    g_hudManager.numViews = 1;
    g_audioNumPlayers = 1;
    g_hudManager.players[1].rectMin.x = 0.0f;
    g_hudManager.players[1].rectMin.y = 0.0f;
    g_hudManager.players[1].rectMax.x = 0.0f;
    g_hudManager.players[1].rectMax.y = 0.0f;
    g_initialMenuState = kMenuStateMainMenu;
    g_frameTimerMode = TIMERMODE_FIXED;
    return true;
}

// FUNCTION: 0x0001a130
// One step of the race. While the player crashes the game asks for 30 pictures a second instead of 60 (g_halfRateRequest; the timer
// mode is TIMERMODE_FIXED then, TIMERMODE_CATCH_UP after the crash). The cameras (g_app.camerasRun: the picture is not held) come last.
void CB3OnePlayerStage::Update()
{
    if (g_app.running) {
        if (mode)
            mode->Update();
        if (owner)
            owner->Update();
        if (mode->HasStageFinished())
            g_game.state = GAMESTATE_START_REPLAY;
        if (g_player1Crashing) {
            if (!g_halfRateOn) {
                g_frameTimerMode = TIMERMODE_FIXED;
                g_halfRateRequest = true;
            }
        } else if (g_halfRateOn) {
            g_frameTimerMode = TIMERMODE_CATCH_UP;
            g_halfRateRequest = false;
        }
    }
    g_hudManager.Update(g_timeStep);
    if (g_app.camerasRun)
        mode->UpdateCameras();
}

// The factors from the 640x480 layout to the screen. Both numbers must be read before either is multiplied.
static __forceinline CVec2 RaceMsgScreenScale()
{
    CVec2 r;
    r.x = (float)g_graphicsManager.m_width;
    r.y = (float)g_graphicsManager.m_height;
    r.x *= 0.0015625f;                              // 1 / 640
    r.y *= 0.0020833334f;                           // 1 / 480
    return r;
}

// The head of a CHudSprite handed to its draw callback (as SPromptQuad in boardinput.cpp).
struct SRaceMsgQuad
{
    CVec2 pos;
    CVec2 size;
    CVec4 colour;
};

// A vector, and a vector divided by a number. Both must return by value.
static __forceinline CVec4 RaceMsgVec4(float x, float y, float z, float w)
{
    CVec4 r;
    r.x = x;
    r.y = y;
    r.z = z;
    r.w = w;
    return r;
}
static __forceinline CVec4 RaceMsgDiv(const CVec4 &a, float s)
{
    float divisor = s;
    CVec4 r;
    r.v = _mm_div_ps(a.v, _mm_load1_ps(&divisor));
    return r;
}

// The message colour, a light yellow.
static __forceinline __m128 RaceMsgColour(float alpha)
{
    CVec4 r;
    r.x = 255.0f;
    r.y = 230.0f;
    r.z = 125.0f;
    r.w = alpha;
    return r.v;
}

// ONLY-MATCHING: the call to IntToWStr must stand in a function of its own; all its other callers depend on it.
static __forceinline void RaceMsgDigits(UTF16 *p, unsigned n)
{
    IntToWStr(p, n, 0, 0);
}

// Sets the message's text, place and colour. The order of the parameters and the references must stay.
static __forceinline void RaceMsgPrompt(CHudSprite *spr, const CVec2 &pivot, const CVec4 &tint, float height,
                                        const UTF16 *msg, const CVec2 &pos)
{
    spr->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &tint, PROMPTSTYLE_GOLD, 2, PROMPTTYPE_STILL, height, (const wchar_t *)msg, 0, 3.402823466e+38f);
}

// FUNCTION: 0x0001a1e0 DrawRaceMessages
// The message in the middle of the screen at the start of a race: the digits of the countdown, or in the modes with a rolling start
// (offline races and road rages) no countdown but "Get Ready!", which appears 1.2 s before the start and fades in for 0.95 s; then
// "GO" for one second. Laid out for 640x480 at (centre, 180) and drawn at once, scaled to the screen.
void DrawRaceMessages(CRacer *racer)
{
    UTF16 buf[12] = { 0 };
    CVec4 colour;   // 0 to 255 until the end
    const UTF16 *msg;
    float height = 60.0f;
    if (!g_game.current->mode->HasRollingStart() && racer->progress.startTime >= g_worldTime) {
        int n = (int)ceil((double)(racer->progress.startTime - g_worldTime));
        UTF16 *p = buf;
        if (n < 0) {
            buf[0] = g_minusSign;
            n = -n;
            p = buf + 1;
        }
        RaceMsgDigits(p, (unsigned)n);
        msg = buf;
        colour.v = RaceMsgColour(255.0f);
    } else {
        float d;
        if (g_game.current->mode->HasRollingStart() && (d = racer->progress.startTime - g_worldTime) <= 1.2f && d >= 0.0f) {
            height = 50.0f;
            float a = (1.2f - d) * 1.0526316f;                  // 1 / 0.95 s
            msg = (const UTF16 *)g_textBank->strings[TEXT_GET_READY];
            if (a > 1.0f)
                a = 1.0f;
            colour.v = RaceMsgColour(a * 255.0f);
        } else {
            colour.v = RaceMsgColour(255.0f);
            d = g_worldTime - racer->progress.startTime;
            if (!(d < 1.0f && d >= 0.0f))
                return;
            msg = (const UTF16 *)g_textBank->strings[TEXT_GO];
        }
        if (msg == 0)
            return;
    }
    if (*msg == 0)
        return;
    CVec4 unit = RaceMsgDiv(RaceMsgVec4(1.0f, 1.0f, 1.0f, 1.0f), 255.0f);
    CHudSprite spr;
    CVec2 scale = RaceMsgScreenScale();
    RaceMsgPrompt(&spr, CVec2(0.5f, 0.0f), colour * unit, height, msg,
                  CVec2((float)(g_graphicsManager.m_displayWidth - g_graphicsManager.m_safeAreaLeft - g_graphicsManager.m_safeAreaRight) * 0.5f,
                        180.0f));
    SRaceMsgQuad tmp;
    tmp.pos = spr.pos;
    tmp.size = spr.size;
    tmp.colour = spr.colour;
    tmp.size.x = tmp.size.x * scale.x;
    tmp.size.y = tmp.size.y * scale.y;
    spr.draw((CHudSprite *)&tmp, &spr.u);
}

// ONLY-MATCHING: gives 0x1A590 its 16-byte aligned stack. Must be a function of its own, not a CVec4 in the body.
static __forceinline void WorldTimeAlign16()
{
    CVec4 aligned16;        // leaves no code
    (void)aligned16;
}

// FUNCTION: 0x0001a590
// Debug text "World Time ..." near the top of the screen, shown while the developers' pause (CAppState::pauseLatched) holds the game.
void DrawWorldTime()
{
    WorldTimeAlign16();
    float colour[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    float sx = (float)((int *)&g_graphicsManager)[0] * 0.0015625f;
    float sy = (float)((int *)&g_graphicsManager)[1] * 0.00208333344f;
    float size = sy * kThirty;
    char text[256];
    wchar_t wtext[256];
    sprintf(text, "World Time %.5f", (double)g_worldTime);
    Utf8ToUnicode(text, (UTF16 *)wtext, 256);
    float y = sy * 50.0f;
    float x = sx * k320 - HudFontTextWidth(g_graphicsManager.m_font, (const unsigned short *)wtext) * size * 0.5f;
    DrawFontString(g_graphicsManager.m_font, wtext, x, y, size, colour);
}

// FUNCTION: 0x0001a6a0
// Draws one frame of the race: the world (RenderOneView draws the whole of it), then the HUD and the start messages, unless a screen of the
// menus is open. No start message while the player crashes or a takedown is shown, no HUD in a replay. The locals `camera` and
// `currentMode` must stay.
void CB3OnePlayerStage::Render()
{
    CONV_ALIGN_NEED();
    CViewCamera *camera = &g_viewCamera;
    camera->Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
    UpdateBoostEffects(g_raceState.racerPool, camera, &g_boostEffectView);
    g_world.RenderOneView();
    CB3StageLogic *currentMode = mode;
    bool takedownShown;
    if (currentMode && currentMode->IsUsingTakedownCamera(0))
        takedownShown = true;
    else
        takedownShown = false;
    g_graphicsManager.StartView(0);
    if (g_player1Crashing || takedownShown) {
        if (!g_frontEndShared.m_screen && !g_replayPlaying) {
            Begin2D();
            HudFlush(0);
            if (g_app.pauseLatched)
                DrawWorldTime();
            if (g_2dBatchCount > 0)
                Flush2D();
            End2D();
            g_hudManager.Render();
        }
    } else if (!g_frontEndShared.m_screen) {
        if (g_replayPlaying) {
            Begin2D();
            HudFlush(0);
            DrawRaceMessages(g_raceState.racerPool);
            if (g_2dBatchCount > 0)
                Flush2D();
            End2D();
        } else {
            g_hudManager.Render();
            Begin2D();
            HudFlush(0);
            DrawRaceMessages(g_raceState.racerPool);
            if (g_app.pauseLatched)
                DrawWorldTime();
            if (g_2dBatchCount > 0)
                Flush2D();
            End2D();
        }
    }
    RwCameraEndUpdate(g_graphicsManager.m_currentView->m_camera);
    g_graphicsManager.m_currentView = 0;
    g_graphicsManager.m_currentBlurView = 0;
}

// FUNCTION: 0x0001a830
// The race is left. In the menus both pads count again, and the memory stays reserved for two more frames.
void CB3OnePlayerStage::Release()
{
    reset = true;
    if (owner)
        owner->Release();
    if (mode)
        mode->Release();
    float now = g_timeNow;
    g_player1Active = true;
    g_player2Active = true;
    g_frameTimerMode = TIMERMODE_CATCH_UP;
    g_replayRunning = false;
    g_player1LastInputTime = now;
    g_player2LastInputTime = now;
    g_halfRateRequest = false;
    g_memoryManager.m_modeHold = 2;
}

// FUNCTION: 0x0001a8b0
bool CRaceStage::StartReplay()
{
    if (mode->StartReplay()) {
        g_replayRunning = true;
        return true;
    }
    return false;
}

// FUNCTION: 0x0001a8d0
int CRaceStage::GetNumLaps()
{
    int laps = 0;
    if (g_gameDataLoaded)
        laps = g_currentEvent->m_numLaps;
    return laps;
}
