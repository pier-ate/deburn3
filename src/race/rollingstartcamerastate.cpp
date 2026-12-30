// A player's camera state during the rolling start of a race (vtable 0x3A94F4, race/playerflow.h).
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
#include "race/rollingstartcamerastate.h"
#include "core/rdataconst.h"            // kOnePoint4
#include "game/racers.h"
#include "core/random.h"
#include <xtl.h>

// CB3Game +0x2E210 (include/game/b3game.h).
#define g_raceFrameTime IN_OBJECT(g_game, 0x2e210, float *)  // 0x004D53B0
void BeginRollingStart(CB3PlayerCameraManager *flow, CB3PlayerCameraStateRollingStart *self);

// FUNCTION: 0x00168FC0
// Rolling start state handler: on notifications it switches the player flow to the matching state; on
// update it steps through the other two start cameras (CAMVIEW_START_2 and _3) once the delay m_restartDelay runs out.
// `partner` is the flow itself, read from its timer. The two Update transitions must each keep their own copy of the restart
// of the timer (CFlowTimer::Start), and the start time must be copied as an int.
void CB3PlayerCameraStateRollingStart::OnMessage(int msg, int context, int notification, int param)
{
    CB3PlayerCameraManager *flow = (CB3PlayerCameraManager *)context;
    switch (msg)
    {
    case STATEMSG_INIT:
        flow->m_startShots[0].m_point = 12;     // one past the 12 sets of places, until BeginRollingStart chooses one
        m_restartDelay = -1.0f;
        return;
    case STATEMSG_ENTER:
        BeginRollingStart(flow, this);
        return;
    case STATEMSG_NOTIFY:
        switch (notification)
        {
        case CAMEVENT_IN_GAME:
        {
            // Off: the last start camera ends behind the car; glide on to the bumper if that is the player's view.
            int mode = flow->m_viewState;
            if (mode != CAMVIEW_BEHIND)
            {
                flow->m_timer.toState = mode;
                flow->m_timer.curve = BLENDCURVE_VERY_SMOOTH;
                flow->m_timer.mode = BLENDCLOCK_REAL;
                CB3PlayerCameraManager *partner = (CB3PlayerCameraManager *)flow->m_timer.owner;
                flow->m_timer.fromState = CAMVIEW_BEHIND;
                flow->m_timer.duration = 0.5f;
                *(int *)&flow->m_timer.startTime = *(int *)&partner->m_timeNoSlowMo;
                partner->m_flags &= ~(1ui64 << CAMVIEW_BEHIND);
                partner = (CB3PlayerCameraManager *)flow->m_timer.owner;
                if (partner->m_live)
                    partner->m_states[CAMVIEW_BLEND]->Enter(partner->m_context);
                partner->m_flags |= PLAYERFLOW_BLENDING;
            }
            flow->SetState(CAMSTATE_IN_GAME, 0);
            return;
        }
        case CAMEVENT_INTRO:
            flow->SetState(CAMSTATE_INTRO, 0);
            return;
        case CAMEVENT_REPLAY:
            flow->SetState(CAMSTATE_REPLAY, 0);
            return;
        case CAMEVENT_EDITOR:
            flow->SetState(CAMSTATE_EDITOR, param);
            return;
        case CAMEVENT_INACTIVE:
            flow->SetState(CAMSTATE_INACTIVE, param);
            return;
        case CAMEVENT_ROLLING_START:
            BeginRollingStart(flow, this);
            return;
        }
        return;
    case STATEMSG_UPDATE:
        // Each glide that has arrived rests for 0.1 s ..
        if ((flow->m_flags & PLAYERFLOW_BLENDING) == 0 && flow->m_timer.toState == CAMVIEW_START_2 && m_restartDelay == -1.0f)
        {
            m_restartDelay = 0.1f;
            return;
        }
        if (!flow->TestFlag(CAMVIEW_BLEND) && flow->m_timer.toState == CAMVIEW_START_3 && m_restartDelay == -1.0f)
        {
            m_restartDelay = 0.1f;
            return;
        }
        // .. then the next one starts: from the second start camera to the third, and from there to the view behind the car.
        if (!flow->TestFlag(CAMVIEW_BLEND) && flow->m_timer.toState == CAMVIEW_START_2 && m_restartDelay <= 0.0f)
        {
            flow->SetActiveBehaviour(CAMVIEW_START_2);
            CB3PlayerCameraManager *partner = (CB3PlayerCameraManager *)flow->m_timer.owner;
            flow->m_timer.fromState = CAMVIEW_START_2;
            flow->m_timer.toState = CAMVIEW_START_3;
            flow->m_timer.curve = BLENDCURVE_SMOOTH;
            flow->m_timer.mode = BLENDCLOCK_REAL;
            flow->m_timer.duration = kOnePoint4;
            *(int *)&flow->m_timer.startTime = *(int *)&partner->m_timeNoSlowMo;
            partner->m_flags &= ~(1ui64 << CAMVIEW_START_2);
            partner = (CB3PlayerCameraManager *)flow->m_timer.owner;
            if (partner->m_live)
                partner->m_states[CAMVIEW_BLEND]->Enter(partner->m_context);
            partner->m_flags |= PLAYERFLOW_BLENDING;
            m_restartDelay = -1.0f;
            return;
        }
        if (!flow->TestFlag(CAMVIEW_BLEND) && flow->m_timer.toState == CAMVIEW_START_3 && m_restartDelay <= 0.0f)
        {
            CB3PlayerCameraManager *partner = (CB3PlayerCameraManager *)flow->m_timer.owner;
            flow->m_timer.fromState = CAMVIEW_START_3;
            flow->m_timer.toState = CAMVIEW_BEHIND;
            flow->m_timer.curve = BLENDCURVE_SMOOTH;
            flow->m_timer.mode = BLENDCLOCK_REAL;
            flow->m_timer.duration = 1.0f;
            *(int *)&flow->m_timer.startTime = *(int *)&partner->m_timeNoSlowMo;
            partner->m_flags &= ~(1ui64 << CAMVIEW_START_3);
            partner = (CB3PlayerCameraManager *)flow->m_timer.owner;
            if (partner->m_live)
                partner->m_states[CAMVIEW_BLEND]->Enter(partner->m_context);
            partner->m_flags |= PLAYERFLOW_BLENDING;
            m_restartDelay = -1.0f;
            return;
        }
        if (m_restartDelay > 0.0f)
            m_restartDelay -= g_raceFrameTime;
        return;
    }
}

// FUNCTION: 0x00169390
// Enters the state: seeds a random generator from the performance counter, picks one of the 12 sets of places
// round the car (g_camEyePts, camera/carviewcamera.cpp; each of the three start cameras has its own place in the set), and starts the blend from the first to the second.
void BeginRollingStart(CB3PlayerCameraManager *flow, CB3PlayerCameraStateRollingStart *self)
{
    __declspec(align(8)) LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    CRandom rnd;
    rnd.a = ~now.LowPart;
    rnd.b = now.LowPart;
    self->m_racer = g_raceState.racers[flow->m_racer];
    unsigned char cameraVariant = (unsigned char)(rnd.Int() % 12);
    flow->m_startShots[0].m_point = cameraVariant;
    flow->m_startShots[1].m_point = cameraVariant;
    flow->m_startShots[2].m_point = cameraVariant;
    flow->SetActiveBehaviour(CAMVIEW_START_1);
    CB3PlayerCameraManager *partner = (CB3PlayerCameraManager *)flow->m_timer.owner;
    flow->m_timer.fromState = CAMVIEW_START_1;
    flow->m_timer.toState = CAMVIEW_START_2;
    flow->m_timer.curve = BLENDCURVE_SMOOTH;
    flow->m_timer.mode = BLENDCLOCK_REAL;
    flow->m_timer.duration = kOnePoint4;
    *(int *)&flow->m_timer.startTime = *(int *)&partner->m_timeNoSlowMo;
    partner->m_flags &= ~(1ui64 << CAMVIEW_START_1);
    partner = (CB3PlayerCameraManager *)flow->m_timer.owner;
    if (partner->m_live)
        partner->m_states[CAMVIEW_BLEND]->Enter(partner->m_context);
    partner->m_flags |= PLAYERFLOW_BLENDING;
}
