// A view of the event request (g_eventRequest, 0x00463AF0; game/eventrequest.h) as the car picker
// sees it (frontend_001.cpp, 0x5FFD0/0x60120). Placeholder names.
//
// MERGE ITEM (eventrequest.h owner): fold these members into CEventRequest.
#ifndef FRONTEND_EVENTCARS_H
#define FRONTEND_EVENTCARS_H

#include "core/defs.h"                  // CgsID
#include "core/random.h"
#include "frontend/randomunlock.h"

inline unsigned FeRandInt()
{
    CRandom &r = g_feRandom;
    r.a = (r.a << 16) + (short)((unsigned)r.a >> 16);
    r.a += r.b;
    r.b += r.a;
    return r.a;
}

enum { kNumCarShades = 3 };

class CEventCars
{
public:
    // 0x0005FFD0 (this=ESI, ret 4): fills the random-car slots [m_first, m_first + m_count) with
    // a car of class `cls` and a shade, avoiding repeats of the same car in the same shade.
    void PickRandomCars(int cls);
    // 0x00060120 (this and cls on the stack, ret 8): picks one car id of the class from the
    // vehicle list (at most 3 uses of a car; owned cars first, anything of the class otherwise).
    CgsID PickCar(int cls);

    char   pad00[0x18];
    int    m_count;                     // +0x18 number of random slots
    char   pad1C[0x30 - 0x1C];
    int    m_first;                     // +0x30 first random slot
    char   pad34[0x80 - 0x34];
    CgsID  m_cars[8];                   // +0x80
    int    m_shades[8];                 // +0xC0
};

// 0x0044CFC8: one flag per car (FindCarIndex order): the car is unlocked.
extern char g_carUnlocked[67];

#endif
