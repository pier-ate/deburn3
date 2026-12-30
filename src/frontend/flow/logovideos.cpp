// Menu-flow state of the logo films at the start of the game (CB3LogoVideosState, g_menuFlow+0x508).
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
#include "frontend/screenmgr.h"
#include "audio/musicplayer.h"

// The number of the first film for a language.
static __forceinline int LogoFilm(int language)
{
    switch (language) {                // the order of the cases must stay
    case LANGUAGE_DUTCH:    return FEMOVIE_LOGOS_DUTCH;
    case LANGUAGE_SWEDISH:  return FEMOVIE_LOGOS_SWEDISH;
    case LANGUAGE_SPANISH:  return FEMOVIE_LOGOS_SPANISH;
    case LANGUAGE_GERMAN:   return FEMOVIE_LOGOS_GERMAN;
    case LANGUAGE_FRENCH:   return FEMOVIE_LOGOS_FRENCH;
    case LANGUAGE_ITALIAN:  return FEMOVIE_LOGOS_ITALIAN;
    case LANGUAGE_JAPANESE: return FEMOVIE_LOGOS_JAPANESE;
    default:                return FEMOVIE_LOGOS_ENGLISH;
    }
}

// FUNCTION: 0x00067880
// Stops the music and plays the film of the current language, which cannot be skipped; then the makers' logo (cri_rw, by
// its name), which can; then goes on to the title film (CB3TitleSequenceState).
void CB3LogoVideosState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER: {
        m_makersLogoNext = true;
        g_musicPlayer.SetMode(MUSICMODE_NONE);
        g_screenMgr.m_playVideo.Show(TEXT_NONE, LogoFilm(g_language), false, 1000.0f);
        break;
    }
    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_DONE_0:
        case CFrontEndShared::RESULT_DONE_2:
            if (m_makersLogoNext) {
                m_makersLogoNext = false;
                g_screenMgr.m_playVideo.Show(TEXT_NONE, FEMOVIE_LOGO_MAKERS, true, 1000.0f);
                return;
            }
            g_menuFlow.SetState(kMenuStateTitleSequence, 0);
            break;
        }
        break;
    }
}
