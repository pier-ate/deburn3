// Menu-flow state between the choice of an event and its start (CB3PreEventVideosState): shows a hint before the first event of a
// kind.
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
#include "gamemodes/task.h"
#include "vehicle/netsnapshot.h"
#include "audio/musicplayer.h"
#include "frontend/online/lobbypage.h"
#include "frontend/vehiclepick.h"
#include "assets/events.h"
#include "net/netvoice.h"
#include "core/conv.h"
#include "frontend/felist.h"
#include "track/series.h"
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "game/eventrequest.h"
#include "profile/calculateddata.h"

// The medals of one level in a region (0 US, 1 EU, 2 Asia); kind 0 = races, 1 = crash events. Must stay a switch with
// the variable `n`.
static __forceinline int MedalCount(int region, int kind, int level)
{
    int n;
    switch (region) {
    case 0:  n = g_calculatedData.m_medalsByKind[0 + kind].byLevel[level]; break;
    case 1:  n = g_calculatedData.m_medalsByKind[2 + kind].byLevel[level]; break;
    case 2:  n = g_calculatedData.m_medalsByKind[4 + kind].byLevel[level]; break;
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
    if (kind == 1) {    // level 2 before level 1 (0x44D1DC, 0x44D1E0)
        n += MedalCount(0, kind, 2);
        n += MedalCount(0, kind, 1);
        n += MedalCount(0, kind, 3);
    } else {
        AddRegionMedals(n, 0, kind);
    }
    AddRegionMedals(n, 2, kind);
    AddRegionMedals(n, 1, kind);
    return n;
}

// The hint state's own bytes (CB3PreEventVideosState +0x18).
struct SHintFlags
{
    bool show;      // +0x18 the hint is on screen
    bool seenB;     // +0x19 the "982" hint was shown
    bool seenA;     // +0x1A the "983" hint was shown
};

// FUNCTION: 0x0006bc40 ?OnMessage@CB3PreEventVideosState@@
// State at g_menuFlow+0x4B8, entered when an event starts: while the profile has no medal for that kind of event it
// shows a hint message once (0x86F70) and waits for it; otherwise, and when the message is closed, it starts the
// event (CEventRequest::Start). The order of the cases and of the stores to the flags must stay.
void CB3PreEventVideosState::OnMessage(int msg, int a, int b, int c)
{
    SHintFlags *flags = (SHintFlags *)m_data;
    switch (msg) {
    case 0:
        flags->seenB = false;
        flags->seenA = false;
        return;
    case 3: {
        if (g_gameMode == 4) {
            g_eventRequest.Start();
            return;
        }
        bool kindA = g_gameMode == 0 ? *(int *)((char *)g_seriesTable[0] + 0x14) == 6 : g_gameSubMode == 3;
        flags->show = false;
        if (kindA) {
            int medals = TotalMedals(1);
            g_flowMessage.textId = 0x983;
            g_flowMessage.value = krShortMovieSeconds;
            if (medals == 0) {
                bool first = !flags->seenA;
                flags->seenA = true;
                flags->show = first;
                switch (g_language) {   // cases in the game's order (jump table 0x6C0FC)
                case 10: g_flowMessage.style = 0x0A; break;
                case 11: g_flowMessage.style = 0x11; break;
                case 5:  g_flowMessage.style = 0x10; break;
                case 3:  g_flowMessage.style = 0x0D; break;
                case 4:  g_flowMessage.style = 0x0C; break;
                case 6:  g_flowMessage.style = 0x0E; break;
                case 2:  g_flowMessage.style = 0x0F; break;
                default: g_flowMessage.style = 0x0B; break;
                }
            }
        } else {
            int medals = TotalMedals(0);
            g_flowMessage.textId = 0x982;
            g_flowMessage.value = krLongMovieLength;
            if (medals == 0) {
                bool first = !flags->seenB;
                flags->seenB = true;
                flags->show = first;
                switch (g_language) {   // jump table 0x6C124
                case 10: g_flowMessage.style = 0x12; break;
                case 11: g_flowMessage.style = 0x19; break;
                case 5:  g_flowMessage.style = 0x18; break;
                case 3:  g_flowMessage.style = 0x15; break;
                case 4:  g_flowMessage.style = 0x14; break;
                case 6:  g_flowMessage.style = 0x16; break;
                case 2:  g_flowMessage.style = 0x17; break;
                default: g_flowMessage.style = 0x13; break;
                }
            }
        }
        if (flags->show) {
            g_musicPlayer.SetMode(3);
            g_screenMgr.m_playVideo.Show(g_flowMessage.textId, g_flowMessage.style, false, g_flowMessage.value);
            return;
        }
        g_eventRequest.Start();
        return;
    }
    case 5:
        switch (b) {   // the message was closed (0x6BFB1)
        case 0:
        case 2:
            g_eventRequest.Start();
        }
        return;
    case 2:
        if (flags->show)
            g_musicPlayer.SetMode(1);
        return;
    default:
        return;
    }
}
