// Per-player flow states (config/tu_split.csv tu 453, 0x168A40-0x168D60): three I01 states of
// the per-player owners (race/playerflow.h), installed by 0x15900 at owner+0x120 (0x3A9C3C),
// +0x190 (0x3AA0DC) and +0x238 (0x3A9044), plus the replay-camera start they share.
// Names are placeholders.
#include "cg1/statemachine.h"
#include "race/playerflow.h"
#include "core/conv.h"

extern bool g_752D80;                   // 0x00752D80
extern bool g_replayCamera;             // 0x0047A132
extern int  g_replayCameraBase;         // 0x0047A134

static const CgsID kStateDefault = 0xBA38E6DC828A38A1ui64;
static const CgsID kState0F      = 0xBA38E6DCF8C737FFui64;
static const CgsID kState10      = 0xBA38E8350DC6A797ui64;
static const CgsID kState11      = 0xBA38E6DCA6D42A7Fui64;
static const CgsID kState14      = 0xBA38E82B9CC11F7Fui64;
static const CgsID kState16      = 0xBA38E63A96099FBFui64;

class C_vt_003A9C3C : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);

    static void Begin(CPlayerFlow *flow);   // 0x168B80 (flow=EAX)
};

class C_vt_003AA0DC : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
};

class C_vt_003A9044 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
};

// FUNCTION: 0x00168a40
void C_vt_003A9C3C::OnMessage(int msg, int context, int a, int b)
{
    CONV_STACK_THIS();
    CPlayerFlow *flow = (CPlayerFlow *)context;
    switch (msg) {
    case STATEMSG_ENTER:
        Begin(flow);
        break;
    case STATEMSG_NOTIFY:
        switch (a) {
        case 0x11:
            flow->SetState(kState11, 0);
            break;
        case 0x0F:
            Begin(flow);
            break;
        case 0x10:
            flow->SetState(kState10, 0);
            break;
        case 0x14:
            flow->SetState(kState14, 0);
            break;
        case 0x16:
            flow->SetState(kState16, b);
            break;
        case 0x0E:
            flow->SetState(kStateDefault, b);
            break;
        }
        break;
    case STATEMSG_UPDATE:
        if (g_752D80 && g_replayCamera)
            flow->m_camera.Update();
        break;
    case STATEMSG_LEAVE:
        flow->m_c47 = false;
        break;
    }
}

// FUNCTION: 0x00168b80
void C_vt_003A9C3C::Begin(CPlayerFlow *flow)
{
    if (g_752D80 && g_replayCamera) {
        CFlowCamera camera;
        camera.target = g_replayCameraBase + 0x340;
        camera.time = 50;
        camera.mode = 1;
        camera.active = true;
        flow->m_camera = camera;
        flow->m_camera.Start();
    } else {
        flow->Func_167CE0(2);
    }
    flow->m_c47 = true;
}

// FUNCTION: 0x00168bf0 (NONMATCHING: one register: the game reloads m_racer into EAX, this build into EDX (same as 0x168D60); esc85: the inner switch arms are in the game's order (jump table 0x168CC0: 0x0F, 0x0E, 0x14, 0x11, 0x16 laid out in that order = source order); tried for the register: forceinline WatchRacer(flow, b80) helper, FollowRacer(flow, racer, mode) helper, m_racer through an inline accessor, a racer local read first, store order swapped (worse), ENTER case after NOTIFY, real Func_167CE0 body as stand-in (no change); sv63_09 (all still 2): returns instead of breaks, ENTER as `if` before the switch (35), ENTER last with returns, per-access context casts, explicit defaults, flow local per arm, CgsID local in 0x16, CStateMachine* local, empty UPDATE/LEAVE cases, (unsigned) inner switch, unsigned racer cast, SetView(flow, 1, racer) inline helper; hk1_08: racer hoisted to function top (85), m_b70 copy before m_b80 store (7), if/else chain on msg (99), NOTIFY case first (2); harness shows no row diff, only "differs" from an instruction size mismatch (jcc/encoding length, text equal); suspect: block layout/jump encoding of the ENTER arm; esc316, all 2: arg local / (unsigned) / (void *) / *(&b) for b in the 0x16 arm, direct m_b70 = m_racer store, unsigned racer local; best score 2)
void C_vt_003AA0DC::OnMessage(int msg, int context, int a, int b)
{
    CPlayerFlow *flow = (CPlayerFlow *)context;
    switch (msg) {
    case STATEMSG_ENTER: {
        int racer = flow->m_racer;
        flow->m_b80 = 1;
        flow->m_b70 = racer;
        flow->Func_167CE0(8);
        break;
    }
    case STATEMSG_NOTIFY:
        switch (a) {
        case 0x0F:
            flow->SetState(kState0F, 0);
            break;
        case 0x0E:
            flow->SetState(kStateDefault, 0);
            break;
        case 0x14:
            flow->SetState(kState14, 0);
            break;
        case 0x11:
            flow->SetState(kState11, 0);
            break;
        case 0x16:
            flow->SetState(kState16, b);
            break;
        }
        break;
    }
}

// FUNCTION: 0x00168cf0
// Plays the camera request passed in b, then returns to the default state on 0x0E.
void C_vt_003A9044::OnMessage(int msg, int context, int a, int b)
{
    CPlayerFlow *flow = (CPlayerFlow *)context;
    switch (msg) {
    case STATEMSG_ENTER:
        flow->m_camera = *(const CFlowCamera *)b;
        flow->m_camera.Start();
        break;
    case STATEMSG_UPDATE:
        flow->m_camera.Update();
        // fall through
    case STATEMSG_NOTIFY:
        if (a == 0x0E)
            flow->SetState(kStateDefault, b);
        break;
    }
}
