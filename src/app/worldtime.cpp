// The race tasks (provisional name worldtime.cpp; config/tu_split.csv tu 18, 0x19FB0-0x1AF30,
// vtables 0x3A9ACC and 0x3A9E5C): the single-player race task, the online race task and their
// base class's shared slots. include/app/racetask.h describes the classes.
//
// The module starts with the out-of-line copy of core/maths.h's IsNearZero (0x19FB0).
#include "core/conv.h"
#include "core/rdataconst.h"
#include "net/sessionhost.h"         // IsSessionHost (esc41)
#include "core/defs.h"
#include "core/maths.h"
#include "app/racetask.h"
#include "app/appstate.h"
#include "hud/hudwidget.h"
#include "render/graphicsmgr.h"
#include "cg1/viewcamera.h"
#include "app/feloader.h"
#include "net/netsession_min.h"
#include "audio/soundmgr.h"
#include "cg1/netclock.h"
#include "frontend/online/onlinefe.h"
#include <stdio.h>
#include "cg1/fenode.h"
#include "cg1/unicode.h"
#include "core/vec4.h"
#include "frontend/feicons.h"
#include "debug/entitymgr.h"
#include "frontend/menuflow.h"
#include "gamemodes/modec.h"

// FUNCTION: 0x00019fb0 ?IsNearZero@@YA_NM@Z
HEADER_INLINE(bool IsNearZero(float x))

// FUNCTION: 0x00019fe0
void CB3OnePlayerStage::Reset()
{
    reset = true;
    mode = 0;
    owner = 0;
}

// FUNCTION: 0x0001a000 ?Start@CB3OnePlayerStage@@  (NONMATCHING: block order only; the game places the `g_raceStartDelay > 0` return after the StartRace failure return. if/goto/nesting/inline-helper shapes tried; esc33: `if (delay <= 0) {..} else return false;` (the 0x12790 fix) moves the delay return to the function end, past the body; goto-fail for one or both returns, result variable, do/while(0)+break, four inline RaceBegin helper shapes, StartRace result local: 15-61 lines. One goto label for both returns gives one block with EBX pushed at entry; the game has two copies (StartRace path without xor) with the delay copy placed second; sv21_07 also tried: `bool ok = StartRace(); if (!ok) return ok;` flat/nested (same 28), ok-flag set in if/else then one test, goto fail/run labels in game block order, `||`/`&&` with comma-expr owner fix, g_fe store duplicated into both arms: none better; best score 28)
bool CB3OnePlayerStage::Start()
{
    g_fe_5A3759 = false;
    if (g_raceStartDelay > 0)
        return false;
    if (g_localOwnerId != 1)
        g_localOwnerId = 1;
    if (!StartRace())
        return false;
    g_racePad = &g_game.input.pads[g_game.input.padOfPlayer[g_raceLocalPlayer]];
    g_raceViewReset = true;
    g_raceStartTime = g_timeNow;
    g_raceViewFlag = false;
    g_graphicsManager.SetView(0);
    int layout = mode->HudLayout();
    g_hudManager.players[0].rectMin.x = g_k3A7964;
    g_hudManager.players[0].rectMin.y = 22.0f;
    g_hudManager.players[0].rectMax.x = g_hudSafeRight;
    g_hudManager.players[0].rectMax.y = g_hudSafeBottom;
    g_hudManager.m_174 = layout;
    g_hudManager.layoutMode = 1;
    g_40E128 = 1;
    g_hudManager.players[1].rectMin.x = 0.0f;
    g_hudManager.players[1].rectMin.y = 0.0f;
    g_hudManager.players[1].rectMax.x = 0.0f;
    g_hudManager.players[1].rectMax.y = 0.0f;
    g_raceMusicId = 0x94413FC035B0F871ui64;
    g_race2E1F0 = 0;
    return true;
}

// FUNCTION: 0x0001a130
void CB3OnePlayerStage::Update()
{
    if (g_app.paused) {
        if (mode)
            mode->Update();
        if (owner)
            owner->Slot4();
        if (mode->WantsExit())
            g_game.state = 12;
        if (g_hudHidden) {
            if (!g_race2E1EE) {
                g_race2E1F0 = 0;
                g_race2E1ED = true;
            }
        } else if (g_race2E1EE) {
            g_race2E1F0 = 1;
            g_race2E1ED = false;
        }
    }
    g_hudManager.Update(g_timeStep);
    if (g_app.showA)
        mode->Render();
}

// FUNCTION: 0x0001a590
// Debug overlay: "World Time %.5f" centred near the top of the screen (640x480 reference layout).
void DrawWorldTime()
{
    CVec4 aligned16;        // deleted: gives the game's `and esp,-16` frame
    (void)aligned16;
    float colour[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    float sx = (float)((int *)&g_graphicsManager)[0] * 0.0015625f;
    float sy = (float)((int *)&g_graphicsManager)[1] * 0.00208333344f;
    float size = sy * g_k3A7964;
    char text[256];
    wchar_t wtext[256];
    sprintf(text, "World Time %.5f", (double)g_worldTime);
    Utf8ToUnicode(text, (UTF16 *)wtext, 256);
    float y = sy * 50.0f;
    float x = sx * g_k396EB0 - HudFontTextWidth(g_font, (const unsigned short *)wtext) * size * 0.5f;
    DrawFontString(g_font, wtext, x, y, size, colour);
}

// FUNCTION: 0x0001a6a0  (NONMATCHING: the `and esp,-8` frame now matches (esc5 R7b: a provider of four aligned objects: CONV_ALIGN_NEED plus the camera/boost/entity callees, ALIGN_NEED in their stand-ins); DrawRaceMessages now takes racer in EAX as the game; left: the game reuses EDI (&g_viewCamera) for UpdateBoostEffects' camera (mov ebx,edi) and loads mode into ECX, ours rematerialises the constant and uses EAX; tried: fixing DrawRaceMessages' entry 28->26; suspect: a camera pointer local or SetupBoostFx stand-in convention; best score 26)
void CB3OnePlayerStage::Render()
{
    CONV_ALIGN_NEED();
    g_viewCamera.Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
    UpdateBoostEffects(g_raceState.racerPool, &g_viewCamera, &g_boostEffectView);
    g_world.BeginFrame();
    bool paused;
    if (mode && mode->IsPaused(0))
        paused = true;
    else
        paused = false;
    g_graphicsManager.RenderWater(0);
    if (g_hudHidden || paused) {
        if (!g_feCurrentScreen && !g_752D33) {
            HudBeginBatch();
            HudFlush(0);
            if (g_app.pauseLatched)
                DrawWorldTime();
            if (g_2dBatchCount > 0)
                Flush2D();
            HudEndBatch();
            g_hudManager.Render();
        }
    } else if (!g_feCurrentScreen) {
        if (g_752D33) {
            HudBeginBatch();
            HudFlush(0);
            DrawRaceMessages(g_raceState.racerPool);
            if (g_2dBatchCount > 0)
                Flush2D();
            HudEndBatch();
        } else {
            g_hudManager.Render();
            HudBeginBatch();
            HudFlush(0);
            DrawRaceMessages(g_raceState.racerPool);
            if (g_app.pauseLatched)
                DrawWorldTime();
            if (g_2dBatchCount > 0)
                Flush2D();
            HudEndBatch();
        }
    }
    RwCameraEndUpdate(g_currentView->m_camera);
    g_currentView = 0;
    g_currentView2 = 0;
}

// FUNCTION: 0x0001a830
void CB3OnePlayerStage::Stop()
{
    reset = true;
    if (owner)
        owner->Slot2();
    if (mode)
        mode->Stop();
    float now = g_timeNow;
    g_raceViewReset = true;
    g_raceViewFlag = true;
    g_race2E1F0 = 1;
    g_raceOver = false;
    g_raceStartTime = now;
    g_raceStartTime2 = now;
    g_race2E1ED = false;
    g_raceStartDelay = 2;
}

// FUNCTION: 0x0001a8b0
bool CTaskLink::IsFinished()
{
    if (mode->IsFinished()) {
        g_raceOver = true;
        return true;
    }
    return false;
}

// FUNCTION: 0x0001a8d0
int CTaskLink::GetLapCount()
{
    int laps = 0;
    if (g_735520)
        laps = g_735524->laps;
    return laps;
}

// FUNCTION: 0x0001a8f0 ?GetPlayerCar@CCarMgr@@
HEADER_INLINE(CPlayerCar *CCarMgr::GetPlayerCar(int player))

// FUNCTION: 0x0001a910
void CB3OnlineStage::Reset()
{
    reset = true;
    mode = 0;
    owner = 0;
    step = 1;
}

// The racers the online start-up links to the net players: CPlayerCar-sized objects (0x1AB0 bytes)
// at 0x0074A7C0 (the storage after g_raceState.aiDrivers, which the front-end calls g_feShowCars[5]).
struct CNetRaceCar
{
    char  pad[0x1A98];
    void *ai;                           // +0x1A98 (back link to the net player)
    char  pad1a9c[0x1AB0 - 0x1A9C];
};
extern CNetRaceCar g_netRaceCars[];     // 0x0074A7C0

// FUNCTION: 0x0001a930 ?Start@CB3OnlineStage@@UAE_NXZ (NONMATCHING: the body follows the game (cases 1-6 fall through, buddy login, race view set-up) but the game's switch has a 24-entry byte table (cmp 0x17; labels 7..0x18 map to the default block; ours folds them into default: cmp 5), `this` lives in ESI (ours EBX), the `g_raceStartDelay > 0` return is placed after the StartRace failure return (as CB3OnePlayerStage::Start 0x1A000) and the store order of the case-1 flags differs; the switch now lowers to the game's `cmp 0x17` byte table because cases 7..24 and default all `goto dflt;` into one shared body (56, was 76); the car slot is indexed per iteration `&g_netRaceCars[i]` (50); the delay return is a goto to a shared `noStart: return false;` at the end (no change). Still differs: the delay-false tail (game puts `xor al,al` at the end, ours inlines it at the top: `jle +0x1a` vs `jg +0x39`), the case-6 buddy-login store `mov [0x57c29c],5` (game immediate, ours a register), and the case-1 loop-guard order. tried: case 7..24 labels before default, car pointer walk, hoisted m_numPlayers (154), whole body inside `if (delay <= 0)` (81), StartRace nested in one if (115), int noHost (159); suspect: the early-return tail placement and the FeBuddyLogin inline's constant store; best score 50)
// Start-up state machine (step 1..6 fall through one another, anything else finishes): link the
// net players to cars, sort the players, log the buddy client in, then the race view set-up of
// CB3OnePlayerStage::Start.
bool CB3OnlineStage::Start()
{
    if (g_raceStartDelay > 0)
        goto noStart;
    if (g_localOwnerId != 1)
        g_localOwnerId = 1;
    if (!StartRace())
        return false;
    switch (step) {
    case 1: {
        g_menuFlow.m_state630.m_81 = true;
        g_menuFlow.m_state630.m_82 = true;
        g_raceMusicId = 0x94413E09C8514CA1ui64;
        g_fe_5A3759 = true;
        g_fe_5A375A = false;
        bool noHost = false;
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            CNetPlayer *player = g_netSession.m_players[i];
            if (!player) {
                g_netSession.m_active = true;
                noHost = true;
            } else {
                CNetRaceCar *slot = &g_netRaceCars[i];
                CNetRaceCar *car = noHost ? slot - 1 : slot;
                if (((CTaskLink *)g_game.current)->mode->ReplayType() != 3) {
                    player->m_race = (CNetRaceState *)car;
                    car->ai = player;
                }
            }
        }
        g_netSession.SortPlayerIds();
        step = 2;
    }
    case 2:
        *(int *)((char *)this + 0x1C8) = 0;
        step = 3;
    case 3:
        step = 4;
    case 4:
        step = 5;
    case 5:
        step = 6;
    case 6:
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            if (g_netSession.m_players[i])
                g_netSession.m_players[i]->m_5D4 = 1;
        }
        FeBuddyLogin(&g_buddyClient);
        step = 7;
        g_5A3718 = 0.0f;
        goto dflt;
    case 7: case 8: case 9: case 10: case 11: case 12: case 13: case 14: case 15:
    case 16: case 17: case 18: case 19: case 20: case 21: case 22: case 23: case 24:
        goto dflt;
    default:
    dflt:
        g_netSession.Func_FCB90();
        g_racePad = &g_game.input.pads[g_game.input.padOfPlayer[g_raceLocalPlayer]];
        g_raceViewReset = true;
        g_raceStartTime = g_audioTime;
        g_raceViewFlag = false;
        g_graphicsManager.SetView(0);
        int layout = mode->HudLayout();
        g_hudManager.players[0].rectMin.x = g_k3A7964;
        g_hudManager.players[0].rectMin.y = 22.0f;
        g_hudManager.players[0].rectMax.x = g_hudSafeRight;
        g_hudManager.players[0].rectMax.y = g_hudSafeBottom;
        g_hudManager.m_174 = layout;
        g_hudManager.layoutMode = 1;
        g_40E128 = 1;
        g_hudManager.players[1].rectMin.x = 0.0f;
        g_hudManager.players[1].rectMin.y = 0.0f;
        g_hudManager.players[1].rectMax.x = 0.0f;
        g_hudManager.players[1].rectMax.y = 0.0f;
        step = 0x17;
        return true;
    }
noStart:
    return false;
}

// FUNCTION: 0x0001adf0 ?Stop@CB3OnlineStage@@UAEXXZ
void CB3OnlineStage::Stop()
{
    reset = true;
    if (owner)
        owner->Slot2();
    if (mode)
        mode->Stop();
    CLobbyClient *lobby = &g_netSession.m_lobby;
    CNetMsgPairTable *pairTable = (CNetMsgPairTable *)((char *)&g_netSession + 0x30D90);
    SNetMsgPair *pair = (SNetMsgPair *)((char *)&g_netSession + 0x30D10);
    if ((lobby->IsConnected() || g_fe_5A3759) && IsSessionHost(lobby))
        pairTable->UnregisterAll();
    else
        pair->Func_1B88F0();
    float now = g_audioTime;
    g_fe_5A3759 = false;
    g_fe_5A375A = true;
    g_raceViewReset = true;
    g_raceStartTime = now;
    g_raceViewFlag = true;
    g_raceStartTime2 = now;
    for (char *p = (char *)&g_netSession + 0xA034; (int)p < (int)&g_netSession + 0x30DB4; p += 0x4DB0)
        *p = 0;
    step = 0x18;
    g_race2E1F0 = 1;
    FeBuddyLogin(&g_buddyClient);
    g_raceStartDelay = 2;
}

// FUNCTION: 0x0001ac30
void CB3OnlineStage::Update()
{
    if (g_app.paused) {
        if (mode)
            mode->Update();
        if (owner)
            owner->Slot4();
        if (mode->WantsExit() && g_game.mode == 5) {
            g_game.thing = &g_frontEnd;
            g_game.state = 6;
        }
        g_hudManager.Update(g_timeStep);
        if (mode != (CTaskMode *)g_modeA && mode != (CTaskMode *)g_modeB) {
            if (g_hudHidden) {
                if (!g_race2E1EE)
                    g_race2E1ED = true;
            } else if (g_race2E1EE) {
                g_race2E1ED = false;
            }
        }
    }
    if (g_app.showA)
        mode->Render();
}

// FUNCTION: 0x0001ad00
// (esc101: matches with SetupBoostFx declared (view, racer, fx), the sv66_09 fix: all 4 game call sites set up
// EAX=racer before EBX=view, i.e. view is declared first.)
void CB3OnlineStage::Render()
{
    CONV_ALIGN_NEED();
    CViewCamera *camera = &g_viewCamera;
    camera->Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
    UpdateBoostEffects(g_raceState.racerPool, camera, &g_boostEffectView);
    g_world.BeginFrame();
    g_graphicsManager.RenderWater(0);
    if (g_hudHidden) {
        if (!g_feCurrentScreen && !g_752D33)
            g_hudManager.Render();
    } else if (!g_feCurrentScreen) {
        if (!g_752D33)
            g_hudManager.Render();
        HudBeginBatch();
        HudFlush(0);
        DrawRaceMessages(g_raceState.racerPool);
        if (g_2dBatchCount > 0)
            Flush2D();
        HudEndBatch();
    }
    RwCameraEndUpdate(g_currentView->m_camera);
    g_currentView = 0;
    g_currentView2 = 0;
}

// FUNCTION: 0x0001af20
void CB3OnlineStage::Slot7()
{
    step = 0x19;
}

// FUNCTION: 0x0001af30 ?GetLapCount@CB3OnlineStage@@UAEHXZ
// Slot 6. The split put it at the head of profile_001.cpp (p142_tiny filed it there on a view
// class); it is the last of CB3OnlineStage's methods, which all sit in this TU (0x1A910-0x1AF30).
int CB3OnlineStage::GetLapCount() { return m_lapCount; }

// The start countdown and the GO message (MVP draft from mvploop44, now harness-visible)
#include "cg1/wstring.h"
#include "core/textbank.h"
#include <math.h>

// FUNCTION: 0x0001a1e0 DrawRaceMessages (NONMATCHING ~185 diff lines: same
// branches, constants and calls; racer now arrives in EAX->ESI as in the game (field and mode re-read after the vcall, buf = {0}), frame 0xB8 (ours 0xD8: the
// UTF16 buf sits at [esp+0x34], unaligned, in the game), the g_game.current load is hoisted ahead of the zeroing; not tuned)
// The centred race message of player `racer`: the countdown digits (255,230,125) while the race
// start time is ahead (and the mode does not use a rolling start, slot 46), text 0x4A5 fading in over
// the last 1.2 s of a rolling start (50 high), and text 0x4A3 (GO) for one second after the start.
// Laid out as a prompt sprite 60 high at (centre, 180) and drawn at once through its draw callback,
// scaled from 640x480 to the screen.
void DrawRaceMessages(CRacer *racer)
{
    UTF16 buf[12] = { 0 };
    float height = 60.0f;
    float alpha = 255.0f;
    const UTF16 *msg;
#define start (*(float *)((char *)racer + 0x1350))
    if (!((CTaskLink *)g_game.current)->mode->CanRestart() && start >= g_worldTime) {
        int n = (int)ceil((double)(start - g_worldTime));
        UTF16 *p = buf;
        if (n < 0) {
            buf[0] = g_minusSign;
            n = -n;
            p = buf + 1;
        }
        IntToWStr(p, (unsigned)n, 0, 0);
        msg = buf;
    } else {
        float now = g_worldTime;
        float d = start - now;
        if (((CTaskLink *)g_game.current)->mode->CanRestart() && d <= 1.2f && d >= 0.0f) {
            msg = (const UTF16 *)g_textBank->strings[0x4A5];
            height = 50.0f;
            float a = (1.2f - d) * 1.0526316f;
            if (a > 1.0f)
                a = 1.0f;
            alpha = a * 255.0f;
        } else {
            d = now - start;
            if (!(d < 1.0f) || d < 0.0f)
                return;
            msg = (const UTF16 *)g_textBank->strings[0x4A3];
        }
        if (msg == 0)
            return;
    }
#undef start
    if (*msg == 0)
        return;
    CVec4 colour;
    colour.x = 255.0f / 255.0f;
    colour.y = 230.0f / 255.0f;
    colour.z = 125.0f / 255.0f;
    colour.w = alpha / 255.0f;
    CVec2 pos((float)(g_graphicsManager.m_displayWidth - g_graphicsManager.m_9b4 - g_graphicsManager.m_9b0) * 0.5f,
              180.0f);
    CVec2 pivot(0.5f, 0.0f);
    CHudSprite spr;
    spr.SetPromptText(g_font, (const wchar_t *)msg, &pos, &pivot, &colour, 1, 2, 0, height, 0, 3.402823466e+38f);
    CHudSprite tmp;
    tmp.pos = spr.pos;
    tmp.size.x = spr.size.x * ((float)g_graphicsManager.m_width * 0.0015625f);
    tmp.size.y = spr.size.y * ((float)g_graphicsManager.m_height * 0.0020833334f);
    tmp.colour = spr.colour;
    spr.draw(&tmp, &spr.u);
}
