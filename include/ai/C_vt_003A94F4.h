// A per-player flow state (vtable 0x3A94F4, config/tu_split.csv tu 455, 0x168FC0-0x169490).
// Names are placeholders.
#ifndef AI_C_VT_003A94F4_H
#define AI_C_VT_003A94F4_H

#include "cg1/statemachine.h"
#include "race/playerflow.h"

struct CRacer;

class C_vt_003A94F4 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x168FC0 (not decompiled)

    CRacer *m_racer;                    // +0x18 the racer being watched
    float   m_1c;                       // +0x1C
};

// 0x169390 (flow=EAX, state=EDI; caller-pop): the state's method with its owner passed in EAX.
void EnterCrash(CPlayerFlow *flow, C_vt_003A94F4 *self);

#endif
