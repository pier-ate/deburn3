// Menu-flow state C_vt_003AC1B8 (g_menuFlow+0x120) (config/tu_split.csv tu 126, 0x66490-0x66B6D,
// .CRT$XCU segment 119: headers H1 H2 H3 H5 H4 H6 H7). Only the small helper is decompiled so far;
// the OnMessage handler at 0x66490 is 0x607 bytes (deferred).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/flowscreens.h"

// FUNCTION: 0x00066ac0  (NONMATCHING: allocation. The game keeps the mode in ESI, the owner id in ECX:EDX and the flag byte in a stack slot (read back as a dword); here the owner takes ESI:EDX and the flag CL. tried: switch, if-chain, int flag, mode local)
// Shows the car chosen for the current slot on the car-selection screen. `this` is unused (the
// original is a member; LTCG dropped it and the callee keeps the member's `ret 0xC`).
void C_vt_003AC1B8::ShowCar(CgsID car, int colour)
{
    CEventView &ev = EventView();
    int slot = ev.m_slot;

    CarShow().m_phase = 0;
    CgsID owner = 0;
    bool flag;
    switch (ev.m_mode) {
    case 0: {
        CLobbySlot *lobby = g_fe_463C08;
        if (lobby && lobby->type == 2)
            owner = lobby->id;
        flag = true;
        break;
    }
    case 2:
        if (ev.m_rules[1] != 4 || g_fe_463C64)
            CarShow().m_phase = slot % 2;
        flag = true;
        break;
    case 3:
        flag = false;
        if (ev.m_rules[2] != 1)
            flag = true;
        break;
    default:
        flag = true;
        break;
    }
    OpenCarShow(&CarShow(), ev.m_shade[slot], owner, IsTeamEvent(), flag, 1, car, colour);
}

#ifdef B3_MVP   // MVP draft: not tried in a harness
#include "game/eventrequest.h"
#include "frontend/eventcars.h"
#include "assets/idlist.h"              // GetVehicleClass
#include "game/input.h"

extern bool g_fe_463C63;                // 0x00463C63 (g_eventRequest+0x173)

// The car the car-selection screen shows (g_screenMgr.m_s02B8 +0x08) and its colour (+0x28).
static inline CgsID &CarShowCar() { return *(CgsID *)((char *)&g_screenMgr.m_s02B8 + 8); }
static inline int &CarShowColour() { return *(int *)((char *)&g_screenMgr.m_s02B8 + 0x28); }
static inline CgsID &EventCar(int i) { return *(CgsID *)&EventView().m_cars[i]; }

// The class used for the random opponents: GetVehicleClass, with class 5 split by the car on show
// (inlined three times in the game; it tests the car on show, not `car`).
static inline int EventCarClass(CgsID car)
{
    int cls = GetVehicleClass(car);
    if (cls == 5) {
        CgsID cur = CarShowCar();
        if (cur == 0x790798FBA1173200ui64)
            cls = 4;
        else if (cur == 0x7704283867422A00ui64)
            cls = 6;
        else if (cur == 0x790798FBA1153E00ui64)
            cls = 3;
        else if (cur == 0x790798FBA1163800ui64)
            cls = 2;
        else if (cur == 0x790798FBA1192600ui64 || cur == 0x790798FBA11A2000ui64)
            cls = 5;
        else
            cls = 1;
    }
    return cls;
}

// FUNCTION: 0x00066490 (NONMATCHING MVP draft from the Ghidra pseudo-C and the disassembly (mvploop10))
// The car pick of an event: on enter, shows the first car; a screen result 0 stores the car on show in the
// current slot and moves on (next slot, random opponents of the class, then CEventRequest::Start or the
// state 0x4B8), result 3 steps back a slot or leaves to the mode's previous state. c = the pad.
void C_vt_003AC1B8::OnMessage(int msg, int a, int b, int c)
{
    CEventView &ev = EventView();
    CEventCars &cars = *(CEventCars *)&g_eventRequest;
    if (msg == FLOW_MSG_ENTER) {
        if (ev.m_mode > 0 && ev.m_mode < 3)
            ShowCar(EventCar(0), ev.m_colours[0]);
        else
            ShowCar(0, 0);
        return;
    }
    if (msg != FLOW_MSG_RESULT)
        return;
    if (b == 3) {
        if (ev.m_slot > 0) {
            ev.m_slot--;
            if (ev.m_mode == 2 && ev.m_rules[1] != 4)
                g_race.input.ReleasePlayer(1);
            ShowCar(EventCar(ev.m_slot), ev.m_colours[ev.m_slot]);
            return;
        }
        if (ev.m_mode == 1)
            g_menuFlow.SetState(kState_0E0, 0);
        else if (ev.m_mode == 2)
            g_menuFlow.SetState(ev.m_rules[1] == 4 ? kState_158 : kState_100, 0);
        else
            g_menuFlow.SetState(kState_1A8, 0);
        return;
    }
    if (b != 0)
        return;
    CgsID cur = CarShowCar();
    EventCar(ev.m_slot) = cur;
    ev.m_colours[ev.m_slot] = CarShowColour();
    switch (ev.m_mode) {
    case 1:
        ev.m_slot = 1;
        cars.PickRandomCars(EventCarClass(cur));
        g_menuFlow.SetState(kState_4B8, 0);
        return;
    case 2:
        if (ev.m_rules[1] == 4) {
            if (!g_fe_463C63) {
                if (g_fe_463C64 && ev.m_slot == 1) {
                    g_race.input.m_b3b[1] = 1;
                    g_race.input.padOfPlayer[1] = (char)c;
                }
                ev.m_slot++;
                if (ev.m_slot < ev.m_numCars) {
                    ShowCar(EventCar(ev.m_slot - 1), ev.m_colours[ev.m_slot - 1]);
                    return;
                }
                g_eventRequest.Start();
                ev.m_slot = 0;
                return;
            }
            if (g_fe_463C64) {
                if (ev.m_slot == 0) {
                    ev.m_slot = 1;
                    ShowCar(EventCar(0), ev.m_colours[0]);
                    return;
                }
                g_race.input.padOfPlayer[1] = (char)c;
                g_race.input.m_b3b[1] = 1;
                for (int i = 2; i < ev.m_numCars; i += 2) {
                    EventCar(i) = EventCar(0);
                    EventCar(i + 1) = EventCar(1);
                }
                ev.m_slot = 0;
                g_eventRequest.Start();
                return;
            }
            for (int i = 1; i < ev.m_numCars; i++) {
                EventCar(i) = EventCar(0);
                ev.m_colours[i] = ev.m_colours[0];
            }
            g_eventRequest.Start();
            return;
        }
        if (ev.m_slot < 1) {
            ev.m_slot++;
            ShowCar(EventCar(ev.m_slot), ev.m_colours[ev.m_slot]);
            return;
        }
        ev.m_slot = 2;
        g_race.input.m_b3b[1] = 1;
        g_race.input.padOfPlayer[1] = (char)c;
        {
            int c0 = EventCarClass(EventCar(0));
            int c1 = EventCarClass(EventCar(1));
            cars.PickRandomCars(c0 < c1 ? c0 : c1);
        }
        g_eventRequest.Start();
        return;
    case 3:
    case 4:
        ev.m_slot = 1;
        g_eventRequest.Start();
        return;
    default:
        ev.m_slot = 1;
        g_menuFlow.SetState(kState_4B8, 0);
        return;
    }
}
#endif // B3_MVP
