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
// length go into g_flowMessage, and CB3MyBurnoutVideosState plays it. The order of the languages must stay.
void CB3MyBurnoutTrainingState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_myBurnoutTraining.Activate();
        return;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 1:
            switch (g_screenMgr.m_myBurnoutTraining.m_selection) {
            case 0:
                g_flowMessage.textId = 0x982;
                g_flowMessage.value = krLongMovieLength;
                switch (g_language) {
                case 10: g_flowMessage.style = 0x12; break;
                case 11: g_flowMessage.style = 0x19; break;
                case 5:  g_flowMessage.style = 0x18; break;
                case 3:  g_flowMessage.style = 0x15; break;
                case 4:  g_flowMessage.style = 0x14; break;
                case 6:  g_flowMessage.style = 0x16; break;
                case 2:  g_flowMessage.style = 0x17; break;
                default: g_flowMessage.style = 0x13; break;
                }
                g_menuFlow.SetState(kMenuStateMyBurnoutVideos, 0);
                break;

            case 1:
                g_flowMessage.textId = 0x983;
                g_flowMessage.value = krShortMovieSeconds;
                switch (g_language) {
                case 10: g_flowMessage.style = 0x0A; break;
                case 11: g_flowMessage.style = 0x11; break;
                case 5:  g_flowMessage.style = 0x10; break;
                case 3:  g_flowMessage.style = 0x0D; break;
                case 4:  g_flowMessage.style = 0x0C; break;
                case 6:  g_flowMessage.style = 0x0E; break;
                case 2:  g_flowMessage.style = 0x0F; break;
                default: g_flowMessage.style = 0x0B; break;
                }
                g_menuFlow.SetState(kMenuStateMyBurnoutVideos, 0);
                break;

            default:
                g_menuFlow.SetState(kMenuStateMainMenu, 0);
                break;
            }
            break;

        case 3:
            g_menuFlow.SetState(kMenuStateMyBurnout, 0);
            break;
        }
        break;
    }
}
