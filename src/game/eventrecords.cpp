// Starting an event from the front end's request: one race set-up per game mode, with its rules object, cars, track and event
// data.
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
#include <string.h>
#include <stdio.h>
#include "game/eventrequest.h"
#include "core/conv.h"
#include "cg1/statemachine.h"
#include "game/b3game.h"
#include "frontend/menuflow.h"
#include "assets/idlist.h"
#include "assets/events.h"
#include "cg1/cgsid.h"
#include "gamemodes/gamemode.h"
#include "core/maths.h"
#include "camera/cartables.h"
#include "frontend/online/gameoptions.h"
#include "world/eventdata.h"
#include "core/random.h"
#include "frontend/randomunlock.h"      // g_feRandom

// The file's own constants, in the game's order.
extern const char *const g_vehicleClassCodes[9] = { "COMP", "MSCL", "CUPE", "SPRT", "SUPR", "HSPC", "HEVY", "TRAF", "TSPC" }; // 0x00389EF4, by class: no reader found
extern const char *const g_regionCodes[3] = { "US", "EU", "AS" }; // 0x00389F18

// The online session's players, not cars (CNetSession::m_players, +0x08; the local player's entry is 0) and their number (+0x28).
#define g_netPlayerPtrs IN_OBJECT(g_netSession, 0x8, int (*)[])  // 0x00572988
#define g_netNumPlayers IN_OBJECT(g_netSession, 0x28, int *)  // 0x005729A8

struct CFrontEndRequest;
extern CFrontEndRequest g_frontEndRequest;      // 0x00463C78
void ResetFrontEndRequest(CFrontEndRequest *request);   // 0x61B20

// The set-up builders of the modes.
CStageBase *__stdcall SetupTourStage(CEventRequest *request, int stage);  // 0x5F0A0 an event of the World Tour
CStageBase *SetupSingleEvent(CEventRequest *request);    // 0x5F4A0 a single event
CStageBase *SetupSplitScreen(CEventRequest *request);     // 0x5F7B0

// Members of g_gameData (CB3GameData, world/eventdata.h): which cars and which traffic are loaded beside the event's own data. Start
// sets them to "none"; only a single race, of one or two players, chooses others (Configure).
#define g_trafficSet IN_OBJECT(g_world, 0x126b40, int *)  // 0x00735540 m_value, 3 = no shared set of traffic
#define g_rivalSet IN_OBJECT(g_world, 0x126b3c, int *)  // 0x0073553C m_rivalSet, 9 = no set of rivals
#define g_sharedTraffic IN_OBJECT(g_world, 0x126b4b, bool *)  // 0x0073554B m_sharedTraffic
#define g_replayRunning IN_OBJECT(g_world, 0x144332, bool *)  // 0x00752D32
#define g_firstSeriesStage IN_OBJECT(g_game, 0x2d0cb, char *)  // 0x004D426B no player: the stage of the series to start with, always 0

// The Crash Party's rules objects for one and two controllers (game modes inside g_game).
#define g_crashParty1PLogic IN_OBJECT(g_game, 0x2dbac, CB3StageLogic *)  // 0x004D4D4C
#define g_crashParty2PLogic IN_OBJECT(g_game, 0x2dc04, CB3StageLogic *)  // 0x004D4DA4

// The other rules objects of offline games (game modes inside g_game), by the request's m_rules[0] for one player and m_rules[1] for
// two. All of them, and the set-ups and owners, must stay places in g_game,
// not globals of their own: SetupSingleEvent depends on it.
#define g_singleRaceLogic IN_OBJECT(g_game, 0x2d9a0, CB3StageLogic *)  // 0x004D4B40
#define g_burningLapLogic IN_OBJECT(g_game, 0x2d9ec, CB3StageLogic *)  // 0x004D4B8C
#define g_roadRageLogic IN_OBJECT(g_game, 0x2da88, CB3StageLogic *)  // 0x004D4C28
#define g_singleCrashLogic IN_OBJECT(g_game, 0x2dafc, CB3StageLogic *)  // 0x004D4C9C
#define g_lapEliminatorLogic IN_OBJECT(g_game, 0x2da38, CB3StageLogic *)  // 0x004D4BD8 the Eliminator's
#define g_race2PLogic IN_OBJECT(g_game, 0x2dcb4, CB3StageLogic *)  // 0x004D4E54
#define g_roadRage2PLogic IN_OBJECT(g_game, 0x2dd00, CB3StageLogic *)  // 0x004D4EA0
#define g_teamCrashLogic IN_OBJECT(g_game, 0x2db54, CB3StageLogic *)  // 0x004D4CF4
#define g_crashBattleLogic IN_OBJECT(g_game, 0x2dc5c, CB3StageLogic *)  // 0x004D4DFC
#define g_gameData IN_OBJECT(g_world, 0x1265c0, CB3GameData *)  // 0x00734FC0 (the same address as g_eventMarkers)

// The online rules objects, by the request's online rule (m_rules[2]).
#define g_onlineRaceRules IN_OBJECT(g_game, 0x2dd74, CB3StageLogic *)  // 0x004D4F14
#define g_onlineRoadRageRules IN_OBJECT(g_game, 0x2ddd8, CB3StageLogic *)  // 0x004D4F78
#define g_onlineTeamCrushRules IN_OBJECT(g_game, 0x2de5c, CB3StageLogic *)  // 0x004D4FFC
#define g_onlineDoubleImpactRules IN_OBJECT(g_game, 0x2ded0, CB3StageLogic *)  // 0x004D5070
#define g_onlineCrashPartyRules IN_OBJECT(g_game, 0x2df44, CB3StageLogic *)  // 0x004D50E4
// The task of an event outside a series (vtable 0x3A987C, track/championshipchallenge.cpp): the owner of the set-ups for a single
// event, split screen and online. A World Tour event belongs to g_game.series, a Crash Party to g_game.crashTournament.
class CB3SingleChallenge;
#define g_singleRace IN_OBJECT(g_game, 0x2e068, CB3SingleChallenge *)  // 0x004D5208
// The event ids of the race types outside a series, a forward and a reversed one each. The set-ups below only take the forward ones, and the
// online games all the first of theirs.
enum { OFFLINE_SINGLE_RACE = 0, OFFLINE_LAP_ELIMINATION = 2, OFFLINE_ROAD_RAGE = 6, OFFLINE_BURNING_LAP = 8 };
extern char g_offlineEvents[14][9];     // 0x003EC978 (assets/main.cpp)
extern char g_onlineEvents[12][9];      // 0x003EC9F8

// The event list of the crash tournament (g_game.crashTournament, 0x004D5270; track/crashtournament.h): count[0] counts the
// events and count[1] takes the request's number of cars.
struct CCrashTournamentEvents
{
    char  pad00[0x08];
    CgsID events[5];                    // +0x08 (0x004D5278)
    CgsID tracks[5];                    // +0x30 (0x004D52A0)
};

// g_game.trackList.Find (0x1575F0), inlined here: the index of a track id, or -1.
static __forceinline int FindTrackIndexInList(CgsID id)
{
    for (int i = 0; i < g_game.trackList.count; i++) {
        if (g_game.trackList.ids[i] == id)
            return i;
    }
    return -1;
}

const CgsID kStateLoading = 0x94413FA737AAA797ui64;    // "MFS_LOADINGS"

// FUNCTION: 0x0005e8c0 ?Start@CEventRequest@@
// Build the race set-up for the requested mode, give it the cars, and start loading.
void CEventRequest::Start()
{
    g_rivalSet = 9;
    g_trafficSet = 3;
    g_sharedTraffic = false;
    CStageBase *setup;
    switch (m_mode) {
    case GAMEMODE_WORLD_TOUR:
        setup = SetupTourStage(this, g_firstSeriesStage);
        break;
    case GAMEMODE_SINGLE_EVENT:
        setup = SetupSingleEvent(this);
        break;
    case GAMEMODE_MULTIPLAYER:
        if (m_rules[1] != MULTI_PARTY_CRASH)
            setup = SetupSplitScreen(this);
        else
            setup = SetupCrashParty(this);
        break;
    case GAMEMODE_ONLINE:
        setup = SetupOnlineRace(this);
        break;
    case GAMEMODE_CAR_VIEWER:
        setup = SetupCarViewer(this);
        break;
    default:
        setup = 0;
        break;
    }
    setup->ApplyCars(this);
    g_replayRunning = false;
    m_state = EVENTSTATE_STARTED;
    ChangeState(&g_menuFlow, kStateLoading, 0);
    ResetFrontEndRequest(&g_frontEndRequest);
    if (g_game.mode == GAMESTATE_RUN) {
        g_game.nextTask = setup;
        g_game.state = GAMESTATE_LEAVE_STAGE;
    }
}

// FUNCTION: 0x0005ea00 ?ApplyCars@CStageBase@@
// Hand the chosen cars to the car slots: the request's own list for the Crash Party and online games (there the local player's car
// is the first of the list and goes to the local player's slot), otherwise the set-up's local players and computer drivers.
void CStageBase::ApplyCars(CEventRequest *request)
{
    CONV_STACK(request);
    if (GAMEMODE_CAR_VIEWER != request->m_mode) {
        if ((GAMEMODE_MULTIPLAYER == request->m_mode) && request->m_rules[1] == MULTI_PARTY_CRASH) {
            for (int slot = 0; slot < request->m_numCars; slot++) {
                g_carSlots.Set(slot, request->m_cars[slot], request->m_colours[slot]);
            }
        } else if (request->m_mode == GAMEMODE_ONLINE) {
            int numPlayers = g_netNumPlayers;
            bool pastLocalPlayer = false;
            for (int slot = 0; slot < numPlayers; slot++) {
                if (g_netPlayerPtrs[slot] != 0) {
                    if (pastLocalPlayer)
                        g_carSlots.Set(slot, request->m_cars[slot], request->m_colours[slot]);
                    else
                        g_carSlots.Set(slot, request->m_cars[slot + 1], request->m_colours[slot + 1]);
                } else {
                    pastLocalPlayer = true;
                    g_carSlots.Set(slot, request->m_cars[0], request->m_colours[0]);
                }
            }
        } else {
            {
                int slot = 0;
                while (slot < setup.numLocal) {
                    g_carSlots.Set(slot, setup.cars[slot], setup.colours[slot]);
                    slot++;
                }
            }
            for (int slot = 0; slot < setup.numAIDrivers; slot++) {
                g_carSlots.Set(setup.numLocal + slot, setup.cars[2 + slot], setup.colours[2 + slot]);
            }
        }
    }
}

// FUNCTION: 0x0005eb90
// Whether the requested event is a crash event, of any number of players; always true for the car viewer.
bool IsCrashEventRequested()
{
    if (g_eventRequest.m_mode == GAMEMODE_WORLD_TOUR) {
        if (g_eventRequest.m_rules[0] == SINGLE_CRASH)
            return true;
    } else if (g_eventRequest.m_mode == GAMEMODE_SINGLE_EVENT) {
        if (g_eventRequest.m_rules[0] == SINGLE_CRASH)
            return true;
    } else if (g_eventRequest.m_mode == GAMEMODE_MULTIPLAYER) {
        if (g_eventRequest.m_rules[1] == MULTI_TEAM_CRUSH || g_eventRequest.m_rules[1] == MULTI_DOUBLE_IMPACT || g_eventRequest.m_rules[1] == MULTI_PARTY_CRASH)
            return true;
    } else if (g_eventRequest.m_mode == GAMEMODE_ONLINE) {
        if (g_eventRequest.m_rules[2] == MULTI_TEAM_CRUSH || g_eventRequest.m_rules[2] == MULTI_DOUBLE_IMPACT || g_eventRequest.m_rules[2] == MULTI_PARTY_CRASH)
            return true;
    } else if (g_eventRequest.m_mode == GAMEMODE_CAR_VIEWER) {
        return true;
    }
    return false;
}

// FUNCTION: 0x0005ebe0 ?FindEvent@@YAPAUSEventEntry@@PBUSEventKey@@@Z
// The record of an event on a track in Data/stagehed.bin, or 0.
SEventEntry *FindEvent(const SEventKey *key)
{
    SEventEntry *e = g_eventList->m_entries;
    for (int i = 0; i < g_eventList->m_count; e++, i++) {
        if (e->m_event == key->m_event && e->m_track == key->m_track)
            return e;
    }
    return 0;
}

// One type for two records, because the game reads the request's m_series (+0x118) and m_stages (+0x12C) as one table of pointers:
// [0] is the event itself (CChallengeInfo, assets/progressiondata.h), [5 + n] its stage n (CChallengeStage).
struct SStageRec
{
    CgsID track;                        // +0x00 the stage's track; of the event itself its id: the class or the car that it is driven with
    CgsID event;                        // +0x08 the event (CChallengeStage::event)
    char  pad10[0x14 - 0x10];
    int   kind;                         // +0x14
    char  pad18[0x30 - 0x18];
    int   f30;                          // +0x30 in the first record, the event's CChallengeInfo: its type (8 = face-off)
};

// One car of an event's record in Data/stagehed.bin, six of which stand at its start (stride 0x98): the player's, then the opponents'.
// `carClass` is a class ("COMP"), 0 = any; `carNumber`, if not 0, the number of the car in it, which goes behind the first four letters.
struct SCarPick
{
    CgsID carClass;                     // +0x00
    CgsID carNumber;                    // +0x08
    char  pad10[0x94 - 0x10];
    signed char colour;                 // +0x94 (-1: pick one)
    char  pad95[0x98 - 0x95];
};

static inline const SStageRec **StageTable(CEventRequest *request)
{
    return (const SStageRec **)&request->m_series;
}

// The scan of g_vehicleList (CIdList::Contains) and of g_carIds (FindCarIndex), written out by the game.
static __forceinline bool InVehicleList(CgsID id)
{
    for (int i = 0; i < g_vehicleList.count; i++) {
        if (g_vehicleList.ids[i] == id)
            return true;
    }
    return false;
}

static inline int CarIndexOf(CgsID id)
{
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_carIds[i] == id)
            return i;
    }
    return -1;
}

static inline CgsID CarIdAt(int index)
{
    if (index == -1 || index >= NUM_CARS)
        return g_carIds[0];
    return g_carIds[index];
}

// How many more of the first `slot` slots may use the car (three at most).
static __forceinline int UsesLeft(const CEventRequest *request, int slot, CgsID id)
{
    int left = 3;
    for (int k = 0; k < slot; k++) {
        if (*(const CgsID *)&request->m_cars[k] == id)
            left--;
    }
    return left;
}

// A car that is not in the table counts as unlocked.
static __forceinline bool IsUnlocked(CgsID id)
{
    int car = CarIndexOf(id);
    if (car == -1)
        return true;
    return g_calculatedData.m_carUnlocked[car];
}

// FUNCTION: 0x0005ec40 ?PickEventCar@@
// A car for slot `slot`: the event's own one if its record names it (class and number make one id), else a
// random unlocked car of the class that fewer than three earlier slots use, then any car of the
// class. If that gives no id, any unlocked car, then any car, both outside the classes HSPC and HEVY. The class is the record's or, if
// it names none, that of the event's id. A class without any car would divide by zero.
// Must return the 64-bit id, not a struct of two words: SetupTourStage needs it.
CgsID __stdcall PickEventCar(const SCarPick *picks, int stage, CEventRequest *request, int slot)
{
    // Must stay one struct: of three separate arrays the compiler puts two in the same place, the game does not.
    struct { char name[16]; char prefix[16]; char joined[32]; } text;
    CgsID base = StageTable(request)[stage]->track;
    CgsID list[20];
    CgsID list2[NUM_CARS];
    int n;
    CgsID result;
    CgsID cls;
    CgsID number;
    if (picks != 0) {
        cls = picks[slot].carClass;
        number = picks[slot].carNumber;
        if (cls == 0) {
            cls = base;
            number = 0;
        }
    } else {
        cls = base;
        number = 0;
    }
    if (number != 0) {
        CgsIDToString(cls, text.joined);
        CgsIDToString(number, text.joined + 4);
        result = CgsIDFromString(text.joined);
        goto picked;
    }
    CgsIDToString(cls, text.prefix);
    n = 0;
    for (int i = 0; i < NUM_CARS; i++) {
        CgsID id = CarIdAt(i);
        if (!g_vehicleList.Contains(id))
            continue;
        if (!IsUnlocked(id))
            continue;
        CgsIDToString(id, text.name);
        if (_strnicmp(text.name, text.prefix, 4) != 0)
            continue;
        if (UsesLeft(request, slot, id) <= 0)
            continue;
        list[n++] = id;
        if (n >= 20)
            break;
    }
    if (n == 0) {
        for (int i = 0; i < NUM_CARS; i++) {
            CgsID id = CarIdAt(i);
            CgsIDToString(id, text.name);
            if (_strnicmp(text.name, text.prefix, 4) != 0)
                continue;
            if (UsesLeft(request, slot, id) <= 0)
                continue;
            list[n++] = id;
            if (n >= 20)
                break;
        }
    }
    result = list[g_feRandom.Int() % n];
picked:
    if (result != 0)
        return result;

    n = 0;
    for (int i = 0; i < NUM_CARS; i++) {
        int cat = g_vehicleCategory[i];
        if (cat == VCLASS_HSPC || cat == VCLASS_HEVY)
            continue;
        CgsID id = CarIdAt(i);
        if (!InVehicleList(id))
            continue;
        if (!IsUnlocked(id))
            continue;
        list2[n++] = CarIdAt(i);
    }
    if (n > 0) {
        result = list2[g_feRandom.Int() % n];
        if (result != 0)
            return result;
    }
    n = 0;
    for (int i = 0; i < NUM_CARS; i++) {
        int cat = g_vehicleCategory[i];
        if (cat == VCLASS_HSPC || cat == VCLASS_HEVY)
            continue;
        list2[n++] = CarIdAt(i);
    }
    if (n > 0)
        return list2[g_feRandom.Int() % n];
    return result;
}

// FUNCTION: 0x0005f0a0
// The set-up of a World Tour event (GAMEMODE_WORLD_TOUR) for stage `stage` of the request. The stage's kind picks the rules
// object; a race is against one car in a face-off, else against five. The player drives the chosen car, in a crash event one that
// PickEventCar gives; so do the opponents, for whom an event record without a class takes the player's. A colour that the record
// leaves open is picked.
// Must stay: the colour search compares whole ids, the car first.
CStageBase *__stdcall SetupTourStage(CEventRequest *request, int stage)
{
    CONV_STACK(stage);
    SRaceSetupData *data = &g_onePlayerStage.setup;
    memset(data, 0, sizeof(*data));
    g_onePlayerStage.owner = (CChallenge *)&g_game.series;
    g_game.series.stage = stage;
    SCarPick *picks = (SCarPick *)FindEvent((const SEventKey *)StageTable(request)[5 + stage]);
    data->traffic = true;
    switch (StageTable(request)[5 + stage]->kind) {
    case OFFLINETYPE_RACE:
        g_onePlayerStage.mode = &g_singleRaceLogic;
        data->numAIDrivers = (StageTable(request)[0]->f30 != EVENTTYPE_FACE_OFF) ? 5 : 1;
        break;
    case OFFLINETYPE_ELIMINATOR:
        g_onePlayerStage.mode = &g_lapEliminatorLogic;
        data->numAIDrivers = 5;
        break;
    case OFFLINETYPE_ROAD_RAGE:
        g_onePlayerStage.mode = &g_roadRageLogic;
        data->numAIDrivers = 3;
        break;
    case OFFLINETYPE_BURNING_LAP:
        g_onePlayerStage.mode = &g_burningLapLogic;
        data->numAIDrivers = 0;
        break;
    case OFFLINETYPE_CRASH:
        g_onePlayerStage.mode = &g_singleCrashLogic;
        data->numAIDrivers = 0;
        break;
    }
    for (int i = 0; i < data->numAIDrivers; i++) {
        if (picks[i + 1].carClass == 0)
            picks[i + 1].carClass = picks[0].carClass;
    }
    request->m_used = 1;
    data->numLocal = 1;
    request->m_track = StageTable(request)[5 + stage]->track;
    data->track = StageTable(request)[5 + stage]->track;
    if (StageTable(request)[5 + stage]->kind == OFFLINETYPE_CRASH)
        *(CgsID *)&data->cars[0] = PickEventCar(picks, 0, request, 0);
    else
        data->cars[0] = request->m_cars[0];
    data->colours[0] = request->m_colours[0];
    // At the first stage every opponent gets a car and a colour; they keep them for the whole series.
    if (stage == 0) {
        for (int i = 0; i < data->numAIDrivers; i++) {
            ((CgsID *)request->m_cars)[request->m_used + i] = PickEventCar(picks, 0, request, request->m_used + i);
            request->m_colours[request->m_used + i] = picks[request->m_used + i].colour;
            if (request->m_colours[request->m_used + i] < 0) {
                // the colour that the fewest earlier slots with the same car use, from a random one on.
                int colour = g_feRandom.Int() % 3;
                int best = colour;
                int bestUses = 8;
                for (int k = 3; k > 0; k--) {
                    int uses = 0;
                    for (int j = 0; j < request->m_used + i; j++) {
                        if (((const CgsID *)request->m_cars)[j] == ((const CgsID *)request->m_cars)[request->m_used + i] && request->m_colours[j] == colour)
                            uses++;
                    }
                    if (uses < bestUses) {
                        bestUses = uses;
                        best = colour;
                    }
                    colour++;
                    if (colour >= 3)
                        colour = 0;
                }
                request->m_colours[request->m_used + i] = best;
            }
        }
    }
    for (int i = 0; i < data->numAIDrivers; i++) {
        data->cars[2 + i] = request->m_cars[request->m_used + i];
        data->colours[2 + i] = request->m_colours[request->m_used + i];
    }
    g_game.trackList.GetTrackPath(data->trackPath,
        g_game.trackList.ids[FindTrackIndexInList(StageTable(request)[5 + stage]->track)]);
    sprintf(data->trackPath + strlen(data->trackPath), "%s", g_gameDataFile);
    data->event = StageTable(request)[5 + stage]->event;
    return &g_onePlayerStage;
}

// FUNCTION: 0x0005f4a0
// The set-up of a single event (GAMEMODE_SINGLE_EVENT): the player's car, then the request's other cars for the computer
// drivers. The kind of event is one of SINGLE_. ONLY-MATCHING: the set-up, its rules objects and its owner
// must be places in g_game (docs/research/ltcg-matching.md, "one game object, one object of ours").
CStageBase *SetupSingleEvent(CEventRequest *request)
{
    SRaceSetupData *data = &g_onePlayerStage.setup;
    memset(data, 0, sizeof(*data));
    g_onePlayerStage.owner = (CChallenge *)&g_singleRace;
    request->m_used = 1;
    data->numLocal = 1;
    data->cars[0] = request->m_cars[0];
    data->colours[0] = request->m_colours[0];
    data->traffic = request->m_trafficOn != false;
    switch (request->m_rules[0]) {
    case SINGLE_RACE:
        g_onePlayerStage.mode = &g_singleRaceLogic;
        data->numAIDrivers = request->NumOpponents();
        data->track = request->m_track;
        for (int i = 0; i < data->numAIDrivers; i++) {
            data->cars[2 + i] = request->m_cars[request->m_used + i];
            data->colours[2 + i] = request->m_colours[request->m_used + i];
        }
        data->event = CgsIDFromString(g_offlineEvents[OFFLINE_SINGLE_RACE]);
        g_gameData.Configure(g_vehicleCategory[FindCarIndex(*(CgsID *)&data->cars[0])],
                             request->TrafficSet(), true);
        break;
    case SINGLE_BURNING_LAP:
        g_onePlayerStage.mode = &g_burningLapLogic;
        data->numAIDrivers = 0;
        data->track = request->m_track;
        data->event = CgsIDFromString(g_offlineEvents[OFFLINE_BURNING_LAP]);
        break;
    case SINGLE_ROAD_RAGE:
        g_onePlayerStage.mode = &g_roadRageLogic;
        data->numAIDrivers = Min(request->NumOpponents(), 3);
        data->track = request->m_track;
        for (int i = 0; i < data->numAIDrivers; i++) {
            data->cars[2 + i] = request->m_cars[request->m_used + i];
            data->colours[2 + i] = request->m_colours[request->m_used + i];
        }
        data->event = CgsIDFromString(g_offlineEvents[OFFLINE_ROAD_RAGE]);
        break;
    case SINGLE_CRASH:
        g_onePlayerStage.mode = &g_singleCrashLogic;
        data->numAIDrivers = 0;
        data->traffic = true;
        data->track = request->m_track;
        data->event = request->m_firstEvent;
        break;
    }
    g_game.trackList.GetTrackPath(data->trackPath, g_game.trackList.ids[FindTrackIndexInList(data->track)]);
    strcat(data->trackPath, g_gameDataFile);
    return &g_onePlayerStage;
}

// FUNCTION: 0x0005f7b0
// The split screen set-up (GAMEMODE_MULTIPLAYER, but not the Crash Party): two local cars, and up to four of the computer in a race
// or a road rage; Team Crush and Double Impact have the crash event of the request.
CStageBase *SetupSplitScreen(CEventRequest *request)
{
    SRaceSetupData *data = &g_splitScreenStage.setup;
    memset(data, 0, sizeof(*data));
    g_splitScreenStage.owner = (CChallenge *)&g_singleRace;
    request->m_used = 2;
    data->numLocal = 2;
    data->cars[0] = request->m_cars[0];
    data->colours[0] = request->m_colours[0];
    data->cars[1] = request->m_cars[1];
    data->colours[1] = request->m_colours[1];
    data->traffic = request->m_trafficOn != false;
    switch (request->m_rules[1]) {
    case MULTI_RACE:
        g_splitScreenStage.mode = &g_race2PLogic;
        data->numAIDrivers = request->NumOpponents();
        if (data->numAIDrivers > 4)
            data->numAIDrivers = 4;
        for (int i = 0; i < data->numAIDrivers; i++) {
            data->cars[2 + i] = request->m_cars[request->m_used + i];
            data->colours[2 + i] = request->m_colours[request->m_used + i];
        }
        data->track = request->m_track;
        data->event = CgsIDFromString(g_offlineEvents[OFFLINE_SINGLE_RACE]);
        g_gameData.Configure(g_vehicleCategory[FindCarIndex(*(CgsID *)&data->cars[0])],
                             request->TrafficSet(), true);
        break;
    case MULTI_ROAD_RAGE:
        g_splitScreenStage.mode = &g_roadRage2PLogic;
        data->numAIDrivers = Min(request->NumOpponents(), 4);
        for (int i = 0; i < data->numAIDrivers; i++) {
            data->cars[2 + i] = request->m_cars[request->m_used + i];
            data->colours[2 + i] = request->m_colours[request->m_used + i];
        }
        data->track = request->m_track;
        data->event = CgsIDFromString(g_offlineEvents[OFFLINE_ROAD_RAGE]);
        break;
    case MULTI_TEAM_CRUSH:
        g_splitScreenStage.mode = &g_teamCrashLogic;
        data->numAIDrivers = 0;
        data->traffic = true;
        data->track = request->m_track;
        data->event = request->m_firstEvent;
        break;
    case MULTI_DOUBLE_IMPACT:
        g_splitScreenStage.mode = &g_crashBattleLogic;
        data->numAIDrivers = 0;
        data->traffic = true;
        data->track = request->m_track;
        data->event = request->m_firstEvent;
        break;
    }
    g_game.trackList.GetTrackPath(data->trackPath, g_game.trackList.ids[FindTrackIndexInList(data->track)]);
    strcat(data->trackPath, g_gameDataFile);
    return &g_splitScreenStage;
}

// FUNCTION: 0x0005fb20
// The Crash Party set-up (GAMEMODE_MULTIPLAYER with MULTI_PARTY_CRASH): the request's crash events become the rounds of the crash
// tournament, the first one's track is loaded.
CStageBase *SetupCrashParty(CEventRequest *request)
{
    CStageBase *setup;
    if (request->m_twoPlayers) {
        setup = &g_splitScreenStage;
        g_splitScreenStage.mode = &g_crashParty2PLogic;
        request->m_used = 2;
    } else {
        setup = &g_onePlayerStage;
        g_onePlayerStage.mode = &g_crashParty1PLogic;
        request->m_used = 1;
    }
    SRaceSetupData *data = &setup->setup;
    memset(data, 0, sizeof(*data));
    CCrashTournamentTurn *tournament = &g_game.crashTournament;
    CCrashTournamentEvents *list = (CCrashTournamentEvents *)tournament;
    for (int i = 0; i < request->NumEvents(); i++) {
        CgsID event = request->m_events[i];
        CgsID track = GetEventTrack(event);
        list->events[tournament->count[0]] = event;
        list->tracks[tournament->count[0]] = track;
        tournament->count[0]++;
        if (i == 0) {
            request->m_firstEvent = event;
            request->m_track = track;
        }
    }
    tournament->count[1] =(unsigned char)request->m_numCars;
    data->cars[0] = request->m_cars[0];
    data->colours[0] = request->m_colours[0];
    if (request->m_twoPlayers) {
        data->cars[1] = request->m_cars[1];
        data->colours[1] = request->m_colours[1];
    }
    setup->owner = (CChallenge *)tournament;
    data->numLocal = request->m_used;
    data->traffic = true;
    data->numAIDrivers = 0;
    data->track = request->m_track;
    data->event = request->m_firstEvent;
    g_game.trackList.GetTrackPath(data->trackPath, g_game.trackList.ids[FindTrackIndexInList(data->track)]);
    strcat(data->trackPath, g_gameDataFile);
    return setup;
}

// What the online race and Road Rage have in common. Must stay a helper.
static __forceinline void SetupOnlineRaceArm(SRaceSetupData *data, CEventRequest *request)
{
    data->numOpponents = request->NumPlayers() - 1;
    data->track = request->m_track;
    data->event = CgsIDFromString(g_onlineEvents[0]);
}

// The rules object of the event's mode and what it needs of the set-up. Must stay a helper in which the race leaves by `return`
// and the other cases by `break`. The crash modes read the event of the global request (0x463C30), not through the parameter.
static __forceinline void SetupOnlineRaceMode(SRaceSetupData *data, CEventRequest *request)
{
    switch ((unsigned)request->m_rules[2]) {
    case MULTI_RACE:
        g_onlineSetup.mode = &g_onlineRaceRules;
        SetupOnlineRaceArm(data, request);
        return;
    case MULTI_ROAD_RAGE:
        g_onlineSetup.mode = &g_onlineRoadRageRules;
        SetupOnlineRaceArm(data, request);
        break;
    case MULTI_PARTY_CRASH:
        g_onlineSetup.mode = &g_onlineCrashPartyRules;
        request->m_numCars = request->NumPlayers();
        data->numOpponents = 0;
        data->track = request->m_track;
        data->traffic = true;
        data->event = g_eventRequest.m_firstEvent;
        break;
    case MULTI_DOUBLE_IMPACT:
        g_onlineSetup.mode = &g_onlineDoubleImpactRules;
        data->numOpponents = request->NumPlayers() - 1;
        data->track = request->m_track;
        data->traffic = true;
        data->event = g_eventRequest.m_firstEvent;
        break;
    case MULTI_TEAM_CRUSH:
        g_onlineSetup.mode = &g_onlineTeamCrushRules;
        data->numOpponents = request->NumPlayers() - 1;
        data->track = request->m_track;
        data->traffic = true;
        data->event = g_eventRequest.m_firstEvent;
        break;
    }
}

// FUNCTION: 0x0005fd30
// The online set-up (GAMEMODE_ONLINE): the local car first, the other players' cars from slot 7.
CStageBase *SetupOnlineRace(CEventRequest *request)
{
    SRaceSetupData *data = &g_onlineSetup.setup;
    memset(data, 0, sizeof(*data));
    g_onlineSetup.owner = (CChallenge *)&g_singleRace;
    request->m_used = 1;
    data->numLocal = 1;
    data->numAIDrivers = 0;
    data->cars[0] = request->m_cars[0];
    data->colours[0] = request->m_colours[0];
    if (request->m_rules[2] != MULTI_PARTY_CRASH) {
        for (int i = 1; i < request->NumPlayers(); i++) {
            data->cars[6 + i] = request->m_cars[i];
            data->colours[6 + i] = request->m_colours[i];
        }
    }
    data->traffic = request->m_trafficOn != false;
    SetupOnlineRaceMode(data, request);
    if (request->m_leaveLobby) {
        request->m_leaveLobby = false;
        g_onlineSetup.mode->LeaveLobby();
    }
    g_game.trackList.GetTrackPath(data->trackPath, g_game.trackList.ids[FindTrackIndexInList(data->track)]);
    strcat(data->trackPath, g_gameDataFile);
    return &g_onlineSetup;
}

// FUNCTION: 0x0005ff80
// The set-up of the car viewer (GAMEMODE_CAR_VIEWER): one car, the request's first, and no track.
CStageBase *SetupCarViewer(CEventRequest *request)
{
    memset(&g_carViewer.setup, 0, sizeof(g_carViewer.setup));
    request->m_used = 1;
    g_carViewer.setup.numLocal = 1;
    g_carViewer.setup.cars[0] = request->m_cars[0];
    g_carViewer.setup.colours[0] = 0;
    g_carViewer.setup.track = 0;
    return &g_carViewer;
}

// ==== data this file owns ====
const char *g_gameDataFile = "Gamedata.bgd";             // 0x003EAF30
#include "frontend/frontendrequest.h"
CEventRequest g_eventRequest;                            // 0x00463AF0
char g_unknown463C68[0x10];                              // 0x00463C68 nothing touches it (perhaps the end of the request)
CFrontEndRequest g_frontEndRequest;                      // 0x00463C78
// ==== end of data ====
