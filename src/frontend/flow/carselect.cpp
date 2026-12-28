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
#include "frontend/eventcars.h"
#include "assets/idlist.h"              // GetVehicleClass
#include "game/input.h"
#include "track/series.h"               // CSeriesInfo

// The cars of the request as whole ids.
static inline CgsID *RequestCars(CEventRequest &request) { return (CgsID *)request.m_cars; }

// The car chosen on the car selection screen and its colour.
static inline CgsID &CarShowCar() { return g_screenMgr.m_carSelect.m_car; }
static inline int &CarShowColour() { return g_screenMgr.m_carSelect.m_colour; }

// The class used for the random opponents: GetVehicleClass, with class 5 split by the car on show (it tests the
// car on show, not `car`, in the original too).
static __forceinline int EventCarClass(CgsID car)
{
    int cls = GetVehicleClass(car);
    if (cls == 5) {
        // Must stay a switch.
        switch (CarShowCar()) {
        case 0x790798FBA1173200ui64:
            cls = 4;
            break;
        case 0x7704283867422A00ui64:
            cls = 6;
            break;
        case 0x790798FBA1153E00ui64:
            cls = 3;
            break;
        case 0x790798FBA1163800ui64:
            cls = 2;
            break;
        case 0x790798FBA1192600ui64:
        case 0x790798FBA11A2000ui64:
            cls = 5;
            break;
        default:
            cls = 1;
            break;
        }
    }
    return cls;
}

// FUNCTION: 0x00066490 ?OnMessage@CB3CarSelectState@@
// The car pick of an event: on enter, shows the first car; a screen result 0 stores the car on show in the
// current slot and moves on (next slot, random opponents of the class, then CEventRequest::Start or the
// videos before the event, kMenuStatePreEventVideos), result 3 steps back a slot or leaves to the mode's previous
// state. c = the pad.
// Where g_eventRequest is written instead of `ev`, and the order of the cases, must stay.
void CB3CarSelectState::OnMessage(int msg, int a, int b, int c)
{
    CEventRequest &ev = g_eventRequest;
    CEventCars &cars = *(CEventCars *)&g_eventRequest;
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case 3:
            if (ev.m_slot > 0) {
                ev.m_slot--;
                if (ev.m_mode == 2 && ev.m_rules[1] != 4)
                    g_game.input.ReleasePlayer(1);
                ShowCar(RequestCars(ev)[ev.m_slot], ev.m_colours[ev.m_slot]);
                return;
            }
            switch (ev.m_mode) {
            case 1:
                g_menuFlow.SetState(kMenuStateOnePlayerModeSelect, 3);
                return;
            case 2:
                if (ev.m_rules[1] == 4)
                    g_menuFlow.SetState(kMenuStatePartyCrashSetup, 3);
                else
                    g_menuFlow.SetState(kMenuStateTwoPlayerModeSelect, 3);
                return;
            default:
                g_menuFlow.SetState(kMenuStateCrashNav, 3);
                return;
            }
        case 0:
            RequestCars(g_eventRequest)[g_eventRequest.m_slot] = CarShowCar();
            g_eventRequest.m_colours[g_eventRequest.m_slot] = CarShowColour();
            switch (ev.m_mode) {
            case 1:
                ev.m_slot = 1;
                cars.PickRandomCars(EventCarClass(CarShowCar()));
                g_menuFlow.SetState(kMenuStatePreEventVideos, 0);
                return;
            case 3:
            case 4:
                ev.m_slot = 1;
                g_eventRequest.Start();
                return;
            case 2:
                if (ev.m_rules[1] == 4) {
                    if (g_eventRequest.m_sameCar) {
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
                    ev.m_slot = 2;
                    g_game.input.padAssigned[1] = 1;
                    g_game.input.padOfPlayer[1] = (char)c;
                    int c0 = EventCarClass(RequestCars(ev)[0]);
                    int c1 = EventCarClass(RequestCars(ev)[1]);
                    CEventRequest *req = &g_eventRequest;
                    if (c0 < c1)
                        ((CEventCars *)req)->PickRandomCars(c0);
                    else
                        ((CEventCars *)req)->PickRandomCars(c1);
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
        if (ev.m_mode > 0 && ev.m_mode <= 2)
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
    CgsID owner = 0;
    CarShow().m_player = 0;
    switch (g_eventRequest.m_mode) {
    case 0:
        if (g_eventRequest.m_series && g_eventRequest.m_series->type == 2)
            owner = g_eventRequest.m_series->id;
        break;
    case 2:
        if (g_eventRequest.m_rules[1] != 4 || g_tourPairs)
            CarShow().m_player = g_eventRequest.m_slot % 2;
        break;
    }
    bool flag = !(g_eventRequest.m_mode == 3 && g_eventRequest.m_rules[2] == 1);
    OpenCarShow(&CarShow(), g_eventRequest.m_carClasses[g_eventRequest.m_slot], owner, IsTeamEvent(), flag, true, car, colour);
}
