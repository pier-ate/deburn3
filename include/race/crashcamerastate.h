// A player's camera state while the car crashes and comes back (vtable 0x3A94F4, race/playerflow.h).
#ifndef RACE_CRASHCAMERASTATE_H
#define RACE_CRASHCAMERASTATE_H

#include "cg1/statemachine.h"
#include "race/playerflow.h"

struct CRacer;

class C_vt_003A94F4 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x168FC0

    CRacer *m_racer;                    // +0x18 the racer being watched
    float   m_1c;                       // +0x1C
};

// 0x169390 (flow=EAX, state=EDI; caller-pop): the state's method with its owner passed in EAX.
void EnterCrash(CPlayerFlow *flow, C_vt_003A94F4 *self);

#endif
