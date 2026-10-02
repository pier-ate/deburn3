// Starting an event from the front end's request: one race set-up per game mode
// (config/tu_split.csv tu 114, 0x5E8C0-0x5FFD0, .CRT$XCU segment 108). Placeholder names.
#include <string.h>
#include "game/eventrequest.h"
#include "core/conv.h"
#include "cg1/statemachine.h"
#include "game/raceobj.h"
#include "frontend/menuflow.h"

struct CFrontEndRequest;
extern CFrontEndRequest g_frontEndRequest;      // 0x00463C78
void ResetFrontEndRequest(CFrontEndRequest *request);   // 0x61B20 (request=EAX)

// The mode handlers (this=the request; the large set-up builders of this module).
CRaceSetup *__stdcall SetupSingleRace(CEventRequest *request, int player);  // 0x5F0A0 (request=EBX)
CRaceSetup *SetupMultiRace(CEventRequest *request);    // 0x5F4A0
CRaceSetup *SetupTeamRace(CEventRequest *request);     // 0x5F7B0
CRaceSetup *SetupTeamCrash(CEventRequest *request);    // 0x5FB20
CRaceSetup *SetupOnlineRace(CEventRequest *request);   // 0x5FD30

extern int  g_735540;                   // 0x00735540
extern int  g_73553C;                   // 0x0073553C
extern bool g_73554B;                   // 0x0073554B
extern bool g_752D32;                   // 0x00752D32
extern char g_raceSetupPlayer;          // 0x004D426B

// The online session's car table (CNetSession +0x08) and player count (+0x28).
extern int g_netCars[];                 // 0x00572988
extern int g_netNumPlayers;             // 0x005729A8

const CgsID kStateLoading = 0x94413FA737AAA797ui64;    // "MFS_LOADINGS"

// FUNCTION: 0x0005e8c0 ?Start@CEventRequest@@
// Build the race set-up for the requested mode, give it the cars, and start loading.
void CEventRequest::Start()
{
    g_73553C = 9;
    g_735540 = 3;
    g_73554B = false;
    CRaceSetup *setup;
    switch (m_mode) {
    case 0:
        setup = SetupSingleRace(this, g_raceSetupPlayer);
        break;
    case 1:
        setup = SetupMultiRace(this);
        break;
    case 2:
        if (m_rules[1] != 4)
            setup = SetupTeamRace(this);
        else
            setup = SetupTeamCrash(this);
        break;
    case 3:
        setup = SetupOnlineRace(this);
        break;
    case 4:
        setup = SetupTracker(this);
        break;
    default:
        setup = 0;
        break;
    }
    setup->ApplyCars(this);
    g_752D32 = false;
    m_state = 2;
    ChangeState(&g_menuFlow, kStateLoading, 0);
    ResetFrontEndRequest(&g_frontEndRequest);
    if (g_race.mode == 5) {
        g_race.thing = reinterpret_cast<CFeLoader *>(setup);
        g_race.state = 6;
    }
}

// FUNCTION: 0x0005ea00 ?ApplyCars@CRaceSetup@@  (NONMATCHING: the online branch loads each car/colour in its arm (this build selects pointers), and the team loops swap EAX/ECX/EDX for the pushed values)
// Hand the chosen cars to the car slots: the request's own list for team crashes and online
// races, otherwise the set-up's two teams.
void CRaceSetup::ApplyCars(CEventRequest *request)
{
    CONV_STACK(request);
    if (request->m_mode == 4)
        return;
    if (request->m_mode == 2 && request->m_rules[1] == 4) {
        for (int i = 0; i < request->m_numCars; i++)
            g_carSlots.Set(i, request->m_cars[i], request->m_colours[i]);
    } else if (request->m_mode == 3) {
        int n = g_netNumPlayers;
        bool shifted = false;
        for (int i = 0; i < n; i++) {
            const SCarId *car;
            const int *colour;
            if (g_netCars[i] == 0) {
                colour = &request->m_colours[0];
                car = &request->m_cars[0];
                shifted = true;
            } else if (shifted) {
                colour = &request->m_colours[i];
                car = &request->m_cars[i];
            } else {
                colour = &request->m_colours[i + 1];
                car = &request->m_cars[i + 1];
            }
            g_carSlots.Set(i, *car, *colour);
        }
    } else {
        for (int i = 0; i < m_numA; i++)
            g_carSlots.Set(i, m_cars[i], m_colours[i]);
        for (int i = 0; i < m_numB; i++)
            g_carSlots.Set(m_numA + i, m_cars[2 + i], m_colours[2 + i]);
    }
}

// FUNCTION: 0x0005eb90
// Whether the requested event is a team event (rule 3 for the race modes, 2-4 otherwise).
bool IsTeamEvent()
{
    if (g_eventRequest.m_mode == 0) {
        if (g_eventRequest.m_rules[0] == 3)
            return true;
    } else if (g_eventRequest.m_mode == 1) {
        if (g_eventRequest.m_rules[0] == 3)
            return true;
    } else if (g_eventRequest.m_mode == 2) {
        if (g_eventRequest.m_rules[1] == 2 || g_eventRequest.m_rules[1] == 3 || g_eventRequest.m_rules[1] == 4)
            return true;
    } else if (g_eventRequest.m_mode == 3) {
        if (g_eventRequest.m_rules[2] == 2 || g_eventRequest.m_rules[2] == 3 || g_eventRequest.m_rules[2] == 4)
            return true;
    } else if (g_eventRequest.m_mode == 4) {
        return true;
    }
    return false;
}

// FUNCTION: 0x0005ebe0
// The lobby's entry for an event on a track, or 0.
SEventEntry *FindEvent(const SEventKey *key)
{
    SEventEntry *e = g_eventList->m_entries;
    for (int i = 0; i < g_eventList->m_count; e++, i++) {
        if (e->m_track == key->m_track && e->m_event == key->m_event)
            return e;
    }
    return 0;
}

// FUNCTION: 0x0005ff80
// The tracker set-up (mode 4): one car, the request's first.
CRaceSetup *SetupTracker(CEventRequest *request)
{
    memset(&g_tracker.m_08, 0, 0x1B0);
    request->m_used = 1;
    g_tracker.m_numA = 1;
    g_tracker.m_cars[0] = request->m_cars[0];
    g_tracker.m_colours[0] = 0;
    g_tracker.m_08 = 0;
    g_tracker.m_0C = 0;
    return &g_tracker;
}
