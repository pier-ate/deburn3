// Per-player flow state 0x3A9C3C (0x168A40-0x168B80), one of three I01 states of the per-player owners
// (race/playerflow.h), installed by 0x15900 at owner+0x120; the two others, +0x190 (0x3AA0DC) and +0x238
// (0x3A9044), have their own files (q2x). Names are placeholders.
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
#include "core/consts/distances.h"
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "cg1/statemachine.h"
#include "race/playerflow.h"
#include "core/conv.h"

// The file's own constants, in the game's order (row 458 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krReplayTimeScale = 0.5f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants458(float r) { return r * krReplayTimeScale; }

#define g_752D80 IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80
extern bool g_replayCamera;             // 0x0047A132
extern int  g_replayCameraBase;         // 0x0047A134

static const CgsID kStateDefault = 0xBA38E6DC828A38A1ui64;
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
