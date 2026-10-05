// Starting an event from the front end's request: one race set-up per game mode
// (config/tu_split.csv tu 114, 0x5E8C0-0x5FFD0, .CRT$XCU segment 108). Placeholder names.
#include <string.h>
#include "game/eventrequest.h"
#include "core/conv.h"
#include "cg1/statemachine.h"
#include "game/raceobj.h"
#include "frontend/menuflow.h"
#include "assets/idlist.h"
#include "assets/events.h"
#include "cg1/cgsid.h"
#include "gamemodes/gamemode.h"
#include "core/maths.h"
#include "camera/cartables.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "world/worldenv.h"

struct CFrontEndRequest;
extern CFrontEndRequest g_frontEndRequest;      // 0x00463C78
void ResetFrontEndRequest(CFrontEndRequest *request);   // 0x61B20 (request=EAX)

// The mode handlers (this=the request; the large set-up builders of this module).
CRaceSetup *__stdcall SetupSingleRace(CEventRequest *request, int player);  // 0x5F0A0 (request=EBX)
CRaceSetup *SetupMultiRace(CEventRequest *request);    // 0x5F4A0
CRaceSetup *SetupTeamRace(CEventRequest *request);     // 0x5F7B0

extern int  g_735540;                   // 0x00735540
extern int  g_73553C;                   // 0x0073553C
extern bool g_73554B;                   // 0x0073554B
extern bool g_752D32;                   // 0x00752D32
extern char g_raceSetupPlayer;          // 0x004D426B

// The online session's car table (CNetSession +0x08) and player count (+0x28).
extern int g_netCars[];                 // 0x00572988
extern int g_netNumPlayers;             // 0x005729A8

// The team-crash rules objects for one and two players (F01 game modes inside g_race).
class CGameMode;
extern CGameMode g_crashRules1P;        // 0x004D4D4C
extern CGameMode g_crashRules2P;        // 0x004D4DA4

// The race rules objects (F01 game modes inside g_race) of the multi-car and team races, by the
// request's rule (m_rules[0] for the first, m_rules[1] for the second); placeholder names.
extern CGameMode g_multiRules0;         // 0x004D4B40
extern CGameMode g_multiRules1;         // 0x004D4B8C
extern CGameMode g_multiRules2;         // 0x004D4C28
extern CGameMode g_multiRules3;         // 0x004D4C9C
extern CGameMode g_teamRules0;          // 0x004D4E54
extern CGameMode g_teamRules1;          // 0x004D4EA0
extern CGameMode g_teamRules2;          // 0x004D4CF4
extern CGameMode g_teamRules3;          // 0x004D4DFC
extern CWorldEnv g_worldEnv;            // 0x00734FC0 (the same address as g_vehicleModelSet)

// The online rules objects, by the request's online rule (m_rules[2]).
extern CGameMode g_onlineRules0;        // 0x004D4F14
extern CGameMode g_onlineRules1;        // 0x004D4F78
extern CGameMode g_onlineRules2;        // 0x004D4FFC
extern CGameMode g_onlineRules3;        // 0x004D5070
extern CGameMode g_onlineRules4;        // 0x004D50E4
extern char      g_onlineOwner[];       // 0x004D5208 (g_race+0x2E068) the online set-up's owner
extern CgsID     g_tourEvent;           // 0x00463C30 (frontend/online/screens_C_vt_003ABF34.h)
char g_onlineRaceEvent[] = "OnSgRcF";   // 0x003EC9F8

// The lap counter's event list (g_race.lapCounter, 0x004D5270). TODO(header): fields of
// track/lapcounter.h's CLapCounter, whose numLaps[0] counts the events and numLaps[1] takes the
// request's car count here.
struct CLapEvents
{
    char  pad00[0x08];
    CgsID events[5];                    // +0x08 (0x004D5278)
    CgsID tracks[5];                    // +0x30 (0x004D52A0)
};

// g_trackList.Find (0x1575F0), inlined here: the index of a track id, or -1.
static inline int FindTrackIndexInList(CgsID id)
{
    for (int i = 0; i < g_trackList.count; i++) {
        if (g_trackList.ids[i] == id)
            return i;
    }
    return -1;
}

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

// FUNCTION: 0x0005f4a0
// The multi-car race set-up (mode 1): the local car, then the request's other cars as team B.
CRaceSetup *SetupMultiRace(CEventRequest *request)
{
    SRaceSetupData *data = g_crashSetup1P.Data();
    memset(data, 0, sizeof(*data));
    g_crashSetup1P.m_owner = g_onlineOwner;
    request->m_used = 1;
    data->numA = 1;
    data->cars[0] = request->m_cars[0];
    data->colours[0] = request->m_colours[0];
    data->flag = request->m_171 != false;
    switch (request->m_rules[0]) {
    case 0:
        g_crashSetup1P.m_mode = &g_multiRules0;
        data->numB = request->NumOpponents();
        data->track = request->m_track;
        for (int i = 0; i < data->numB; i++) {
            data->cars[2 + i] = request->m_cars[request->m_used + i];
            data->colours[2 + i] = request->m_colours[request->m_used + i];
        }
        data->event = CgsIDFromString("OffSgRcF");
        g_worldEnv.Configure(g_vehicleCategory[FindCarIndex(*(CgsID *)&data->cars[0])],
                             request->WorldEnvValue(), true);
        break;
    case 1:
        g_crashSetup1P.m_mode = &g_multiRules1;
        data->numB = 0;
        data->track = request->m_track;
        data->event = CgsIDFromString("OffBrLpF");
        break;
    case 2:
        g_crashSetup1P.m_mode = &g_multiRules2;
        data->numB = Min(request->NumOpponents(), 3);
        data->track = request->m_track;
        for (int i = 0; i < data->numB; i++) {
            data->cars[2 + i] = request->m_cars[request->m_used + i];
            data->colours[2 + i] = request->m_colours[request->m_used + i];
        }
        data->event = CgsIDFromString("OffRRgeF");
        break;
    case 3:
        g_crashSetup1P.m_mode = &g_multiRules3;
        data->numB = 0;
        data->flag = true;
        data->track = request->m_track;
        data->event = request->m_firstEvent;
        break;
    }
    g_trackList.GetTrackPath(data->trackPath, g_trackList.ids[FindTrackIndexInList(data->track)]);
    strcat(data->trackPath, g_gameDataFile);
    return &g_crashSetup1P;
}

// FUNCTION: 0x0005f7b0 (NONMATCHING only the track id local lives in EDI:EBP here, EBP:EDI in the game (lo=EBP); tried: tail local copy, default arm reload, local declared at top / after memset, chained assignment)
// The two-player race set-up (mode 2, rules other than the team crash): two local cars as team A.
CRaceSetup *SetupTeamRace(CEventRequest *request)
{
    SRaceSetupData *data = g_crashSetup2P.Data();
    memset(data, 0, sizeof(*data));
    g_crashSetup2P.m_owner = g_onlineOwner;
    request->m_used = 2;
    data->numA = 2;
    data->cars[0] = request->m_cars[0];
    data->colours[0] = request->m_colours[0];
    data->cars[1] = request->m_cars[1];
    data->colours[1] = request->m_colours[1];
    data->flag = request->m_171 != false;
    CgsID track;
    switch (request->m_rules[1]) {
    case 0:
        g_crashSetup2P.m_mode = &g_teamRules0;
        data->numB = request->NumOpponents();
        if (data->numB > 4)
            data->numB = 4;
        for (int i = 0; i < data->numB; i++) {
            data->cars[2 + i] = request->m_cars[request->m_used + i];
            data->colours[2 + i] = request->m_colours[request->m_used + i];
        }
        track = request->m_track;
        data->track = track;
        data->event = CgsIDFromString("OffSgRcF");
        g_worldEnv.Configure(g_vehicleCategory[FindCarIndex(*(CgsID *)&data->cars[0])],
                             request->WorldEnvValue(), true);
        break;
    case 1:
        g_crashSetup2P.m_mode = &g_teamRules1;
        data->numB = Min(request->NumOpponents(), 4);
        for (int i = 0; i < data->numB; i++) {
            data->cars[2 + i] = request->m_cars[request->m_used + i];
            data->colours[2 + i] = request->m_colours[request->m_used + i];
        }
        track = request->m_track;
        data->track = track;
        data->event = CgsIDFromString("OffRRgeF");
        break;
    case 2:
        g_crashSetup2P.m_mode = &g_teamRules2;
        data->numB = 0;
        data->flag = true;
        track = request->m_track;
        data->track = track;
        data->event = request->m_firstEvent;
        break;
    case 3:
        g_crashSetup2P.m_mode = &g_teamRules3;
        data->numB = 0;
        data->flag = true;
        track = request->m_track;
        data->track = track;
        data->event = request->m_firstEvent;
        break;
    default:
        track = data->track;
        break;
    }
    g_trackList.GetTrackPath(data->trackPath, g_trackList.ids[FindTrackIndexInList(track)]);
    strcat(data->trackPath, g_gameDataFile);
    return &g_crashSetup2P;
}

// FUNCTION: 0x0005fb20  (NONMATCHING: g_trackList.count is loaded between the two halves of the data->event store, the game loads it after both; tried a CIdList* helper, a const& id, an index local, a 2-dword copy and taking g_trackList's address)
// The team crash set-up (mode 2, rule 4): the request's events become the lap counter's list,
// the first one's track is loaded.
CRaceSetup *SetupTeamCrash(CEventRequest *request)
{
    CRaceSetup *setup;
    if (request->m_twoPlayers) {
        setup = &g_crashSetup2P;
        g_crashSetup2P.m_mode = &g_crashRules2P;
        request->m_used = 2;
    } else {
        setup = &g_crashSetup1P;
        g_crashSetup1P.m_mode = &g_crashRules1P;
        request->m_used = 1;
    }
    SRaceSetupData *data = setup->Data();
    memset(data, 0, sizeof(*data));
    CLapCounter *laps = &g_race.lapCounter;
    CLapEvents *list = (CLapEvents *)laps;
    for (int i = 0; i < request->NumEvents(); i++) {
        CgsID event = request->m_events[i];
        CgsID track = GetEventTrack(event);
        list->events[laps->numLaps[0]] = event;
        list->tracks[laps->numLaps[0]] = track;
        laps->numLaps[0]++;
        if (i == 0) {
            request->m_firstEvent = event;
            request->m_track = track;
        }
    }
    laps->numLaps[1] = (unsigned char)request->m_numCars;
    data->cars[0] = request->m_cars[0];
    data->colours[0] = request->m_colours[0];
    if (request->m_twoPlayers) {
        data->cars[1] = request->m_cars[1];
        data->colours[1] = request->m_colours[1];
    }
    setup->m_owner = laps;
    data->numA = request->m_used;
    data->flag = true;
    data->numB = 0;
    data->track = request->m_track;
    data->event = request->m_firstEvent;
    g_trackList.GetTrackPath(data->trackPath, g_trackList.ids[FindTrackIndexInList(data->track)]);
    strcat(data->trackPath, g_gameDataFile);
    return setup;
}

// FUNCTION: 0x0005fd30  (NONMATCHING: only the case 0/1 arms: the game keeps the shared code in case 0 and case 1 jumps back to it, this build the reverse; case order 0/1 or 1/0, a goto and an if/else don't change it)
// The online set-up (mode 3): the local car first, the other players' cars from slot 7.
CRaceSetup *SetupOnlineRace(CEventRequest *request)
{
    SRaceSetupData *data = g_onlineSetup.Data();
    memset(data, 0, sizeof(*data));
    g_onlineSetup.m_owner = g_onlineOwner;
    request->m_used = 1;
    data->numA = 1;
    data->numB = 0;
    data->cars[0] = request->m_cars[0];
    data->colours[0] = request->m_colours[0];
    if (request->m_rules[2] != 4) {
        for (int i = 1; i < request->NumPlayers(); i++) {
            data->cars[6 + i] = request->m_cars[i];
            data->colours[6 + i] = request->m_colours[i];
        }
    }
    data->flag = request->m_171 != false;
    switch (request->m_rules[2]) {
    case 0:
        g_onlineSetup.m_mode = &g_onlineRules0;
        data->numOpponents = request->NumPlayers() - 1;
        data->track = request->m_track;
        data->event = CgsIDFromString(g_onlineRaceEvent);
        break;
    case 1:
        g_onlineSetup.m_mode = &g_onlineRules1;
        data->numOpponents = request->NumPlayers() - 1;
        data->track = request->m_track;
        data->event = CgsIDFromString(g_onlineRaceEvent);
        break;
    case 4:
        g_onlineSetup.m_mode = &g_onlineRules4;
        request->m_numCars = request->NumPlayers();
        data->numOpponents = 0;
        data->track = request->m_track;
        data->flag = true;
        data->event = g_tourEvent;
        break;
    case 3:
        g_onlineSetup.m_mode = &g_onlineRules3;
        data->numOpponents = request->NumPlayers() - 1;
        data->track = request->m_track;
        data->flag = true;
        data->event = g_tourEvent;
        break;
    case 2:
        g_onlineSetup.m_mode = &g_onlineRules2;
        data->numOpponents = request->NumPlayers() - 1;
        data->track = request->m_track;
        data->flag = true;
        data->event = g_tourEvent;
        break;
    }
    if (request->m_177) {
        request->m_177 = false;
        g_onlineSetup.m_mode->V51();
    }
    g_trackList.GetTrackPath(data->trackPath, g_trackList.ids[FindTrackIndexInList(data->track)]);
    strcat(data->trackPath, g_gameDataFile);
    return &g_onlineSetup;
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
