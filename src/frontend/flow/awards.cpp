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
#include "vehicle/snapshotbuffer.h"
#include <string.h>

#include "app/feloader.h"
#include "camera/cartables.h"
#include "core/conv.h"
#include "core/loadsteps.h"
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
// Leaves the award state for the menu state that fits the event: the World Tour map, the online lobby, two players or one; after a
// lost connection to EA's server for the main menu. The 0x3D only means "begin with the kind of event" (any number but 3).
void FlowRequestState(CB3AwardPresentationState *state)
{
    if (state->m_toMainMenu) {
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

// Set by the debug menu (screens/awarddebug.cpp): show every award there is instead of the ones just won.
extern bool g_showAllAwards;                // 0x004A1D44
// CB3FrontEnd::m_firstSeriesStage. Only 0 is ever stored there.
#define g_firstSeriesStage IN_OBJECT(g_game, 0x2d0cb, char *)  // 0x004D426B

typedef CB3AwardPresentationState STATE;    // for the names of its steps

// The three orders.
void __stdcall ShowNextAwardTakedowns(CB3AwardPresentationState *state);     // 0x64BD0 (switch on m_stepA)
void __stdcall ShowNextAwardRace(CB3AwardPresentationState *state);     // 0x655A0 (switch on m_stepB)
void __stdcall ShowNextAwardCrash(CB3AwardPresentationState *state);     // 0x65BF0 (switch on m_stepC)

// FUNCTION: 0x000649e0 ?OnMessage@CB3AwardPresentationState@@UAEXHHHH@Z
// Entering the state picks the order for the kind of event: crash events, events that count takedowns, or the rest (a burning
// lap). Whenever a screen is left the order goes on; at its end the profile counts as seen, and the menus come back. (Starting
// the next event instead needs g_firstSeriesStage above 0, which never happens.) After online play with both crash events and
// races the order for takedowns follows the one for crash events.
// The ENTER arm must use if / else around FlowRequestState, no `return`.
void CB3AwardPresentationState::OnMessage(int msg, int a, int b, int c)
{
    CB3AwardPresentationState *s = this;
    switch (msg) {
    case STATEMSG_ENTER:
        if (b == (int)&g_menuFlow.m_serverDisconnect) {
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
            FlowRequestState(this);
        } else {
            if (g_frontEndRequest.m_crashEvent || g_frontEndRequest.m_onlineCrashDone)
                s->m_mode = ORDER_CRASH;
            else if ((g_frontEndRequest.m_statRows & STATROW_TAKEDOWNS) || g_frontEndRequest.m_onlineRaceDone)
                s->m_mode = ORDER_TAKEDOWNS;
            else
                s->m_mode = ORDER_RACE;
            s->m_stepA = STEPA_VIDEOS;
            s->m_stepB = STEPB_VIDEOS;
            s->m_stepC = STEPC_VIDEOS;
            s->m_item = -1;
            s->m_groupShown = 0;
            s->m_done = 0;
            switch (s->m_mode) {
            case ORDER_CRASH:
                ShowNextAwardCrash(this);
                break;
            case ORDER_RACE:
                ShowNextAwardRace(this);
                break;
            default:
                ShowNextAwardTakedowns(this);
                break;
            }
        }
        break;

    case STATEMSG_NOTIFY:
        switch (b) {
        case CFrontEndShared::RESULT_DONE_0:
        case CFrontEndShared::RESULT_DONE_2:
            // The screen was left: show the next one.
            switch (s->m_mode) {
            case ORDER_CRASH:
                ShowNextAwardCrash(this);
                if (!s->m_done)
                    return;
                if (g_frontEndRequest.m_onlineRaceDone) {
                    s->m_item = -1;
                    s->m_groupShown = 0;
                    s->m_done = 0;
                    s->m_mode = ORDER_TAKEDOWNS;
                    ShowNextAwardTakedowns(this);
                }
                break;
            case ORDER_RACE:
                ShowNextAwardRace(this);
                break;
            default:
                ShowNextAwardTakedowns(this);
                break;
            }
            if (s->m_done) {
                // Nothing in the profile is new any more; then on to the next event or to the menus.
                ApplyProfile(g_profile);
                bool showedAll = g_showAllAwards;
                memcpy(&g_profileCopyB, &g_calculatedData, sizeof(SProfileUnlocks));
                g_frontEndRequest.m_onlinePending = false;
                if (showedAll) {
                    g_showAllAwards = false;
                    g_menuFlow.SetState(kMenuStateMyBurnoutDevelopment, 0);
                    return;
                }
                ApplyProfile(g_profile);
                if (g_firstSeriesStage > 0)
                    g_eventRequest.Start();
                else
                    FlowRequestState(this);
            }
            break;
        }
        break;
    }
}

bool OtherRegionHasNewEvent(SProfileRecord *record, int skip);     // 0x1E5C0 (profile.cpp)

// The three films that can be unlocked (all race events, all crash events, the credits), for the first step of each order. The
// tables and the movies' lengths belong to the movie screen, screens/mainmenuupdate.cpp.
extern const int kPlayMovieA[3];        // 0x0038FF98 the film (EFeMovie)
extern const int kPlayTextA[3];         // 0x0038FFA4 its title; TEXT_NONE for the first two
extern const int kPlayHelpA[3];         // 0x0038FFB0 the text at the bottom
extern const float krEventMovieSeconds; // 0x0056B0E8 (300 frames)

// The car-unlock screen (CB3CarAwardPage, g_screenMgr.m_carAward): Show is 0x71000, defined in
// src/frontend/screens/moviegains.cpp; returns true.
struct CCarUnlockScreen
{
    // headingStyle: the picture beside the title: HEADING_ICON_1 for medals, _2 crash events, _3 Burnout points, _4 takedowns
    bool Show(CgsID car, int colour, int headingStyle);
};

// The first part of opening the movie screen: makes it current and stops a movie that runs.
static __forceinline void FlowBBegin()
{
    CB3MoviePage &scr = g_screenMgr.m_movie;
    SetCurrentScreen(&scr);
    scr.m_keepMusic = false;
    int loaderState = g_frontEnd.m_movieState;
    if (loaderState != LOADSTEP_RELEASED && loaderState != LOADSTEP_BEGIN) {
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
    fader.m_loadingShown = g_frontEndShared.m_loading;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 4;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_frontEndShared.m_spritePool.m_layers[hi].mode = 0x10;
    g_frontEndShared.m_spritePool.m_layers[lo].mode = 8;
}

static __forceinline void FlowBFader(int movie)
{
    FlowBFaderSetup();
    g_widgetMgr.m_background.Start(0);
    g_widgetMgr.m_background.LayPattern();
    g_frontEnd.m_movieNumber = movie;
    g_widgetMgr.m_prompts.Prepare(0, 3);
    g_screenMgr.m_movie.m_skippable = false;
}

static __forceinline void FlowBTitle(int text)
{
    CB3MoviePage &scr = g_screenMgr.m_movie;
    if (scr.m_keepMusic)
        g_widgetMgr.m_credits.Prepare(false);
    if (text != TEXT_GET_READY_CAPITALS && text != TEXT_NONE)
        g_widgetMgr.m_heading.SetText(HEADING_PLAIN, g_textBank->strings[text]);
    else
        FeTitleSetStyle(&g_widgetMgr.m_heading, HEADING_PLAIN);
    g_widgetMgr.m_promptBar.Refresh();
    scr.m_phase = 0;
    scr.m_streamReady = false;
    scr.m_movieReady = false;
}

// CB3MoviePage::Play (0x782F0) for the two kinds the orders show themselves: a film that was unlocked, and the film of a
// World Tour region (0 to 2). The kind is a constant at every call; the switch must stay all the same.
static __forceinline void FlowBMovie(int movie, int kind)
{
    int text = TEXT_GET_READY_CAPITALS;                   // no title text
    bool show = true;
    int film;                           // its number in g_feMovieNames
    FlowBBegin();
    int arg = movie;
    switch (kind) {
    case CB3MoviePage::KIND_REGION:
        text = TEXT_BURNOUT_WORLD_TOUR;
        // The films are 0x23 Europe, 0x24 USA, 0x25 Far East; ETrackRegion begins with the USA.
        if (movie < 2)
            movie = 1 - movie;
        film = movie + 0x23;
        break;
    case CB3MoviePage::KIND_UNLOCKED_FILM:
        text = kPlayTextA[movie];
        film = kPlayMovieA[movie];
        if (movie == 2) {
            g_screenMgr.m_movie.m_keepMusic = true;
            g_screenMgr.m_movie.m_fadeTime = -1.0f;
            show = false;
        } else {
            g_widgetMgr.m_helpBar.SetHelpOne(g_textBank->strings[kPlayHelpA[movie]], 0, 80.0f);
        }
        break;
    }
    FlowBFader(film);
    if (show)
        g_widgetMgr.m_awardText.Setup(kind, arg);
    FlowBTitle(text);
}

// The films of the five race series and their titles, defined in screens/mainmenuupdate.cpp.
extern const int kPlayMovieB[5];        // 0x0038FE70
extern const int kPlayTextB[5];         // 0x0038FE84
extern const float krIntroMovieSeconds; // 0x0056B0F4 (510 frames)

// FlowBBegin with the longer of the two movie lengths, for the film of a race series (STEPA_SERIES).
static __forceinline void FlowABeginB()
{
    CB3MoviePage &scr = g_screenMgr.m_movie;
    SetCurrentScreen(&scr);
    scr.m_keepMusic = false;
    int loaderState = g_frontEnd.m_movieState;
    if (loaderState != LOADSTEP_RELEASED && loaderState != LOADSTEP_BEGIN) {
        g_frontEnd.CloseMovie();
        g_frontEnd.StopMovie();
    }
    scr.m_fadeTime = krIntroMovieSeconds;
}

// The whole opening of the movie screen in one piece (CB3MoviePage::Play 0x782F0 has the same body). Not used: a
// readable summary of the parts above. setupMode < 0: no CB3AwardTextComponent::Setup call; help NULL: no help line.
static __forceinline void FlowStartMovie(int movie, int text, float fadeTime, bool keepMusic, const unsigned short *help,
                           int setupMode, int setupArg)
{
    CB3MoviePage &scr = g_screenMgr.m_movie;
    SetCurrentScreen(&scr);
    scr.m_keepMusic = false;
    int loaderState = g_frontEnd.m_movieState;
    if (loaderState != LOADSTEP_RELEASED && loaderState != LOADSTEP_BEGIN) {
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
    fader.m_loadingShown = g_frontEndShared.m_loading;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 4;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_frontEndShared.m_spritePool.m_layers[hi].mode = 0x10;
    g_frontEndShared.m_spritePool.m_layers[lo].mode = 8;
    fader.Start(0);
    fader.LayPattern();
    g_frontEnd.m_movieNumber = movie;
    g_widgetMgr.m_prompts.Prepare(0, 3);
    scr.m_skippable = false;
    if (setupMode >= 0)
        g_widgetMgr.m_awardText.Setup(setupMode, setupArg);
    if (scr.m_keepMusic)
        g_widgetMgr.m_credits.Prepare(false);
    if (text != TEXT_GET_READY_CAPITALS && text != TEXT_NONE)
        g_widgetMgr.m_heading.SetText(HEADING_PLAIN, g_textBank->strings[text]);
    else
        FeTitleSetStyle(&g_widgetMgr.m_heading, HEADING_PLAIN);
    g_widgetMgr.m_promptBar.Refresh();
    scr.m_phase = 0;
    scr.m_streamReady = false;
    scr.m_movieReady = false;
}

// FUNCTION: 0x00064bd0 ?ShowNextAwardTakedowns@@YGXPAVCB3AwardPresentationState@@@Z
// The awards after an event whose results count takedowns: each call shows the next screen and returns; a step whose list is
// empty falls through to the next. The new cars come after the screen that shows what they were earned with. The film of
// another region comes only when no new special event was shown. After the last step m_done is set.
void __stdcall ShowNextAwardTakedowns(CB3AwardPresentationState *state)
{
    CONV_STACK(state);
    CB3AwardPresentationState *s = state;
    CFrontEndRequest *req = &g_frontEndRequest;
    CCarUnlockScreen *unlock = (CCarUnlockScreen *)&g_screenMgr.m_carAward;
    int i;

    switch (s->m_stepA) {
    case STATE::STEPA_VIDEOS:
        i = NextNewVideo(req, s->m_item, g_showAllAwards);
        s->m_item = i;
        if (i >= 0) {
            FlowBMovie(i, CB3MoviePage::KIND_UNLOCKED_FILM);
            return;
        }
        s->m_stepA = STATE::STEPA_SERIES;
        // fall through
    case STATE::STEPA_SERIES:
        i = NextNewSeries(req, s->m_item, g_showAllAwards);
        s->m_item = i;
        if (i >= 0) {
            FlowABeginB();
            int movie = kPlayMovieB[i];
            int text = kPlayTextB[i];
            FlowBFader(movie);
            FlowBTitle(text);
            return;
        }
        s->m_stepA = STATE::STEPA_CARS_RACE_OPEN;
        // fall through
    case STATE::STEPA_CARS_RACE_OPEN:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_RACE_OPEN, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_1); return; }
        s->m_stepA = STATE::STEPA_CARS_ALL_GOLD;
    case STATE::STEPA_CARS_ALL_GOLD:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_ALL_GOLD, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_1); return; }
        s->m_stepA = STATE::STEPA_CARS_ALL_RACES_GOLD;
    case STATE::STEPA_CARS_ALL_RACES_GOLD:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_ALL_RACES_GOLD, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_1); return; }
        s->m_stepA = STATE::STEPA_CARS_SERIES_GOLD;
    case STATE::STEPA_CARS_SERIES_GOLD:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_SERIES_GOLD, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_1); return; }
        s->m_stepA = STATE::STEPA_CARS_RACE_GOLD;
    case STATE::STEPA_CARS_RACE_GOLD:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_RACE_GOLD, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_1); return; }
        s->m_stepA = STATE::STEPA_CARS_GOLD_RACES;
    case STATE::STEPA_CARS_GOLD_RACES:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_GOLD_RACES, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_1); return; }
        s->m_stepA = STATE::STEPA_POSTCARDS;
    case STATE::STEPA_POSTCARDS:
        s->m_item = NextNewSpecialGold(req, s->m_item, g_showAllAwards);
        if (s->m_item >= 0) {
            g_screenMgr.m_movie.Play(s->m_item, CB3MoviePage::KIND_POSTCARD, 0);
            return;
        }
        s->m_stepA = STATE::STEPA_CARS_ALL_SPECIAL;
    case STATE::STEPA_CARS_ALL_SPECIAL:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_ALL_SPECIAL, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_1); return; }
        s->m_stepA = STATE::STEPA_POINTS;
    case STATE::STEPA_POINTS:
        s->m_stepA = STATE::STEPA_CARS_POINTS;
        PrepareEventPointsPage(&g_screenMgr.m_eventPoints, CB3PostEventComponent::SUMMARY_POINTS);
        return;
    case STATE::STEPA_CARS_POINTS:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_POINTS, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_3); return; }
        s->m_stepA = STATE::STEPA_TAKEDOWNS;
    case STATE::STEPA_TAKEDOWNS:
        s->m_stepA = STATE::STEPA_CARS_TAKEDOWNS;
        PrepareEventPointsPage(&g_screenMgr.m_eventPoints, CB3PostEventComponent::SUMMARY_TAKEDOWNS);
        return;
    case STATE::STEPA_CARS_TAKEDOWNS:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_TAKEDOWNS, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_4); return; }
        s->m_stepA = STATE::STEPA_SIGNATURES;
    case STATE::STEPA_SIGNATURES:
        s->m_item = NextNewSignature(req, s->m_item, g_showAllAwards);
        if (s->m_item >= 0) {
            g_screenMgr.m_movie.Play(s->m_item, CB3MoviePage::KIND_SIGNATURE, 0);
            return;
        }
        s->m_stepA = STATE::STEPA_CARS_ALL_SIGNATURES;
    case STATE::STEPA_CARS_ALL_SIGNATURES:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_ALL_SIGNATURES, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_4); return; }
        s->m_stepA = STATE::STEPA_TARGETS;
    case STATE::STEPA_TARGETS:
        // For each group of targets: first the list with the new ones, then, if the group is complete, its trophy.
        for (i = s->m_item + 1; i < 4; ) {
            if (!s->m_groupShown && FindGoalSlot(req, -1, i, g_showAllAwards) >= 0) {
                g_screenMgr.m_awardPresentation.Show(s->m_item + 1);
                s->m_groupShown = 1;
                return;
            }
            int cur = s->m_item;
            if (NextNewTargetGroup(req, cur, g_showAllAwards) == i) {
                g_screenMgr.m_movie.Play(i, CB3MoviePage::KIND_TAKEDOWN_TARGET, 0);
                s->m_item++;
                s->m_groupShown = 0;
                return;
            }
            int group = cur + 1;
            s->m_item = group;
            s->m_groupShown = 0;
            i = group + 1;
        }
        s->m_item = -1;
        s->m_stepA = STATE::STEPA_CARS_ALL_TARGETS;
    case STATE::STEPA_CARS_ALL_TARGETS:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_ALL_TARGETS, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_4); return; }
        s->m_stepA = STATE::STEPA_SPECIAL_EVENTS;
    case STATE::STEPA_SPECIAL_EVENTS: {
        int prev = s->m_item;
        s->m_item = NextNewSpecialEvent(req, prev, g_showAllAwards);
        if (s->m_item >= 0) {
            g_screenMgr.m_movie.Play(s->m_item, CB3MoviePage::KIND_SPECIAL_EVENT, 0);
            return;
        }
        if (prev != -1)
            break;
        s->m_stepA = STATE::STEPA_REGION;
    }
    case STATE::STEPA_REGION:
        if (s->m_item == -1 && OtherRegionHasNewEvent(g_profile, g_eventRequest.m_region)
            && req->m_regionMovie != -1) {
            s->m_item = req->m_regionMovie;
            FlowBMovie(state->m_item, CB3MoviePage::KIND_REGION);     // must be read back through `state`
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

// FUNCTION: 0x000655a0 ?ShowNextAwardRace@@YGXPAVCB3AwardPresentationState@@@Z
// The awards after an event without takedowns in its results (a burning lap): as ShowNextAwardTakedowns, without the race series
// and the cars that an open race brings (RACE_OPEN), and without all that belongs to takedowns: the breakdown, the signature
// takedowns, the targets and the cars for each.
void __stdcall ShowNextAwardRace(CB3AwardPresentationState *state)
{
    CONV_STACK(state);
    CB3AwardPresentationState *s = state;
    CFrontEndRequest *req = &g_frontEndRequest;
    CCarUnlockScreen *unlock = (CCarUnlockScreen *)&g_screenMgr.m_carAward;
    int i;

    switch (s->m_stepB) {
    case STATE::STEPB_VIDEOS:
        i = NextNewVideo(req, s->m_item, g_showAllAwards);
        s->m_item = i;
        if (i >= 0) {
            FlowBMovie(i, CB3MoviePage::KIND_UNLOCKED_FILM);
            return;
        }
        s->m_stepB = STATE::STEPB_CARS_ALL_GOLD;
        // fall through
    case STATE::STEPB_CARS_ALL_GOLD:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_ALL_GOLD, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_1); return; }
        s->m_stepB = STATE::STEPB_CARS_ALL_RACES_GOLD;
    case STATE::STEPB_CARS_ALL_RACES_GOLD:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_ALL_RACES_GOLD, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_1); return; }
        s->m_stepB = STATE::STEPB_CARS_SERIES_GOLD;
    case STATE::STEPB_CARS_SERIES_GOLD:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_SERIES_GOLD, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_1); return; }
        s->m_stepB = STATE::STEPB_CARS_RACE_GOLD;
    case STATE::STEPB_CARS_RACE_GOLD:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_RACE_GOLD, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_1); return; }
        s->m_stepB = STATE::STEPB_CARS_GOLD_RACES;
    case STATE::STEPB_CARS_GOLD_RACES:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_GOLD_RACES, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_1); return; }
        s->m_stepB = STATE::STEPB_POSTCARDS;
    case STATE::STEPB_POSTCARDS:
        s->m_item = NextNewSpecialGold(req, s->m_item, g_showAllAwards);
        if (s->m_item >= 0) {
            g_screenMgr.m_movie.Play(s->m_item, CB3MoviePage::KIND_POSTCARD, 0);
            return;
        }
        s->m_stepB = STATE::STEPB_CARS_ALL_SPECIAL;
    case STATE::STEPB_CARS_ALL_SPECIAL:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_ALL_SPECIAL, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_1); return; }
        s->m_stepB = STATE::STEPB_POINTS;
    case STATE::STEPB_POINTS:
        s->m_stepB = STATE::STEPB_CARS_POINTS;
        PrepareEventPointsPage(&g_screenMgr.m_eventPoints, CB3PostEventComponent::SUMMARY_POINTS);
        return;
    case STATE::STEPB_CARS_POINTS:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_POINTS, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_3); return; }
        s->m_stepB = STATE::STEPB_SPECIAL_EVENTS;
    case STATE::STEPB_SPECIAL_EVENTS: {
        int prev = s->m_item;
        s->m_item = NextNewSpecialEvent(req, prev, g_showAllAwards);
        if (s->m_item >= 0) {
            g_screenMgr.m_movie.Play(s->m_item, CB3MoviePage::KIND_SPECIAL_EVENT, 0);
            return;
        }
        if (prev != -1)
            break;
        s->m_stepB = STATE::STEPB_REGION;
    }
    case STATE::STEPB_REGION:
        if (s->m_item == -1 && OtherRegionHasNewEvent(g_profile, g_eventRequest.m_region)
            && req->m_regionMovie != -1) {
            s->m_item = req->m_regionMovie;
            FlowBMovie(state->m_item, CB3MoviePage::KIND_REGION);     // must be read back through `state`
            return;
        }
        break;
    default:
        return;
    }
    s->m_done = true;
}

// HighestCrashEventGroup 0x1E180 (profile.cpp): declared in game/savegame.h (SProfileArg by value).

// Ends the set-up of the movie screen when the new region is the USA (last step of ShowNextAwardCrash), under a title of its own.
static __forceinline void FlowCTitle()
{
    CB3MoviePage &scr = g_screenMgr.m_movie;
    if (scr.m_keepMusic)
        g_widgetMgr.m_credits.Prepare(false);
    g_widgetMgr.m_heading.SetText(HEADING_ICON_2, g_textBank->strings[TEXT_BURNOUT_CRASH_TOUR]);
    g_widgetMgr.m_promptBar.Refresh();
    scr.m_phase = 0;
    scr.m_streamReady = false;
    scr.m_movieReady = false;
}

// FUNCTION: 0x00065bf0 ?ShowNextAwardCrash@@YGXPAVCB3AwardPresentationState@@@Z
// The awards after a crash event, in the order of the steps: films, the cars for all gold medals and for all crash events with
// gold, the CRASH $ screen and the cars for the damage, the crash headlines and the cars for all of them, and the region's film.
void __stdcall ShowNextAwardCrash(CB3AwardPresentationState *state)
{
    CONV_STACK(state);
    CB3AwardPresentationState *s = state;
    CFrontEndRequest *req = &g_frontEndRequest;
    CCarUnlockScreen *unlock = (CCarUnlockScreen *)&g_screenMgr.m_carAward;
    int i;

    switch (s->m_stepC) {
    case STATE::STEPC_VIDEOS:
        i = NextNewVideo(req, s->m_item, g_showAllAwards);
        s->m_item = i;
        if (i >= 0) {
            FlowBMovie(i, CB3MoviePage::KIND_UNLOCKED_FILM);
            return;
        }
        s->m_stepC = STATE::STEPC_CARS_ALL_GOLD;
        // fall through
    case STATE::STEPC_CARS_ALL_GOLD:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_ALL_GOLD, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_1); return; }
        s->m_stepC = STATE::STEPC_CARS_ALL_CRASH_GOLD;
    case STATE::STEPC_CARS_ALL_CRASH_GOLD:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_ALL_CRASH_GOLD, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_1); return; }
        s->m_stepC = STATE::STEPC_CRASH_TOTAL;
    case STATE::STEPC_CRASH_TOTAL:
        s->m_stepC = STATE::STEPC_CARS_CRASH_DAMAGE;
        PrepareEventPointsPage(&g_screenMgr.m_eventPoints, CB3PostEventComponent::SUMMARY_CRASH);
        return;
    case STATE::STEPC_CARS_CRASH_DAMAGE:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_CRASH_DAMAGE, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_2); return; }
        s->m_stepC = STATE::STEPC_HEADLINES;
    case STATE::STEPC_HEADLINES:
        s->m_item = NextNewHeadline(req, s->m_item, g_showAllAwards);
        if (s->m_item >= 0) {
            g_screenMgr.m_movie.Play(s->m_item, CB3MoviePage::KIND_HEADLINE, 0);
            return;
        }
        s->m_stepC = STATE::STEPC_CARS_ALL_HEADLINES;
    case STATE::STEPC_CARS_ALL_HEADLINES:
        if ((i = s->m_item = FindCarOfClass(req, g_showAllAwards, CARUNLOCK_ALL_HEADLINES, s->m_item)) >= 0) { unlock->Show(GetCarId(i), req->m_carColour, HEADING_ICON_2); return; }
        s->m_stepC = STATE::STEPC_REGION;
    case STATE::STEPC_REGION: {
        SProfileRecord *profile = g_profile;
        if (s->m_item == -1 && OtherRegionHasNewEvent(profile, g_eventRequest.m_region)
            && req->m_regionMovie != -1) {
            if ((s->m_item = req->m_regionMovie) == 0) {
                // The USA: the same film (0x24), but under the title BURNOUT CRASH TOUR and with the text that a lap of it
                // is completed: each of the five groups of 20 crash events begins there, so the group before is done.
                int last = s->m_item = HighestCrashEventGroup(ProfileArg(profile)) - 1;
                FlowBBegin();
                FlowBFader(0x24);
                g_widgetMgr.m_awardText.Setup(CB3MoviePage::KIND_CRASH_TOUR, last);
                FlowCTitle();
                return;
            }
            FlowBMovie(s->m_item, CB3MoviePage::KIND_REGION);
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
