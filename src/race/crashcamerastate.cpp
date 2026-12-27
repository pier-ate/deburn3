// A player's camera state while the car crashes and comes back (vtable 0x3A94F4, race/playerflow.h). Names are placeholders.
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
#include "race/crashcamerastate.h"
#include "core/rdataconst.h"            // g_k3925A4
#include "game/racers.h"
#include "core/random.h"
#include <xtl.h>

// Raw views of fields that include/race/playerflow.h does not name.
static inline unsigned char &FlowByte(CB3PlayerCameraManager *f, int off) { return *(unsigned char *)((char *)f + off); }
static inline int &FlowInt(CB3PlayerCameraManager *f, int off)             { return *(int *)((char *)f + off); }
static inline float &FlowFloat(CB3PlayerCameraManager *f, int off)         { return *(float *)((char *)f + off); }

// CB3Game +0x2E210 (include/game/raceobj.h).
#define g_raceFrameTime IN_OBJECT(g_game, 0x2e210, float *)  // 0x004D53B0
void EnterCrash(CB3PlayerCameraManager *flow, CB3PlayerCameraStateRollingStart *self);

// FUNCTION: 0x00168FC0
// Crash-recovery state handler: on notifications it switches the player flow to the matching state; on
// update it steps the partner flow through its two-stage restart (0x12 then 0x13) once the delay m_restartDelay runs out.
// The two Update transitions must each keep their own copy of the partner-flow restart.
void CB3PlayerCameraStateRollingStart::OnMessage(int msg, int context, int notification, int param)
{
    CB3PlayerCameraManager *flow = (CB3PlayerCameraManager *)context;
    switch (msg)
    {
    case STATEMSG_INIT:
        FlowByte(flow, 0x408) = 12;
        m_restartDelay = -1.0f;
        return;
    case STATEMSG_ENTER:
        EnterCrash(flow, this);
        return;
    case STATEMSG_NOTIFY:
        switch (notification)
        {
        case 0x11:
        {
            int mode = FlowInt(flow, 0xC3C);
            if (mode != 2)
            {
                FlowInt(flow, 0xA94) = mode;
                FlowInt(flow, 0xAA0) = 1;
                FlowInt(flow, 0xAA4) = 1;
                CB3PlayerCameraManager *partner = *(CB3PlayerCameraManager **)((char *)flow + 0xA80);
                FlowInt(flow, 0xA90) = 2;
                FlowFloat(flow, 0xA88) = 0.5f;
                FlowInt(flow, 0xA84) = *(int *)((char *)partner + 0xC2C);
                partner->m_flags &= ~(unsigned __int64)4;
                partner = *(CB3PlayerCameraManager **)((char *)flow + 0xA80);
                if (partner->m_live)
                    partner->m_states[10]->Enter(partner->m_context);
                partner->m_flags |= PLAYERFLOW_FLAG_400;
            }
            flow->SetState(0xBA38E6DCA6D42A7Fui64, 0);
            return;
        }
        case 0xF:
            flow->SetState(0xBA38E6DCF8C737FFui64, 0);
            return;
        case 0x14:
            flow->SetState(0xBA38E82B9CC11F7Fui64, 0);
            return;
        case 0x16:
            flow->SetState(0xBA38E63A96099FBFui64, param);
            return;
        case 0xE:
            flow->SetState(0xBA38E6DC828A38A1ui64, param);
            return;
        case 0x10:
            EnterCrash(flow, this);
            return;
        }
        return;
    case STATEMSG_UPDATE:
        if ((flow->m_flags & 0x400) == 0 && FlowInt(flow, 0xA94) == 0x12 && m_restartDelay == -1.0f)
        {
            m_restartDelay = 0.1f;
            return;
        }
        if (!flow->TestFlag(10) && FlowInt(flow, 0xA94) == 0x13 && m_restartDelay == -1.0f)
        {
            m_restartDelay = 0.1f;
            return;
        }
        if (!flow->TestFlag(10) && FlowInt(flow, 0xA94) == 0x12 && m_restartDelay <= 0.0f)
        {
            flow->SetActiveBehaviour(0x12);
            CB3PlayerCameraManager *partner = *(CB3PlayerCameraManager **)((char *)flow + 0xA80);
            FlowInt(flow, 0xA90) = 0x12;
            FlowInt(flow, 0xA94) = 0x13;
            FlowInt(flow, 0xAA0) = 3;
            FlowInt(flow, 0xAA4) = 1;
            FlowFloat(flow, 0xA88) = g_k3925A4;
            FlowInt(flow, 0xA84) = *(int *)((char *)partner + 0xC2C);
            partner->m_flags &= ~(unsigned __int64)0x40000;
            partner = *(CB3PlayerCameraManager **)((char *)flow + 0xA80);
            if (partner->m_live)
                partner->m_states[10]->Enter(partner->m_context);
            partner->m_flags |= PLAYERFLOW_FLAG_400;
            m_restartDelay = -1.0f;
            return;
        }
        if (!flow->TestFlag(10) && FlowInt(flow, 0xA94) == 0x13 && m_restartDelay <= 0.0f)
        {
            CB3PlayerCameraManager *partner = *(CB3PlayerCameraManager **)((char *)flow + 0xA80);
            FlowInt(flow, 0xA90) = 0x13;
            FlowInt(flow, 0xA94) = 2;
            FlowInt(flow, 0xAA0) = 3;
            FlowInt(flow, 0xAA4) = 1;
            FlowFloat(flow, 0xA88) = 1.0f;
            FlowInt(flow, 0xA84) = *(int *)((char *)partner + 0xC2C);
            partner->m_flags &= ~(unsigned __int64)0x80000;
            partner = *(CB3PlayerCameraManager **)((char *)flow + 0xA80);
            if (partner->m_live)
                partner->m_states[10]->Enter(partner->m_context);
            partner->m_flags |= PLAYERFLOW_FLAG_400;
            m_restartDelay = -1.0f;
            return;
        }
        if (m_restartDelay > 0.0f)
            m_restartDelay -= g_raceFrameTime;
        return;
    }
}

// FUNCTION: 0x00169390
// Enters the crash state: seeds a random generator from the performance counter, picks a random
// camera variant (0-11) for the flow, and starts the partner flow's sub-state 10 (the one at flow+0xA80).
void EnterCrash(CB3PlayerCameraManager *flow, CB3PlayerCameraStateRollingStart *self)
{
    __declspec(align(8)) LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    CRandom rnd;
    rnd.a = ~now.LowPart;
    rnd.b = now.LowPart;
    self->m_racer = g_raceState.racers[flow->m_racer];
    unsigned char cameraVariant = (unsigned char)(rnd.Int() % 12);
    FlowByte(flow, 0x408) = cameraVariant;
    FlowByte(flow, 0x448) = cameraVariant;
    FlowByte(flow, 0x488) = cameraVariant;
    flow->SetActiveBehaviour(0x11);
    CB3PlayerCameraManager *partner = *(CB3PlayerCameraManager **)((char *)flow + 0xA80);
    FlowInt(flow, 0xA90) = 0x11;
    FlowInt(flow, 0xA94) = 0x12;
    FlowInt(flow, 0xAA0) = 3;
    FlowInt(flow, 0xAA4) = 1;
    FlowFloat(flow, 0xA88) = g_k3925A4;
    FlowInt(flow, 0xA84) = *(int *)((char *)partner + 0xC2C);
    partner->m_flags &= ~(unsigned __int64)0x20000;
    partner = *(CB3PlayerCameraManager **)((char *)flow + 0xA80);
    if (partner->m_live)
        partner->m_states[10]->Enter(partner->m_context);
    partner->m_flags |= PLAYERFLOW_FLAG_400;
}
