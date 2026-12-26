// The race tasks (provisional name worldtime.cpp; config/tu_split.csv tu 18, 0x19FB0-0x1AF30,
// vtables 0x3A9ACC and 0x3A9E5C): the single-player race task, the online race task and their
// base class's shared slots. include/app/racetask.h describes the classes.
//
// The module starts with the out-of-line copy of core/maths.h's IsNearZero (0x19FB0).
#include "core/inobject.h"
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
#include "gamemodes/statustable_aae48.h"

// FUNCTION: 0x00019fb0 ?IsNearZero@@YA_NM@Z
HEADER_INLINE(bool IsNearZero(float x))

// FUNCTION: 0x00019fe0
void CB3OnePlayerStage::Reset()
{
    reset = true;
    mode = 0;
    owner = 0;
}

// FUNCTION: 0x0001a000 ?Start@CB3OnePlayerStage@@  (matched via a `bool raceStarted` flag set inside `if (delay <= 0)` and tested after it: the delay return then lands after the StartRace failure return)
bool CB3OnePlayerStage::Start()
{
    g_fe_5A3759 = false;
    bool raceStarted = false;
    if (g_statusTable.m_modeHold <= 0) {
        if (g_statusTable.mode != 1)
            g_statusTable.mode = 1;
        if (!CTaskLink::Start())
            return false;
        raceStarted = true;
    }
    if (!raceStarted)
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

// esc593: the game's `and esp,-16` frame of 0x1A590 from a call-free forceinline helper, not a dead CVec4 in
// the body (an __m128 holder in the whole program, esc591's 0x828F0 rule).
static __forceinline void WorldTimeAlign16()
{
    CVec4 aligned16;        // deleted: gives the game's `and esp,-16` frame
    (void)aligned16;
}

// FUNCTION: 0x0001a590
// Debug overlay: "World Time %.5f" centred near the top of the screen (640x480 reference layout).
void DrawWorldTime()
{
    WorldTimeAlign16();
    float colour[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    float sx = (float)((int *)&g_graphicsManager)[0] * 0.0015625f;
    float sy = (float)((int *)&g_graphicsManager)[1] * 0.00208333344f;
    float size = sy * g_k3A7964;
    char text[256];
    wchar_t wtext[256];
    sprintf(text, "World Time %.5f", (double)g_worldTime);
    Utf8ToUnicode(text, (UTF16 *)wtext, 256);
    float y = sy * 50.0f;
    float x = sx * g_k396EB0 - HudFontTextWidth(g_graphicsManager.m_font, (const unsigned short *)wtext) * size * 0.5f;
    DrawFontString(g_graphicsManager.m_font, wtext, x, y, size, colour);
}

// FUNCTION: 0x0001a6a0  (matched with a `CViewCamera *camera = &g_viewCamera` local (EDI reused for UpdateBoostEffects' camera) and a `CTaskMode *currentMode = mode` local; CONV_ALIGN_NEED gives the `and esp,-8` frame)
void CB3OnePlayerStage::Render()
{
    CONV_ALIGN_NEED();
    CViewCamera *camera = &g_viewCamera;
    camera->Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
    UpdateBoostEffects(g_raceState.racerPool, camera, &g_boostEffectView);
    g_world.BeginFrame();
    CTaskMode *currentMode = mode;
    bool paused;
    if (currentMode && currentMode->IsPaused(0))
        paused = true;
    else
        paused = false;
    g_graphicsManager.RenderWater(0);
    if (g_hudHidden || paused) {
        if (!g_feFade.m_screen && !g_noFrontEndReturn) {
            HudBeginBatch();
            HudFlush(0);
            if (g_app.pauseLatched)
                DrawWorldTime();
            if (g_2dBatchCount > 0)
                Flush2D();
            HudEndBatch();
            g_hudManager.Render();
        }
    } else if (!g_feFade.m_screen) {
        if (g_noFrontEndReturn) {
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
    RwCameraEndUpdate(g_graphicsManager.m_currentView->m_camera);
    g_graphicsManager.m_currentView = 0;
    g_graphicsManager.m_currentView2 = 0;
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
    g_statusTable.m_modeHold = 2;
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
#define g_netRaceCars IN_OBJECT(g_world, 0x13bdc0, CNetRaceCar (*)[])  // 0x0074A7C0

// FUNCTION: 0x0001a930 ?Start@CB3OnlineStage@@UAE_NXZ (matched: `bool started` flag like CB3OnePlayerStage::Start, case 24 shares case 1, cases 7..23 and default `goto dflt`, the buddy login written out in case 6, m_174 stored after g_40E128)
// Start-up state machine (step 1..6 fall through one another, anything else finishes): link the
// net players to cars, sort the players, log the buddy client in, then the race view set-up of
// CB3OnePlayerStage::Start.
bool CB3OnlineStage::Start()
{
    bool started = false;
    if (g_statusTable.m_modeHold <= 0) {
        if (g_statusTable.mode != 1)
            g_statusTable.mode = 1;
        if (!CTaskLink::Start())
            return false;
        started = true;
    }
    if (!started)
        return false;
    switch (step) {
    case 1:
    case 24: {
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
        if (g_buddyClient.m_state != BUDDYSTATE_6) {
            g_buddyClient.m_state = (EBuddyState)5;
            BuddyApiLogin(g_buddyClient.m_ref, g_buddyClient.m_password, g_buddyClient.m_locale);
            BuddyApiPresence(g_buddyClient.m_ref, 5, g_buddyClient.m_presence, g_buddyClient.m_user, 0);
        }
        step = 7;
        g_5A3718 = 0.0f;
        goto dflt;
    case 7: case 8: case 9: case 10: case 11: case 12: case 13: case 14: case 15:
    case 16: case 17: case 18: case 19: case 20: case 21: case 22: case 23:
        goto dflt;
    default:
    dflt:
        g_netSession.Func_FCB90();
        g_racePad = &g_game.input.pads[g_game.input.padOfPlayer[g_raceLocalPlayer]];
        g_raceViewReset = true;
        g_raceStartTime = g_audioTime;
        g_raceViewFlag = false;
        g_graphicsManager.SetView(0);
        int hudLayout = mode->HudLayout();
        g_hudManager.players[0].rectMin.x = g_k3A7964;
        g_hudManager.players[0].rectMin.y = 22.0f;
        g_hudManager.players[0].rectMax.x = g_hudSafeRight;
        g_hudManager.players[0].rectMax.y = g_hudSafeBottom;
        g_hudManager.layoutMode = 1;
        g_40E128 = 1;
        g_hudManager.m_174 = hudLayout;
        g_hudManager.players[1].rectMin.x = 0.0f;
        g_hudManager.players[1].rectMin.y = 0.0f;
        g_hudManager.players[1].rectMax.x = 0.0f;
        g_hudManager.players[1].rectMax.y = 0.0f;
        step = 0x17;
        return true;
    }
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
    g_statusTable.m_modeHold = 2;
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
        if (!g_feFade.m_screen && !g_noFrontEndReturn)
            g_hudManager.Render();
    } else if (!g_feFade.m_screen) {
        if (!g_noFrontEndReturn)
            g_hudManager.Render();
        HudBeginBatch();
        HudFlush(0);
        DrawRaceMessages(g_raceState.racerPool);
        if (g_2dBatchCount > 0)
            Flush2D();
        HudEndBatch();
    }
    RwCameraEndUpdate(g_graphicsManager.m_currentView->m_camera);
    g_graphicsManager.m_currentView = 0;
    g_graphicsManager.m_currentView2 = 0;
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

// The 640x480 -> screen scale as a named-result CVec2 (built at [esp+0x20] and copied out through
// EAX/EDX before SetPromptText, 0x1A46D..0x1A497; esc523).
static __forceinline CVec2 RaceMsgScreenScale()
{
    CVec2 r;
    r.x = (float)g_graphicsManager.m_width;
    r.y = (float)g_graphicsManager.m_height;
    r.x *= 0.0015625f;                              // 1 / 640
    r.y *= 0.0020833334f;                           // 1 / 480
    return r;
}

// The head of a CHudSprite handed to its draw callback (as SPromptQuad in C_vt_003ABF04.cpp).
struct SRaceMsgQuad
{
    CVec2 pos;
    CVec2 size;
    CVec4 colour;
};

// A vector and a vector divided by a splat (divps 0x1A45A), both returned by value: the temporaries of
// `RaceMsgDiv(RaceMsgVec4(1, 1, 1, 1), 255)` share the arms' colour slot ([esp+0x10]) and the scale's ([esp+0x20]).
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

// The message colour (255,230,125,alpha) as a named-result CVec4: each arm of the game builds it in
// a slot and loads it into XMM3 (0x1A2CC, 0x1A392, 0x1A3DC), i.e. `colour` itself is a register.
static __forceinline __m128 RaceMsgColour(float alpha)
{
    CVec4 r;
    r.x = 255.0f;
    r.y = 230.0f;
    r.z = 125.0f;
    r.w = alpha;
    return r.v;
}

// esc598: the IntToWStr call goes through a forceinline helper (esc568's wrap rule). Called directly from this
// realign16 body it takes IntToWStr's dst out of EAX for the whole program (sublink string_001 + worldtime: dst on
// the stack; 64 callers, FormatDistance 0x640B0 among them); the game keeps EAX with the same frame.
static __forceinline void RaceMsgDigits(UTF16 *p, unsigned n)
{
    IntToWStr(p, n, 0, 0);
}

// The prompt's position and pivot are expression temporaries in the game (w50b: by-reference parameters, then the
// address, so VC packs their slots).
static __forceinline void RaceMsgPrompt(CHudSprite *spr, const CVec2 &pivot, const CVec4 &tint, float height,
                                        const UTF16 *msg, const CVec2 &pos)
{
    spr->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &tint, 1, 2, 0, height, (const wchar_t *)msg, 0, 3.402823466e+38f);
}

// FUNCTION: 0x0001a1e0 DrawRaceMessages
// h16c 49 -> MATCH: the screen scale is read whole and then scaled (`r.x = w; r.y = h; r.x *= k; r.y *= k2;`: both
// conversions leave before the unit's stores, 49 -> 23), the tint is `colour * unit` (6), and RaceMsgPrompt takes the pivot
// before the tint (0).
// Older notes: h9c 49 unchanged, 88 forms: 46 with r.y stored before r.x in the scale
// helper, not kept because the game stores x first. h5p 149 -> 49: the unit as nested by-value inlines before the sprite and the scale, `unit * colour`, RaceMsgPrompt's parameters reordered (the argument evaluation order places the temporaries), locals declared colour, msg, height. Left: the game converts m_height for the scale before it builds (1,1,1,1), so XMM0 / XMM1 trade places from there on. History: w50i 168 -> 149: the SetPromptText pos / pivot / tint as expression temporaries through RaceMsgPrompt (const-reference parameters): frame 0xB8 = the game's (was 0xD8); left: the (1,1,1,1)/255 divps is computed late (game: before the scale builder; moving the unit above `scale` 172), colour in XMM1 vs the game's XMM3; w49ai: the 0x20 frame difference is slot sharing: in the game the (1,1,1,1) temp is stored at [esp+0x10] (the arms' colour slot, rows +24B..+25D) and the 255 splat source at [esp+0x20] (shared with the scale builder), ours puts them at [esp+0x60..0x6C] / [0x38]; an explicit `{ CVec4 one; ..; unit.v = div }` block around the unit computation does not make them share (168; unit before scale 170), so sequential-block sharing is not triggered for the forceinline helpers' locals; esc523: 361 -> 180: the colour is a register value built per arm
// (RaceMsgColour), scaled by (1,1,1,1)/255 into a separate `tint` object, g_worldTime read after the second CanRestart,
// arm 3's `!(d < 1 && d >= 0)`, the screen scale a named-result CVec2 made before SetPromptText; left: frame 0xD8 vs 0xB8
// (slot sharing of the temporaries), XMM numbering (colour XMM1 vs XMM3); esc435: colour divided by a 255 splat (divps) as the game: 398 -> 361; older: ~185 diff lines: same
// branches, constants and calls; racer now arrives in EAX->ESI as in the game (field and mode re-read after the vcall, buf = {0}), frame 0xB8 (ours 0xD8: the
// UTF16 buf sits at [esp+0x34], unaligned, in the game), the g_game.current load is hoisted ahead of the zeroing; not tuned;
// f13b 180 -> 168: the final size products are `tmp.size * scale` (the game loads scale and multiplies by the tmp field);
// unit before scale as the game orders them: 182 (the (1,1,1,1) temp still gets its own slot 0x60; in the game it
// shares the arms' colour slot 0x10, the 255 shares the scale builder's 0x20 and the scale sits at 0x30/0x34))
// The centred race message of player `racer`: the countdown digits (255,230,125) while the race
// start time is ahead (and the mode does not use a rolling start, slot 46), text 0x4A5 fading in over
// the last 1.2 s of a rolling start (50 high), and text 0x4A3 (GO) for one second after the start.
// Laid out as a prompt sprite 60 high at (centre, 180) and drawn at once through its draw callback,
// scaled from 640x480 to the screen.
void DrawRaceMessages(CRacer *racer)
{
    UTF16 buf[12] = { 0 };
    CVec4 colour;   // esc523: built in each arm (0x1A294, 0x1A35E, 0x1A399), scaled by (1,1,1,1)/255 at the end
    const UTF16 *msg;
    float height = 60.0f;
#define start (*(float *)((char *)racer + 0x1350))
    if (!((CTaskLink *)g_game.current)->mode->CanRestart() && start >= g_worldTime) {
        int n = (int)ceil((double)(start - g_worldTime));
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
        if (((CTaskLink *)g_game.current)->mode->CanRestart() && (d = start - g_worldTime) <= 1.2f && d >= 0.0f) {
            height = 50.0f;
            float a = (1.2f - d) * 1.0526316f;
            msg = (const UTF16 *)g_textBank->strings[0x4A5];
            if (a > 1.0f)
                a = 1.0f;
            colour.v = RaceMsgColour(a * 255.0f);
        } else {
            colour.v = RaceMsgColour(255.0f);
            d = g_worldTime - start;
            if (!(d < 1.0f && d >= 0.0f))
                return;
            msg = (const UTF16 *)g_textBank->strings[0x4A3];
        }
        if (msg == 0)
            return;
    }
#undef start
    if (*msg == 0)
        return;
    CVec4 unit = RaceMsgDiv(RaceMsgVec4(1.0f, 1.0f, 1.0f, 1.0f), 255.0f);
    CHudSprite spr;
    CVec2 scale = RaceMsgScreenScale();
    RaceMsgPrompt(&spr, CVec2(0.5f, 0.0f), colour * unit, height, msg,
                  CVec2((float)(g_graphicsManager.m_displayWidth - g_graphicsManager.m_safeAreaLeft - g_graphicsManager.m_safeAreaRight) * 0.5f,
                        180.0f));
    SRaceMsgQuad tmp;   // 0x20 bytes at [esp+0x50] (the game's frame is 0xB8)
    tmp.pos = spr.pos;
    tmp.size = spr.size;
    tmp.colour = spr.colour;
    tmp.size.x = tmp.size.x * scale.x;
    tmp.size.y = tmp.size.y * scale.y;
    spr.draw((CHudSprite *)&tmp, &spr.u);
}
