// Menu-flow state between the choice of an event and its start (CB3PreEventVideosState): plays the
// training film before the first event of a kind.
#include "core/consts/barrier.h"
#include "core/consts/frametime.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/fifty.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/screen.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "core/inobject.h"
#include "frontend/toursetup.h"
#include "frontend/flowviews.h"
#include "audio/soundmgr.h"
#include "app/racetask.h"
#include "app/feloader.h"
#include "gamemodes/challenge.h"
#include "vehicle/snapshotbuffer.h"
#include "audio/musicplayer.h"
#include "frontend/online/lobbypage.h"
#include "frontend/crasheventpick.h"
#include "assets/events.h"
#include "net/netvoice.h"
#include "core/conv.h"
#include "frontend/felist.h"
#include "track/series.h"
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "game/eventrequest.h"
#include "profile/calculateddata.h"

enum { KIND_RACES, KIND_CRASHES };      // `kind` below: the second row of a region in m_medalsByKind is for crash events

// The medals of one level in a region. Must stay a switch with the variable `n`.
static __forceinline int MedalCount(int region, int kind, int level)
{
    int n;
    switch (region) {
    case MEDALROW_US: n = g_calculatedData.m_medalsByKind[MEDALKIND_US_RACE + kind].byLevel[level]; break;
    case MEDALROW_EU: n = g_calculatedData.m_medalsByKind[MEDALKIND_EU_RACE + kind].byLevel[level]; break;
    case MEDALROW_AS: n = g_calculatedData.m_medalsByKind[MEDALKIND_AS_RACE + kind].byLevel[level]; break;
    default: n = 0; break;
    }
    return n;
}
static __forceinline void AddRegionMedals(int &n, int region, int kind)
{
    n += MedalCount(region, kind, 1);
    n += MedalCount(region, kind, 2);
    n += MedalCount(region, kind, 3);
}
// All medals of one kind. The order US, Asia, EU must stay (0x6BC9A, 0x6BD9A), and the exchange in the first arm.
static __forceinline int TotalMedals(int kind)
{
    int n = 0;
    if (kind == KIND_CRASHES) {         // level 2 before level 1 (0x44D1DC, 0x44D1E0)
        n += MedalCount(MEDALROW_US, kind, 2);
        n += MedalCount(MEDALROW_US, kind, 1);
        n += MedalCount(MEDALROW_US, kind, 3);
    } else {
        AddRegionMedals(n, MEDALROW_US, kind);
    }
    AddRegionMedals(n, MEDALROW_AS, kind);
    AddRegionMedals(n, MEDALROW_EU, kind);
    return n;
}

// FUNCTION: 0x0006bc40 ?OnMessage@CB3PreEventVideosState@@
// State at g_menuFlow+0x4B8, entered when an event starts. While the profile has no medal for that kind of event (races or
// crash events), it plays the training film once in each run of the game, in the player's language; otherwise, and when the film
// is over, it starts the event (CEventRequest::Start). The order of the cases and of the stores to the flags must stay.
void CB3PreEventVideosState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_INIT:
        m_racesHintSeen = false;
        m_crashHintSeen = false;
        return;
    case FLOW_MSG_ENTER: {
        if (g_gameMode == GAMEMODE_CAR_VIEWER) {
            g_eventRequest.Start();
            return;
        }
        bool crashEvent = g_gameMode == GAMEMODE_WORLD_TOUR ? g_eventRequest.m_stages[0]->kind == OFFLINETYPE_CRASH : g_gameSubMode == SINGLE_CRASH;
        m_showing = false;
        if (crashEvent) {
            // A crash event: the film "CRASH TRAINING" in the player's language.
            int medals = TotalMedals(KIND_CRASHES);
            g_flowFilm.heading = TEXT_CRASH_TRAINING;
            g_flowFilm.length = krShortMovieSeconds;
            if (medals == 0) {
                bool first = !m_crashHintSeen;
                m_crashHintSeen = true;
                m_showing = first;
                switch (g_language) {   // cases in the game's order (jump table 0x6C0FC)
                case LANGUAGE_DUTCH:    g_flowFilm.film = FEMOVIE_CRASH_TRAINING_DUTCH; break;
                case LANGUAGE_SWEDISH:  g_flowFilm.film = FEMOVIE_CRASH_TRAINING_SWEDISH; break;
                case LANGUAGE_SPANISH:  g_flowFilm.film = FEMOVIE_CRASH_TRAINING_SPANISH; break;
                case LANGUAGE_GERMAN:   g_flowFilm.film = FEMOVIE_CRASH_TRAINING_GERMAN; break;
                case LANGUAGE_FRENCH:   g_flowFilm.film = FEMOVIE_CRASH_TRAINING_FRENCH; break;
                case LANGUAGE_ITALIAN:  g_flowFilm.film = FEMOVIE_CRASH_TRAINING_ITALIAN; break;
                case LANGUAGE_JAPANESE: g_flowFilm.film = FEMOVIE_CRASH_TRAINING_JAPANESE; break;
                default:                g_flowFilm.film = FEMOVIE_CRASH_TRAINING_ENGLISH; break;
                }
            }
        } else {
            // A race: "RACE TRAINING".
            int medals = TotalMedals(KIND_RACES);
            g_flowFilm.heading = TEXT_RACE_TRAINING;
            g_flowFilm.length = krLongMovieLength;
            if (medals == 0) {
                bool first = !m_racesHintSeen;
                m_racesHintSeen = true;
                m_showing = first;
                switch (g_language) {   // jump table 0x6C124
                case LANGUAGE_DUTCH:    g_flowFilm.film = FEMOVIE_RACE_TRAINING_DUTCH; break;
                case LANGUAGE_SWEDISH:  g_flowFilm.film = FEMOVIE_RACE_TRAINING_SWEDISH; break;
                case LANGUAGE_SPANISH:  g_flowFilm.film = FEMOVIE_RACE_TRAINING_SPANISH; break;
                case LANGUAGE_GERMAN:   g_flowFilm.film = FEMOVIE_RACE_TRAINING_GERMAN; break;
                case LANGUAGE_FRENCH:   g_flowFilm.film = FEMOVIE_RACE_TRAINING_FRENCH; break;
                case LANGUAGE_ITALIAN:  g_flowFilm.film = FEMOVIE_RACE_TRAINING_ITALIAN; break;
                case LANGUAGE_JAPANESE: g_flowFilm.film = FEMOVIE_RACE_TRAINING_JAPANESE; break;
                default:                g_flowFilm.film = FEMOVIE_RACE_TRAINING_ENGLISH; break;
                }
            }
        }
        if (m_showing) {
            g_musicPlayer.SetMode(MUSICMODE_SILENT);
            g_screenMgr.m_playVideo.Show(g_flowFilm.heading, g_flowFilm.film, false, g_flowFilm.length);
            return;
        }
        g_eventRequest.Start();
        return;
    }
    case FLOW_MSG_RESULT:
        switch (b) {   // the film is over (0x6BFB1)
        case CFrontEndShared::RESULT_DONE_0:
        case CFrontEndShared::RESULT_DONE_2:
            g_eventRequest.Start();
        }
        return;
    case STATEMSG_LEAVE:
        if (m_showing)
            g_musicPlayer.SetMode(MUSICMODE_MENU);
        return;
    default:
        return;
    }
}
