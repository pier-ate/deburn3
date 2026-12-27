// The menu flow's award state (CB3AwardPresentationState): after an event it shows, one after the other, what was won: movies,
// unlocked cars, Burnout points, goals.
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
#include "frontend/flow.h"
#include "frontend/posteventpage.h"
#include "frontend/flowscreens.h"
#include "frontend/loadscreen.h"        // g_frontEndRequest
#include "frontend/online/gameoptions.h"                // g_calculatedData
#include "game/eventrequest.h"
#include "game/savegame.h"
#include "gamemodes/savestate.h"
#include "frontend/helpbar.h"
#include "vehicle/netsnapshot.h"
#include <string.h>

// The state (CFlowAwardView below) as FlowRequestState reads it.
struct CFlowCtx2D
{
    char pad00[0x2D];
    bool m_toMainMenu;                          // +0x2D
};

#include "app/feloader.h"
#include "camera/cartables.h"
#include "core/conv.h"
#include "core/textbank.h"
#include "frontend/rewardtext.h"
#include "frontend/fecommon.h"
#include "frontend/screenviews.h"
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"

#include "app/feloader.h"
#include "camera/cartables.h"
#include "core/textbank.h"
#include "frontend/rewardtext.h"
#include "frontend/fecommon.h"
#include "frontend/screenviews.h"
#include "frontend/widgetmgr.h"

// FUNCTION: 0x00064920
// Leaves the award state for the menu state that fits the event: the series, the online menu, two players or one.
void FlowRequestState(CFlowCtx2D *ctx)
{
    if (ctx->m_toMainMenu) {
        g_menuFlow.SetState(kMenuStateMainMenu, 0);
        return;
    }
    if (g_frontEndRequest.m_inSeries) {
        g_menuFlow.SetState(kMenuStateCrashNav, 0);
        return;
    }
    if (g_frontEndRequest.m_online) {
        g_frontEndRequest.m_onlinePending = false;
        g_menuFlow.SetState(kMenuStateOnlineOpenLobby, 0);
        return;
    }
    if (!g_frontEndRequest.m_twoPlayers && !g_frontEndRequest.m_teams && !g_frontEndRequest.m_crashParty) {
        g_menuFlow.SetState(kMenuStateOnePlayerModeSelect, 0x3D);
        return;
    }
    g_menuFlow.SetState(kMenuStateTwoPlayerModeSelect, 0x3D);
}

// The state's own fields (CB3AwardPresentationState keeps them as padding behind CState): a three-way mode and
// the step counter of each mode.
struct CFlowAwardView
{
    char pad00[0x18];
    int  m_mode;                        // +0x18 which step machine runs: 0 = A, 1 = B, 2 = C
    int  m_stepA;                       // +0x1C
    int  m_stepB;                       // +0x20
    int  m_stepC;                       // +0x24
    int  m_item;                          // +0x28
    char m_groupShown;                          // +0x2C
    bool m_toMainMenu;                          // +0x2D
    bool m_done;                          // +0x2E the screens finished
};

// Flags the state polls (not yet in a header).
extern bool g_showAllAwards;                // 0x004A1D44
#define g_raceSetupPlayer IN_OBJECT(g_game, 0x2d0cb, char *)  // 0x004D426B

// The three step machines.
void __stdcall FlowStepA(CB3AwardPresentationState *state);     // 0x64BD0 (switch on m_stepA)
void __stdcall FlowStepB(CB3AwardPresentationState *state);     // 0x655A0 (switch on m_stepB)
void __stdcall FlowStepC(CB3AwardPresentationState *state);     // 0x65BF0 (switch on m_stepC)

// FUNCTION: 0x000649e0 ?OnMessage@CB3AwardPresentationState@@UAEXHHHH@Z
// The race-award flow state (g_menuFlow+0x260). Entering it (from the awards, +0x948, or from any
// other state) picks which step machine runs; a finished one applies the profile and moves on.
// The ENTER arm must use if / else around FlowRequestState, no `return`.
void CB3AwardPresentationState::OnMessage(int msg, int a, int b, int c)
{
    CFlowAwardView *s = (CFlowAwardView *)this;
    switch (msg) {
    case STATEMSG_ENTER:
        if (b == (int)&g_menuFlow + 0x948) {
            if (g_frontEndRequest.m_awardsShown) {
                g_menuFlow.SetState(kMenuStateMainMenu, 0);
                return;
            }
            s->m_toMainMenu = true;
        } else {
            s->m_toMainMenu = false;
        }
        g_frontEndRequest.m_awardsShown = true;
        if (!g_frontEndRequest.m_countsForProfile) {
            FlowRequestState((CFlowCtx2D *)this);
        } else {
            if (g_frontEndRequest.m_crashEvent || g_frontEndRequest.m_onlineCrashDone)
                s->m_mode = 2;
            else if ((g_frontEndRequest.m_statRows & 8) || g_frontEndRequest.m_onlineRaceDone)
                s->m_mode = 0;
            else
                s->m_mode = 1;
            s->m_stepA = 0;
            s->m_stepB = 0;
            s->m_stepC = 0;
            s->m_item = -1;
            s->m_groupShown = 0;
            s->m_done = 0;
            switch (s->m_mode) {
            case 2:
                FlowStepC(this);
                break;
            case 1:
                FlowStepB(this);
                break;
            default:
                FlowStepA(this);
                break;
            }
        }
        break;

    case STATEMSG_NOTIFY:
        switch (b) {
        case 0:
        case 2:
            switch (s->m_mode) {
            case 2:
                FlowStepC(this);
                if (!s->m_done)
                    return;
                if (g_frontEndRequest.m_onlineRaceDone) {
                    s->m_item = -1;
                    s->m_groupShown = 0;
                    s->m_done = 0;
                    s->m_mode = 0;
                    FlowStepA(this);
                }
                break;
            case 1:
                FlowStepB(this);
                break;
            default:
                FlowStepA(this);
                break;
            }
            if (s->m_done) {
                ApplyProfile(g_profile);
                bool hud = g_showAllAwards;
                memcpy(&g_profileCopyB, &g_calculatedData, sizeof(SProfileUnlocks));
                g_frontEndRequest.m_onlinePending = false;
                if (hud) {
                    g_showAllAwards = false;
                    g_menuFlow.SetState(kMenuStateMyBurnoutDevelopment, 0);
                    return;
                }
                ApplyProfile(g_profile);
                if (g_raceSetupPlayer > 0)
                    g_eventRequest.Start();
                else
                    FlowRequestState((CFlowCtx2D *)this);
            }
            break;
        }
        break;
    }
}

bool OtherRegionHasNewEvent(SProfileRecord *record, int skip);     // 0x1E5C0 (profile.cpp)

// The unlock movies FlowStepA/FlowStepB start themselves (case 0); .rdata tables indexed by the list entry.
// They and the movies' lengths belong to the movie screen, screens/moviescreen.cpp.
extern const int kPlayMovieA[3];        // 0x0038FF98
extern const int kPlayTextA[3];         // 0x0038FFA4 (0x547 / 0xF90: no title text)
extern const int kPlayHelpA[3];         // 0x0038FFB0
extern const float krEventMovieSeconds; // 0x0056B0E8 (300 frames)

// The car-unlock screen at g_screenMgr+0x37D0 (0x55CB60): Show is 0x71000, defined in
// src/frontend/screens/moviegains.cpp; returns true.
struct CCarUnlockScreen
{
    bool Show(CgsID car, int colour, int kind);
};

// The first part of opening the movie screen: makes it current and stops a movie that runs.
static __forceinline void FlowBBegin()
{
    CB3MoviePage &scr = g_screenMgr.m_movie;
    SetCurrentScreen(&scr);
    scr.m_keepMusic = false;
    int loaderState = *(int *)((char *)&g_frontEnd + 0x23C);
    if (loaderState != 0x18 && loaderState != 1) {
        g_frontEnd.CloseMovie();
        g_frontEnd.StopMovie();
    }
    scr.m_fadeTime = krEventMovieSeconds;       // must be read here, not passed in
}

// Sets the background fader up for a movie. ONLY-MATCHING: the unused 16-byte object must stand here, not in the
// callers.
static __forceinline void FlowBFaderSetup()
{
    CONV_ALIGN16_OBJ();
    CB3BackgroundComponent &fader = g_widgetMgr.m_background;
    int lo = g_widgetMgr.m_background.m_layer + 1;
    int hi = g_widgetMgr.m_background.m_layer + 2;
    fader.m_loadingShown = g_feFade.m_loading;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 4;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 0x10;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
}

static __forceinline void FlowBFader(int movie)
{
    FlowBFaderSetup();
    g_widgetMgr.m_background.Start(0);
    g_widgetMgr.m_background.Update();
    *(int *)((char *)&g_frontEnd + 0x240) = movie;
    g_widgetMgr.m_prompts.Prepare(0, 3);
    g_screenMgr.m_movie.m_skippable = false;
}

static __forceinline void FlowBTitle(int text)
{
    CB3MoviePage &scr = g_screenMgr.m_movie;
    if (scr.m_keepMusic)
        g_widgetMgr.m_credits.Prepare(false);
    if (text != 0x547 && text != 0xF90)
        g_widgetMgr.m_heading.SetText(5, g_textBank->strings[text]);
    else
        FeTitleSetStyle(&g_widgetMgr.m_heading, 5);
    g_widgetMgr.m_promptBar.Refresh();
    scr.m_phase = 0;
    scr.m_streamReady = false;
    scr.m_movieReady = false;
}

// CMovieScreen::Play (0x782F0) for the two kinds the step machines show themselves: 8 = the unlock movies, 9 = the
// profile's list. The kind is a constant at every call; the switch must stay all the same.
static __forceinline void FlowBMovie(int movie, int kind)
{
    int text = 0x547;                   // no title text
    bool show = true;
    int v;
    FlowBBegin();
    int arg = movie;
    switch (kind) {
    case 9:
        text = 0xCA4;
        if (movie < 2)
            movie = 1 - movie;
        v = movie + 0x23;
        break;
    case 8:
        text = kPlayTextA[movie];
        v = kPlayMovieA[movie];
        if (movie == 2) {
            g_screenMgr.m_movie.m_keepMusic = true;
            g_screenMgr.m_movie.m_fadeTime = -1.0f;
            show = false;
        } else {
            g_widgetMgr.m_helpBar.SetHelpOne(g_textBank->strings[kPlayHelpA[movie]], 0, 80.0f);
        }
        break;
    }
    FlowBFader(v);
    if (show)
        g_widgetMgr.m_awardText.Setup(kind, arg);
    FlowBTitle(text);
}

// The movie screen's tables and lengths, defined in screens/moviescreen.cpp.
extern const int kPlayMovieB[5];        // 0x0038FE70
extern const int kPlayTextB[5];         // 0x0038FE84
extern const float krIntroMovieSeconds; // 0x0056B0F4 (510 frames)

// FlowBBegin with the second fade-in time (FlowStepA case 1).
static __forceinline void FlowABeginB()
{
    CB3MoviePage &scr = g_screenMgr.m_movie;
    SetCurrentScreen(&scr);
    scr.m_keepMusic = false;
    int loaderState = *(int *)((char *)&g_frontEnd + 0x23C);
    if (loaderState != 0x18 && loaderState != 1) {
        g_frontEnd.CloseMovie();
        g_frontEnd.StopMovie();
    }
    scr.m_fadeTime = krIntroMovieSeconds;
}

// The whole opening of the movie screen in one piece (CMovieScreen::Play 0x782F0 has the same body). Not used: a
// readable summary of the parts above. setupMode < 0: no CB3AwardTextComponent::Setup call; help NULL: no help line.
static __forceinline void FlowStartMovie(int movie, int text, float fadeTime, bool keepMusic, const unsigned short *help,
                           int setupMode, int setupArg)
{
    CB3MoviePage &scr = g_screenMgr.m_movie;
    SetCurrentScreen(&scr);
    scr.m_keepMusic = false;
    int loaderState = *(int *)((char *)&g_frontEnd + 0x23C);
    if (loaderState != 0x18 && loaderState != 1) {
        g_frontEnd.CloseMovie();
        g_frontEnd.StopMovie();
    }
    scr.m_fadeTime = fadeTime;
    if (keepMusic) {
        scr.m_keepMusic = true;
        scr.m_fadeTime = -1.0f;
    }
    if (help)
        g_widgetMgr.m_helpBar.SetHelpOne(help, 0, 80.0f);
    CB3BackgroundComponent &fader = g_widgetMgr.m_background;
    int lo = g_widgetMgr.m_background.m_layer + 1;
    int hi = g_widgetMgr.m_background.m_layer + 2;
    fader.m_loadingShown = g_feFade.m_loading;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 4;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 0x10;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
    fader.Start(0);
    fader.Update();
    *(int *)((char *)&g_frontEnd + 0x240) = movie;
    g_widgetMgr.m_prompts.Prepare(0, 3);
    scr.m_skippable = false;
    if (setupMode >= 0)
        g_widgetMgr.m_awardText.Setup(setupMode, setupArg);
    if (scr.m_keepMusic)
        g_widgetMgr.m_credits.Prepare(false);
    if (text != 0x547 && text != 0xF90)
        g_widgetMgr.m_heading.SetText(5, g_textBank->strings[text]);
    else
        FeTitleSetStyle(&g_widgetMgr.m_heading, 5);
    g_widgetMgr.m_promptBar.Refresh();
    scr.m_phase = 0;
    scr.m_streamReady = false;
    scr.m_movieReady = false;
}

// FUNCTION: 0x00064bd0 ?FlowStepA@@YGXPAVCB3AwardPresentationState@@@Z
// The award step machine (mode 0 of CB3AwardPresentationState): each call shows the next post-race screen and returns; a
// step whose list is empty falls through to the next. 0/1: unlock movies; 2..7, 9, 0xB, 0xD, 0xF, 0x11: the
// car of a class the race unlocked (0x71000); 8, 0xE, 0x12: movie screen Play; 0xA: BURNOUT POINTS, 0xC:
// TAKEDOWN BREAKDOWN; 0x10: the goal screens; 0x13: the profile's unlock movie; then m_done (done).
void __stdcall FlowStepA(CB3AwardPresentationState *state)
{
    CONV_STACK(state);
    CFlowAwardView *s = (CFlowAwardView *)state;
    CFrontEndRequest *req = &g_frontEndRequest;
    CCarUnlockScreen *unlock = (CCarUnlockScreen *)((char *)&g_screenMgr + 0x37D0);
    int i;

    switch (s->m_stepA) {
    case 0:
        i = NextList6(req, s->m_item, g_showAllAwards);
        s->m_item = i;
        if (i >= 0) {
            FlowBMovie(i, 8);
            return;
        }
        s->m_stepA = 1;
        // fall through
    case 1:
        i = NextList5(req, s->m_item, g_showAllAwards);
        s->m_item = i;
        if (i >= 0) {
            FlowABeginB();
            int movie = kPlayMovieB[i];
            int text = kPlayTextB[i];
            FlowBFader(movie);
            FlowBTitle(text);
            return;
        }
        s->m_stepA = 2;
        // fall through
    case 2:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 1, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepA = 3;
    case 3:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 9, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepA = 4;
    case 4:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 7, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepA = 5;
    case 5:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 3, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepA = 6;
    case 6:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 2, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepA = 7;
    case 7:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 6, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepA = 8;
    case 8:
        s->m_item = NextList3(req, s->m_item, g_showAllAwards);
        if (s->m_item >= 0) {
            ((CMovieScreen *)&g_screenMgr.m_movie)->Play(s->m_item, 4, 0);
            return;
        }
        s->m_stepA = 9;
    case 9:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 0xD, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepA = 0xA;
    case 0xA:
        s->m_stepA = 0xB;
        PrepareEventPointsPage(&g_screenMgr.m_eventPoints, 0);       // BURNOUT POINTS
        return;
    case 0xB:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 4, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 8); return; }
        s->m_stepA = 0xC;
    case 0xC:
        s->m_stepA = 0xD;
        PrepareEventPointsPage(&g_screenMgr.m_eventPoints, 1);       // TAKEDOWN BREAKDOWN
        return;
    case 0xD:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 5, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 9); return; }
        s->m_stepA = 0xE;
    case 0xE:
        s->m_item = NextList1(req, s->m_item, g_showAllAwards);
        if (s->m_item >= 0) {
            ((CMovieScreen *)&g_screenMgr.m_movie)->Play(s->m_item, 2, 0);
            return;
        }
        s->m_stepA = 0xF;
    case 0xF:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 0xB, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 9); return; }
        s->m_stepA = 0x10;
    case 0x10:
        for (i = s->m_item + 1; i < 4; ) {
            if (!s->m_groupShown && FindGoalSlot(req, -1, i, g_showAllAwards) >= 0) {
                g_screenMgr.m_awardPresentation.Show(s->m_item + 1);
                s->m_groupShown = 1;
                return;
            }
            int cur = s->m_item;
            if (NextList0(req, cur, g_showAllAwards) == i) {
                ((CMovieScreen *)&g_screenMgr.m_movie)->Play(i, 1, 0);
                s->m_item++;
                s->m_groupShown = 0;
                return;
            }
            int n = cur + 1;
            s->m_item = n;
            s->m_groupShown = 0;
            i = n + 1;
        }
        s->m_item = -1;
        s->m_stepA = 0x11;
    case 0x11:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 0xC, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 9); return; }
        s->m_stepA = 0x12;
    case 0x12: {
        int prev = s->m_item;
        s->m_item = NextList2(req, prev, g_showAllAwards);
        if (s->m_item >= 0) {
            ((CMovieScreen *)&g_screenMgr.m_movie)->Play(s->m_item, 3, 0);
            return;
        }
        if (prev != -1)
            break;
        s->m_stepA = 0x13;
    }
    case 0x13:
        if (s->m_item == -1 && OtherRegionHasNewEvent(g_profile, *(int *)((char *)&g_eventRequest + 0xE0))
            && req->m_regionMovie != -1) {
            s->m_item = req->m_regionMovie;
            FlowBMovie(((CFlowAwardView *)state)->m_item, 9);     // must be read back through `state`
            return;
        }
        break;
    default:
        return;
    }
    s->m_done = true;
}

// FindCarOfClass under a shorter name (not used).
static __forceinline int FindCar(CFrontEndRequest *req, bool plain, int cls, int cur)
{
    return FindCarOfClass(req, plain, cls, cur);
}

// FUNCTION: 0x000655a0 ?FlowStepB@@YGXPAVCB3AwardPresentationState@@@Z
// The award step machine of mode 1 (CB3AwardPresentationState): each call shows the next post-race screen and
// returns; a step whose list is empty falls through to the next. 0: unlock movies; 1..5, 7, 9: the car
// of a class the race unlocked (0x71000); 6, 10: movie screen Play; 8: BURNOUT POINTS; 11: the profile's
// unlock movie; then m_done (done).
void __stdcall FlowStepB(CB3AwardPresentationState *state)
{
    CONV_STACK(state);
    CFlowAwardView *s = (CFlowAwardView *)state;
    CFrontEndRequest *req = &g_frontEndRequest;
    CCarUnlockScreen *unlock = (CCarUnlockScreen *)((char *)&g_screenMgr + 0x37D0);
    int i;

    switch (s->m_stepB) {
    case 0:
        i = NextList6(req, s->m_item, g_showAllAwards);
        s->m_item = i;
        if (i >= 0) {
            FlowBMovie(i, 8);
            return;
        }
        s->m_stepB = 1;
        // fall through
    case 1:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 9, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepB = 2;
    case 2:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 7, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepB = 3;
    case 3:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 3, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepB = 4;
    case 4:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 2, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepB = 5;
    case 5:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 6, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepB = 6;
    case 6:
        s->m_item = NextList3(req, s->m_item, g_showAllAwards);
        if (s->m_item >= 0) {
            ((CMovieScreen *)&g_screenMgr.m_movie)->Play(s->m_item, 4, 0);
            return;
        }
        s->m_stepB = 7;
    case 7:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 0xD, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepB = 8;
    case 8:
        s->m_stepB = 9;
        PrepareEventPointsPage(&g_screenMgr.m_eventPoints, 0);       // BURNOUT POINTS
        return;
    case 9:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 4, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 8); return; }
        s->m_stepB = 10;
    case 10: {
        int prev = s->m_item;
        s->m_item = NextList2(req, prev, g_showAllAwards);
        if (s->m_item >= 0) {
            ((CMovieScreen *)&g_screenMgr.m_movie)->Play(s->m_item, 3, 0);
            return;
        }
        if (prev != -1)
            break;
        s->m_stepB = 11;
    }
    case 11:
        if (s->m_item == -1 && OtherRegionHasNewEvent(g_profile, *(int *)((char *)&g_eventRequest + 0xE0))
            && req->m_regionMovie != -1) {
            s->m_item = req->m_regionMovie;
            FlowBMovie(((CFlowAwardView *)state)->m_item, 9);     // must be read back through `state`
            return;
        }
        break;
    default:
        return;
    }
    s->m_done = true;
}

// HighestCrashEventGroup 0x1E180 (profile.cpp, the unlock-movie count): declared in game/savegame.h (SProfileArg by value).

// The title block of the last unlock movie (case 8 of FlowStepC with list entry 0): style 7, fixed text.
static __forceinline void FlowCTitle()
{
    CB3MoviePage &scr = g_screenMgr.m_movie;
    if (scr.m_keepMusic)
        g_widgetMgr.m_credits.Prepare(false);
    g_widgetMgr.m_heading.SetText(7, g_textBank->strings[0xCA3]);
    g_widgetMgr.m_promptBar.Refresh();
    scr.m_phase = 0;
    scr.m_streamReady = false;
    scr.m_movieReady = false;
}

// FUNCTION: 0x00065bf0 ?FlowStepC@@YGXPAVCB3AwardPresentationState@@@Z
// The award step machine of mode 2 (CB3AwardPresentationState): like FlowStepB with a shorter list of cars (classes 9, 8,
// 0xA, 0xE), the BURNOUT POINTS screen (mode 2) and the movie screen of NextList4, then the profile's last
// unlock movie (list entry 0 counts the profile's movies).
void __stdcall FlowStepC(CB3AwardPresentationState *state)
{
    CONV_STACK(state);
    CFlowAwardView *s = (CFlowAwardView *)state;
    CFrontEndRequest *req = &g_frontEndRequest;
    CCarUnlockScreen *unlock = (CCarUnlockScreen *)((char *)&g_screenMgr + 0x37D0);
    int i;

    switch (s->m_stepC) {
    case 0:
        i = NextList6(req, s->m_item, g_showAllAwards);
        s->m_item = i;
        if (i >= 0) {
            FlowBMovie(i, 8);
            return;
        }
        s->m_stepC = 1;
        // fall through
    case 1:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 9, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepC = 2;
    case 2:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 8, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 6); return; }
        s->m_stepC = 3;
    case 3:
        s->m_stepC = 4;
        PrepareEventPointsPage(&g_screenMgr.m_eventPoints, 2);       // BURNOUT POINTS
        return;
    case 4:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 0xA, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 7); return; }
        s->m_stepC = 5;
    case 5:
        s->m_item = NextList4(req, s->m_item, g_showAllAwards);
        if (s->m_item >= 0) {
            ((CMovieScreen *)&g_screenMgr.m_movie)->Play(s->m_item, 5, 0);
            return;
        }
        s->m_stepC = 6;
    case 6:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, 0xE, s->m_item)) >= 0) { unlock->Show(GetCarId(i), ((signed char *)req)[0xE0], 7); return; }
        s->m_stepC = 8;
    case 8: {
        SProfileRecord *profile = g_profile;
        if (s->m_item == -1 && OtherRegionHasNewEvent(profile, *(int *)((char *)&g_eventRequest + 0xE0))
            && req->m_regionMovie != -1) {
            if ((s->m_item = req->m_regionMovie) == 0) {
                int last = s->m_item = HighestCrashEventGroup(ProfileArg(profile)) - 1;
                FlowBBegin();
                FlowBFader(0x24);
                g_widgetMgr.m_awardText.Setup(0xB, last);
                FlowCTitle();
                return;
            }
            FlowBMovie(s->m_item, 9);
            return;
        }
        break;
    }
    default:
        return;
    }
    s->m_done = true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
bool g_showAllAwards = false;                                // 0x004A1D44
// ==== end of data ====
