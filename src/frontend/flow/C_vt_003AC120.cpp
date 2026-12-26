// C_vt_003AC120: the game's source file of row 168 of config/xcu/header_profiles.csv. Part of flow_018.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "frontend/p17_fe.h"
#include "audio/soundmgr.h"
#include "app/racetask.h"
#include "app/feloader.h"
#include "gamemodes/task.h"
#include "vehicle/netsnapshot.h"
#include "audio/musicplayer.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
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

// One tally of a region (0 US, 1 EU, 2 Asia); kind 0 = events, 1 = vehicles. The switch folds away, but its result
// variable keeps every value in a register of its own.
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
// All medals of one kind; the game reads US, Asia, EU (0x6BC9A, 0x6BD9A).
static __forceinline int TotalMedals(int kind)
{
    int n = 0;
    if (kind == 1) {    // g1: the vehicle tally's first two operands the other way round (loads 0x44D1DC, 0x44D1E0)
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

// The hint state's own bytes (C_vt_003AC120 +0x18).
struct SHintFlags
{
    bool show;      // +0x18 the hint is on screen
    bool seenB;     // +0x19 the "982" hint was shown
    bool seenA;     // +0x1A the "983" hint was shown
};

// FUNCTION: 0x0006bc40 ?OnMessage@C_vt_003AC120@@
// Matching (h19c): the tallies are read through an inline getter with a switch and a result local (all nine load through
// registers and add in source order; a plain indexed getter gives 96), one `n +=` per tally; the "first time" value sits
// in a bool local, stored after the seen flag (the other order leaves `sete dl`). Arms in the game's order 0, 3, 5, 2 with
// Start() called in case 3 and case 5; language cases in jump-table order.
// State at g_menuFlow+0x4B8, entered when an event starts: the first time a kind of event is played
// (the profile counters are all 0) it shows a hint message (0x86F70) and waits for it; otherwise, and
// when the message is closed, it starts the event (CEventRequest::Start).
void C_vt_003AC120::OnMessage(int msg, int a, int b, int c)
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
                switch (g_language) {   // cases in the game's arm order (jump table 0x6C0FC)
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
            g_screenMgr.m_s37F8.Show(g_flowMessage.textId, g_flowMessage.style, false, g_flowMessage.value);
            return;
        }
        g_eventRequest.Start();
        return;
    }
    case 5:
        switch (b) {   // `sub eax,0; je; sub eax,2; jne` (0x6BFB1)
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
