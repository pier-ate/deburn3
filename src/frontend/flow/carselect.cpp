// Menu-flow state of choosing the cars for an event (CB3CarSelectState, g_menuFlow+0x120).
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
#include "frontend/flowscreens.h"

#include "game/eventrequest.h"
#include "assets/idlist.h"              // GetVehicleClass
#include "game/input.h"
#include "track/series.h"               // CChallengeInfo

// The cars of the request as whole ids.
static inline CgsID *RequestCars(CEventRequest &request) { return (CgsID *)request.m_cars; }

// The car that was chosen last on the car selection screen, and its colour.
static inline CgsID &CarShowCar() { return g_screenMgr.m_carSelect.m_car; }
static inline int &CarShowColour() { return g_screenMgr.m_carSelect.m_colour; }

// The class of the random opponents for a player's car: the car's own, but most special cars (VCLASS_HSPC) race against cars of
// an ordinary class; only HSPCCAR24 and HSPCCAR25 race against each other. That class is looked up by the car chosen last, not
// by `car`; with two players that is the second player's car, so a special car of the first player can get the wrong class (a
// mistake of the original).
static __forceinline int EventCarClass(CgsID car)
{
    int vehicleClass = GetVehicleClass(car);
    if (vehicleClass == VCLASS_HSPC) {
        // Must stay a switch.
        switch (CarShowCar()) {
        case 0x790798FBA1173200ui64:        // HSPCCAR22
            vehicleClass = VCLASS_SUPR;
            break;
        case 0x7704283867422A00ui64:        // HEVYCAR36
            vehicleClass = VCLASS_HEVY;
            break;
        case 0x790798FBA1153E00ui64:        // HSPCCAR20
            vehicleClass = VCLASS_SPRT;
            break;
        case 0x790798FBA1163800ui64:        // HSPCCAR21
            vehicleClass = VCLASS_CUPE;
            break;
        case 0x790798FBA1192600ui64:        // HSPCCAR24
        case 0x790798FBA11A2000ui64:        // HSPCCAR25
            vehicleClass = VCLASS_HSPC;
            break;
        default:
            vehicleClass = VCLASS_MSCL;
            break;
        }
    }
    return vehicleClass;
}

// FUNCTION: 0x00066490 ?OnMessage@CB3CarSelectState@@
// The choice of the cars for an event. Entering shows the first car. Accept stores the car on show in the current slot and moves
// on: to the next player's car, or with random opponents of the class to the event or the videos before it (the World Tour's
// events choose their opponents when they start, game/eventrecords.cpp). Back steps to the car before or leaves for the menu that
// the mode came from; the argument 3 tells that menu to open at its last step. For a result c is the pad that confirmed: it
// becomes the second player's.
// Where g_eventRequest is written instead of `ev`, and the order of the cases, must stay.
void CB3CarSelectState::OnMessage(int msg, int a, int b, int c)
{
    CEventRequest &ev = g_eventRequest;
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_BACK:
            if (ev.m_slot > 0) {
                ev.m_slot--;
                if (ev.m_mode == GAMEMODE_MULTIPLAYER && ev.m_rules[1] != MULTI_PARTY_CRASH)
                    g_game.input.ReleasePlayer(1);
                ShowCar(RequestCars(ev)[ev.m_slot], ev.m_colours[ev.m_slot]);
                return;
            }
            switch (ev.m_mode) {
            case GAMEMODE_SINGLE_EVENT:
                g_menuFlow.SetState(kMenuStateOnePlayerModeSelect, 3);
                return;
            case GAMEMODE_MULTIPLAYER:
                if (ev.m_rules[1] == MULTI_PARTY_CRASH)
                    g_menuFlow.SetState(kMenuStatePartyCrashSetup, 3);
                else
                    g_menuFlow.SetState(kMenuStateTwoPlayerModeSelect, 3);
                return;
            default:
                g_menuFlow.SetState(kMenuStateCrashNav, 3);
                return;
            }
        case CFrontEndShared::RESULT_DONE_0:
            RequestCars(g_eventRequest)[g_eventRequest.m_slot] = CarShowCar();
            g_eventRequest.m_colours[g_eventRequest.m_slot] = CarShowColour();
            switch (ev.m_mode) {
            case GAMEMODE_SINGLE_EVENT:
                ev.m_slot = 1;
                ev.PickRandomCars(EventCarClass(CarShowCar()));
                g_menuFlow.SetState(kMenuStatePreEventVideos, 0);
                return;
            case GAMEMODE_ONLINE:
            case GAMEMODE_CAR_VIEWER:
                ev.m_slot = 1;
                g_eventRequest.Start();
                return;
            case GAMEMODE_MULTIPLAYER:
                if (ev.m_rules[1] == MULTI_PARTY_CRASH) {
                    if (g_eventRequest.m_sameCar) {
                        // One car for all, or in pairs one for all the first and one for all the second players.
                        if (g_tourPairs) {
                            if (ev.m_slot == 0) {
                                ev.m_slot = 1;
                                ShowCar(RequestCars(ev)[0], ev.m_colours[0]);
                                return;
                            }
                            g_game.input.padOfPlayer[1] = (char)c;
                            g_game.input.padAssigned[1] = 1;
                            for (int i = 2; i < g_eventRequest.m_numCars; i += 2) {
                                RequestCars(g_eventRequest)[i] = RequestCars(g_eventRequest)[0];
                                RequestCars(g_eventRequest)[i + 1] = RequestCars(g_eventRequest)[1];
                            }
                            ev.m_slot = 0;
                            g_eventRequest.Start();
                            return;
                        }
                        for (int i = 1; i < g_eventRequest.m_numCars; i++) {
                            RequestCars(g_eventRequest)[i] = RequestCars(g_eventRequest)[0];
                            g_eventRequest.m_colours[i] = g_eventRequest.m_colours[0];
                        }
                        g_eventRequest.Start();
                        return;
                    }
                    // Everyone chooses a car, one after the other.
                    if (g_tourPairs && ev.m_slot == 1) {
                        g_game.input.padAssigned[1] = 1;
                        g_game.input.padOfPlayer[1] = (char)c;
                    }
                    ev.m_slot++;
                    if (ev.m_slot < ev.m_numCars) {
                        ShowCar(RequestCars(ev)[ev.m_slot - 1], ev.m_colours[ev.m_slot - 1]);
                        return;
                    }
                    g_eventRequest.Start();
                    ev.m_slot = 0;
                    return;
                }
                if (ev.m_slot >= 1) {
                    // The second player has chosen too: opponents of the lower one of the two classes.
                    ev.m_slot = 2;
                    g_game.input.padAssigned[1] = 1;
                    g_game.input.padOfPlayer[1] = (char)c;
                    int class1 = EventCarClass(RequestCars(ev)[0]);
                    int class2 = EventCarClass(RequestCars(ev)[1]);
                    CEventRequest *req = &g_eventRequest;
                    if (class1 < class2)
                        req->PickRandomCars(class1);
                    else
                        req->PickRandomCars(class2);
                    req->Start();
                    return;
                }
                ev.m_slot++;
                ShowCar(RequestCars(ev)[ev.m_slot], ev.m_colours[ev.m_slot]);
                return;
            default:
                ev.m_slot = 1;
                g_menuFlow.SetState(kMenuStatePreEventVideos, 0);
                return;
            }
        }
        return;
    case FLOW_MSG_ENTER:
        if (ev.m_mode > GAMEMODE_WORLD_TOUR && ev.m_mode <= GAMEMODE_MULTIPLAYER)
            ShowCar(RequestCars(ev)[0], ev.m_colours[0]);
        else
            ShowCar(0, 0);
        return;
    }
}

// FUNCTION: 0x00066ac0
// Shows the car chosen for the current slot on the car-selection screen. g_eventRequest must be written out at
// every use.
void CB3CarSelectState::ShowCar(CgsID car, int colour)
{
    CgsID onlyCar = 0;                  // the only car that can be chosen, 0 = any
    CarShow().m_player = 0;
    switch (g_eventRequest.m_mode) {
    case GAMEMODE_WORLD_TOUR:
        if (g_eventRequest.m_series && g_eventRequest.m_series->type == 2)      // the event names a car (flow/worldmap.cpp)
            onlyCar = g_eventRequest.m_series->id;
        break;
    case GAMEMODE_MULTIPLAYER:
        if (g_eventRequest.m_rules[1] != MULTI_PARTY_CRASH || g_tourPairs)
            CarShow().m_player = g_eventRequest.m_slot % 2;
        break;
    }
    bool special = !(g_eventRequest.m_mode == GAMEMODE_ONLINE && g_eventRequest.m_rules[2] == MULTI_ROAD_RAGE);
    OpenCarShow(&CarShow(), g_eventRequest.m_carClasses[g_eventRequest.m_slot], onlyCar, IsCrashEventRequested(), special, true, car, colour);
}
