// A per-player flow state (vtable 0x3A9D4C, config/tu_split.csv tu 451, 0x1682A0-0x168360).
// One of the I01 states of the per-player owners at g_game+0x28980 (race/playerflow.h),
// installed by 0x15900 at owner+0x100. It remembers which state to go to next and switches
// there when notified with 0x17. Names are placeholders.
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
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "cg1/statemachine.h"

class C_vt_003A9D4C : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);

    CgsID m_next;                       // +0x18
};

static const CgsID kNextDefault = 0xBA38E6DC828A38A1ui64;
static const CgsID kNext0F      = 0xBA38E6DCF8C737FFui64;
static const CgsID kNext11      = 0xBA38E6DCA6D42A7Fui64;
static const CgsID kNext14      = 0xBA38E82B9CC11F7Fui64;

// FUNCTION: 0x001682a0
void C_vt_003A9D4C::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_ENTER: {
        // a = the previous state: return to it later, or to the default.
        CState *prev = (CState *)a;
        if (!prev)
            m_next = kNextDefault;
        else
            m_next = prev->m_id;
        break;
    }
    case STATEMSG_NOTIFY:
        switch (a) {
        case 0x0F:
            m_next = kNext0F;
            break;
        case 0x11:
            m_next = kNext11;
            break;
        case 0x14:
            m_next = kNext14;
            break;
        case 0x17:
            ((CStateMachine *)context)->SetState(m_next, 0);
            break;
        }
        break;
    }
}
