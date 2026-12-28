// A player's camera state (vtable 0x3A964C, race/playerflow.h), installed by 0x15900 at owner+0x1E0.
// The replay: a camera at the side of the road watches the player's car and is put to a new place every few seconds, the sooner
// the faster the car goes. Messages lead to other states.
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
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/inobject.h"
#include "cg1/statemachine.h"
#include "race/playerflow.h"
#include "game/racers.h"
#include "gamemodes/gamemode.h"         // g_racerSlots
#include "core/maths.h"
#include "core/rdataconst.h"

// CB3Game +0x2E210 (include/game/b3game.h).
#define g_raceFrameTime IN_OBJECT(g_game, 0x2e210, float *)  // 0x004D53B0

inline float RacerSpeed(const CRacer *r)
{
    return r->speed;
}

#include "race/flowstates.h"     // CB3PlayerCameraStateReplay

// FUNCTION: 0x00168d60
// Works out from the racer's speed how long the next shot lasts (2 * speed, 15 to 50 m, divided by the speed, and one second
// more; at most 3 s) and starts a new shot of the player's own racer from the side of the road (sub-state 8, m_trackSideMode 0).
void CB3PlayerCameraStateReplay::SetNextCut(CB3PlayerCameraManager *flow)
{
    const CRacer *racer = g_raceState.racers[flow->m_racer];
    float wait = ClampF(2.0f * RacerSpeed(racer), 15.0f, 50.0f);
    if (!(Abs(RacerSpeed(racer)) <= kNearZero))
        wait = MinF(3.0f, wait / RacerSpeed(racer) + 1.0f);
    else
        wait = 3.0f;
    m_wait = wait;
    flow->m_trackSideMode = 0;
    {
        // ONLY-MATCHING: the racer index goes through a one-element array and a pointer.
        unsigned racerSlot[1];
        racerSlot[0] = flow->m_racer;
        unsigned *p = racerSlot;
        flow->m_trackSideRacer = p[0];
    }
    flow->SetActiveBehaviour(CAMVIEW_ROADSIDE);
}

// FUNCTION: 0x00168e50
void CB3PlayerCameraStateReplay::OnMessage(int msg, int context, int a, int b)
{
    CB3PlayerCameraManager *flow = (CB3PlayerCameraManager *)context;
    switch (msg) {
    case STATEMSG_ENTER:
        SetNextCut(flow);
        m_time = 0.0f;
        m_wait = 3.0f;
        break;
    case STATEMSG_UPDATE:
        m_time += g_raceFrameTime;
        if (m_time > m_wait) {
            SetNextCut(flow);
            m_time = 0.0f;
        }
        break;
    case STATEMSG_NOTIFY:
        switch (a) {
        case CAMEVENT_INACTIVE:
            flow->SetState(CAMSTATE_INACTIVE, 0);
            break;
        case CAMEVENT_CRASH_MODE:
            flow->SetState(CAMSTATE_CRASH_MODE, (int)g_racerSlots[flow->m_racer].m_object);
            break;
        case CAMEVENT_IN_GAME:
            flow->SetState(CAMSTATE_IN_GAME, 0);
            break;
        case CAMEVENT_EDITOR:
            flow->SetState(CAMSTATE_EDITOR, b);
            break;
        case CAMEVENT_INTRO:
            flow->SetState(CAMSTATE_INTRO, b);
            break;
        case CAMEVENT_OUTRO:
            flow->SetState(CAMSTATE_OUTRO, b);
            break;
        }
        break;
    }
}
