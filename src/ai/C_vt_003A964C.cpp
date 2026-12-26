// A per-player flow state (vtable 0x3A964C, config/tu_split.csv tu 454, 0x168D60-0x168FC0),
// installed by 0x15900 at owner+0x1E0. While active it re-picks a racer to watch every few
// seconds (sooner the faster the racer goes) and passes screen results on to other states.
// Names are placeholders.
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
#include "core/rdataconst.h"            // g_k384208

// TODO(merge): CB3Game +0x2E210 (include/game/raceobj.h).
#define g_raceFrameTime IN_OBJECT(g_game, 0x2e210, float *)  // 0x004D53B0

// TODO(merge): CRacer +0x64 (include/game/racers.h).
inline float RacerSpeed(const CRacer *r)
{
    return *(const float *)((const char *)r + 0x64);
}

class C_vt_003A964C : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);

    void PickNext(CPlayerFlow *flow);   // 0x168D60 (this=ECX, flow=EAX)

    float m_time;                       // +0x18 time since the last pick
    float m_wait;                       // +0x1C time until the next pick
};

// FUNCTION: 0x00168d60
// Re-arms the pick timer from the watched racer's speed (2*speed clamped to 15..50, divided by the speed,
// at most 3 s) and watches the flow's own racer again (state 8, m_b80 clear).
void C_vt_003A964C::PickNext(CPlayerFlow *flow)
{
    const CRacer *racer = g_raceState.racers[flow->m_racer];
    float wait = ClampF(2.0f * RacerSpeed(racer), 15.0f, 50.0f);
    if (!(Abs(RacerSpeed(racer)) <= g_k384208))
        wait = MinF(3.0f, wait / RacerSpeed(racer) + 1.0f);
    else
        wait = 3.0f;
    m_wait = wait;
    flow->m_b80 = 0;
    {
        // matching: the racer index goes through a one-element array and a pointer (a plain `unsigned` local
        // leaves the m_racer reload in EDX instead of the game's EAX)
        unsigned racerSlot[1];
        racerSlot[0] = flow->m_racer;
        unsigned *p = racerSlot;
        flow->m_b70 = p[0];
    }
    flow->Func_167CE0(8);
}

// FUNCTION: 0x00168e50
void C_vt_003A964C::OnMessage(int msg, int context, int a, int b)
{
    CPlayerFlow *flow = (CPlayerFlow *)context;
    switch (msg) {
    case STATEMSG_ENTER:
        PickNext(flow);
        m_time = 0.0f;
        m_wait = 3.0f;
        break;
    case STATEMSG_UPDATE:
        m_time += g_raceFrameTime;
        if (m_time > m_wait) {
            PickNext(flow);
            m_time = 0.0f;
        }
        break;
    case STATEMSG_NOTIFY:
        switch (a) {
        case 0x0E:
            flow->SetState(0xBA38E6DC828A38A1ui64, 0);
            break;
        case 0x15:
            flow->SetState(0xBA38E5FB73BF9888ui64, (int)g_racerSlots[flow->m_racer].m_object);
            break;
        case 0x11:
            flow->SetState(0xBA38E6DCA6D42A7Fui64, 0);
            break;
        case 0x16:
            flow->SetState(0xBA38E63A96099FBFui64, b);
            break;
        case 0x0F:
            flow->SetState(0xBA38E6DCF8C737FFui64, b);
            break;
        case 0x12:
            flow->SetState(0xBA38E7C8878337FFui64, b);
            break;
        }
        break;
    }
}
