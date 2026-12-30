// Menu-flow state of the TRAINING menu: race training or crash training, a film per language (CB3MyBurnoutTrainingState).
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
#include "frontend/flow.h"
#include "audio/musicplayer.h"

// FUNCTION: 0x000698e0
// State at g_menuFlow+0x478: the menu is CB3MyBurnoutTrainingPage (g_screenMgr+0x2324). The chosen film's number, heading and
// length go into g_flowFilm, and CB3MyBurnoutVideosState plays it. The order of the languages must stay.
void CB3MyBurnoutTrainingState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_myBurnoutTraining.Activate();
        return;

    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_DONE:
            switch (g_screenMgr.m_myBurnoutTraining.m_selection) {
            case CB3MyBurnoutTrainingPage::ENTRY_RACE:
                g_flowFilm.heading = TEXT_RACE_TRAINING;
                g_flowFilm.length = krLongMovieLength;
                switch (g_language) {
                case LANGUAGE_DUTCH:    g_flowFilm.film = FEMOVIE_RACE_TRAINING_DUTCH; break;
                case LANGUAGE_SWEDISH:  g_flowFilm.film = FEMOVIE_RACE_TRAINING_SWEDISH; break;
                case LANGUAGE_SPANISH:  g_flowFilm.film = FEMOVIE_RACE_TRAINING_SPANISH; break;
                case LANGUAGE_GERMAN:   g_flowFilm.film = FEMOVIE_RACE_TRAINING_GERMAN; break;
                case LANGUAGE_FRENCH:   g_flowFilm.film = FEMOVIE_RACE_TRAINING_FRENCH; break;
                case LANGUAGE_ITALIAN:  g_flowFilm.film = FEMOVIE_RACE_TRAINING_ITALIAN; break;
                case LANGUAGE_JAPANESE: g_flowFilm.film = FEMOVIE_RACE_TRAINING_JAPANESE; break;
                default:                g_flowFilm.film = FEMOVIE_RACE_TRAINING_ENGLISH; break;
                }
                g_menuFlow.SetState(kMenuStateMyBurnoutVideos, 0);
                break;

            case CB3MyBurnoutTrainingPage::ENTRY_CRASH:
                g_flowFilm.heading = TEXT_CRASH_TRAINING;
                g_flowFilm.length = krShortMovieSeconds;
                switch (g_language) {
                case LANGUAGE_DUTCH:    g_flowFilm.film = FEMOVIE_CRASH_TRAINING_DUTCH; break;
                case LANGUAGE_SWEDISH:  g_flowFilm.film = FEMOVIE_CRASH_TRAINING_SWEDISH; break;
                case LANGUAGE_SPANISH:  g_flowFilm.film = FEMOVIE_CRASH_TRAINING_SPANISH; break;
                case LANGUAGE_GERMAN:   g_flowFilm.film = FEMOVIE_CRASH_TRAINING_GERMAN; break;
                case LANGUAGE_FRENCH:   g_flowFilm.film = FEMOVIE_CRASH_TRAINING_FRENCH; break;
                case LANGUAGE_ITALIAN:  g_flowFilm.film = FEMOVIE_CRASH_TRAINING_ITALIAN; break;
                case LANGUAGE_JAPANESE: g_flowFilm.film = FEMOVIE_CRASH_TRAINING_JAPANESE; break;
                default:                g_flowFilm.film = FEMOVIE_CRASH_TRAINING_ENGLISH; break;
                }
                g_menuFlow.SetState(kMenuStateMyBurnoutVideos, 0);
                break;

            default:
                g_menuFlow.SetState(kMenuStateMainMenu, 0);
                break;
            }
            break;

        case CFrontEndShared::RESULT_BACK:
            g_menuFlow.SetState(kMenuStateMyBurnout, 0);
            break;
        }
        break;
    }
}
