// A second view of the event request (CEventRequest g_eventRequest 0x463AF0, game/eventrequest.h) from +0x20 on. It has nothing to
// do with the World Tour, in spite of the names g_tourSetup and toursetup.h: the menu states of the Crash Party
// (flow/partycrash.cpp), of a single event, of events for two players and of the online lobby write through it. players = m_numCars, rounds = m_numEvents, index = m_slot, cls = m_carClasses,
// crashEvents = m_events. Its two tables are longer than the real ones. Must stay one object (0x6B380).
#ifndef FRONTEND_TOURSETUP_H
#define FRONTEND_TOURSETUP_H
#include "core/inobject.h"
#include "core/defs.h"

// cls[] runs over CEventRequest's m_cars and m_colours (only the first `players` entries, at most 8, are used), crashEvents[] over
// m_series and what follows it (only the first `rounds`, at most 5, are used).
struct SPartySetup
{
    int   m_pad00;                         // +0x00 0x463B10
    int   players;                         // +0x04 0x463B14
    int   rounds;                       // +0x08 0x463B18 the number of rounds
    int   m_pad0C;                         // +0x0C 0x463B1C
    int   index;                        // +0x10 0x463B20 the cls[] slot being picked (0x6DE50)
    int   m_pad14;                         // +0x14 0x463B24
    int   m_pad18;                         // +0x18 0x463B28 (CEventRequest::m_startDamage)
    int   cls[45];                      // +0x1C 0x463B2C
    CgsID crashEvents[10];                   // +0xD0 0x463BE0 the crash event picked for each round
};
#define g_tourSetup IN_OBJECT(g_eventRequest, 0x20, SPartySetup *)  // 0x00463B10

#endif
