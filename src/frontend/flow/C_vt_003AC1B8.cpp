// Menu-flow state C_vt_003AC1B8 (g_menuFlow+0x120) (config/tu_split.csv tu 126, 0x66490-0x66B6D,
// .CRT$XCU segment 119: headers H1 H2 H3 H5 H4 H6 H7). Only the small helper is decompiled so far;
// the OnMessage handler at 0x66490 is 0x607 bytes (deferred).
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

extern class CEventRequest g_eventRequest;  // 0x00463AF0
#define g_fe_463C63 IN_OBJECT(g_eventRequest, 0x173, bool *)  // 0x00463C63 (g_eventRequest+0x173)

// The car the car-selection screen shows (g_screenMgr.m_s02B8 +0x08) and its colour (+0x28).
static inline CgsID &CarShowCar() { return *(CgsID *)((char *)&g_screenMgr.m_s02B8 + 8); }
static inline int &CarShowColour() { return *(int *)((char *)&g_screenMgr.m_s02B8 + 0x28); }
static inline CgsID &EventCar(int i) { return *(CgsID *)&EventView().m_cars[i]; }

// The class used for the random opponents: GetVehicleClass, with class 5 split by the car on show
// (inlined three times in the game; it tests the car on show, not `car`).
static __forceinline int EventCarClass(CgsID car)
{
    int cls = GetVehicleClass(car);
    if (cls == 5) {
        // A switch on the 64-bit id: the game's binary compare tree.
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

// FUNCTION: 0x00066490 ?OnMessage@C_vt_003AC1B8@@
// Matched: switch(msg)/switch(b)/switch(mode) give the game's sub/je chains and case order (3/4 before 2);
// the state is read through EventView() (one object, so the slot is re-read after each car store), the loops
// through EventView() each time (indexed, the count re-read); EventCarClass is a 64-bit switch (compare tree).
// The car pick of an event: on enter, shows the first car; a screen result 0 stores the car on show in the
// current slot and moves on (next slot, random opponents of the class, then CEventRequest::Start or the
// state 0x4B8), result 3 steps back a slot or leaves to the mode's previous state. c = the pad.
void C_vt_003AC1B8::OnMessage(int msg, int a, int b, int c)
{
    CEventView &ev = EventView();
    CEventCars &cars = *(CEventCars *)&g_eventRequest;
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case 3:
            if (ev.m_slot > 0) {
                ev.m_slot--;
                if (ev.m_mode == 2 && ev.m_rules[1] != 4)
                    g_game.input.ReleasePlayer(1);
                ShowCar(ev.m_cars[ev.m_slot], ev.m_colours[ev.m_slot]);
                return;
            }
            switch (ev.m_mode) {
            case 1:
                g_menuFlow.SetState(kState_0E0, 3);
                return;
            case 2:
                if (ev.m_rules[1] == 4)
                    g_menuFlow.SetState(kState_158, 3);
                else
                    g_menuFlow.SetState(kState_100, 3);
                return;
            default:
                g_menuFlow.SetState(kState_1A8, 3);
                return;
            }
        case 0:
            // Through EventView() itself, not the `ev` reference: stores through the reference may
            // alias the (escaped) screen manager and force the car on show to be re-read (esc242).
            EventView().m_cars[EventView().m_slot] = CarShowCar();
            EventView().m_colours[EventView().m_slot] = CarShowColour();
            switch (ev.m_mode) {
            case 1:
                ev.m_slot = 1;
                cars.PickRandomCars(EventCarClass(CarShowCar()));
                g_menuFlow.SetState(kState_4B8, 0);
                return;
            case 3:
            case 4:
                ev.m_slot = 1;
                g_eventRequest.Start();
                return;
            case 2:
                if (ev.m_rules[1] == 4) {
                    if (g_fe_463C63) {
                        if (g_tourPairs) {
                            if (ev.m_slot == 0) {
                                ev.m_slot = 1;
                                ShowCar(ev.m_cars[0], ev.m_colours[0]);
                                return;
                            }
                            g_game.input.padOfPlayer[1] = (char)c;
                            g_game.input.m_b3b[1] = 1;
                            for (int i = 2; i < EventView().m_numCars; i += 2) {
                                EventView().m_cars[i] = EventView().m_cars[0];
                                EventView().m_cars[i + 1] = EventView().m_cars[1];
                            }
                            ev.m_slot = 0;
                            g_eventRequest.Start();
                            return;
                        }
                        for (int i = 1; i < EventView().m_numCars; i++) {
                            EventView().m_cars[i] = EventView().m_cars[0];
                            EventView().m_colours[i] = EventView().m_colours[0];
                        }
                        g_eventRequest.Start();
                        return;
                    }
                    if (g_tourPairs && ev.m_slot == 1) {
                        g_game.input.m_b3b[1] = 1;
                        g_game.input.padOfPlayer[1] = (char)c;
                    }
                    ev.m_slot++;
                    if (ev.m_slot < ev.m_numCars) {
                        ShowCar(ev.m_cars[ev.m_slot - 1], ev.m_colours[ev.m_slot - 1]);
                        return;
                    }
                    g_eventRequest.Start();
                    ev.m_slot = 0;
                    return;
                }
                if (ev.m_slot >= 1) {
                    ev.m_slot = 2;
                    g_game.input.m_b3b[1] = 1;
                    g_game.input.padOfPlayer[1] = (char)c;
                    int c0 = EventCarClass(ev.m_cars[0]);
                    int c1 = EventCarClass(ev.m_cars[1]);
                    CEventRequest *req = &g_eventRequest;
                    if (c0 < c1)
                        ((CEventCars *)req)->PickRandomCars(c0);
                    else
                        ((CEventCars *)req)->PickRandomCars(c1);
                    req->Start();
                    return;
                }
                ev.m_slot++;
                ShowCar(ev.m_cars[ev.m_slot], ev.m_colours[ev.m_slot]);
                return;
            default:
                ev.m_slot = 1;
                g_menuFlow.SetState(kState_4B8, 0);
                return;
            }
        }
        return;
    case FLOW_MSG_ENTER:
        if (ev.m_mode > 0 && ev.m_mode <= 2)
            ShowCar(ev.m_cars[0], ev.m_colours[0]);
        else
            ShowCar(0, 0);
        return;
    }
}

// FUNCTION: 0x00066ac0  (h5p 38 -> MATCH: EventView() written at every use, no reference local for it (with one: 51-65).
// History: esc394 124 -> 38: OpenCarShow's isTeam/flag/one are bool in the header now (the int declaration made our call widen both with movzx; the flag now lives in the game's byte slot read back as a dword); left: allocation, the game keeps the mode in ESI and the owner id in ECX:EDX, ours mode ECX, owner EDX:ESI, and the shade load sits after the IsTeamEvent call in the game; tried: switch, if-chain, int flag, mode local, owner declared first (38), `flag = true; if (..) flag = false;` (69); esc396: the IsTeamEvent stand-in now clobbers only EAX like the game (xmmclobber GP row gone): no change, 38; `ev.m_mode` re-read for the switch and/or the `== 3` test gives the game's mode=ESI, owner=ECX:EDX but the zero register becomes owner.hi instead of owner.lo (the `0x463C64` / null tests and `false` stop using it) and the `== 1` compare shares the `1` of `flag = true` (51 both ways))
// f11b (38, no change): the whole diff is one rotation (game owner.lo/zero ECX, owner.hi EDX, mode ESI; ours EDX,
// ESI, ECX). `owner = 0` after the m_phase store: identical code (38). No mode local (ev.m_mode in the switch and
// in the `== 3` test) with m_phase before owner: mode ESI, owner ECX:EDX as the game, but the shared zero is again
// owner.hi and the flag set-up changes (53, 61 instructions).
// f40b (38, no change; 19 variants): two basins. 38 (rotation): mode declared first / after the m_phase store,
// `CgsID owner; .. owner = 0;`, a `team` local for IsTeamEvent, a `slot` local, flag as `!(a && b)`. 51 (mode ESI,
// owner ECX:EDX, but zero = owner.hi and a shared `1`): any re-read of ev.m_mode (switch, test, or both), with the
// flag as `!(..)`, `!= ||`, inverted if/else. Worse: a `case 3:` arm for the flag 87-89, nested ifs 53-123.
// IsTeamEvent 0x5EB90 takes no register argument (convprobe), so mode's ESI is not an argument home.
// Shows the car chosen for the current slot on the car-selection screen. `this` is unused (the
// original is a member; LTCG dropped it and the callee keeps the member's `ret 0xC`).
void C_vt_003AC1B8::ShowCar(CgsID car, int colour)
{
    CgsID owner = 0;
    CarShow().m_phase = 0;
    switch (EventView().m_mode) {
    case 0:
        if (g_fe_463C08 && g_fe_463C08->type == 2)
            owner = g_fe_463C08->id;
        break;
    case 2:
        if (EventView().m_rules[1] != 4 || g_tourPairs)
            CarShow().m_phase = EventView().m_slot % 2;
        break;
    }
    bool flag = !(EventView().m_mode == 3 && EventView().m_rules[2] == 1);
    OpenCarShow(&CarShow(), EventView().m_shade[EventView().m_slot], owner, IsTeamEvent(), flag, true, car, colour);
}
