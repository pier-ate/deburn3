// A player's camera state during the rolling start of a race (vtable 0x3A94F4, race/playerflow.h). It has nothing to do with crashes.
#ifndef RACE_ROLLINGSTARTCAMERASTATE_H
#define RACE_ROLLINGSTARTCAMERASTATE_H

#include "cg1/statemachine.h"
#include "race/playerflow.h"

struct CRacer;

// While the cars roll towards the line, three cameras fixed to the player's car (CB3PlayerCameraManager::m_startShots, places chosen
// at random) follow one another in slow glides; the last glide ends at the camera behind the car. m_restartDelay is the rest
// between two glides, -1 = none runs.
class CB3PlayerCameraStateRollingStart : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x168FC0

    CRacer *m_racer;                    // +0x18 the racer being watched
    float   m_restartDelay;                       // +0x1C
};

// 0x169390 (flow=EAX, state=EDI; caller-pop): the state's method with its owner passed in EAX. Begins the rolling start (the name
// is wrong).
void BeginRollingStart(CB3PlayerCameraManager *flow, CB3PlayerCameraStateRollingStart *self);

#endif
