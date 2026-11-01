// A per-player flow state (vtable 0x3A964C, config/tu_split.csv tu 454, 0x168D60-0x168FC0),
// installed by 0x15900 at owner+0x1E0. While active it re-picks a racer to watch every few
// seconds (sooner the faster the racer goes) and passes screen results on to other states.
// Names are placeholders.
#include "cg1/statemachine.h"
#include "race/playerflow.h"
#include "game/racers.h"
#include "gamemodes/gamemode.h"         // g_racerSlots
#include "core/maths.h"

// TODO(merge): CB3Game +0x2E210 (include/game/raceobj.h).
extern float g_raceFrameTime;           // 0x004D53B0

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

// FUNCTION: 0x00168d60  (NONMATCHING: esc317 class: pure scratch-register tie (skip);one register: the game reloads m_racer into EAX, this build into EDX; tried: b70/b80 store order, m_wait stored per arm, int copy local, > instead of !<=, real Func_167CE0 body as stand-in, free function (flow, self), racer/wait in an inner block, ternary store of m_wait; this session: idx local at top (12), b70 before lookup (27), b80 before lookup (20), racer+speed locals (19), m_wait after b70 (15), block-scoped int copy for b70 (2), const zero local for b80 (2); const racer pointer (2); unsigned index (2); racer slot pointer (2); abs by negate branch (24); MinF operands swapped (29); suspect: allocator tie in the racer pointer's live range; best score 2)
void C_vt_003A964C::PickNext(CPlayerFlow *flow)
{
    const CRacer *racer = g_raceState.racers[(unsigned)flow->m_racer];
    float wait = ClampF(RacerSpeed(racer) * 2.0f, 15.0f, 50.0f);
    if (!(Abs(RacerSpeed(racer)) <= 1.5258789e-05f))
        wait = MinF(3.0f, wait / RacerSpeed(racer) + 1.0f);
    else
        wait = 3.0f;
    m_wait = wait;
    flow->m_b80 = 0;
    {
        int r = flow->m_racer;
        flow->m_b70 = r;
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
